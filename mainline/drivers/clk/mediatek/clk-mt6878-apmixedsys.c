// SPDX-License-Identifier: GPL-2.0-only
/*
 * Copyright (c) 2023 MediaTek Inc.
 * Author: Chuan-wen Chen <chuan-wen.chen@mediatek.com>
 *
 * Generated from the vendor driver by mainline/tools/gen-mt6878-clk.py.
 */

#include <dt-bindings/clock/mediatek,mt6878-clk.h>
#include <linux/clk-provider.h>
#include <linux/mod_devicetable.h>
#include <linux/module.h>
#include <linux/platform_device.h>

#include "clk-mtk.h"
#include "clk-pll.h"

/*
 * The PLLs share one enable register with set/clear addresses (vendor "setclr_data");
 * mainpll, univpll and mmpll are also voted by the hardware voter, which mainline does
 * not have for this SoC: they stay on (PLL_AO), as do the CPU and CCI PLLs. There is no
 * fence status register as on MT8196; the set/clear ops read the enable bit back instead
 * (the generic ops would also write power bits at offset 0, AP_PLL_CON0 here).
 */
#define PLLEN_ALL		0x070
#define PLLEN_ALL_SET		0x074
#define PLLEN_ALL_CLR		0x078

#define MT6878_PLL_FMAX		(3800UL * MHZ)
#define MT6878_PLL_FMIN		(1500UL * MHZ)
#define MT6878_INTEGER_BITS	8

#define PLL(_id, _name, _reg, _flags, _en_bit, _pd_reg, _pcw_reg,	\
	    _tuner_reg, _tuner_en_reg, _tuner_en_bit, _pcwbits) {	\
		.id = _id,						\
		.name = _name,						\
		.reg = _reg,						\
		.en_reg = PLLEN_ALL,					\
		.en_set_reg = PLLEN_ALL_SET,				\
		.en_clr_reg = PLLEN_ALL_CLR,				\
		.pll_en_bit = _en_bit,					\
		.fenc_sta_ofs = PLLEN_ALL,				\
		.fenc_sta_bit = _en_bit,				\
		.ops = &mtk_pll_fenc_clr_set_ops,			\
		.flags = _flags,					\
		.fmax = MT6878_PLL_FMAX,				\
		.fmin = MT6878_PLL_FMIN,				\
		.pd_reg = _pd_reg,					\
		.pd_shift = 24,						\
		.tuner_reg = _tuner_reg,				\
		.tuner_en_reg = _tuner_en_reg,				\
		.tuner_en_bit = _tuner_en_bit,				\
		.pcw_reg = _pcw_reg,					\
		.pcw_shift = 0,						\
		.pcwbits = _pcwbits,					\
		.pcwibits = MT6878_INTEGER_BITS,			\
	}

static const struct mtk_pll_data apmixed_plls[] = {
	PLL(CLK_APMIXED_ARMPLL_LL, "armpll-ll", 0x204, PLL_AO, 9, 0x208, 0x208, 0, 0, 0, 22),
	PLL(CLK_APMIXED_ARMPLL_BL, "armpll-bl", 0x214, PLL_AO, 8, 0x218, 0x218, 0, 0, 0, 22),
	PLL(CLK_APMIXED_CCIPLL, "ccipll", 0x224, PLL_AO, 7, 0x228, 0x228, 0, 0, 0, 22),
	PLL(CLK_APMIXED_MAINPLL, "mainpll", 0x304, PLL_AO, 6, 0x308, 0x308, 0, 0, 0, 22),
	PLL(CLK_APMIXED_UNIVPLL, "univpll", 0x314, PLL_AO, 5, 0x318, 0x318, 0, 0, 0, 22),
	PLL(CLK_APMIXED_MSDCPLL, "msdcpll", 0x35c, 0, 4, 0x360, 0x360, 0, 0, 0, 22),
	PLL(CLK_APMIXED_MMPLL, "mmpll", 0x324, PLL_AO, 3, 0x328, 0x328, 0, 0, 0, 22),
	PLL(CLK_APMIXED_UFSPLL, "ufspll", 0x36c, 0, 2, 0x370, 0x370, 0, 0, 0, 22),
	PLL(CLK_APMIXED_APLL1, "apll1", 0x334, 0, 1, 0x338, 0x33c, 0x040, 0x00c, 0, 32),
	PLL(CLK_APMIXED_APLL2, "apll2", 0x348, 0, 0, 0x34c, 0x350, 0x044, 0x00c, 1, 32),
};

static const struct of_device_id of_match_clk_mt6878_apmixed[] = {
	{ .compatible = "mediatek,mt6878-apmixedsys" },
	{ /* sentinel */ }
};
MODULE_DEVICE_TABLE(of, of_match_clk_mt6878_apmixed);

static int clk_mt6878_apmixed_probe(struct platform_device *pdev)
{
	struct device_node *node = pdev->dev.of_node;
	struct clk_hw_onecell_data *clk_data;
	int r;

	clk_data = mtk_alloc_clk_data(ARRAY_SIZE(apmixed_plls));
	if (!clk_data)
		return -ENOMEM;

	r = mtk_clk_register_plls(&pdev->dev, apmixed_plls, ARRAY_SIZE(apmixed_plls),
				  clk_data);
	if (r)
		goto free_clk_data;

	r = of_clk_add_hw_provider(node, of_clk_hw_onecell_get, clk_data);
	if (r)
		goto unregister_plls;

	platform_set_drvdata(pdev, clk_data);
	return 0;

unregister_plls:
	mtk_clk_unregister_plls(apmixed_plls, ARRAY_SIZE(apmixed_plls), clk_data);
free_clk_data:
	mtk_free_clk_data(clk_data);
	return r;
}

static void clk_mt6878_apmixed_remove(struct platform_device *pdev)
{
	struct clk_hw_onecell_data *clk_data = platform_get_drvdata(pdev);

	of_clk_del_provider(pdev->dev.of_node);
	mtk_clk_unregister_plls(apmixed_plls, ARRAY_SIZE(apmixed_plls), clk_data);
	mtk_free_clk_data(clk_data);
}

static struct platform_driver clk_mt6878_apmixed_drv = {
	.probe = clk_mt6878_apmixed_probe,
	.remove = clk_mt6878_apmixed_remove,
	.driver = {
		.name = "clk-mt6878-apmixed",
		.of_match_table = of_match_clk_mt6878_apmixed,
	},
};
module_platform_driver(clk_mt6878_apmixed_drv);

MODULE_DESCRIPTION("MediaTek MT6878 PLLs driver");
MODULE_LICENSE("GPL");
