# Userspace integration

## Trusted app

Obtain the matching **goodixfp64** trusted application from your own Zenfone 9 stock vendor firmware. Keep its split files from one release together. The working example has `goodixfp64.mdt` and `goodixfp64.b00` through `goodixfp64.b08`. A different image layout requires separate verification. The checker only tests the presence of these files and cannot verify compatibility.

The Arch service override points at `/usr/lib/firmware/updates/qcom/sm8475/asus/davinci/goodixfp64.mdt`. The postmarketOS setup used `/lib/firmware/qcom/sm8475/asus/davinci/`. To check the second location without editing any service, run

```sh
DAVINCI_FP_TA=/lib/firmware/qcom/sm8475/asus/davinci/goodixfp64.mdt sh check.sh
```

On an OpenRC system a missing systemd override is expected. Review the equivalent runtime paths, permissions and device access in the service actually used.

## libfprint and fprintd

The [patch](../integration/0001-goodix-qtee-driver.patch) shows the integration points in upstream libfprint **1.94.9**. This platform sensor has no ordinary USB device ID. The port registers `goodix_qtee` as a virtual device when the regulator state path and TEE node exist. The driver dispatches blocking operations to a worker and returns progress to the main loop. The custom client also services storage requests from the trusted app. Keep its state local to the handset.

The Meson source list documents the boundary of this excerpt. Only `fp_hw.c` and `fp_hw.h` are supplied here. Applying the patch to an otherwise unmodified libfprint checkout will leave missing sources. Treat it as a reference for an independent port.

| File in this repository | Reference installation |
| --- | --- |
| [72-davinci-fp.rules](../integration/72-davinci-fp.rules) | /usr/lib/udev/rules.d/72-davinci-fp.rules |
| [fprintd-davinci.conf](../integration/fprintd-davinci.conf) | /usr/lib/systemd/system/fprintd.service.d/50-davinci.conf |

The rule creates a stable TLMM symlink. The service uses the alias in its device policy. This grants access to the controller as a whole, so review it before deployment. Keep access scoped to the service. The storage exception is for `/var/lib/davinci-fp/tz`. Preserve existing enrollment data and your usual login method throughout testing.

## Diagnose by layer

| Symptom | First thing to compare |
| --- | --- |
| No fingerprint state file | Booted DTB, regulator consumer and PMIC node |
| Missing TEE | QCOMTEE driver, kernel configuration, matching modules and the actual TEE device number |
| TLMM check fails | Parent device path and udev alias. A different gpiochip number is fine |
| Firmware check fails | TA path, segment set and directory visibility to the service |
| All paths pass but fprintd sees nothing | Confirm that fprintd uses the patched libfprint build with the full driver |
| Driver works outside the service | Compare the effective service environment, device policy and writable storage path |
| Enrollment works but screen unlock fails | Check the desktop's fprintd or PAM integration separately |

Once your complete driver is installed, use the standard fprintd tools with your own test account. Confirm that a different finger is rejected, a matching finger is accepted and a normal reboot preserves the enrollment. Verify desktop unlock separately before depending on it. The published checks make no claim of Android-equivalent security.
