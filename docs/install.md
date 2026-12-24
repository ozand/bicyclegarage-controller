# Install without compiling

Use Linux with Python 3, venv, unzip and access to USB serial devices. These images are for **M5StickS3 K150 with 8 MiB flash**. Do not select a Cardputer or another ESP32-S3. Installation replaces the current firmware. Leave the board powered throughout each operation.

## 1. Check the download

Download `BicycleGarage-Controller-K150-v0.1.0.zip` and `SHA256SUMS` from the [v0.1.0 release](https://github.com/ozand/bicyclegarage-controller/releases/tag/v0.1.0) into a new directory. The optional rebuild archive is for developers. Run each step in the same terminal. Stop on any error or mismatch.

```sh
sha256sum --check --ignore-missing SHA256SUMS
unzip BicycleGarage-Controller-K150-v0.1.0.zip -d sticks3-v0.1.0
cd sticks3-v0.1.0
python3 scripts/update.py --bundle bundle
```

Check that the **firmware ZIP** shows `OK` and the printed bundle digest matches the one on the release page. The ZIP checksum covers the whole archive. The bundle digest covers the four images and their flash offsets. Neither operation accesses USB.

## 2. Identify and back up your board

Run `ls -l /dev/serial/by-id/` before, during and after unplugging only the StickS3. Use the full path of the link that disappeared and returned. Close any serial monitor. If the device is ambiguous, stop. Review [recovery](recovery.md) first.

```sh
read -r -p "Confirmed /dev/serial/by-id/ path: " PORT
TOOLS="$HOME/.local/share/bg-controller-tools/esptool"
python3 -m venv "$TOOLS"
PY="$TOOLS/bin/python"
"$PY" -m pip install esptool==5.7.0
"$PY" scripts/backup.py --port "$PORT" --confirmed-stick
```

Copy the **verified backup folder** printed by the tool. Keep a second private copy on another disk. Never share the flash dump.

```sh
read -r -p "Verified backup folder: " BACKUP
(cd "$BACKUP" && sha256sum --check SHA256SUMS)
read -r -p "Bundle SHA-256 from the release page: " DIGEST
```

## 3. Write only to the confirmed StickS3

For the **first installation**, use the following command only after a successful backup. It writes the bootloader, partition table, OTA selector and application. Other firmware may store settings outside the preserved NVS area.

```sh
"$PY" scripts/update.py --bundle bundle --sha256 "$DIGEST" --backup "$BACKUP" --port "$PORT" --confirmed-stick --install
```

For a **compatible controller upgrade**, use `--update` in place of `--install` after a fresh backup. If the layout check fails, stop and see [maintenance](update.md).

Wait for successful verification and restart. Choose **BG StickS3** in your cycling app and follow the [controller checks](verification.md). For rollback, use the [same-board recovery instructions](recovery.md).
