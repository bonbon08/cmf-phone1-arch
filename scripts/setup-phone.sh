#!/usr/bin/env bash
# Second stage, run on the PC after the first boot of the Arch rootfs (phone on USB).
# Everything that needs the phone itself to build:
#   1. Halium 16 GSI system image for the Android container (GPU, modem, camera HALs)
#   2. libhybris (+ our patches)            -> /opt/libhybris
#   3. wlroots0.20 with our hwcomposer backend (GPU Phosh)
#   4. ModemManager plugin for the MediaTek modem
#   5. camera app
#   6. GPS client (tetris-gnss)
#   7. fingerprint client (tetris-fp)
#   7b. Vulkan compat library for the Mali GPU (tetris-vk-compat, used by tetris-vulkan)
#   8. the Nothing shell (nothing-wm + nothing-shell, phone layout; scripts/setup-nothing.sh)
# then switches the GPU shell on and reboots into the Nothing shell (Phosh stays installed). Takes a while (libhybris and wlroots compile on
# the phone) and needs internet on the phone (WLAN, or `sudo scripts/host-nat.sh up`).
#
# Usage: setup-phone.sh <halium-system.img>
#   PHOSH=1 setup-phone.sh ...   keeps Phosh as the shell instead of the Nothing shell
#   NOTHING_SRC=<dir>            Nothing_Wayland checkout for setup-nothing.sh
#   SUDO_PASS=...                if alarm's password is no longer "alarm"
#   The image: LuneOS halium_arm64 GSI (webOS-ports/halium-images, release
#   halium-luneos-20261005, halium_arm64 20261017-1); unpack it to the raw system.img.
set -euo pipefail
P=$(realpath "$(dirname "$0")/..")
IMG=${1:?usage: setup-phone.sh <halium-system.img>}
SSH="$P/scripts/phone-ssh.sh"
scp_() { scp -i "$P/out/ssh/id_ed25519" -o UserKnownHostsFile="$P/out/known_hosts" \
    -o StrictHostKeyChecking=accept-new "$@"; }
PHONE=alarm@172.16.42.1
PASS=${SUDO_PASS:-alarm}
export SUDO_PASS=$PASS

echo "== Halium system image"
scp_ "$IMG" "$PHONE:system.img"
"$SSH" "echo '$PASS' | sudo -S -p '' install -Dm644 system.img /var/lib/lxc/android/system.img && rm system.img"

echo "== sources and patches"
"$SSH" 'rm -rf ~/libhybris-patches ~/mm-plugin-tetris ~/tetris-camera-app ~/tetris-gnss ~/tetris-fp ~/tetris-vk-compat; mkdir -p ~/libhybris-patches'
scp_ "$P"/pkgbuilds/*.sh "$P/patches/wlroots/0002-hwcomposer-backend-hybris-allocator.patch" "$PHONE:"
scp_ "$P"/patches/libhybris/*.patch "$PHONE:libhybris-patches/"
scp_ -r "$P/patches/modemmanager/tetris" "$PHONE:mm-plugin-tetris"
scp_ -r "$P/rootfs/src/tetris-camera-app" "$PHONE:tetris-camera-app"
scp_ -r "$P/rootfs/src/tetris-gnss" "$PHONE:tetris-gnss"
scp_ -r "$P/rootfs/src/tetris-fp" "$PHONE:tetris-fp"
scp_ -r "$P/rootfs/src/tetris-vk-compat" "$PHONE:tetris-vk-compat"

echo "== libhybris"
"$SSH" "SUDOPW='$PASS' ~/build-libhybris.sh"
echo "== wlroots (hwcomposer backend)"
"$SSH" "SUDOPW='$PASS' ~/build-wlroots-phoc.sh"
echo "== ModemManager plugin"
"$SSH" "SUDOPW='$PASS' ~/build-mm-plugin-tetris.sh"
echo "== camera app"
"$SSH" "make -C ~/tetris-camera-app && echo '$PASS' | sudo -S -p '' make -C ~/tetris-camera-app install"

echo "== GPS"
"$SSH" "make -C ~/tetris-gnss && echo '$PASS' | sudo -S -p '' sh -c 'make -C ~/tetris-gnss install && systemctl enable tetris-gnss'"

echo "== fingerprint"
"$SSH" "make -C ~/tetris-fp && echo '$PASS' | sudo -S -p '' sh -c 'make -C ~/tetris-fp install && systemctl enable tetris-fp'"

echo "== Vulkan compat library"
"$SSH" "make -C ~/tetris-vk-compat && echo '$PASS' | sudo -S -p '' make -C ~/tetris-vk-compat install"

if [ -z "${PHOSH:-}" ]; then
    echo "== Nothing shell"
    "$P/scripts/setup-nothing.sh" ${NOTHING_SRC:+"$NOTHING_SRC"}
fi

echo "== GPU shell on, reboot"
"$SSH" "echo '$PASS' | sudo -S -p '' sh -c 'touch /etc/tetris-android/gpu-shell; systemctl reboot'" || true
echo "Done. After the reboot the shell starts on the GPU (falls back to software if that fails)."
