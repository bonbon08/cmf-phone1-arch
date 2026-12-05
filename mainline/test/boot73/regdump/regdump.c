// SPDX-License-Identifier: GPL-2.0-only
/*
 * regdump: prints a range of 32-bit MMIO registers at load and refuses to stay loaded, to
 * compare the vendor kernel's hardware state with the 7.3 test boot (initramfs tool mmio):
 *   insmod regdump.ko addr=0x11f40300 len=0x80; dmesg | grep regdump
 * Built against the vendor kernel like memlog.ko.
 */
#include <linux/io.h>
#include <linux/module.h>

static unsigned long addr;
static unsigned int len = 0x80;
module_param(addr, ulong, 0444);
module_param(len, uint, 0444);

static int __init regdump_init(void)
{
	void __iomem *base = ioremap(addr, len);
	unsigned int i;

	if (!base)
		return -ENOMEM;
	for (i = 0; i < len; i += 16)
		pr_info("regdump %08lx: %08x %08x %08x %08x\n", addr + i, readl(base + i),
			readl(base + i + 4), readl(base + i + 8), readl(base + i + 12));
	iounmap(base);
	return -EAGAIN;
}
module_init(regdump_init);
MODULE_LICENSE("GPL");
