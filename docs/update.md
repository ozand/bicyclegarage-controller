# Local controller maintenance

Use USB for a deliberate maintenance operation on **one identified M5StickS3 K150**. Normal rides use BLE. The helper targets Arduino ESP32 2.0.17, its default 8 MiB layout and esptool 5.7.0. It never searches for a port or writes on connection.

For a prebuilt release, follow [Install without compiling](install.md) and skip the build step below. The release archive uses the directory `bundle` in place of `controller-bundle`.

## Prepare and check the build

On the trusted build machine, build the pinned project from its root and put the four matching files into one directory.

```sh
pio run -e sticks3
mkdir -p controller-bundle
cp .pio/build/sticks3/bootloader.bin .pio/build/sticks3/partitions.bin .pio/build/sticks3/firmware.bin controller-bundle/
cp "${PLATFORMIO_CORE_DIR:-$HOME/.platformio}/packages/framework-arduinoespressif32/tools/partitions/boot_app0.bin" controller-bundle/
python3 scripts/update.py --bundle controller-bundle
```

Record the printed SHA-256 through a trusted channel. Transfer the directory and both Python scripts together to the Linux maintenance host. The helper validates the chip identifier, image lengths, image descriptors and embedded digests. It pins the partition table and OTA selector to the versions in this build. The bundle digest covers each offset and length encoded as little-endian 32-bit integers followed by the corresponding bytes, ordered by flash offset. A digest checks integrity. It does not authenticate a publisher. Only accept builds and expected digests from a trusted source.

## Before every write

Follow [backup and recovery](recovery.md). Confirm the physical device by reconnecting it, save a fresh double-read backup and keep that backup private. Set `PORT` to the confirmed stable serial link, `BACKUP` to the folder containing `flash.bin` and `SHA256SUMS`, and `DIGEST` to the trusted bundle digest. Use the same esptool environment as for backup. Keep the board powered throughout the operation.

```sh
PY="$HOME/.local/share/bg-controller-tools/esptool/bin/python"
"$PY" scripts/update.py --bundle controller-bundle
```

### First installation

This replaces the bootloader at 0x0000, partition table at 0x8000, OTA selector at 0xe000 and app0 at 0x10000. It preserves bytes in the Arduino NVS range 0x9000–0xdfff. An unrelated previous firmware may store settings elsewhere. Its full backup is essential.

```sh
"$PY" scripts/update.py --bundle controller-bundle --sha256 "$DIGEST" --backup "$BACKUP" --port "$PORT" --confirmed-stick --install
```

### Desktop maintenance on Fedora

After first installation, run the local English GTK 3 window with the system Python. Keep `maintenance.py`, `backup.py` and `update.py` together. The window uses Fedora’s Python GTK bindings and starts the existing isolated esptool Python for the write.

```sh
/usr/bin/python3 scripts/maintenance.py
```

1. Follow the backup instructions above. Choose the **Firmware bundle** and fresh **Backup folder** containing `flash.bin` and `SHA256SUMS`.
2. Paste the trusted **Expected digest**. Disconnect and reconnect only the controller, using **Refresh** to identify its USB link. Select the matching `/dev/serial/by-id/` entry explicitly.
3. Choose **Review update**. This validates the files locally without opening the port. Verify the link, bundle and backup in the confirmation window.
4. Choose **Cancel** to leave the device untouched or explicitly confirm to start the app-only update. Keep USB connected until verification finishes. Inspect the controller after restart.

This window never installs a bootloader or starts an automatic update. If no USB link appears, check the data cable and device permissions. If the app-only update refuses the existing layout, keep the backup and investigate the mismatch.

### Subsequent updates from the command line

Use this command once the controller is installed. It writes **only app0**. It refuses to write if the existing bootloader, partition table or OTA selector differs from the bundle. This is a local maintenance operation rather than a dual-slot OTA rollout.

```sh
"$PY" scripts/update.py --bundle controller-bundle --sha256 "$DIGEST" --backup "$BACKUP" --port "$PORT" --confirmed-stick --update
```

Both modes check the backup digest and compare the connected board's boot region and app header with that backup before writing. Both verify the selected images and compare NVS contents before resetting. If a check fails, stop and inspect the reason. Never switch to installation merely to bypass an update refusal. If power fails during a write, use the [recovery procedure](recovery.md) on the same board. After reset check the English screen, BLE connection, button mapping and existing preferences.
