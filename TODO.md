# Open work

Handoff list for the next session (state of 2026-12-05). The README's roadmap tables say *what*
works; this file says *what to do next* and where to start. Keep it current: strike what is done,
add what you find.

## Waiting for a test by the owner (needs hands on the phone)

| What | How to test | Code |
|---|---|---|
| USB keyboard over an OTG adapter | plug it in; `cat /sys/class/usb_role/*/role` should say `host`, `journalctl -b \| grep tetris-usb-role` shows "host (Type-C stack)" | `rootfs/overlay/usr/local/bin/tetris-usb-role` |
| Double-tap to wake (FT3519 port) | `sudo python3 mainline/test/gesture-test.py` on the phone, then double-tap the dark screen; touch must work after waking | `mainline/drivers/input/touchscreen/focaltech-ft3519.c` |
| Torch tile in the control centre | Nothing shell → swipe down → "Taschenlampe" | Nothing_Wayland `shell/nothing_de/control.py` |
| Fingerprint after a reboot | unlock with the finger after the next boots; if not: `sudo tetris-fp list`, `ls /dev/goodix_fp` (see docs/09, Fingerprint). Cause on 4 Dec: the phone still ran the old `tetris-fp-hal` without the TEE wait; deployed on 4 Dec | `rootfs/overlay/usr/local/bin/tetris-fp-hal` |
| Upper case on the lock screen | ⇧ key on the lock screen keyboard (tap: next letter, twice: caps lock); hot-installed into the old nothing-de 0.1.0 on the phone, active after a reboot | Nothing_Wayland branch `lockscreen-shift` (PR open) |
| Minecraft on the GPU | start the 26.3 instance from Prism as usual (wrapper command `tetris-vulkan` is set in its `instance.cfg`, old file `instance.cfg.vorher-2026-12-04`; backend Vulkan, max 60 FPS). Raise the render distance if it runs well. Tested on 4 Dec only with a direct Java launch (no Prism account dialog over SSH) | `rootfs/src/tetris-vk-compat`, `rootfs/overlay/usr/local/bin/tetris-vulkan` |
| Clock in the status bar | correct (CET) after the next reboot; `/etc/localtime` was linked by hand on 14 Nov | `scripts/build-rootfs.sh` (TIMEZONE) |

## Move to mainline 7.x: drivers

Status values as in the README. All ports live in `mainline/`, build for the phone kernel with
`mainline/test/build-for-phone.sh` (6.1) and for 7.3 as external modules in `out/mainline-7.3`
(`make ARCH=arm64 LLVM=1 W=1 M=<dir> modules`; modpost errors there only mean no Module.symvers).

### MT6375: all parts written; next: the HK auxadc and the SC8541 charge pump

Core (`mainline/drivers/mfd/mt6375.c`), Type-C (`tcpci_mt6375.c`), charger
(`mt6375-charger.c`) and ADC (`mainline/drivers/iio/adc/mt6375-adc.c`) are written and build; none has run (see "Not run yet" below).

1. ~~**ADC**~~ done 4 Dec: `mainline/drivers/iio/adc/mt6375-adc.c` (built for 6.1 and 7.3, not run;
   scales checked against the vendor ADC). Binding not checked with dt-schema (install
   `dtschema` and run `make dt_binding_check` in the 7.3 tree).
2. ~~**Gauge**~~ done 4 Dec with our own algorithm (owner's choice):
   `mainline/drivers/power/supply/mt6375-gauge.c`, built for 6.1 and 7.3, not run; current
   conversion checked against the vendor driver. Open: battery temperature (the vendor reads
   it through the HK auxadc `mediatek,mt6375-auxadc`, no port yet), tuning the anchors on a
   7.x kernel (rest time, full condition), saving the level across reboots (userspace).
3. Charger follow-ups: ADC readings (VBUS, IBUS) in the power supply through `io-channels`
   (`&mt6375_adc MT6375_ADC_CHGVIN` / `MT6375_ADC_IBUS`); the
   SC8541 charge pump (I2C11 0x6a, vendor `sc8541_charger.c`) for fast charging and PD above 5 V
   (then add higher sink PDOs in `mainline/dts/tetris-mt6375.dtsi`).

### Not run yet (built only)

These need a 7.x kernel on the phone; on the vendor kernel the MT6375 core would take the chip
from the vendor charger and gauge (charging and battery level would stop).

- `mainline/drivers/mfd/mt6375.c`, `mainline/drivers/usb/typec/tcpm/tcpci_mt6375.c`,
  `mainline/drivers/power/supply/mt6375-charger.c`, `mainline/drivers/iio/adc/mt6375-adc.c`,
  `mainline/drivers/power/supply/mt6375-gauge.c` (checked read-only on the phone through
  i2c-dev: ids, RT2 bank, IRQ masks, every charger field decodes to the vendor driver's values)
- HL5280 audio switch = mainline `fsa4480` (`mainline/dts/tetris-hl5280-audioswitch.dtsi`)
- AW88261 speaker amp = mainline `aw88261` with the vendor `aw882xx_acf.bin`
  (`mainline/dts/tetris-aw88261-speaker.dtsi`, checker `mainline/tests/check_aw88261_acf.py`)

### Done on the vendor kernel, built for 7.3

RT6010 haptics, FT3519 touch (incl. FOD, screen off, double-tap), LM3644 flash LED. Each is loaded
by `initramfs/init` right before the vendor module it replaces.

### Other rows of the README's 7.x table

- **Kernel config / device tree for 7.x**: builds (4 Dec). `mainline/apply-to-tree.sh` on a clean
  v7.3 (or `patches/mainline/0001-0003`), `make ARCH=arm64 LLVM=1 defconfig tetris.config`,
  `make Image modules dtbs`. **Boots on the phone into a test initramfs** (4 Dec):
  `mainline/test/build-boot73.sh`, then `mainline/test/boot73/run-test.sh <n>` (log in
  `out/boot73-log-<n>.txt` and `out/boot73-console-<n>.txt`; `boot73/lk-events.sh` shows how
  LK/ATF saw the run). Since 5 Dec every run ends in a boot loop that needs Power + Volume
  down (see below); the script waits and restores.
  Found on the way, all fixed in the dts: pinctrl-mt6878 wants the vendor reg-names (its 7.3
  binding says otherwise), and i2c-mt65xx's optional "vbus" regulator lookup searches the
  bus's children and found the TCPC's vbus-supply (a deadlock; I2C5 now has `vio18`).
  Test boots on 5 Dec (runs 18-33, branch `mainline/fb73`):
  - **simpledrm works**: the splash framebuffer is a no-map `reserved-memory` node in the
    board dts (the shim keeps it instead of LK's `mblock-15-framebuffer`); fbcon shows the
    console on the display (seen by the owner, run 27). The "no-map hangs" of 4 Dec were a
    shim bug (an unaligned 64-bit load with the MMU off; now `-mstrict-align`, `fdt64_ld`).
  - **USB device**: mtu3 + XS-PHY probe (`mediatek,mt6878-mtu3`/`-xsphy`, dr_mode
    peripheral, no power domain/clock driver), the init's NCM+ACM gadget binds and pulls
    up D+, but the PC never sees it: the MT6375 TCPC keeps DRP toggling (TCPM log ends in
    `TOGGLING` at 1.5 s, no attach is ever reported although CC2 shows Rp), so the PC port
    sees Rp now and then and drops VBUS ("power ready off" every few seconds). Next: find
    why the TCPC raises no alert after Look4Connection (compare the vendor
    `tcpc_mt6375.c` toggling/low-power handling, rt1711h's `start_drp_toggling`); read TCPCI
    registers 0x10-0x23 with `regmap_read` from the driver (reading the whole regmap through
    debugfs hangs). The charger now runs BC1.2 once per attach (it re-ran it ~900 times).
    The XS-PHY node got a `ranges` window after the test (same addresses, not run again).
  - **The test loop needs the owner's hands again**: LK takes every reset of the 7.3
    kernel (reboot into fastboot, panic, watchdog) for an abnormal boot: `RAM_CONSOLE detect
    abnormal boot wdt_status:0x8401C6`, no DDR reserve (the RAM log is lost), boot mode
    dropped, normal boot of the test again, in a loop until Power + Volume down. Only runs
    18 and 19 came back cleanly; unclear why. The shim now sets stage 3 in NONRST_REG2 as
    the vendor's aee hangdet does (LK then says "rst from: kernel" instead of "?"), not
    enough. Next: what the vendor kernel writes before a reboot (aee `ram_console` in SRAM
    0x11D000, `wdt_status`/`exp_type`, mrdump control block) and do the same in the shim or
    a tiny 7.x driver. The preloader's "FASTBOOT" handshake (it answers `READYTOO`) did not
    change the boot.
  - Debug aids: the shim writes progress marks to NONRST_REG (0x1c00a020; ATF prints it on a
    watchdog reset, `boot73/lk-events.sh`); the kernel console goes to ramoops in debug_met
    (`out/boot73-console-<n>.txt`, also after a hang if the RAM survives); softdog panics on
    a hang before the init.
  Still open from 4 Dec:
  1. touch: no answer (its vdd is a PMIC LDO); needs the MT6363/MT6369 regulators (SPMI)
  2. an MT6878 clock driver (vendor `clk-mt6878*.c` as the template, mainline's mt8188/mt8196
     clock drivers as the model); then real clocks for I2C/UART/USB instead of the fixed ones
  3. PMIC regulators (MT6363/MT6369 on SPMI: mainline has mt6363 bits, check), UFS with its
     PHY and clocks (storage for the rootfs)
- **Display panel** (s6e8fc3x02, AMOLED): vendor `drivers/gpu/drm/panel/panel-samsung-s6e8fc3x02.c`
  plus HBM patch 0003; a mainline DRM panel driver is a candidate once there is a display path.
- Blocked (need blobs or a whole subsystem): GPU, display path, modem, Wi-Fi/BT, GNSS, camera,
  sensors hub, fingerprint TEE.
- Chips in the vendor DT that are **not fitted** on this phone (no nodes needed): rt5133, both
  rt6160, rt4831, rt5512, upm6720.

## Open features on the current (vendor) system

- **Desktop OpenGL on the GPU**: Zink on the Mali Vulkan (with `tetris-vk-compat`) would give
  OpenGL 4.x, but Mesa's EGL only loads Zink on Wayland with a DRM render node (`failed to
  create dri2 screen`; with `LIBGL_ALWAYS_SOFTWARE` Zink wants a CPU device). Needs a Mesa
  patch: Zink through kopper on the swrast path with a hardware Vulkan device.
- **libhybris patch 0004** is only rebuilt into the Vulkan Wayland platform on the phone
  (`/opt/libhybris/lib/libhybris/vulkanplatform_wayland.so`, old one `.orig`); the EGL Wayland
  platform shares the file and gets it with the next `build-libhybris.sh` (untested there).

- **Calls**: no audio; incoming calls only on MIPC (`rootfs/src/tetris-mipc`, `tetris-voicecall`).
- **Standby**: the SoC hangs in deep sleep; suspend is disabled.
- **GPS first fix**: needs a test outdoors.
- **Headset over USB-C adapter**: untested.
- **Unexplained reset** on 14 Nov 2026: first boot after an empty battery, journal ends at 480 s
  without an oops (`journalctl -b <n>`; the pstore console record on the phone is a stale one
  from 1 Nov, kernel build #1). Watch whether it happens again.
- **Charger asleep on a PC port at end of charge** (vendor kernel): power ready 0, IBUS 0, the
  battery carries the load (-30 to -70 mA). Seen with the vendor driver; unclear whether it is
  intended. Check with a wall charger.
- Android `charger` service in the Halium container restarts every 5 s ("cannot set
  capabilities for charger"): harmless, but noise and wakeups; could be disabled in the container.
- **Nothing shell on the phone is old**: the installed nothing-de 0.1.0 is from 14 Nov (Nothing_Wayland
  `2c84408`); main has themes, splash etc. since. Rebuild and install it (makepkg on the phone),
  then `lockscreen.py` comes from the package again.
- Harmless kernel warnings at boot: `enable_irq` unbalanced in `mt6375_battery` (via
  `fg_sw_bat_cycle_accu`), `scs_patch` on module load.
