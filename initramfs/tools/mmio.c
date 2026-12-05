// mmio <phys addr> [value]: reads (prints 0x%08x) or writes one 32-bit register through an
// mmap of /dev/mem, for the initramfs (the Arch Linux ARM busybox has no devmem applet).
// Registers a driver claimed need iomem=relaxed. Freestanding (no libc) like reboot-mode.c.
#define SYS_openat 56
#define SYS_close 57
#define SYS_write 64
#define SYS_exit 93
#define SYS_munmap 215
#define SYS_mmap 222
#define AT_FDCWD -100
#define O_RDWR 2
#define O_SYNC 04010000
#define PROT_RW 3
#define MAP_SHARED 1
#define PAGE 4096UL

static long sc(long n, long a, long b, long c, long d, long e, long f)
{
	register long x8 asm("x8") = n, x0 asm("x0") = a, x1 asm("x1") = b, x2 asm("x2") = c,
		      x3 asm("x3") = d, x4 asm("x4") = e, x5 asm("x5") = f;
	asm volatile("svc #0" : "+r"(x0) : "r"(x8), "r"(x1), "r"(x2), "r"(x3), "r"(x4), "r"(x5)
		     : "memory");
	return x0;
}

static unsigned long hex(const char *s)
{
	unsigned long v = 0;

	if (s[0] == '0' && (s[1] == 'x' || s[1] == 'X'))
		s += 2;
	for (; *s; s++)
		v = v * 16 + (*s <= '9' ? *s - '0' : (*s | 0x20) - 'a' + 10);
	return v;
}

void _start_c(long *sp)
{
	char **argv = (char **)(sp + 1);
	unsigned long addr;
	volatile unsigned int *reg;
	unsigned int v;
	char out[11];
	char *p;
	long mem;
	int i;

	if (sp[0] < 2)
		sc(SYS_exit, 2, 0, 0, 0, 0, 0);
	addr = hex(argv[1]);
	mem = sc(SYS_openat, AT_FDCWD, (long)"/dev/mem", O_RDWR | O_SYNC, 0, 0, 0);
	if (mem < 0)
		sc(SYS_exit, 3, 0, 0, 0, 0, 0);
	p = (char *)sc(SYS_mmap, 0, PAGE, PROT_RW, MAP_SHARED, mem, (long)(addr & ~(PAGE - 1)));
	if ((unsigned long)p > -4096UL)
		sc(SYS_exit, 4, 0, 0, 0, 0, 0);
	reg = (volatile unsigned int *)(p + (addr & (PAGE - 1) & ~3UL));
	if (sp[0] > 2) {
		*reg = (unsigned int)hex(argv[2]);
	} else {
		v = *reg;
		out[0] = '0';
		out[1] = 'x';
		for (i = 0; i < 8; i++)
			out[2 + i] = "0123456789abcdef"[(v >> (28 - 4 * i)) & 0xf];
		out[10] = '\n';
		sc(SYS_write, 1, (long)out, sizeof(out), 0, 0, 0);
	}
	sc(SYS_munmap, (long)p, PAGE, 0, 0, 0, 0);
	sc(SYS_close, mem, 0, 0, 0, 0, 0);
	sc(SYS_exit, 0, 0, 0, 0, 0, 0);
}

asm(".globl _start\n_start:\n mov x0, sp\n b _start_c\n");
