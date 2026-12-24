// SPDX-License-Identifier: GPL-2.0-only
/*
 * Test module, not a driver: switches the MT6878's radio subsystem (CONNSYS) on, reads the IDs
 * of its digital part and of the radio chip (MT6631), sets both up and starts the Wi-Fi
 * processor, whose firmware the bootloader has already put into memory. Removal switches it off.
 * The order of the steps follows the vendor's consys_hw_pwr_on() and wf_pwr_on_consys_mcu().
 * Left out: the subsystem's own sleep mode (and with it the code for its restore engine).
 */
#include <linux/arm-smccc.h>
#include <linux/bitfield.h>
#include <linux/delay.h>
#include <linux/io.h>
#include <linux/iopoll.h>
#include <linux/module.h>
#include <linux/of_address.h>
#include <linux/of_platform.h>
#include <linux/platform_device.h>
#include <linux/pm_runtime.h>
#include <linux/regulator/consumer.h>
#include <linux/soc/mediatek/mtk_sip_svc.h>

/* offsets from 0x18000000 */
#define CFG_ON_ADIE_CTL		0x01010	/* bit 0: radio chip out of reset */
#define WT_SLP_TOP_CK_ADDR	0x03084
#define WT_SLP_TOP_CK_0		0x03120	/* bit 0: enable, bit 1: busy */
#define CFG_IP_VERSION		0x11000
#define CFG_EFUSE		0x11020
#define RFSPI_STA		0x42000
#define RFSPI_TOP_ADDR		0x42050
#define RFSPI_TOP_WDAT		0x42054
#define RFSPI_TOP_RDAT		0x42058
#define SEMA_M2_OWN_STA(n)	(0x72000 + (n) * 4)
#define SEMA_M2_OWN_REL(n)	(0x72200 + (n) * 4)

#define IP_VERSION_MT6878	0x02050401
#define IP_VERSION_WF		0x02040300
#define ADIE_CHIP_ID		0x24
#define ADIE_EFUSE_CTL		0x100
#define ADIE_EFUSE_DATA(n)	(0x11c + (n) * 4)
#define SEMA_RFSPI		12

#define CFG_ON_PWRCTRL1		0x01210	/* bit 16: ready */
#define WF_SLP_CTRL		0x01440	/* bit 0: bus protection */
#define WF_SLP_STATUS		0x01444
#define RGU_WF_PWR		0x00010
#define RGU_WF_PWR_KEY		0x57460000
#define RGU_WF_CPU_RST_B	0x00120
#define SYSRAM			0x50000
#define SYSRAM_SIZE		0x5000
#define SW_CR_ADIE_ID		0x53800
#define SW_CR_DDIE_EFUSE	0x53820
#define SW_CR_RADIO_STATUS	0x53834
#define SW_CR_CLOCK_TYPE	0x5383c
#define BUS_WF_PERI_REMAP	0x4b364
#define HOST_WAKEUP_WF		0x601a4
#define HOST_REMAP_EMI		0x60354
#define HOST_PWR_STATES		0x60a10
#define HOST_WF_MON_EN		0x60b00
#define HOST_WF_MON_SEL		0x60b04
#define HOST_WF_MON_OUT		0x60b10
#define WF_AP2WF_REMAP		0x400120
#define WF_IP_VERSION		0x4b0010
#define WF_ROMCODE_INDEX	0x4c1604
#define WF_SLPPROT_STATUS	0x4c300c
#define WF_BUSHANG		0x4f0440
#define WF_REMAP_WIN		0x500000
#define WF_DEBUG_CTRL_AO	0x810f0000
#define WF_ROM_DONE		0x1d1e

#define MTK_SIP_CONNSYS		MTK_SIP_SMC_CMD(0x534)
#define SIP_CONNSYS_EMI_REMAP	70

#define EMI_FW_VERSION_PTR	0xb00024
#define EMI_SIZE		0xd00000

#define SRCLKEN_RC_CFG1		0x1c00d004
#define CKSYS_CONN_REQ		0x10000504

/* pad settings of the lines to the radio chip, as the vendor sets them */
#define IOCFG_RT		0x11ec0000
#define IOCFG_RT_DRV0		0x00
#define IOCFG_RT_PUPD0		0x90

static bool wifi = true;
module_param(wifi, bool, 0444);
MODULE_PARM_DESC(wifi, "start the Wi-Fi processor");

struct connsys {
	struct device *dev;
	void __iomem *base;
	struct regulator_bulk_data supplies[3];
	phys_addr_t emi;
	bool wifi_on;
};

static int connsys_rmw(phys_addr_t pa, u32 mask, u32 val)
{
	void __iomem *p = ioremap(pa, 4);

	if (!p)
		return -ENOMEM;
	writel((readl(p) & ~mask) | val, p);
	iounmap(p);
	return 0;
}

static int connsys_top_ck(struct connsys *c, bool on)
{
	u32 v = readl(c->base + WT_SLP_TOP_CK_0);

	writel(on ? v | BIT(0) : v & ~BIT(0), c->base + WT_SLP_TOP_CK_0);
	return readl_poll_timeout(c->base + WT_SLP_TOP_CK_0, v, !(v & BIT(1)), 5, 500);
}

static int connsys_adie_read(struct connsys *c, u32 addr, u32 *val)
{
	u32 v;
	int ret;

	ret = readl_poll_timeout(c->base + RFSPI_STA, v, !(v & BIT(5)), 50, 5000);
	if (ret)
		return ret;
	writel(0xb000 | addr, c->base + RFSPI_TOP_ADDR);
	writel(0, c->base + RFSPI_TOP_WDAT);
	udelay(1);
	ret = readl_poll_timeout(c->base + RFSPI_STA, v, !(v & BIT(5)), 50, 5000);
	if (ret)
		return ret;
	*val = readl(c->base + RFSPI_TOP_RDAT);
	return 0;
}

static int connsys_adie_write(struct connsys *c, u32 addr, u32 val)
{
	u32 v;
	int ret;

	ret = readl_poll_timeout(c->base + RFSPI_STA, v, !(v & BIT(5)), 50, 5000);
	if (ret)
		return ret;
	writel(0xa000 | addr, c->base + RFSPI_TOP_ADDR);
	writel(val, c->base + RFSPI_TOP_WDAT);
	udelay(1);
	return readl_poll_timeout(c->base + RFSPI_STA, v, !(v & BIT(5)), 50, 5000);
}

struct connsys_reg {
	u32 off, mask, val;
};

static void connsys_write_table(struct connsys *c, const struct connsys_reg *r, size_t n)
{
	for (; n; n--, r++) {
		u32 v = r->mask == ~0U ? 0 : readl(c->base + r->off) & ~r->mask;

		writel(v | r->val, c->base + r->off);
	}
}
#define WRITE_TABLE(c, t)	connsys_write_table(c, t, ARRAY_SIZE(t))
#define SET(off, bits)		{ off, bits, bits }
#define CLR(off, bits)		{ off, bits, 0 }

static const struct connsys_reg digital_cfg[] = {
	{ 0x4b070, ~0U, 0x04000000 },		/* window to memory */
	{ 0x4b074, ~0U, 0x43ffffff },
	{ 0x00050, ~0U, 0 },			/* SRAMs: sleep, but stay powered */
	{ 0x00054, ~0U, 3 },
	{ 0x00070, ~0U, 0 },
	{ 0x00074, ~0U, 1 },
	{ 0x00000, 0xffff0040, 0x494e0000 },
	/* where the radio chip has its clock and wake-up registers */
	{ 0x03070, 0x0fff0fff, 0x0fff0a04 },
	{ 0x03074, 0x0fff0fff, 0x0fff0080 },
	{ 0x03078, 0x0fff0fff, 0x0fff0fff },
	{ 0x0307c, 0xfff, 0xa08 },
	{ 0x03080, 0xfff, 0x084 },
	{ 0x03084, 0xfff, 0xa10 },
	{ 0x03088, 0x0fff0fff, 0x0fff0a0c },
	{ 0x0308c, 0xfff, 0xfff },
	{ 0x03090, 0xfff, 0xfff },
};

/* what the sleep controller writes to the radio chip */
static const struct connsys_reg adie_sleep_cfg[] = {
	{ 0x03004, 0x1f, 7 },
	{ 0x03010, ~0U, 0xa0c0 },
	{ 0x03014, ~0U, 0xaa10 },
	{ 0x03018, ~0U, 0xaa04 },
	{ 0x0301c, ~0U, 0xaa08 },
	{ 0x03020, ~0U, 0xa080 },
	{ 0x03024, ~0U, 0xa084 },
	{ 0x03028, ~0U, 0xaa10 },
	{ 0x03030, ~0U, 0x38200001 },
	{ 0x03034, ~0U, 0xffffffff },
	{ 0x03038, ~0U, 0 },
	{ 0x0303c, ~0U, 0 },
	{ 0x03040, ~0U, 0 },
	{ 0x03044, ~0U, 0 },
	{ 0x03048, ~0U, 0xffffffff },
	{ 0x03050, ~0U, 0x20200001 },
	{ 0x03054, ~0U, 0 },
	{ 0x03058, ~0U, 0 },
	{ 0x0305c, ~0U, 0 },
	{ 0x03060, ~0U, 0 },
	{ 0x03064, ~0U, 0 },
	{ 0x03068, ~0U, 0xffffffff },
};

static const struct connsys_reg pll_cfg[] = {
	{ 0x410f4, 0x7fff7fff, 0x03140521 },	/* 26 MHz crystal */
	{ 0x41004, 0x300cf, 0x30047 },
	{ 0x4100c, 0x78000, 0x68000 },
};

static const struct connsys_reg osc_cfg[] = {
	CLR(0x01340, BIT(7)),
	{ 0x01300, 0xffffff, 0x80706 },
	CLR(0x01304, BIT(16)),
};

/* the four users of the clock request, then the switch from the old to the new control */
static const struct connsys_reg osc_rc_cfg1[] = {
	{ 0x01354, ~0U, 0x02080706 },
	CLR(0x01350, BIT(15)),
	{ 0x01364, ~0U, 0x02080706 },
	CLR(0x01360, BIT(15)),
	{ 0x01374, ~0U, 0x02080706 },
	CLR(0x01370, BIT(15)),
	{ 0x01384, ~0U, 0x02080706 },
	CLR(0x01380, BIT(15)),
	SET(0x01348, BIT(3)),
};

static const struct connsys_reg osc_rc_cfg2[] = {
	SET(0x01348, BIT(0)),
	SET(0x01348, BIT(1)),
	SET(0x01348, BIT(2)),
	SET(0x01340, BIT(4)),
	SET(0x01340, BIT(5)),
	SET(0x01340, BIT(6)),
	SET(0x01348, BIT(20)),
	CLR(0x01340, BIT(31)),
	CLR(0x01340, BIT(0)),
	{ 0x01300, 0xffffff, 0x80706 },
	CLR(0x01304, BIT(16)),
	SET(0x01340, BIT(30)),
	{ 0x01348, 0xf0, 0xc0 },
	SET(0x01348, BIT(21)),
};

static const struct connsys_reg bus_clk_cfg[] = {
	{ 0x00020, 0xffff0040, 0x42540000 },
	{ 0x00010, 0xffff0040, 0x57460000 },
	SET(0x11100, BIT(18)),
	{ 0x11100, 0x7ff0, 0x3ff0 },
	SET(0x11100, BIT(15)),
	SET(0x0e110, BIT(14)),
	SET(0x0e110, BIT(16)),
	SET(0x0e104, BIT(14)),
	SET(0x0e104, BIT(16)),
	SET(0x4b374, 0xc63),
	{ 0x4b024, 0x7f8, 0x240 },		/* bus timeouts */
	SET(0x4b024, BIT(0)),
	{ 0x0e038, 0x7f8, 0x188 },
	SET(0x0e038, BIT(0)),
	{ 0x0e024, 0x7f8, 0x498 },
	SET(0x0e024, BIT(0)),
	SET(0x4d000, BIT(9)),
	{ 0x4d000, 0xffff0000, 0x11df0000 },
	SET(0x4d000, BIT(2)),
	SET(0x4d000, BIT(3)),
	SET(0x4d000, BIT(4)),
	CLR(0x4d000, BIT(9)),
	SET(0x12000, BIT(0)),			/* PLL dividers */
	SET(0x12004, BIT(0)),
	SET(0x12008, BIT(0)),
	SET(0x1200c, BIT(0)),
	CLR(0x12038, BIT(7)),
	SET(0x12038, BIT(6)),
	SET(0x12038, BIT(4)),
	SET(0x12034, BIT(0)),
	{ 0x42320, 0x31ff, 0x1ff },
	SET(0x60380, BIT(31)),
	SET(0x60380, BIT(0)),
	{ 0x12064, ~0U, 0xffffffff },
	{ 0x12074, 0xffff, 0xffff },
	CLR(0x12050, BIT(0)),
};

static void connsys_afe_cal(struct connsys *c)
{
	static const struct connsys_reg patch[] = {
		CLR(0x4115c, BIT(31)),
		{ 0x41008, 0x7700, 0x4400 },
		SET(0x41000, BIT(0)),
	};
	static const struct connsys_reg rc_done[] = { CLR(0x41000, BIT(0)), SET(0x41008, BIT(21)) };
	static const struct connsys_reg wpll[] = { SET(0x41008, BIT(20)) };
	static const struct connsys_reg tx[] = {
		SET(0x41000, BIT(21)), SET(0x41000, BIT(20)), SET(0x41000, BIT(19)),
	};
	static const struct connsys_reg tx_done[] = {
		CLR(0x41000, BIT(21)), CLR(0x41000, BIT(20)), CLR(0x41000, BIT(19)),
		CLR(0x41008, BIT(21)), CLR(0x41008, BIT(20)),
	};

	WRITE_TABLE(c, patch);
	udelay(60);
	WRITE_TABLE(c, rc_done);
	udelay(30);
	WRITE_TABLE(c, wpll);
	udelay(60);
	WRITE_TABLE(c, tx);
	usleep_range(800, 900);
	WRITE_TABLE(c, tx_done);
}

/* called with the SPI semaphore held and the radio chip's clock on */
static int connsys_adie_setup(struct connsys *c, u32 id)
{
	static const u8 sw_cr[8] = { 0x04, 0x08, 0x0c, 0x10, 0x48, 0x4c, 0x50, 0x54 };
	u32 v = 0;
	int i, ret;

	writel(id, c->base + SW_CR_ADIE_ID);
	ret = connsys_adie_write(c, ADIE_EFUSE_CTL, 4);
	udelay(20);
	ret = ret ?: connsys_adie_read(c, ADIE_EFUSE_CTL, &v);
	dev_info(c->dev, "radio chip: efuse %svalid (%pe)\n", v & 1 ? "" : "in", ERR_PTR(ret));
	for (i = 0; !ret && (v & 1) && i < 8; i++) {
		u32 e = 0;

		ret = connsys_adie_read(c, ADIE_EFUSE_DATA(i), &e);
		if (!ret)
			writel(e, c->base + SW_CR_ADIE_ID + sw_cr[i]);
	}

	ret = ret ?: connsys_adie_write(c, 0xa04, 0xffffffff);	/* Wi-Fi clock on */
	ret = ret ?: connsys_adie_write(c, 0x000, 0xffffffff);
	ret = ret ?: connsys_adie_write(c, 0x080, 0xffffffff);
	udelay(150);
	ret = ret ?: connsys_adie_write(c, 0x0cc, 0x80);
	ret = ret ?: connsys_adie_write(c, 0x080, 0);
	udelay(60);
	ret = ret ?: connsys_adie_write(c, 0xa04, 0);
	ret = ret ?: connsys_adie_write(c, 0x0c8, 0x64d34700);
	ret = ret ?: connsys_adie_write(c, 0xa10, 0);
	writel(0x50b05a10, c->base + 0x40018);
	dev_info(c->dev, "radio chip: set up (%pe)\n", ERR_PTR(ret));
	return ret;
}

static int connsys_digital_setup(struct connsys *c)
{
	struct device_node *parent, *np;
	struct arm_smccc_res res;
	struct resource r;
	u32 v;

	/* the bootloader reserves the memory, puts the firmware there and adds this node */
	parent = of_find_node_by_path("/reserved-memory");
	for_each_child_of_node(parent, np)
		if (strstr(np->name, "consys_emi") && !of_address_to_resource(np, 0, &r))
			c->emi = r.start;
	of_node_put(parent);

	v = readl(c->base + BUS_WF_PERI_REMAP);
	arm_smccc_smc(MTK_SIP_CONNSYS, SIP_CONNSYS_EMI_REMAP, 0, 0, 0, 0, 0, 0, &res);
	/* the window's own register reads as 0, the call also sets the one for the SoC's registers */
	dev_info(c->dev, "memory %pa, window %#x, register window %#x -> %#x (firmware call: %ld)\n",
		 &c->emi, readl(c->base + HOST_REMAP_EMI), v,
		 readl(c->base + BUS_WF_PERI_REMAP), (long)res.a0);

	v = readl(c->base + 0x0e120);
	writel(v | 3, c->base + 0x0e120);
	memset_io(c->base + SYSRAM, 0, SYSRAM_SIZE);
	writel(readl(c->base + CFG_EFUSE), c->base + SW_CR_DDIE_EFUSE);
	WRITE_TABLE(c, digital_cfg);
	writel(1, c->base + SW_CR_CLOCK_TYPE);	/* 26 MHz, crystal shared with the SoC */
	return c->emi ? 0 : -ENXIO;
}

static void connsys_clocks(struct connsys *c)
{
	void __iomem *p = ioremap(SRCLKEN_RC_CFG1, 4);
	bool rc = p && (readl(p) & BIT(0));

	if (p)
		iounmap(p);
	dev_info(c->dev, "clock requests through the %s\n", rc ? "resource controller" : "SPM");
	connsys_afe_cal(c);
	WRITE_TABLE(c, pll_cfg);
	writel(readl(c->base + SW_CR_RADIO_STATUS) | BIT(3), c->base + SW_CR_RADIO_STATUS);
	if (rc) {
		WRITE_TABLE(c, osc_rc_cfg1);
		udelay(30);
		WRITE_TABLE(c, osc_rc_cfg2);
	} else {
		WRITE_TABLE(c, osc_cfg);
	}
	WRITE_TABLE(c, bus_clk_cfg);
}

static void connsys_fw_version(struct connsys *c)
{
	void __iomem *emi = ioremap(c->emi, EMI_SIZE);
	char ver[80] = "";
	u32 off;

	if (!emi)
		return;
	off = readl(emi + EMI_FW_VERSION_PTR) & 0xffffff;
	if (off && off < EMI_SIZE - sizeof(ver))
		memcpy_fromio(ver, emi + off, sizeof(ver) - 1);
	dev_info(c->dev, "firmware in memory: offset %#x, \"%*pE\"\n", off,
		 (int)strnlen(ver, sizeof(ver)), ver);
	iounmap(emi);
}

#define WAIT(c, off, cond, us, name) ({						\
	u32 v;									\
	int r = readl_poll_timeout((c)->base + (off), v, cond, 500, us);	\
	dev_info((c)->dev, "%s: %#010x (%pe)\n", name, v, ERR_PTR(r));		\
	r; })

static int connsys_wifi_start(struct connsys *c)
{
	static const struct connsys_reg prepare[] = {
		{ 0x12064, ~0U, 0x01010101 },
		{ 0x12074, ~0U, 0x00000101 },
		CLR(RGU_WF_CPU_RST_B, BIT(0)),
		CLR(WF_SLP_CTRL, BIT(0)),
		{ RGU_WF_PWR, 0xffff0080, RGU_WF_PWR_KEY | BIT(7) },
	};
	static const struct connsys_reg debug[] = {
		{ WF_BUSHANG, 0xff, 3 },
		SET(WF_BUSHANG, BIT(31) | BIT(28)),
		{ WF_AP2WF_REMAP, ~0U, WF_DEBUG_CTRL_AO },
		SET(WF_REMAP_WIN, BIT(3)),
		SET(WF_REMAP_WIN, BIT(9)),
		CLR(WF_REMAP_WIN, BIT(9)),
		{ WF_REMAP_WIN, 0xffff0000, 0x04f50000 },
		SET(WF_REMAP_WIN + 0xc, BIT(8)),
		SET(WF_REMAP_WIN, BIT(4) | BIT(3) | BIT(2)),
		SET(HOST_WF_MON_EN, BIT(0)),
		{ HOST_WF_MON_SEL, 0x1f, 0xc },
		SET(RGU_WF_CPU_RST_B, BIT(0)),
	};
	ktime_t t;
	int ret;

	writel(readl(c->base + HOST_WAKEUP_WF) | BIT(0), c->base + HOST_WAKEUP_WF);
	fsleep(1000);
	/* the ready bit belongs to the restore engine, which is not in use: only look */
	dev_info(c->dev, "ready: %#x\n", readl(c->base + CFG_ON_PWRCTRL1));

	WRITE_TABLE(c, prepare);
	c->wifi_on = true;
	ret = WAIT(c, HOST_PWR_STATES, v & BIT(30), 20000, "Wi-Fi core power");
	ret = ret ?: WAIT(c, WF_SLP_STATUS, !(v & (BIT(31) | BIT(29))), 50000, "Wi-Fi bus");
	/* no access to the Wi-Fi core before this point, it would hang the bus */
	ret = ret ?: WAIT(c, WF_SLPPROT_STATUS, !(v & (BIT(23) | BIT(21))), 50000, "Wi-Fi DMA bus");
	ret = ret ?: WAIT(c, WF_IP_VERSION, v == IP_VERSION_WF, 10000, "Wi-Fi core version");
	if (ret)
		return ret;

	WRITE_TABLE(c, debug);
	t = ktime_get();
	ret = WAIT(c, HOST_WF_MON_OUT, v == WF_ROM_DONE, 1000000, "Wi-Fi processor");
	dev_info(c->dev, "%s after %lld ms, code index %#x\n", ret ? "gave up" : "running",
		 ktime_ms_delta(ktime_get(), t), readl(c->base + WF_ROMCODE_INDEX));
	return ret;
}

static void connsys_wifi_stop(struct connsys *c)
{
	static const struct connsys_reg protect[] = { SET(WF_SLP_CTRL, BIT(0)) };
	static const struct connsys_reg off[] = { { RGU_WF_PWR, 0xffff0080, RGU_WF_PWR_KEY } };

	if (!c->wifi_on)
		return;
	WRITE_TABLE(c, protect);
	WAIT(c, WF_SLP_STATUS, v & BIT(31), 50000, "Wi-Fi bus protection");
	WRITE_TABLE(c, off);
	WAIT(c, HOST_PWR_STATES, !(v & BIT(30)), 20000, "Wi-Fi core power");
}

static int connsys_radio_on(struct connsys *c)
{
	u32 v, id = 0;
	int ret;

	ret = readl_poll_timeout(c->base + CFG_IP_VERSION, v, v == IP_VERSION_MT6878, 1000, 11000);
	dev_info(c->dev, "digital part: IP version %#010x (%pe)\n", v, ERR_PTR(ret));
	if (ret)
		return ret;
	dev_info(c->dev, "digital part: efuse %#010x\n", readl(c->base + CFG_EFUSE));

	ret = connsys_digital_setup(c);
	if (ret)
		return ret;
	ret = connsys_top_ck(c, true);
	dev_info(c->dev, "radio chip clock: %pe\n", ERR_PTR(ret));
	if (ret)
		return ret;

	ret = readl_poll_timeout(c->base + SEMA_M2_OWN_STA(SEMA_RFSPI), v, (v & 3) == 1, 1, 1000);
	if (ret) {
		dev_err(c->dev, "SPI semaphore: %pe\n", ERR_PTR(ret));
		goto out;
	}
	writel(readl(c->base + CFG_ON_ADIE_CTL) | BIT(0), c->base + CFG_ON_ADIE_CTL);
	ret = connsys_adie_read(c, ADIE_CHIP_ID, &id);
	dev_info(c->dev, "radio chip: ID %#010x (%pe)\n", id, ERR_PTR(ret));
	if (!ret)
		ret = connsys_adie_setup(c, id);
	writel(1, c->base + SEMA_M2_OWN_REL(SEMA_RFSPI));
	if (!ret)
		WRITE_TABLE(c, adie_sleep_cfg);
out:
	connsys_top_ck(c, false);
	return ret;
}

static int connsys_probe(struct platform_device *pdev)
{
	struct connsys *c;
	int ret;

	c = devm_kzalloc(&pdev->dev, sizeof(*c), GFP_KERNEL);
	if (!c)
		return -ENOMEM;
	c->dev = &pdev->dev;
	c->base = devm_platform_ioremap_resource(pdev, 0);
	if (IS_ERR(c->base))
		return PTR_ERR(c->base);
	platform_set_drvdata(pdev, c);

	c->supplies[0].supply = "vrfio18";
	c->supplies[1].supply = "vcn33-1";
	c->supplies[2].supply = "vcn33-2";
	ret = devm_regulator_bulk_get(c->dev, ARRAY_SIZE(c->supplies), c->supplies);
	if (ret)
		return dev_err_probe(c->dev, ret, "supplies\n");
	ret = regulator_bulk_enable(ARRAY_SIZE(c->supplies), c->supplies);
	if (ret)
		return dev_err_probe(c->dev, ret, "cannot switch the supplies on\n");
	dev_info(c->dev, "supplies on: %d %d %d uV\n",
		 regulator_get_voltage(c->supplies[0].consumer),
		 regulator_get_voltage(c->supplies[1].consumer),
		 regulator_get_voltage(c->supplies[2].consumer));

	ret = connsys_rmw(IOCFG_RT + IOCFG_RT_DRV0, 0x1f8000, 0x48000) ?:
	      connsys_rmw(IOCFG_RT + IOCFG_RT_PUPD0, 0x110, 0) ?:
	      connsys_rmw(CKSYS_CONN_REQ, BIT(3), 0);
	if (ret)
		goto err_supply;

	pm_runtime_enable(c->dev);
	ret = pm_runtime_resume_and_get(c->dev);
	dev_info(c->dev, "power domain: %pe\n", ERR_PTR(ret));
	if (ret)
		goto err_pm;
	msleep(5);

	/* stay bound also on errors, so that the state can be looked at */
	if (!connsys_radio_on(c)) {
		connsys_clocks(c);
		connsys_fw_version(c);
		if (wifi && !connsys_wifi_start(c)) {
			ret = devm_of_platform_populate(c->dev);
			dev_info(c->dev, "children: %pe\n", ERR_PTR(ret));
		}
	}
	return 0;

err_pm:
	pm_runtime_disable(c->dev);
err_supply:
	regulator_bulk_disable(ARRAY_SIZE(c->supplies), c->supplies);
	return ret;
}

static void connsys_remove(struct platform_device *pdev)
{
	struct connsys *c = platform_get_drvdata(pdev);
	int ret;

	devm_of_platform_depopulate(c->dev);
	connsys_wifi_stop(c);
	writel(readl(c->base + CFG_ON_ADIE_CTL) & ~BIT(0), c->base + CFG_ON_ADIE_CTL);
	ret = pm_runtime_put_sync(c->dev);
	pm_runtime_disable(c->dev);
	regulator_bulk_disable(ARRAY_SIZE(c->supplies), c->supplies);
	dev_info(c->dev, "off (%d)\n", ret);
}

static const struct of_device_id connsys_of_match[] = {
	{ .compatible = "mediatek,mt6878-consys" },
	{ }
};
MODULE_DEVICE_TABLE(of, connsys_of_match);

static struct platform_driver connsys_driver = {
	.probe = connsys_probe,
	.remove = connsys_remove,
	.driver = { .name = "connsys-test", .of_match_table = connsys_of_match },
};
module_platform_driver(connsys_driver);

MODULE_DESCRIPTION("MT6878 CONNSYS power-on test");
MODULE_LICENSE("GPL");
