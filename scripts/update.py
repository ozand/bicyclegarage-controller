"""Validate a StickS3 bundle or explicitly install/update a confirmed board."""

import argparse
from hashlib import sha256
from pathlib import Path

# Pinned Arduino ESP32 2.0.17 default_8MB.csv and boot_app0.bin.
PARTITIONS = "1d9cca96de0fe07ad7fc0648b9878ddecd9ce565e38b589ad20fea698ed4c80c"
BOOT_APP0 = "f94c5d786a7a8fab06ac5d10e33bf37711a6697636dc037559ea19cc410a17f0"
NVS = 0x9000
OTA = 0xE000
APP = 0x10000
APP_SIZE = 0x330000


def load_bundle(folder):
    files = [(offset, (folder / name).read_bytes()) for offset, name in (
        (0, "bootloader.bin"), (0x8000, "partitions.bin"),
        (OTA, "boot_app0.bin"), (APP, "firmware.bin"))]
    if sha256(files[1][1]).hexdigest() != PARTITIONS or sha256(files[2][1]).hexdigest() != BOOT_APP0:
        raise ValueError("Unexpected partition layout or OTA selector.")
    for (offset, data), limit in [(files[0], 0x8000), (files[3], APP_SIZE)]:
        if not (64 <= len(data) <= limit and data[0] == 0xE9 and data[12:14] == b"\x09\x00"
                and data[23] == 1 and sha256(data[:-32]).digest() == data[-32:]):
            raise ValueError(f"Invalid ESP32-S3 image at {offset:#x}.")
        if (data[32:36] == b"\x32\x54\xcd\xab") != (offset == APP):
            raise ValueError("Unexpected bootloader or application descriptor.")
    digest = sha256()
    for offset, data in files:
        digest.update(offset.to_bytes(4, "little"))
        digest.update(len(data).to_bytes(4, "little"))
        digest.update(data)
    return files, digest.hexdigest()


def verified_backup(folder):
    image = (folder / "flash.bin").read_bytes()
    receipt = (folder / "SHA256SUMS").read_text(encoding="ascii").strip()
    if len(image) != 8 * 1024 * 1024 or receipt != f"{sha256(image).hexdigest()}  flash.bin":
        raise ValueError("Invalid backup size or SHA256SUMS.")
    return image


def apply(esp, files, original, install):
    import esptool

    # Compare boot sectors and app0 header with the pre-update image. Mutable NVS
    # can change between resets, so read and verify its current bytes separately.
    before = esptool.read_flash(esp, 0, APP + 4096, no_progress=True)
    if (len(before) != APP + 4096 or before[:NVS] != original[:NVS]
            or before[APP:] != original[APP:APP + 4096]):
        raise ValueError("Board does not match backup. Check the physical port and make a fresh backup.")
    if not install:
        for offset, data in files[:-1]:
            if before[offset:offset + len(data)] != data:
                raise ValueError("Bootloader, partition table or OTA selection changed. App-only update refused.")
        files = files[-1:]
    esptool.write_flash(esp, files)
    esptool.verify_flash(esp, files)
    if esptool.read_flash(esp, NVS, OTA - NVS, no_progress=True) != before[NVS:OTA]:
        raise RuntimeError("NVS verification failed. Preserve the backup for recovery.")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--bundle", type=Path, required=True)
    mode = parser.add_mutually_exclusive_group()
    mode.add_argument("--install", action="store_true", help="Write bootloader, layout, OTA selector and app0")
    mode.add_argument("--update", action="store_true", help="Update app0 only on a matching installation")
    parser.add_argument("--sha256", help="Expected bundle digest from trusted build")
    parser.add_argument("--backup", type=Path, help="Verified backup directory from backup.py")
    parser.add_argument("--port", type=Path, help="Physically identified /dev/serial/by-id/... link")
    parser.add_argument("--confirmed-stick", action="store_true")
    args = parser.parse_args()
    files, digest = load_bundle(args.bundle)
    if not (args.install or args.update):
        print(f"Validated bundle SHA-256: {digest}")
        return
    if not (args.confirmed_stick and args.port and args.backup and args.sha256 == digest):
        parser.error("Writing requires --confirmed-stick, --port, --backup and a matching --sha256.")
    original = verified_backup(args.backup)
    from backup import connected
    with connected(args.port) as esp:
        apply(esp, files, original, args.install)
    print("Verified firmware and preserved the NVS partition.")


if __name__ == "__main__":
    main()
