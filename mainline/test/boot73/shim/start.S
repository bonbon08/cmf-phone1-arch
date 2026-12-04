/* SPDX-License-Identifier: GPL-2.0-only */
/*
 * Entry with an arm64 Image header, so LK loads the shim like a kernel. Code, data, .bss and
 * the stack stay in the first 2 MiB; the embedded mainline Image starts 2 MiB in (a valid
 * kernel base if LK loads us 2 MiB aligned), its dtb right behind it.
 */
	.section .head, "ax"
	.globl _head
_head:
	b	start			/* code0 */
	.long	0			/* code1 */
	.quad	0			/* text_offset */
	.quad	0			/* image_size, set by the build */
	.quad	0xa			/* flags: little endian, 4K pages, any 2M base */
	.quad	0, 0, 0
	.ascii	"ARM\x64"		/* magic */
	.long	0

start:
	mov	x19, x0			/* LK's device tree */
	adrp	x1, __bss_start
	add	x1, x1, :lo12:__bss_start
	adrp	x2, __bss_end
	add	x2, x2, :lo12:__bss_end
1:	cmp	x1, x2
	b.hs	2f
	str	xzr, [x1], #8
	b	1b
2:	adrp	x1, __stack_top
	add	x1, x1, :lo12:__stack_top
	mov	sp, x1
	mov	x0, x19
	bl	shim_main
3:	wfi
	b	3b

	.text
	.globl jump_to_kernel
jump_to_kernel:			/* x0 = kernel entry, x1 = dtb */
	mov	x4, x0
	mov	x0, x1
	mov	x1, xzr
	mov	x2, xzr
	mov	x3, xzr
	ic	iallu			/* the kernel may have moved */
	dsb	sy
	isb
	br	x4

	.section .payload, "a"
	.globl payload_image, payload_image_end, payload_dtb
payload_image:
	.incbin	PAYLOAD_IMAGE
payload_image_end:
	.balign	8
payload_dtb:
	.incbin	PAYLOAD_DTB
