#!/bin/sh
# Read-only integration check. No hardware control, TEE calls or user records.
set -eu
root=${1:-}
case "$root" in ""|/*) ;; *) echo 'Use an absolute fixture root' >&2; exit 2 ;; esac
failed=0
check() {
 label=$1
 shift
 if "$@"; then printf 'OK    %s\n' "$label"
 else printf 'CHECK %s\n' "$label"; failed=1
 fi
}
device() {
 if [ -n "$root" ]; then test -e "$1"; else test -c "$1"; fi
}
tlmm() {
 chip=$(readlink -f "$root/dev/davinci-fp-tlmm") || return 1
 device "$chip" || return 1
 case "${chip##*/}" in gpiochip[0-9]*) ;; *) return 1 ;; esac
 node="$root/sys/bus/gpio/devices/${chip##*/}"
 test -d "$node" || return 1
 case "$(readlink -f "$node")" in */f100000.pinctrl/gpiochip*) return 0 ;; *) return 1 ;; esac
}
fw=${DAVINCI_FP_TA:-/usr/lib/firmware/updates/qcom/sm8475/asus/davinci/goodixfp64.mdt}
case "$fw" in /*/goodixfp64.mdt) ;; *) echo 'Expected an absolute goodixfp64.mdt path' >&2;exit 2 ;; esac
parts() {
 for i in 00 01 02 03 04 05 06 07 08; do
  test -s "$root${fw%.mdt}.b$i" || return 1
 done
}
check 'Fingerprint regulator state node' test -e "$root/sys/bus/platform/devices/fingerprint/state"
check 'TEE character device' device "$root/dev/tee0"
check 'TLMM alias and parent controller' tlmm
check 'ASUS trusted app metadata' test -s "$root$fw"
check 'Reference firmware segments b00 through b08' parts
check 'Arch fprintd drop-in (packaged or local)' sh -c 'test -f "$1/etc/systemd/system/fprintd.service.d/50-davinci.conf" || test -f "$1/usr/lib/systemd/system/fprintd.service.d/50-davinci.conf"' sh "$root"
echo 'These checks only cover paths and device wiring. They do not prove a fingerprint match.'
exit "$failed"
