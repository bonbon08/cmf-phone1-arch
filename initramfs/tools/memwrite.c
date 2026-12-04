// memwrite <phys addr> <file>: copies the file to physical memory through an mmap of /dev/mem
// (on arm64 read/write on /dev/mem refuse no-map reserved memory, mmap doesn't).
// Freestanding (no libc) like reboot-mode.c, for the initramfs.
#define SYS_openat 56
#define SYS_close 57
#define SYS_read 63
#define SYS_exit 93
#define SYS_munmap 215
#define SYS_mmap 222
#define SYS_msync 227
#define AT_FDCWD -100
#define O_RDWR 2
#define O_SYNC 04010000
#define PROT_RW 3
#define MAP_SHARED 1
#define MAX (1L << 20)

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
	long mem, in, n, total = 0;
	char *p;

	if (sp[0] < 3)
		sc(SYS_exit, 2, 0, 0, 0, 0, 0);
	addr = hex(argv[1]);
	in = sc(SYS_openat, AT_FDCWD, (long)argv[2], 0, 0, 0, 0);
	mem = sc(SYS_openat, AT_FDCWD, (long)"/dev/mem", O_RDWR | O_SYNC, 0, 0, 0);
	if (in < 0 || mem < 0)
		sc(SYS_exit, 3, 0, 0, 0, 0, 0);
	p = (char *)sc(SYS_mmap, 0, MAX, PROT_RW, MAP_SHARED, mem, (long)addr);
	if ((unsigned long)p > -4096UL)
		sc(SYS_exit, 4, 0, 0, 0, 0, 0);
	while (total < MAX && (n = sc(SYS_read, in, (long)(p + total), MAX - total, 0, 0, 0)) > 0)
		total += n;
	sc(SYS_msync, (long)p, MAX, 4 /* MS_SYNC */, 0, 0, 0);
	sc(SYS_munmap, (long)p, MAX, 0, 0, 0, 0);
	sc(SYS_close, in, 0, 0, 0, 0, 0);
	sc(SYS_close, mem, 0, 0, 0, 0, 0);
	sc(SYS_exit, 0, 0, 0, 0, 0, 0);
}

asm(".globl _start\n_start:\n mov x0, sp\n b _start_c\n");
