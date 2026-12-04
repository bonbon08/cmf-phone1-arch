#!/usr/bin/env bash
# One test boot of the mainline kernel on slot b, from the running vendor system (debug boot
# set on slot b, memlog.ko built for it in ~/build on the phone):
#   1. clear the RAM log area, reboot into fastboot
#   2. flash out/boot73-{boot,vendor_boot}.img, boot; the test initramfs ends in fastboot
#   3. flash the debug boot set back, boot the vendor system, read the RAM log
#   mainline/test/boot73/run-test.sh <n>   -> out/boot73-log-<n>.txt
set -euo pipefail
R=$(realpath "$(dirname "$0")/../../..")
N=${1:?usage: run-test.sh <n>}
SSH=$R/scripts/phone-ssh.sh
OUT=$R/out
memlog() { # memlog <shell command using /sys/kernel/debug/memlog>
    timeout 60 "$SSH" "echo alarm | sudo -S -p '' sh -c 'mount -t debugfs none /sys/kernel/debug 2>/dev/null; insmod /home/alarm/build/memlog.ko size=0x300000 && { $1; }; rmmod memlog'"
}
to_fastboot() {
    timeout 15 "$SSH" "echo alarm | sudo -S -p '' sync; echo alarm | sudo -S -p '' python3 -c 'import ctypes; ctypes.CDLL(None).syscall(142,0xfee1dead,672274793,0xA1B2C3D4,b\"bootloader\")'" >/dev/null 2>&1 || true
    for _ in $(seq 60); do fastboot devices 2>/dev/null | grep -q . && return; sleep 3; done
    echo "no fastboot" >&2; exit 1
}
memlog "head -c 3145728 /dev/zero > /sys/kernel/debug/memlog"
to_fastboot
fastboot flash boot_b "$OUT/boot73-boot.img"
fastboot flash vendor_boot_b "$OUT/boot73-vendor_boot.img"
fastboot reboot
t0=$(date +%s)
sleep 20
for _ in $(seq 120); do fastboot devices 2>/dev/null | grep -q . && break; sleep 5; done
echo "== back in fastboot after $(( $(date +%s) - t0 )) s"
fastboot flash boot_b "$OUT/debug-boot.img"
fastboot flash vendor_boot_b "$OUT/debug-vendor_boot.img"
fastboot reboot
for _ in $(seq 60); do timeout 8 "$SSH" true 2>/dev/null && break; sleep 5; done
memlog "cat /sys/kernel/debug/memlog > /tmp/memlog.bin"
timeout 60 "$SSH" "cat /tmp/memlog.bin" > "$OUT/boot73-memlog-$N.bin"
python3 "$R/mainline/test/boot73/read-memlog.py" "$OUT/boot73-memlog-$N.bin" "$OUT/boot73-log-$N.txt"
echo "== $(wc -l < "$OUT/boot73-log-$N.txt") lines in out/boot73-log-$N.txt"
