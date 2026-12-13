# Source and validation notes

The hardware helper and integration examples are excerpts of a Zenfone 9 Linux port. The device-tree file combines only the fingerprint-related nodes of the working AI2202 board source. The PMIC also supplies cameras. The board-specific data here exclude factory calibration and device identity.

| Material | Origin and license |
| --- | --- |
| hardware/fp_hw.c, hardware/fp_hw.h | Original davinci-fp hardware helpers, GPL-2.0 as marked in each source file. See [license](../licenses/GPL-2.0-only.txt) |
| kernel/fingerprint.dtsi | sm8475-asus-davinci.dts excerpts, [BSD-3-Clause](../licenses/BSD-3-Clause.txt) |
| integration/0001-goodix-qtee-driver.patch | Meson and detection changes against the [libfprint 1.94.9 source tree](https://gitlab.freedesktop.org/libfprint/libfprint/-/tree/v1.94.9). Upstream license terms apply to the included context |
| Remaining files | Integration notes, configuration excerpts, read-only checker and host fixtures |

The original Arch and postmarketOS build patches were byte-identical. Their SHA-256 digest is `4c401b545d073490ea217beac414c61d96b5684d365cba8659cb2d9938c7969d`. The Arch rules and service paths have been checked on a running AI2202. The repository test also rejects fixtures with a missing segment, an incorrect GPIO controller and an absent TEE node. The tests do not exercise biometric authentication.

The discovery patch passed a dry run with zero fuzz against the libfprint 1.94.9 tarball with SHA-256 `6398e7a28c91b3a16ff17e6a577c7a03692a5de509e8def817396f1120823ecf`. Both files in the Arch service table match the installed copies byte for byte. This validates patch context and file provenance only.
