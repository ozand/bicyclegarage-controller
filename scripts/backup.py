"""Read and compare two complete M5StickS3 flash images. For Linux with esptool 5.7.0."""

import argparse
from contextlib import contextmanager
import hashlib
import os
from pathlib import Path
import tempfile

import esptool

SIZE = 8 * 1024 * 1024
BACKUPS = Path.home() / ".local" / "share" / "bg-controller-backups"


def check_port(port):
    """Only allow the stable link selected by physically reconnecting the board."""
    if port.parent != Path("/dev/serial/by-id") or not port.is_symlink():
        raise ValueError("Select the confirmed /dev/serial/by-id/... link.")
    tty = port.resolve(strict=True)
    if tty.parent != Path("/dev") or not tty.name.startswith("ttyACM") or not tty.is_char_device():
        raise ValueError("Expected a USB CDC serial port.")
    device = (Path("/sys/class/tty") / tty.name / "device").resolve(strict=True).parent
    if (device / "idVendor").read_text().strip() != "303a":
        raise ValueError("Expected an Espressif USB device.")


@contextmanager
def connected(port):
    check_port(port)
    with esptool.detect_chip(port=str(port)) as rom:
        if rom.CHIP_NAME != "ESP32-S3":
            raise ValueError("Wrong chip. Expected an ESP32-S3.")
        try:
            if rom.secure_download_mode or rom.get_secure_boot_enabled() or rom.get_flash_encryption_enabled():
                raise ValueError("Protected device. Stop and consult the original firmware provider.")
            description = rom.get_chip_description()
            if not description.startswith("ESP32-S3-PICO-1 "):
                raise ValueError("Wrong ESP32-S3 package. Expected ESP32-S3-PICO-1.")
            print(description)
            esp = esptool.run_stub(rom)
            esptool.attach_flash(esp)
            if esptool.flash_size_bytes(esptool.detect_flash_size(esp)) != SIZE:
                raise ValueError("Expected exactly 8 MiB of flash.")
            yield esp
        finally:
            esptool.reset_chip(rom)


def capture(port):
    with connected(port) as esp:
        print("Reading original flash twice. Keep the USB cable attached.", flush=True)
        data = esptool.read_flash(esp, 0, SIZE, no_progress=True)
        if not data or len(data) != SIZE or data.count(data[:1]) == SIZE:
            raise ValueError("Incomplete or blank flash.")
        if data != esptool.read_flash(esp, 0, SIZE, no_progress=True):
            raise ValueError("Flash reads differ. Do not update.")
        return data


def save(data):
    destination = BACKUPS.resolve()
    if any((folder / ".git").exists() for folder in (destination, *destination.parents)):
        raise ValueError("Backup location must be outside a Git working tree.")
    destination.mkdir(parents=True, mode=0o700, exist_ok=True)
    folder = Path(tempfile.mkdtemp(prefix="sticks3-", dir=destination))
    image = folder / "flash.bin"
    digest = hashlib.sha256(data).hexdigest()
    with image.open("xb") as stream:
        stream.write(data)
        stream.flush()
        os.fsync(stream.fileno())
    if image.read_bytes() != data:
        raise OSError("Backup verification failed. Do not update.")
    (folder / "SHA256SUMS").write_text(f"{digest}  flash.bin\n", encoding="ascii")
    print(f"Verified backup: {folder}")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--port", type=Path, required=True)
    parser.add_argument("--confirmed-stick", action="store_true", required=True,
                        help="I identified this physical StickS3 by unplugging and reconnecting it.")
    args = parser.parse_args()
    os.umask(0o077)
    save(capture(args.port))
