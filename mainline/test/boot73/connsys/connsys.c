// SPDX-License-Identifier: GPL-2.0-only
/*
 * Test module, not a driver: switches the MT6878's radio subsystem (CONNSYS) on, reads the IDs
 * of its digital part and of the radio chip (MT6631) and switches it off again on removal.
 * The order of the steps follows the vendor's consys_hw_pwr_on().
 */
#include <linux/bitfield.h>
#include <linux/delay.h>
#include <linux/io.h>
#include <linux/iopoll.h>
#include <linux/module.h>
#include <linux/platform_device.h>
#include <linux/pm_runtime.h>
#include <linux/regulator/consumer.h>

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
#define ADIE_CHIP_ID		0x24
#define SEMA_RFSPI		12

/* pad settings of the lines to the radio chip, as the vendor sets them */
#define IOCFG_RT		0x11ec0000
#define IOCFG_RT_DRV0		0x00
#define IOCFG_RT_PUPD0		0x90

struct connsys {
	struct device *dev;
	void __iomem *base;
	struct regulator_bulk_data supplies[3];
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

static int connsys_identify(struct connsys *c)
{
	u32 v, id = 0;
	int ret;

	ret = readl_poll_timeout(c->base + CFG_IP_VERSION, v, v == IP_VERSION_MT6878, 1000, 11000);
	dev_info(c->dev, "digital part: IP version %#010x (%pe)\n", v, ERR_PTR(ret));
	if (ret)
		return ret;
	dev_info(c->dev, "digital part: efuse %#010x\n", readl(c->base + CFG_EFUSE));

	v = readl(c->base + WT_SLP_TOP_CK_ADDR);
	writel((v & ~0xfff) | 0xa10, c->base + WT_SLP_TOP_CK_ADDR);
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
	writel(1, c->base + SEMA_M2_OWN_REL(SEMA_RFSPI));
	dev_info(c->dev, "radio chip: ID %#010x (%pe)\n", id, ERR_PTR(ret));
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
	      connsys_rmw(IOCFG_RT + IOCFG_RT_PUPD0, 0x110, 0);
	if (ret)
		goto err_supply;

	pm_runtime_enable(c->dev);
	ret = pm_runtime_resume_and_get(c->dev);
	dev_info(c->dev, "power domain: %pe\n", ERR_PTR(ret));
	if (ret)
		goto err_pm;
	msleep(5);

	/* stay bound also on errors, so that the state can be looked at */
	connsys_identify(c);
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
