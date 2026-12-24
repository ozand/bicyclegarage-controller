# Security policy

## Supported versions

Security fixes target the latest stable M5StickS3 firmware release and its bundled tools, starting with v0.1.0. Use the [latest release](https://github.com/ozand/bicyclegarage-controller/releases/latest) when checking an issue. Older builds and custom forks have no separate maintenance branch.

## Report privately

[Open a private security advisory](https://github.com/ozand/bicyclegarage-controller/security/advisories/new) while signed in to GitHub. Include the affected release, board model, host operating system, expected behavior, observed impact and minimal steps using synthetic data. Keep sensitive details out of public issues and pull requests.

Remove device identifiers, credentials and personal information. Never attach a flash backup or a real ride recording.

## Operating precautions

Use Bluetooth in a trusted environment. The optional telemetry service transmits unencrypted ride data. Keep only one cycling host connected. Before installing firmware, verify the release checksums, identify the board and [save a private backup](docs/recovery.md).
