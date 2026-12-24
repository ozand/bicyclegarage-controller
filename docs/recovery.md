# Preserve and recover an M5StickS3

Use a data cable only during provisioning. The controller runs wirelessly afterwards.
This procedure targets Linux, M5StickS3 (K150) and esptool 5.7.0.

## Identify the board before opening any port

1. Run `ls -l /dev/serial/by-id/` before, during and after disconnecting only the StickS3.
2. Select the single link that disappears and returns. Another board can have the same VID/PID or chip package. Never select by port order. Stop if the identity remains ambiguous.
3. Close any serial monitor on this board. Keep it attached to reliable power. The backup resets the controller and runs a temporary loader in RAM. It never writes flash.

## Save the original image

From the repository root, set `PORT` to the **full stable link** identified above. Use your normal user account.

```sh
TOOLS="$HOME/.local/share/bg-controller-tools/esptool"
python3 -m venv "$TOOLS"
"$TOOLS/bin/python" -m pip install esptool==5.7.0
"$TOOLS/bin/python" scripts/backup.py --port "$PORT" --confirmed-stick
```

The script verifies the chip package and capacity, rejects protected devices, and compares two complete 8 MiB reads in one session. It saves one verified image in a unique private folder under `~/.local/share/bg-controller-backups/`. Flash can contain private configuration. Keep it offline, outside source control and away from shared logs. Keep a second private copy on a separate disk.

Set `BACKUP` to the printed folder and verify it before any update.

```sh
(cd "$BACKUP" && sha256sum --check SHA256SUMS)
```

If identification, reads or verification fail, stop. A backup of SPI flash does not preserve eFuses. Do not alter eFuses, enable secure boot or change encryption during an update.

## Restore only on the same board

This **overwrites the entire flash**, including current settings. Use it only when rollback is intended, after confirming the physical board again and checking the backup. If necessary, follow [M5Stack download mode](https://docs.m5stack.com/en/core/StickS3) and reconfirm the device path. Never use force flags.

```sh
(
  set -eu
  cd "$BACKUP"
  sha256sum --check SHA256SUMS
  test "$(wc -c < flash.bin)" -eq 8388608
  "$TOOLS/bin/python" -m esptool --chip esp32s3 --port "$PORT" write-flash 0x0 flash.bin
)
```

Wait for successful verification and reset. Confirm that the original firmware starts. See the [esptool basic commands](https://docs.espressif.com/projects/esptool/en/latest/esp32s3/esptool/basic-commands.html).
