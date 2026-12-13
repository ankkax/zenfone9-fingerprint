# Zenfone 9 fingerprint reader on Linux

This is a bring-up guide for the **ASUS Zenfone 9 (AI2202, davinci, SM8475)**. The power button contains a **Goodix GF3626**. The most useful starting point is the Qualcomm TEE. The normal Linux SPI stack does not own this reader.

```text
Lock screen → fprintd → libfprint (goodix_qtee) → /dev/tee0 → ASUS goodixfp64
                                  │                              │
                             power, reset, IRQ             sensor over SPI
```

The reference port has enrolled a finger, accepted a match, rejected a different finger and unlocked the screen. The current Arch Linux ARM phone runs a 7.3.8-based kernel, libfprint-davinci 1.94.9-1, fprintd 1.94.5-2 and davinci-device 1-8. Its earlier postmarketOS port used the same driver with Alpine packaging. You can use fprintd without adopting the reference phone's desktop shell.

**Scope** — This repository builds the GPIO and power-control library. It includes the board fragment, the libfprint discovery and build patch, a udev rule, an fprintd service override and a read-only check. The patch references a separate custom driver. Enrollment and screen unlock require the complete port. Firmware, the trusted-app client, authentication code, enrolled prints and device-specific state are excluded.

## Start here

1. Check the [board wiring and kernel prerequisites](docs/bring-up.md). Pay special attention to the LDO3 limits before merging any device-tree changes.
2. On the phone run `sh check.sh` as a regular user. It checks paths and wiring without toggling power, opening the TEE, claiming the sensor, contacting fprintd or reading enrollment data. The defaults match the reference Arch installation.
3. On a development machine run `make test` with a C compiler, Linux GPIO v2 headers, Make, binutils, cpp, dtc and fdtget. It builds `build/libdavinci-fp-hw.a`, checks mock layouts and compiles the DTS fragment with placeholder parent nodes. It does not flash, install or operate the reader.
4. Compare the [userspace integration](docs/userspace.md) with your distribution. An existing TEE node alone is insufficient for libfprint discovery.

## If you are comparing ports

The most useful report is your distro, kernel version, whether your kernel includes Qualcomm QTEE support, the six lines from `sh check.sh` and the first stage that fails. Say whether you have a driver that registers as `goodix_qtee`. Avoid sharing firmware, private keys, raw logs, templates or the contents of either fingerprint database.

[Source notes and licensing](docs/source.md)
