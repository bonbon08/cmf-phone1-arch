// SPDX-License-Identifier: GPL-2.0-only
/*
 * tetris-shim: lets the stock bootloader (MediaTek LK) start a mainline kernel with its own
 * device tree.
 *
 * LK only boots a device tree it can patch: it applies the vendor overlays from dtbo_b and
 * then needs the vendor's nodes (SCP, modem, ...) in it, halting otherwise. So LK gets the
 * stock vendor device tree and this shim as its "kernel". The shim takes from LK's finished
 * tree what only LK knows (memory size, the reserved memory it set up, the command line and
 * the initramfs location, the KASLR seed), writes it into our mainline device tree and
 * starts the mainline kernel embedded behind it (start.S), as the arm64 boot protocol says:
 * MMU off, x0 = device tree.
 */
#include <libfdt.h>
#include <stdint.h>

#define SZ_2M		0x200000UL
#define DTB_SPACE	0x100000

extern char payload_image[], payload_image_end[], payload_dtb[];
void jump_to_kernel(void *entry, void *dtb) __attribute__((noreturn));

static uintptr_t align_up(uintptr_t v, uintptr_t a)
{
	return (v + a - 1) & ~(a - 1);
}

static void halt(void)
{
	for (;;) {
#ifndef SHIM_HOST_TEST	/* built on the PC to test merge() */
		__asm__ volatile("wfi");
#endif
	}
}

/* copy a property from LK's node to ours, if LK has it */
static void copy_prop(const void *lk, int lk_node, void *fdt, int node, const char *name)
{
	int len;
	const void *v = fdt_getprop(lk, lk_node, name, &len);

	if (v)
		fdt_setprop(fdt, node, name, v, len);
}

static int find_memory(const void *fdt)
{
	int node = fdt_path_offset(fdt, "/memory");

	if (node >= 0)
		return node;
	return fdt_node_offset_by_prop_value(fdt, -1, "device_type", "memory", sizeof("memory"));
}

static void merge(const void *lk, void *fdt)
{
	int lk_node, node, child;

	/* memory: LK knows the size */
	lk_node = find_memory(lk);
	node = find_memory(fdt);
	if (lk_node >= 0 && node >= 0)
		copy_prop(lk, lk_node, fdt, node, "reg");

	/* the reserved memory LK set up (TEE, modem, SCP, framebuffer, pstore, ...) */
	lk_node = fdt_path_offset(lk, "/reserved-memory");
	if (lk_node >= 0) {
		node = fdt_path_offset(fdt, "/reserved-memory");
		if (node < 0) {
			node = fdt_add_subnode(fdt, 0, "reserved-memory");
			fdt_setprop_u32(fdt, node, "#address-cells", 2);
			fdt_setprop_u32(fdt, node, "#size-cells", 2);
			fdt_setprop(fdt, node, "ranges", NULL, 0);
		}
		fdt_for_each_subnode(child, lk, lk_node) {
			const char *name = fdt_get_name(lk, child, NULL);
			int len, n;
			const fdt64_t *reg = fdt_getprop(lk, child, "reg", &len);

			/* only fixed regions: dynamic ones are allocated by vendor drivers */
			if (!reg || len < 16)
				continue;
			n = fdt_add_subnode(fdt, node, name);
			if (n < 0)
				continue;
			copy_prop(lk, child, fdt, n, "reg");
			/*
			 * Taken as they are. Making the splash framebuffer (mblock-15) no-map, so
			 * simpledrm could ioremap() it, hangs the kernel within its first 0.1 s.
			 */
			copy_prop(lk, child, fdt, n, "no-map");
			copy_prop(lk, child, fdt, n, "reusable");
		}
	}

	/* command line, initramfs, KASLR seed */
	lk_node = fdt_path_offset(lk, "/chosen");
	node = fdt_path_offset(fdt, "/chosen");
	if (node < 0)
		node = fdt_add_subnode(fdt, 0, "chosen");
	if (lk_node >= 0 && node >= 0) {
		copy_prop(lk, lk_node, fdt, node, "bootargs");
		copy_prop(lk, lk_node, fdt, node, "linux,initrd-start");
		copy_prop(lk, lk_node, fdt, node, "linux,initrd-end");
		copy_prop(lk, lk_node, fdt, node, "kaslr-seed");
		copy_prop(lk, lk_node, fdt, node, "rng-seed");
	}
}

void shim_main(void *lk_fdt)
{
	uintptr_t image = (uintptr_t)payload_image;
	uintptr_t size = payload_image_end - payload_image;
	uint64_t image_size = *(uint64_t *)(payload_image + 16);	/* arm64 Image header */
	uintptr_t kernel, dtb;

	if (fdt_check_header(lk_fdt) || fdt_check_header(payload_dtb))
		halt();

	/* the kernel wants a 2 MiB aligned base; move it up if LK loaded us elsewhere */
	kernel = align_up(image, SZ_2M);
	dtb = align_up(kernel + image_size + SZ_2M, SZ_2M);

	/* the dtb first: the kernel's .bss later covers where payload_dtb is now */
	if (fdt_open_into(payload_dtb, (void *)dtb, DTB_SPACE))
		halt();
	if (kernel != image)
		memmove((void *)kernel, (void *)image, size);
	merge(lk_fdt, (void *)dtb);
	fdt_pack((void *)dtb);

	jump_to_kernel((void *)kernel, (void *)dtb);
}
