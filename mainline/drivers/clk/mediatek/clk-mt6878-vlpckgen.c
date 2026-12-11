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
#include "clk-mux.h"

static DEFINE_SPINLOCK(mt6878_vlp_clk_lock);

static const struct mtk_fixed_factor vlp_divs[] = {
	FACTOR(CLK_VLP_SCP, "vlp_scp_ck", "vlp_scp_sel", 1, 1),
	FACTOR(CLK_VLP_PWRAP_ULPOSC, "vlp_pwrap_ulposc_ck", "vlp_pwrap_ulposc_sel", 1, 1),
	FACTOR(CLK_VLP_SPMI_P_MST, "vlp_spmi_p_ck", "vlp_spmi_p_sel", 1, 1),
	FACTOR(CLK_VLP_SPMI_M_MST, "vlp_spmi_m_ck", "vlp_spmi_m_sel", 1, 1),
	FACTOR(CLK_VLP_DVFSRC, "vlp_dvfsrc_ck", "vlp_dvfsrc_sel", 1, 1),
	FACTOR(CLK_VLP_PWM_VLP, "vlp_pwm_vlp_ck", "vlp_pwm_vlp_sel", 1, 1),
	FACTOR(CLK_VLP_AXI_VLP, "vlp_axi_vlp_ck", "vlp_axi_vlp_sel", 1, 1),
	FACTOR(CLK_VLP_DBGAO_26M, "vlp_dbgao_26m_ck", "vlp_dbgao_26m_sel", 1, 1),
	FACTOR(CLK_VLP_SYSTIMER_26M, "vlp_systimer_26m_ck", "vlp_systimer_26m_sel", 1, 1),
	FACTOR(CLK_VLP_SSPM, "vlp_sspm_ck", "vlp_sspm_sel", 1, 1),
	FACTOR(CLK_VLP_SSPM_F26M, "vlp_sspm_f26m_ck", "vlp_sspm_f26m_sel", 1, 1),
	FACTOR(CLK_VLP_SRCK, "vlp_srck_ck", "vlp_srck_sel", 1, 1),
	FACTOR(CLK_VLP_SCP_SPI, "vlp_scp_spi_ck", "vlp_scp_spi_sel", 1, 1),
	FACTOR(CLK_VLP_SCP_IIC, "vlp_scp_iic_ck", "vlp_scp_iic_sel", 1, 1),
	FACTOR(CLK_VLP_SCP_SPI_HS, "vlp_scp_spi_hs_ck", "vlp_scp_spi_hs_sel", 1, 1),
	FACTOR(CLK_VLP_SCP_IIC_HS, "vlp_scp_iic_hs_ck", "vlp_scp_iic_hs_sel", 1, 1),
	FACTOR(CLK_VLP_SSPM_ULPOSC, "vlp_sspm_ulposc_ck", "vlp_sspm_ulposc_sel", 1, 1),
	FACTOR(CLK_VLP_TIA_ULPOSC, "vlp_tia_ulposc_ck", "tia_ulposc_sel", 1, 1),
	FACTOR(CLK_VLP_APXGPT_26M, "vlp_apxgpt_26m_ck", "vlp_apxgpt_26m_sel", 1, 1),
	FACTOR(CLK_VLP_SPM, "vlp_spm_ck", "top_mainpll_d7_d4", 1, 1),
};

static const char * const vlp_scp_parents[] = {
	"top_tck_26m_mx9_ck",
	"top_univpll_d4",
	"top_univpll_d3",
	"top_mainpll_d3",
	"top_univpll_d6",
	"top_apll1_ck",
	"top_mainpll_d4",
	"top_mainpll_d7",
	"top_osc_d10",
};

static const char * const vlp_pwrap_ulposc_parents[] = {
	"top_tck_26m_mx9_ck",
	"top_osc_d10",
	"top_osc_d7",
	"top_osc_d8",
	"top_osc_d16",
	"top_mainpll_d7_d8",
};

static const char * const vlp_spmi_p_parents[] = {
	"top_tck_26m_mx9_ck",
	"top_f26m_d2",
	"top_osc_d8",
	"top_osc_d10",
	"top_osc_d16",
	"top_osc_d7",
	"top_clkrtc",
	"top_mainpll_d7_d8",
	"top_mainpll_d6_d8",
	"top_mainpll_d5_d8",
};

static const char * const vlp_spmi_m_parents[] = {
	"top_tck_26m_mx9_ck",
	"top_f26m_d2",
	"top_osc_d8",
	"top_osc_d10",
	"top_osc_d16",
	"top_osc_d7",
	"top_clkrtc",
	"top_mainpll_d7_d8",
	"top_mainpll_d6_d8",
	"top_mainpll_d5_d8",
};

static const char * const vlp_dvfsrc_parents[] = {
	"top_tck_26m_mx9_ck",
	"top_osc_d10",
};

static const char * const vlp_pwm_vlp_parents[] = {
	"top_tck_26m_mx9_ck",
	"top_osc_d4",
	"top_clkrtc",
	"top_osc_d10",
	"top_mainpll_d4_d8",
};

static const char * const vlp_axi_vlp_parents[] = {
	"top_tck_26m_mx9_ck",
	"top_osc_d10",
	"top_osc_d2",
	"top_mainpll_d7_d4",
	"top_mainpll_d7_d2",
};

static const char * const vlp_dbgao_26m_parents[] = {
	"top_tck_26m_mx9_ck",
	"top_osc_d10",
};

static const char * const vlp_systimer_26m_parents[] = {
	"top_tck_26m_mx9_ck",
	"top_osc_d10",
};

static const char * const vlp_sspm_parents[] = {
	"top_tck_26m_mx9_ck",
	"top_osc_d10",
	"top_mainpll_d5_d2",
	"top_osc_ck",
	"top_mainpll_d6",
};

static const char * const vlp_sspm_f26m_parents[] = {
	"top_tck_26m_mx9_ck",
	"top_osc_d10",
};

static const char * const vlp_srck_parents[] = {
	"top_tck_26m_mx9_ck",
	"top_osc_d10",
};

static const char * const vlp_scp_spi_parents[] = {
	"top_tck_26m_mx9_ck",
	"top_mainpll_d5_d4",
	"top_mainpll_d7_d2",
	"top_osc_d10",
};

static const char * const vlp_scp_iic_parents[] = {
	"top_tck_26m_mx9_ck",
	"top_mainpll_d5_d4",
	"top_mainpll_d7_d2",
	"top_osc_d10",
};

static const char * const vlp_scp_spi_hs_parents[] = {
	"top_tck_26m_mx9_ck",
	"top_mainpll_d5_d4",
	"top_mainpll_d7_d2",
	"top_osc_d10",
};

static const char * const vlp_scp_iic_hs_parents[] = {
	"top_tck_26m_mx9_ck",
	"top_mainpll_d5_d4",
	"top_mainpll_d7_d2",
	"top_osc_d10",
};

static const char * const vlp_sspm_ulposc_parents[] = {
	"top_osc_ck",
	"top_univpll_d5_d2",
};

static const char * const vlp_apxgpt_26m_parents[] = {
	"top_tck_26m_mx9_ck",
	"top_osc_d10",
};

static const struct mtk_mux vlp_muxes[] = {
	MUX_GATE_CLR_SET_UPD(CLK_VLP_SCP_SEL, "vlp_scp_sel", vlp_scp_parents,
		0x008, 0x00c, 0x010, 0, 4, 7, 0x004, 0),
	MUX_CLR_SET_UPD(CLK_VLP_PWRAP_ULPOSC_SEL, "vlp_pwrap_ulposc_sel", vlp_pwrap_ulposc_parents,
		0x008, 0x00c, 0x010, 8, 3, 0x004, 1),
	MUX_CLR_SET_UPD(CLK_VLP_SPMI_P_MST_SEL, "vlp_spmi_p_sel", vlp_spmi_p_parents,
		0x008, 0x00c, 0x010, 16, 4, 0x004, 2),
	MUX_CLR_SET_UPD(CLK_VLP_SPMI_M_MST_SEL, "vlp_spmi_m_sel", vlp_spmi_m_parents,
		0x008, 0x00c, 0x010, 24, 4, 0x004, 3),
	MUX_CLR_SET_UPD(CLK_VLP_DVFSRC_SEL, "vlp_dvfsrc_sel", vlp_dvfsrc_parents,
		0x014, 0x018, 0x01c, 0, 1, 0x004, 4),
	MUX_CLR_SET_UPD(CLK_VLP_PWM_VLP_SEL, "vlp_pwm_vlp_sel", vlp_pwm_vlp_parents,
		0x014, 0x018, 0x01c, 8, 3, 0x004, 5),
	MUX_CLR_SET_UPD(CLK_VLP_AXI_VLP_SEL, "vlp_axi_vlp_sel", vlp_axi_vlp_parents,
		0x014, 0x018, 0x01c, 16, 3, 0x004, 6),
	MUX_CLR_SET_UPD(CLK_VLP_DBGAO_26M_SEL, "vlp_dbgao_26m_sel", vlp_dbgao_26m_parents,
		0x014, 0x018, 0x01c, 24, 1, 0x004, 7),
	MUX_CLR_SET_UPD(CLK_VLP_SYSTIMER_26M_SEL, "vlp_systimer_26m_sel", vlp_systimer_26m_parents,
		0x020, 0x024, 0x028, 0, 1, 0x004, 8),
	MUX_CLR_SET_UPD(CLK_VLP_SSPM_SEL, "vlp_sspm_sel", vlp_sspm_parents,
		0x020, 0x024, 0x028, 8, 3, 0x004, 9),
	MUX_CLR_SET_UPD(CLK_VLP_SSPM_F26M_SEL, "vlp_sspm_f26m_sel", vlp_sspm_f26m_parents,
		0x020, 0x024, 0x028, 16, 1, 0x004, 10),
	MUX_CLR_SET_UPD(CLK_VLP_SRCK_SEL, "vlp_srck_sel", vlp_srck_parents,
		0x020, 0x024, 0x028, 24, 1, 0x004, 11),
	MUX_CLR_SET_UPD(CLK_VLP_SCP_SPI_SEL, "vlp_scp_spi_sel", vlp_scp_spi_parents,
		0x02c, 0x030, 0x034, 0, 2, 0x004, 12),
	MUX_CLR_SET_UPD(CLK_VLP_SCP_IIC_SEL, "vlp_scp_iic_sel", vlp_scp_iic_parents,
		0x02c, 0x030, 0x034, 8, 2, 0x004, 13),
	MUX_CLR_SET_UPD(CLK_VLP_SCP_SPI_HS_SEL, "vlp_scp_spi_hs_sel", vlp_scp_spi_hs_parents,
		0x02c, 0x030, 0x034, 16, 2, 0x004, 14),
	MUX_CLR_SET_UPD(CLK_VLP_SCP_IIC_HS_SEL, "vlp_scp_iic_hs_sel", vlp_scp_iic_hs_parents,
		0x02c, 0x030, 0x034, 24, 2, 0x004, 15),
	MUX_CLR_SET_UPD(CLK_VLP_SSPM_ULPOSC_SEL, "vlp_sspm_ulposc_sel", vlp_sspm_ulposc_parents,
		0x038, 0x03c, 0x040, 0, 1, 0x004, 16),
	MUX_CLR_SET_UPD(CLK_VLP_APXGPT_26M_SEL, "vlp_apxgpt_26m_sel", vlp_apxgpt_26m_parents,
		0x038, 0x03c, 0x040, 16, 1, 0x004, 18),
};

static const struct mtk_clk_desc vlpck_desc = {
	.factor_clks = vlp_divs,
	.num_factor_clks = ARRAY_SIZE(vlp_divs),
	.mux_clks = vlp_muxes,
	.num_mux_clks = ARRAY_SIZE(vlp_muxes),
	.clk_lock = &mt6878_vlp_clk_lock,
};

static const struct of_device_id of_match_clk_mt6878_vlpck[] = {
	{ .compatible = "mediatek,mt6878-vlpckgen", .data = &vlpck_desc },
	{ /* sentinel */ }
};
MODULE_DEVICE_TABLE(of, of_match_clk_mt6878_vlpck);

static struct platform_driver clk_mt6878_vlpck_drv = {
	.probe = mtk_clk_simple_probe,
	.remove = mtk_clk_simple_remove,
	.driver = {
		.name = "clk-mt6878-vlpck",
		.of_match_table = of_match_clk_mt6878_vlpck,
	},
};
module_platform_driver(clk_mt6878_vlpck_drv);

MODULE_DESCRIPTION("MediaTek MT6878 VLP clock generator driver");
MODULE_LICENSE("GPL");
