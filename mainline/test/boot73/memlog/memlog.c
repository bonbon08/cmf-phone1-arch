// SPDX-License-Identifier: GPL-2.0-only
/*
 * memlog: a reserved RAM area as /sys/kernel/debug/memlog, for the vendor kernel, which has
 * no /dev/mem. The mainline test initramfs (boot73/init) writes its log there through
 * /dev/mem; after the warm reboot the vendor kernel reads it back:
 *   insmod memlog.ko [addr=0x9f3ff000 size=0x10000]; cat /sys/kernel/debug/memlog
 * The default is the vendor's "debug_met" reserved region (no-map), unused here.
 */
#include <linux/debugfs.h>
#include <linux/fs.h>
#include <linux/io.h>
#include <linux/module.h>

static unsigned long addr = 0x9f3ff000;
static unsigned long size = 0x10000;
module_param(addr, ulong, 0444);
module_param(size, ulong, 0444);

static void *mem;
static struct dentry *file;

static ssize_t memlog_read(struct file *f, char __user *buf, size_t n, loff_t *pos)
{
	return simple_read_from_buffer(buf, n, pos, mem, size);
}

static ssize_t memlog_write(struct file *f, const char __user *buf, size_t n, loff_t *pos)
{
	return simple_write_to_buffer(mem, size, pos, buf, n);
}

static const struct file_operations memlog_fops = {
	.read = memlog_read,
	.write = memlog_write,
	.llseek = default_llseek,
};

static int __init memlog_init(void)
{
	mem = memremap(addr, size, MEMREMAP_WC);
	if (!mem)
		return -ENOMEM;
	file = debugfs_create_file("memlog", 0600, NULL, NULL, &memlog_fops);
	return 0;
}

static void __exit memlog_exit(void)
{
	debugfs_remove(file);
	memunmap(mem);
}

module_init(memlog_init);
module_exit(memlog_exit);
MODULE_DESCRIPTION("Reserved RAM area as a debugfs file");
MODULE_LICENSE("GPL");
