// SPDX-License-Identifier: GPL-2.0
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <poll.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/ioctl.h>
#include <time.h>
#include <unistd.h>
#include <linux/gpio.h>

#include "fp_hw.h"

#define TLMM_LABEL	"f100000.pinctrl"
#define GPIO_RESET	71
#define GPIO_IRQ	40
#define POWER_STATE	"/sys/bus/platform/devices/fingerprint/state"

static void msleep(int ms)
{
	struct timespec ts = { ms / 1000, (ms % 1000) * 1000000L };

	while (nanosleep(&ts, &ts) && errno == EINTR)
		;
}

static int open_tlmm(void)
{
	struct gpiochip_info info;
	struct dirent *de;
	DIR *d = opendir("/dev");
	int fd = -ENODEV;

	if (!d)
		return -errno;
	while ((de = readdir(d))) {
		char p[300];
		int f;

		if (strncmp(de->d_name, "gpiochip", 8))
			continue;
		snprintf(p, sizeof(p), "/dev/%s", de->d_name);
		f = open(p, O_RDWR | O_CLOEXEC);
		if (f < 0)
			continue;
		if (!ioctl(f, GPIO_GET_CHIPINFO_IOCTL, &info) &&
		    !strcmp(info.label, TLMM_LABEL)) {
			fd = f;
			break;
		}
		close(f);
	}
	closedir(d);
	return fd;
}

static int request_line(int chip, unsigned int off, uint64_t flags, int val)
{
	struct gpio_v2_line_request r;

	memset(&r, 0, sizeof(r));
	r.offsets[0] = off;
	r.num_lines = 1;
	snprintf(r.consumer, sizeof(r.consumer), "davinci-fp");
	r.config.flags = flags;
	if (flags & GPIO_V2_LINE_FLAG_OUTPUT) {
		r.config.num_attrs = 1;
		r.config.attrs[0].attr.id = GPIO_V2_LINE_ATTR_ID_OUTPUT_VALUES;
		r.config.attrs[0].attr.values = val;
		r.config.attrs[0].mask = 1;
	}
	if (ioctl(chip, GPIO_V2_GET_LINE_IOCTL, &r))
		return -errno;
	return r.fd;
}

static int set_line(int fd, int val)
{
	struct gpio_v2_line_values v = { .bits = val ? 1 : 0, .mask = 1 };

	return ioctl(fd, GPIO_V2_LINE_SET_VALUES_IOCTL, &v) ? -errno : 0;
}

int fp_hw_open(struct fp_hw *hw, const char *power_path)
{
	int ret;

	memset(hw, 0, sizeof(*hw));
	hw->reset_fd = hw->irq_fd = hw->cancel_fd = -1;
	hw->power_path = power_path ? (*power_path ? power_path : NULL) : POWER_STATE;
	hw->chip_fd = open_tlmm();
	if (hw->chip_fd < 0)
		return hw->chip_fd;
	/*
	 * Request RESET as output without changing its level: read it first
	 * as input so a running sensor is not reset by merely opening it.
	 */
	ret = request_line(hw->chip_fd, GPIO_RESET, GPIO_V2_LINE_FLAG_INPUT, 0);
	if (ret >= 0) {
		struct gpio_v2_line_values v = { .mask = 1 };
		int cur = !ioctl(ret, GPIO_V2_LINE_GET_VALUES_IOCTL, &v) && (v.bits & 1);

		close(ret);
		ret = request_line(hw->chip_fd, GPIO_RESET, GPIO_V2_LINE_FLAG_OUTPUT, cur);
	}
	if (ret < 0)
		goto err;
	hw->reset_fd = ret;
	ret = request_line(hw->chip_fd, GPIO_IRQ, GPIO_V2_LINE_FLAG_INPUT |
			   GPIO_V2_LINE_FLAG_EDGE_RISING, 0);
	if (ret < 0)
		goto err;
	hw->irq_fd = ret;
	return 0;
err:
	fp_hw_close(hw);
	return ret;
}

static int power_write(struct fp_hw *hw, int on)
{
	int fd, ret = 0;
	const char *s = on ? "enabled" : "disabled";

	if (!hw->power_path)
		return 0;
	fd = open(hw->power_path, O_WRONLY | O_CLOEXEC);
	if (fd < 0)
		return -errno;
	if (write(fd, s, strlen(s)) < 0)
		ret = -errno;
	close(fd);
	return ret;
}

int fp_hw_power(struct fp_hw *hw, int on)
{
	int ret;

	if (!on) {
		set_line(hw->reset_fd, 0);
		msleep(10);
		return power_write(hw, 0);
	}
	set_line(hw->reset_fd, 0);
	ret = power_write(hw, 1);
	if (ret)
		return ret;
	msleep(15);
	ret = set_line(hw->reset_fd, 1);
	msleep(3);
	return ret;
}

int fp_hw_reset(struct fp_hw *hw)
{
	int ret = set_line(hw->reset_fd, 0);

	if (ret)
		return ret;
	msleep(3);
	ret = set_line(hw->reset_fd, 1);
	msleep(3);
	return ret;
}

int fp_hw_wait_irq(struct fp_hw *hw, int timeout_ms)
{
	struct pollfd pfd[2] = {
		{ .fd = hw->irq_fd, .events = POLLIN },
		{ .fd = hw->cancel_fd, .events = POLLIN },
	};
	struct gpio_v2_line_event ev;
	int ret = poll(pfd, hw->cancel_fd >= 0 ? 2 : 1, timeout_ms);

	if (ret <= 0)
		return ret < 0 ? -errno : 0;
	if (hw->cancel_fd >= 0 && (pfd[1].revents & POLLIN))
		return -ECANCELED;
	if (read(hw->irq_fd, &ev, sizeof(ev)) != sizeof(ev))
		return -EIO;
	return 1;
}

int fp_hw_irq_level(struct fp_hw *hw)
{
	struct gpio_v2_line_values v = { .mask = 1 };

	if (ioctl(hw->irq_fd, GPIO_V2_LINE_GET_VALUES_IOCTL, &v))
		return -errno;
	return v.bits & 1;
}

void fp_hw_close(struct fp_hw *hw)
{
	if (hw->irq_fd >= 0)
		close(hw->irq_fd);
	if (hw->reset_fd >= 0)
		close(hw->reset_fd);
	if (hw->chip_fd >= 0)
		close(hw->chip_fd);
	hw->irq_fd = hw->reset_fd = hw->chip_fd = -1;
}
