/* SPDX-License-Identifier: GPL-2.0-only */
ENTRY(_head)
SECTIONS
{
	. = 0x40000000;
	.head : { *(.head) }
	.text : { *(.text*) }
	.rodata : { *(.rodata*) }
	.data : { *(.data*) }
	. = ALIGN(16);
	__bss_start = .;
	.bss : { *(.bss*) *(COMMON) }
	. = ALIGN(16);
	__bss_end = .;
	. += 0x10000;
	__stack_top = .;
	ASSERT(. < 0x40200000, "shim too large for its 2 MiB")
	. = 0x40200000;
	.payload : { *(.payload) }
	/DISCARD/ : { *(.comment) *(.note*) *(.eh_frame*) }
}
