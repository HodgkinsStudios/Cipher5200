# Cipher5200 documentation

[Project README](../README.md) · [Release notes](RELEASE_NOTES.md) · [Changelog](../CHANGELOG.md)

## Getting started

| Guide | Description |
|---|---|
| [User guide](USER_GUIDE.md) | Controls, preferences, peripherals, saves and recording |
| [Build and installation](BUILDING.md) | Linux dependencies, build targets and packaging |
| [ROM loading](ROM_LOADING.md) | Cartridge formats and BIOS requirements |

## Accuracy and compatibility

| Reference | Description |
|---|---|
| [Hardware accuracy](ACCURACY.md) | Subsystem coverage, diagnostic evidence and limitations |
| [Game compatibility](COMPATIBILITY.md) | Startup verdicts and methodology |
| [ROM compatibility CSV](ROM_COMPATIBILITY.csv) | Individual cartridge identities and SHA-256 hashes |
| [v0.3.1 execution results](verification/v031_startup_execution.csv) | BIOS-backed execution verification |
| [Testing and reproduction](TESTING.md) | Regression suites and release verification |

The tested collection contains 215 cartridge files representing 212 unique byte images. Startup compatibility is not full-game playability, and regression counts do not establish a universal hardware accuracy percentage.

## Development and release

- [Core architecture](ARCHITECTURE.md)
- [Shared core ABI](CORE_ABI.md)
- [Contributing](../CONTRIBUTING.md)
- [Third-party notices](../NOTICE.md)
