# Contributing to BicycleGarage Controller

Use a public issue for ordinary bugs and feature proposals. For a suspected security problem, follow [SECURITY.md](SECURITY.md).

## Build and test

From the repository root, use PlatformIO Core to build for the M5StickS3 (K150) without flashing a device.

```sh
pio run -e sticks3
```

Run the [portable C++ tests](README.md#build-and-test) and `python scripts/producer.py` with Python 3. The producer prints two sample telemetry frames without connecting to Bluetooth. For changes to device behavior, follow the [hardware checks](docs/verification.md) when a board is available. If you change a packet, update the [protocol](docs/protocol.md), example and tests together.

## Before opening a pull request

- Use your GitHub noreply address for commits. Stage the intended files, run `python scripts/check_public.py` and review the diff before pushing. See [public checks](docs/public-check.md) for coverage.
- Use synthetic rides and sample values. Keep flash backups, device addresses, serial numbers, recordings, local paths and credentials out of commits, screenshots and reports.
- Describe the user-visible change and how to reproduce it. List the checks that passed and identify anything you could not test on hardware.

Only submit material you have the right to share under the [MIT license](LICENSE). Keep third-party notices intact.
