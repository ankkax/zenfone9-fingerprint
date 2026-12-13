/* SPDX-License-Identifier: GPL-2.0 */
/*
 * Sensor power, reset and interrupt for the Goodix GF3626 on the Zenfone 9.
 *
 * The sensor sits on a TrustZone-owned SPI bus (QUP SE10, GPIO 36-39); Linux
 * only drives its supply, reset line and interrupt line:
 *   VCC   PM8010 "j" LDO3, 3.0 V: DT node "fingerprint" (regulator-output,
 *         drivers/regulator/userspace-consumer.c), sysfs "state"
 *   RESET TLMM GPIO 71, active low, output
 *   IRQ   TLMM GPIO 40, rising edge on finger / image ready
 * Stock timing (gf3626 driver): VCC on, 15 ms, RESET high, 3 ms; reset pulse:
 * low 3 ms, high, 3 ms.
 */
#ifndef DAVINCI_FP_HW_H
#define DAVINCI_FP_HW_H

struct fp_hw {
	int chip_fd;
	int reset_fd;		/* line request, output */
	int irq_fd;		/* line request, rising edge events */
	const char *power_path;	/* sysfs "state" file or NULL */
	int cancel_fd;		/* -1, or an fd that becomes readable to abort waits */
};

/* power_path NULL: default sysfs path; "" leaves power alone. */
int fp_hw_open(struct fp_hw *hw, const char *power_path);
int fp_hw_power(struct fp_hw *hw, int on);
int fp_hw_reset(struct fp_hw *hw);
/* Returns 1 on an edge, 0 on timeout, -ECANCELED if cancel_fd fired, <0 on error. */
int fp_hw_wait_irq(struct fp_hw *hw, int timeout_ms);
int fp_hw_irq_level(struct fp_hw *hw);
void fp_hw_close(struct fp_hw *hw);

#endif
