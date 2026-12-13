# Board and kernel

The board fragment is specific to the Zenfone 9. Check your board identity and your existing DTS before making changes. Different phones with a Goodix part can have different wiring or firmware.

| Function | Working davinci configuration |
| --- | --- |
| SPI | QUP SE10, GPIOs 36–39, owned by TrustZone |
| Power | PM8010 J, LDO3, regulator-output consumer named fingerprint |
| Reset | TLMM GPIO 71, active low, initially low with pull-down |
| Interrupt | TLMM GPIO 40, rising edge |
| TLMM label | f100000.pinctrl |
| Power control | /sys/bus/platform/devices/fingerprint/state |
| Trusted-app interface | /dev/tee0 on the reference device |

**Supply warning.** The reference board uses 2,992,000 µV minimum and 3,000,000 µV maximum. The nearby discrete values are 2.992 V and 3.008 V. The latter caused a SoC reset during bring-up. Preserve both limits. Keep the numeric limits even though the label `vreg_l3j_3p0` suggests 3 V.

## Merge checklist

- Compare [fragment.config](../kernel/fragment.config) with the kernel you actually boot. This is an excerpt of working settings, so keep the rest of your platform configuration. QCOMTEE is a module here. Make sure your image ships the matching module. A downstream Android kernel with a different secure-world interface needs independent integration.
- Review [fingerprint.dtsi](../kernel/fingerprint.dtsi). The names `tlmm`, `apps_rsc` and `regulators-4` match the reference tree. Find the existing PM8010 instance with PMIC ID **j**. Merge the LDO3 properties there and preserve the camera supplies on the same PMIC. Avoid duplicate regulators, duplicate labels or a second consumer under a different name.
- Use the existing board build to compile the final DTB. For example, `fdtget board.dtb /fingerprint compatible` should report `regulator-output`. Compare the numerical `vout-supply` cell with the phandle of that board's J LDO3. Phandles vary between builds.
- Keep the trusted SPI bus under its existing owner. The Linux client needs the GPIO character device, regulator consumer and Qualcomm TEE interface.

## Hardware code

[fp_hw.h](../hardware/fp_hw.h) exposes the hardware helper API. The implementation searches gpiochips by controller label. Chip numbers can change across boots. It requests reset and a rising-edge interrupt with the Linux GPIO v2 API. Its power-on sequence holds reset low, enables the supply, waits 15 ms, releases reset and waits 3 ms. The reset pulse uses 3 ms low followed by 3 ms high.

Only one driver should own the lines. The library is for a driver that manages acquisition and release. The diagnostic script never calls it.
