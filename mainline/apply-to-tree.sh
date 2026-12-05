#!/usr/bin/env bash
# Adds all CMF Phone 1 ports to a mainline kernel tree, so it builds a kernel for the phone:
# the drivers with their Kconfig/Makefile entries, the device-tree bindings and headers, the
# MT6878 SoC dtsi with the phone's board dts (arch/arm64/boot/dts/mediatek), and
# MAINTAINERS entries. Run it on a clean tree; it refuses to run twice.
#   mainline/apply-to-tree.sh <linux-tree>
# Then: make ARCH=arm64 LLVM=1 defconfig tetris.config && make ARCH=arm64 LLVM=1 W=1
# (tetris.config is mainline/configs/tetris.config, copied to arch/arm64/configs/).
set -euo pipefail
M=$(realpath "$(dirname "$0")")
T=${1:?usage: apply-to-tree.sh <linux-tree>}
[[ -f $T/drivers/input/misc/Kconfig ]] || { echo "not a kernel tree: $T" >&2; exit 1; }
grep -q INPUT_RT6010_HAPTIC "$T/drivers/input/misc/Kconfig" && { echo "already applied" >&2; exit 1; }

# drivers, headers, bindings, device trees: same paths in the tree as in mainline/
for f in drivers/input/misc/rt6010-haptic.c \
         drivers/input/touchscreen/focaltech-ft3519.c \
         drivers/leds/flash/leds-lm3644.c \
         drivers/mfd/mt6375.c \
         drivers/usb/typec/tcpm/tcpci_mt6375.c \
         drivers/power/supply/mt6375-charger.c \
         drivers/power/supply/mt6375-gauge.c \
         drivers/iio/adc/mt6375-adc.c \
         include/dt-bindings/iio/adc/mediatek,mt6375-adc.h \
         Documentation/devicetree/bindings/input/richtek,rt6010-haptic.yaml \
         Documentation/devicetree/bindings/leds/ti,lm3644.yaml \
         Documentation/devicetree/bindings/mfd/mediatek,mt6375.yaml; do
    install -Dm644 "$M/$f" "$T/$f"
done
for f in "$M"/dts/*.dts "$M"/dts/*.dtsi; do
    install -m644 "$f" "$T/arch/arm64/boot/dts/mediatek/"
done
install -Dm644 "$M/configs/tetris.config" "$T/arch/arm64/configs/tetris.config"

python3 - "$T" <<'PY'
import sys, pathlib
T = pathlib.Path(sys.argv[1])

def insert(path, anchor, text, after=False):
    p = T / path
    s = p.read_text()
    assert s.count(anchor) == 1, (path, anchor)
    p.write_text(s.replace(anchor, anchor + text if after else text + anchor))

def kconfig(d, before, name, body):
    insert(f"{d}/Kconfig", f"config {before}\n", f"config {name}\n{body}\n")

def make(d, anchor_line, line):
    insert(f"{d}/Makefile", anchor_line + "\n", line + "\n", after=True)

kconfig("drivers/input/misc", "INPUT_HISI_POWERKEY", "INPUT_RT6010_HAPTIC", '''\
\ttristate "RT6010 haptic driver (LRA actuator)"
\tdepends on I2C
\tselect INPUT_FF_MEMLESS
\thelp
\t  Say Y or M if your device has an RT6010 haptic driver with an
\t  LRA vibration motor, such as the CMF Phone 1. The motor is
\t  exposed as a force-feedback device (FF_RUMBLE). The chip
\t  configuration is read from the firmware file haptic_config.bin.

\t  To compile this driver as a module, choose M here: the module
\t  will be called rt6010-haptic.
''')
make("drivers/input/misc", "obj-$(CONFIG_INPUT_REGULATOR_HAPTIC)\t+= regulator-haptic.o",
     "obj-$(CONFIG_INPUT_RT6010_HAPTIC)\t+= rt6010-haptic.o")

kconfig("drivers/input/touchscreen", "TOUCHSCREEN_EDT_FT5X06", "TOUCHSCREEN_FT3519", '''\
\ttristate "FocalTech FT3519 touchscreen"
\tdepends on I2C
\thelp
\t  Say Y or M if your device has a FocalTech FT3519 touch
\t  controller, such as the CMF Phone 1 (multitouch, the spot of
\t  the fingerprint sensor, double-tap to wake).

\t  To compile this driver as a module, choose M here: the module
\t  will be called focaltech-ft3519.
''')
make("drivers/input/touchscreen", "obj-$(CONFIG_TOUCHSCREEN_EDT_FT5X06)\t+= edt-ft5x06.o",
     "obj-$(CONFIG_TOUCHSCREEN_FT3519)\t+= focaltech-ft3519.o")

kconfig("drivers/leds/flash", "LEDS_MT6370_FLASH", "LEDS_LM3644", '''\
\ttristate "LED flash support for TI LM3644"
\tdepends on I2C && LEDS_CLASS_FLASH
\tselect REGMAP_I2C
\thelp
\t  Say Y or M for the TI LM3644 dual flash LED driver, such as the
\t  flash and torch of the CMF Phone 1.

\t  To compile this driver as a module, choose M here: the module
\t  will be called leds-lm3644.
''')
make("drivers/leds/flash", "obj-$(CONFIG_LEDS_MT6370_FLASH)\t+= leds-mt6370-flash.o",
     "obj-$(CONFIG_LEDS_LM3644)\t+= leds-lm3644.o")

kconfig("drivers/mfd", "MFD_MT6370", "MFD_MT6375", '''\
\ttristate "MediaTek MT6375 SubPMIC"
\tdepends on I2C && OF
\tselect MFD_CORE
\tselect REGMAP
\tselect REGMAP_IRQ
\thelp
\t  Say Y or M for the MediaTek MT6375 SubPMIC core: charger,
\t  USB Type-C port controller, ADC and fuel gauge behind several
\t  I2C addresses. The functions have their own drivers.

\t  To compile this driver as a module, choose M here: the module
\t  will be called mt6375.
''')
make("drivers/mfd", "obj-$(CONFIG_MFD_MT6370)\t+= mt6370.o",
     "obj-$(CONFIG_MFD_MT6375)\t+= mt6375.o")

kconfig("drivers/usb/typec/tcpm", "TYPEC_TCPCI_MT6370", "TYPEC_TCPCI_MT6375", '''\
\ttristate "MediaTek MT6375 Type-C driver"
\tdepends on MFD_MT6375
\thelp
\t  Say Y or M for the USB Type-C port controller of the MediaTek
\t  MT6375 SubPMIC, on the TCPCI core.

\t  To compile this driver as a module, choose M here: the module
\t  will be called tcpci_mt6375.
''')
make("drivers/usb/typec/tcpm", "obj-$(CONFIG_TYPEC_TCPCI_MT6370)\t+= tcpci_mt6370.o",
     "obj-$(CONFIG_TYPEC_TCPCI_MT6375)\t+= tcpci_mt6375.o")

kconfig("drivers/power/supply", "CHARGER_MT6370", "CHARGER_MT6375", '''\
\ttristate "MediaTek MT6375 charger"
\tdepends on MFD_MT6375 && REGULATOR
\tselect LINEAR_RANGES
\thelp
\t  Say Y or M for the switching charger of the MediaTek MT6375
\t  SubPMIC: charge limits, BC1.2 detection and the OTG boost.

\t  To compile this driver as a module, choose M here: the module
\t  will be called mt6375-charger.

config BATTERY_MT6375
\ttristate "MediaTek MT6375 fuel gauge"
\tdepends on MFD_MT6375 && IIO
\thelp
\t  Say Y or M for the fuel gauge of the MediaTek MT6375 SubPMIC.
\t  The battery level is counted from the gauge's coulomb counter
\t  with OCV, rest and end-of-charge corrections.

\t  To compile this driver as a module, choose M here: the module
\t  will be called mt6375-gauge.
''')
make("drivers/power/supply", "obj-$(CONFIG_CHARGER_MT6370)\t+= mt6370-charger.o",
     "obj-$(CONFIG_CHARGER_MT6375)\t+= mt6375-charger.o\n"
     "obj-$(CONFIG_BATTERY_MT6375)\t+= mt6375-gauge.o")

kconfig("drivers/iio/adc", "MEDIATEK_MT6370_ADC", "MEDIATEK_MT6375_ADC", '''\
\ttristate "MediaTek MT6375 ADC"
\tdepends on MFD_MT6375
\thelp
\t  Say Y or M for the charger ADC of the MediaTek MT6375 SubPMIC
\t  (VBUS, VSYS, VBAT, IBUS, IBAT, temperatures).

\t  To compile this driver as a module, choose M here: the module
\t  will be called mt6375-adc.
''')
make("drivers/iio/adc", "obj-$(CONFIG_MEDIATEK_MT6370_ADC) += mt6370-adc.o",
     "obj-$(CONFIG_MEDIATEK_MT6375_ADC) += mt6375-adc.o")

insert("arch/arm64/boot/dts/mediatek/Makefile",
       "dtb-$(CONFIG_ARCH_MEDIATEK) += mt6795-sony-xperia-m5.dtb\n",
       "dtb-$(CONFIG_ARCH_MEDIATEK) += mt6878-nothing-tetris.dtb\n", after=True)

# MT6878 compatibles in bindings that already cover the IP block
insert("Documentation/devicetree/bindings/usb/mediatek,mtu3.yaml",
       "          - mediatek,mt8173-mtu3\n", "          - mediatek,mt6878-mtu3\n")
insert("Documentation/devicetree/bindings/phy/mediatek,xsphy.yaml",
       "          - mediatek,mt7988-xsphy\n", "          - mediatek,mt6878-xsphy\n")

insert("MAINTAINERS", "RICOH R5C592 MEMORYSTICK DRIVER\n",
       "RICHTEK RT6010 HAPTIC DRIVER\n"
       "S:\tMaintained\n"
       "F:\tDocumentation/devicetree/bindings/input/richtek,rt6010-haptic.yaml\n"
       "F:\tdrivers/input/misc/rt6010-haptic.c\n\n")
PY
echo "applied to $T"
