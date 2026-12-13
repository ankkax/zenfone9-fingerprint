#!/bin/sh
set -eu
d=$(mktemp -d)
trap 'rm -rf -- "$d"' EXIT
unset DAVINCI_FP_TA
fw=$d/usr/lib/firmware/updates/qcom/sm8475/asus/davinci
ctrl=$d/sys/devices/platform/soc/f100000.pinctrl/gpiochip9
mkdir -p "$d/sys/bus/platform/devices/fingerprint" "$ctrl" "$d/sys/bus/gpio/devices" "$d/dev" "$fw" "$d/etc/systemd/system/fprintd.service.d"
touch "$d/sys/bus/platform/devices/fingerprint/state" "$d/dev/tee0" "$d/dev/gpiochip9"
touch "$d/etc/systemd/system/fprintd.service.d/50-davinci.conf"
ln -s gpiochip9 "$d/dev/davinci-fp-tlmm"
ln -s "$ctrl" "$d/sys/bus/gpio/devices/gpiochip9"
for ext in mdt b00 b01 b02 b03 b04 b05 b06 b07 b08; do echo dummy >"$fw/goodixfp64.$ext"; done
sh check.sh "$d" >/dev/null
negative() {
 if sh check.sh "$d" >"$d/check"; then echo 'Missing fixture went undetected' >&2;exit 1;fi
 grep -F "CHECK $1" "$d/check" >/dev/null
}
rm "$fw/goodixfp64.b06"
negative 'Reference firmware segments'
echo dummy >"$fw/goodixfp64.b06"
rm "$d/sys/bus/gpio/devices/gpiochip9"
ln -s "$d/dev" "$d/sys/bus/gpio/devices/gpiochip9"
negative 'TLMM alias'
rm "$d/dev/tee0"
negative 'TEE character device'
echo 'PASS fixture discovery, missing firmware, wrong GPIO controller and missing TEE'
# Isolate DTS syntax from the board source. Only one regulator mode is referenced.
mkdir -p "$d/dt-bindings/regulator"
echo '#define RPMH_REGULATOR_MODE_HPM 3' >"$d/dt-bindings/regulator/qcom,rpmh-regulator.h"
cat >"$d/sample.dts" <<'DTS'
/dts-v1/;
/ {
    tlmm: pinctrl {};
    apps_rsc: rsc {};
};
#include "fingerprint.dtsi"
DTS
cpp -P -nostdinc -I"$d" -Ikernel -undef -x assembler-with-cpp "$d/sample.dts" >"$d/sample.pp"
dtc -I dts -O dtb -o "$d/sample.dtb" "$d/sample.pp"
get() { fdtget "$d/sample.dtb" "$@"; }
test "$(get /fingerprint compatible)" = regulator-output
test "$(get /pinctrl/fp-irq-default-state pins)" = gpio40
test "$(get /pinctrl/fp-reset-default-state pins)" = gpio71
ldo=/rsc/regulators-4/ldo3
test "$(get /fingerprint vout-supply)" = "$(get "$ldo" phandle)"
test "$(get "$ldo" regulator-min-microvolt)" = 2992000
test "$(get "$ldo" regulator-max-microvolt)" = 3000000
echo 'PASS isolated DTS syntax, pin selection, regulator limits and reference'
