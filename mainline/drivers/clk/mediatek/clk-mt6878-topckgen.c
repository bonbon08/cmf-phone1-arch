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
#include "clk-gate.h"

static DEFINE_SPINLOCK(mt6878_clk_lock);

static const struct mtk_fixed_factor top_divs[] = {
	FACTOR(CLK_TOP_ARMPLL_BL_CK_VRPOC, "top_armpll_bl_vrpoc", "armpll-bl", 1, 1),
	FACTOR(CLK_TOP_ARMPLL_LL_CK_VRPOC, "top_armpll_ll_vrpoc", "armpll-ll", 1, 1),
	FACTOR(CLK_TOP_CCIPLL, "top_ccipll_ck", "ccipll", 1, 1),
	FACTOR(CLK_TOP_MFGPLL, "top_mfgpll_ck", "mfg-ao-mfgpll", 1, 1),
	FACTOR(CLK_TOP_MFGSCPLL, "top_mfgscpll_ck", "mfgsc-ao-mfgscpll", 1, 1),
	FACTOR(CLK_TOP_MAINPLL, "top_mainpll_ck", "mainpll", 1, 1),
	FACTOR(CLK_TOP_MAINPLL_D3, "top_mainpll_d3", "mainpll", 1, 3),
	FACTOR(CLK_TOP_MAINPLL_D4, "top_mainpll_d4", "mainpll", 1, 4),
	FACTOR(CLK_TOP_MAINPLL_D4_D2, "top_mainpll_d4_d2", "mainpll", 1, 8),
	FACTOR(CLK_TOP_MAINPLL_D4_D4, "top_mainpll_d4_d4", "mainpll", 1, 16),
	FACTOR(CLK_TOP_MAINPLL_D4_D8, "top_mainpll_d4_d8", "mainpll", 43, 1375),
	FACTOR(CLK_TOP_MAINPLL_D4_D16, "top_mainpll_d4_d16", "mainpll", 64, 4099),
	FACTOR(CLK_TOP_MAINPLL_D5, "top_mainpll_d5", "mainpll", 1, 5),
	FACTOR(CLK_TOP_MAINPLL_D5_D2, "top_mainpll_d5_d2", "mainpll", 1, 10),
	FACTOR(CLK_TOP_MAINPLL_D5_D4, "top_mainpll_d5_d4", "mainpll", 1, 20),
	FACTOR(CLK_TOP_MAINPLL_D5_D8, "top_mainpll_d5_d8", "mainpll", 1, 40),
	FACTOR(CLK_TOP_MAINPLL_D6, "top_mainpll_d6", "mainpll", 1, 6),
	FACTOR(CLK_TOP_MAINPLL_D6_D2, "top_mainpll_d6_d2", "mainpll", 1, 12),
	FACTOR(CLK_TOP_MAINPLL_D6_D4, "top_mainpll_d6_d4", "mainpll", 1, 24),
	FACTOR(CLK_TOP_MAINPLL_D6_D8, "top_mainpll_d6_d8", "mainpll", 1, 48),
	FACTOR(CLK_TOP_MAINPLL_D7, "top_mainpll_d7", "mainpll", 1, 7),
	FACTOR(CLK_TOP_MAINPLL_D7_D2, "top_mainpll_d7_d2", "mainpll", 1, 14),
	FACTOR(CLK_TOP_MAINPLL_D7_D4, "top_mainpll_d7_d4", "mainpll", 1, 28),
	FACTOR(CLK_TOP_MAINPLL_D7_D8, "top_mainpll_d7_d8", "mainpll", 1, 56),
	FACTOR(CLK_TOP_MAINPLL_D9, "top_mainpll_d9", "mainpll", 1, 9),
	FACTOR(CLK_TOP_UNIVPLL, "top_univpll_ck", "univpll", 1, 1),
	FACTOR(CLK_TOP_UNIVPLL_D2, "top_univpll_d2", "univpll", 1, 2),
	FACTOR(CLK_TOP_UNIVPLL_D3, "top_univpll_d3", "univpll", 1, 3),
	FACTOR(CLK_TOP_UNIVPLL_D4, "top_univpll_d4", "univpll", 1, 4),
	FACTOR(CLK_TOP_UNIVPLL_D4_D2, "top_univpll_d4_d2", "univpll", 1, 8),
	FACTOR(CLK_TOP_UNIVPLL_D4_D4, "top_univpll_d4_d4", "univpll", 1, 16),
	FACTOR(CLK_TOP_UNIVPLL_D4_D8, "top_univpll_d4_d8", "univpll", 1, 32),
	FACTOR(CLK_TOP_UNIVPLL_D5, "top_univpll_d5", "univpll", 1, 5),
	FACTOR(CLK_TOP_UNIVPLL_D5_D2, "top_univpll_d5_d2", "univpll", 1, 10),
	FACTOR(CLK_TOP_UNIVPLL_D5_D4, "top_univpll_d5_d4", "univpll", 1, 20),
	FACTOR(CLK_TOP_UNIVPLL_D5_D8, "top_univpll_d5_d8", "univpll", 1, 40),
	FACTOR(CLK_TOP_UNIVPLL_D5_D16, "top_univpll_d5_d16", "univpll", 1, 80),
	FACTOR(CLK_TOP_UNIVPLL_D6, "top_univpll_d6", "univpll", 1, 6),
	FACTOR(CLK_TOP_UNIVPLL_D6_D2, "top_univpll_d6_d2", "univpll", 1, 12),
	FACTOR(CLK_TOP_UNIVPLL_D6_D4, "top_univpll_d6_d4", "univpll", 1, 24),
	FACTOR(CLK_TOP_UNIVPLL_D6_D8, "top_univpll_d6_d8", "univpll", 1, 48),
	FACTOR(CLK_TOP_UNIVPLL_D6_D16, "top_univpll_d6_d16", "univpll", 1, 96),
	FACTOR(CLK_TOP_UNIVPLL_D7, "top_univpll_d7", "univpll", 1, 7),
	FACTOR(CLK_TOP_UNIVPLL_D7_D2, "top_univpll_d7_d2", "univpll", 1, 14),
	FACTOR(CLK_TOP_UNIVPLL_192M, "top_uvpll192m_ck", "univpll", 1, 13),
	FACTOR(CLK_TOP_UVPLL192M_D2, "top_uvpll192m_d2", "univpll", 1, 26),
	FACTOR(CLK_TOP_UVPLL192M_D4, "top_uvpll192m_d4", "univpll", 1, 52),
	FACTOR(CLK_TOP_UVPLL192M_D8, "top_uvpll192m_d8", "univpll", 1, 104),
	FACTOR(CLK_TOP_UVPLL192M_D10, "top_uvpll192m_d10", "univpll", 1, 130),
	FACTOR(CLK_TOP_UVPLL192M_D16, "top_uvpll192m_d16", "univpll", 1, 208),
	FACTOR(CLK_TOP_UVPLL192M_D32, "top_uvpll192m_d32", "univpll", 1, 416),
	FACTOR(CLK_TOP_USB20_192M, "top_usb20_192m_ck", "univpll", 1, 13),
	FACTOR(CLK_TOP_USB20_PLL_D2, "top_usb20_pll_d2", "univpll", 1, 26),
	FACTOR(CLK_TOP_USB20_PLL_D4, "top_usb20_pll_d4", "univpll", 1, 52),
	FACTOR(CLK_TOP_APLL1, "top_apll1_ck", "apll1", 1, 1),
	FACTOR(CLK_TOP_APLL1_D2, "top_apll1_d2", "apll1", 1, 2),
	FACTOR(CLK_TOP_APLL1_D4, "top_apll1_d4", "apll1", 1, 4),
	FACTOR(CLK_TOP_APLL1_D8, "top_apll1_d8", "apll1", 1, 8),
	FACTOR(CLK_TOP_APLL2, "top_apll2_ck", "apll2", 1, 1),
	FACTOR(CLK_TOP_APLL2_D2, "top_apll2_d2", "apll2", 1, 2),
	FACTOR(CLK_TOP_APLL2_D4, "top_apll2_d4", "apll2", 1, 4),
	FACTOR(CLK_TOP_APLL2_D8, "top_apll2_d8", "apll2", 1, 8),
	FACTOR(CLK_TOP_CLK26M_BYP, "top_clk26m_byp", "apll2", 57, 431),
	FACTOR(CLK_TOP_MMPLL, "top_mmpll_ck", "mmpll", 1, 1),
	FACTOR(CLK_TOP_MMPLL_D3, "top_mmpll_d3", "mmpll", 1, 3),
	FACTOR(CLK_TOP_MMPLL_D4, "top_mmpll_d4", "mmpll", 1, 4),
	FACTOR(CLK_TOP_MMPLL_D4_D2, "top_mmpll_d4_d2", "mmpll", 1, 8),
	FACTOR(CLK_TOP_MMPLL_D4_D4, "top_mmpll_d4_d4", "mmpll", 1, 16),
	FACTOR(CLK_TOP_MMPLL_D5, "top_mmpll_d5", "mmpll", 1, 5),
	FACTOR(CLK_TOP_MMPLL_D5_D2, "top_mmpll_d5_d2", "mmpll", 1, 10),
	FACTOR(CLK_TOP_MMPLL_D5_D4, "top_mmpll_d5_d4", "mmpll", 1, 20),
	FACTOR(CLK_TOP_MMPLL_D6, "top_mmpll_d6", "mmpll", 1, 6),
	FACTOR(CLK_TOP_MMPLL_D6_D2, "top_mmpll_d6_d2", "mmpll", 1, 12),
	FACTOR(CLK_TOP_MMPLL_D7, "top_mmpll_d7", "mmpll", 1, 7),
	FACTOR(CLK_TOP_MMPLL_D9, "top_mmpll_d9", "mmpll", 1, 9),
	FACTOR(CLK_TOP_UFSPLL, "top_ufspll_ck", "ufspll", 1, 1),
	FACTOR(CLK_TOP_UFSPLL_D2, "top_ufspll_d2", "ufspll", 1, 2),
	FACTOR(CLK_TOP_UFSPLL_D4, "top_ufspll_d4", "ufspll", 1, 4),
	FACTOR(CLK_TOP_UFSPLL_D8, "top_ufspll_d8", "ufspll", 1, 8),
	FACTOR(CLK_TOP_UFSPLL_D16, "top_ufspll_d16", "ufspll", 92, 1473),
	FACTOR(CLK_TOP_MSDCPLL, "top_msdcpll_ck", "msdcpll", 1, 1),
	FACTOR(CLK_TOP_MSDCPLL_D2, "top_msdcpll_d2", "msdcpll", 1, 2),
	FACTOR(CLK_TOP_MSDCPLL_D4, "top_msdcpll_d4", "msdcpll", 1, 4),
	FACTOR(CLK_TOP_MSDCPLL_D8, "top_msdcpll_d8", "msdcpll", 1, 8),
	FACTOR(CLK_TOP_MSDCPLL_D16, "top_msdcpll_d16", "msdcpll", 1, 16),
	FACTOR(CLK_TOP_ARMPLL_26M, "top_armpll_26m_ck", "None", 1, 1),
	FACTOR(CLK_TOP_CLKRTC, "top_clkrtc", "clk32k", 1, 1),
	FACTOR(CLK_TOP_TCK_26M_MX8, "top_tck_26m_mx8_ck", "clk26m", 1, 1),
	FACTOR(CLK_TOP_TCK_26M_MX9, "top_tck_26m_mx9_ck", "clk26m", 1, 1),
	FACTOR(CLK_TOP_TCK_26M_MX10, "top_tck_26m_mx10_ck", "clk26m", 1, 1),
	FACTOR(CLK_TOP_TCK_26M_MX11, "top_tck_26m_mx11_ck", "clk26m", 1, 1),
	FACTOR(CLK_TOP_TCK_26M_MX12, "top_tck_26m_mx12_ck", "clk26m", 1, 1),
	FACTOR(CLK_TOP_CSW_FAXI, "top_csw_faxi_ck", "clk26m", 1, 1),
	FACTOR(CLK_TOP_F26M_CK_D52, "top_f26m_d52", "clk26m", 1, 1),
	FACTOR(CLK_TOP_F26M_CK_D2, "top_f26m_d2", "clk26m", 1, 1),
	FACTOR(CLK_TOP_OSC, "top_osc_ck", "ulposc", 1, 1),
	FACTOR(CLK_TOP_OSC_D2, "top_osc_d2", "ulposc", 1, 2),
	FACTOR(CLK_TOP_OSC_D3, "top_osc_d3", "ulposc", 1, 3),
	FACTOR(CLK_TOP_OSC_D4, "top_osc_d4", "ulposc", 1, 4),
	FACTOR(CLK_TOP_OSC_D7, "top_osc_d7", "ulposc", 1, 7),
	FACTOR(CLK_TOP_OSC_D8, "top_osc_d8", "ulposc", 1, 8),
	FACTOR(CLK_TOP_OSC_D16, "top_osc_d16", "ulposc", 61, 973),
	FACTOR(CLK_TOP_OSC_D10, "top_osc_d10", "ulposc", 1, 10),
	FACTOR(CLK_TOP_OSC_D20, "top_osc_d20", "ulposc", 1, 20),
	FACTOR(CLK_TOP_OSC_CK_2, "top_osc_2", "ulposc", 1, 1),
	FACTOR(CLK_TOP_OSC2_D2, "top_osc2_d2", "ulposc", 1, 2),
	FACTOR(CLK_TOP_OSC2_D3, "top_osc2_d3", "ulposc", 1, 3),
	FACTOR(CLK_TOP_OSC2_D5, "top_osc2_d5", "ulposc", 8, 13),
	FACTOR(CLK_TOP_F26M, "top_f26m_ck", "clk26m", 1, 1),
	FACTOR(CLK_TOP_RTC, "top_rtc_ck", "clk32k", 1, 1),
	FACTOR(CLK_TOP_AXI, "top_axi_ck", "top_axi_sel", 1, 1),
	FACTOR(CLK_TOP_AXI_P, "top_axip_ck", "top_axip_sel", 1, 1),
	FACTOR(CLK_TOP_AXI_UFS, "top_axi_ufs_ck", "top_axi_ufs_sel", 1, 1),
	FACTOR(CLK_TOP_BUS, "top_b", "top_bus_aximem_sel", 1, 1),
	FACTOR(CLK_TOP_DISP0, "top_disp0_ck", "top_disp0_sel", 1, 1),
	FACTOR(CLK_TOP_MMINFRA, "top_mminfra_ck", "top_mminfra_sel", 1, 1),
	FACTOR(CLK_TOP_MMUP, "top_mmup_ck", "top_mmup_sel", 1, 1),
	FACTOR(CLK_TOP_CAMTG, "top_camtg_ck", "top_camtg_sel", 1, 1),
	FACTOR(CLK_TOP_CAMTG2, "top_camtg2_ck", "top_camtg2_sel", 1, 1),
	FACTOR(CLK_TOP_CAMTG3, "top_camtg3_ck", "top_camtg3_sel", 1, 1),
	FACTOR(CLK_TOP_CAMTG4, "top_camtg4_ck", "top_camtg4_sel", 1, 1),
	FACTOR(CLK_TOP_CAMTG5, "top_camtg5_ck", "top_camtg5_sel", 1, 1),
	FACTOR(CLK_TOP_CAMTG6, "top_camtg6_ck", "top_camtg6_sel", 1, 1),
	FACTOR(CLK_TOP_UART, "top_uart_ck", "top_uart_sel", 1, 1),
	FACTOR(CLK_TOP_SPI0, "top_spi0_ck", "top_spi0_sel", 1, 1),
	FACTOR(CLK_TOP_SPI1, "top_spi1_ck", "top_spi1_sel", 1, 1),
	FACTOR(CLK_TOP_SPI2, "top_spi2_ck", "top_spi2_sel", 1, 1),
	FACTOR(CLK_TOP_SPI3, "top_spi3_ck", "top_spi3_sel", 1, 1),
	FACTOR(CLK_TOP_SPI4, "top_spi4_ck", "top_spi4_sel", 1, 1),
	FACTOR(CLK_TOP_SPI5, "top_spi5_ck", "top_spi5_sel", 1, 1),
	FACTOR(CLK_TOP_SPI6, "top_spi6_ck", "top_spi6_sel", 1, 1),
	FACTOR(CLK_TOP_SPI7, "top_spi7_ck", "top_spi7_sel", 1, 1),
	FACTOR(CLK_TOP_MSDC_0P, "top_msdc_0p_ck", "top_msdc_0p_sel", 1, 1),
	FACTOR(CLK_TOP_MSDC50_0_HCLK, "top_msdc5hclk_ck", "top_msdc5hclk_sel", 1, 1),
	FACTOR(CLK_TOP_MSDC50_0, "top_msdc50_0_ck", "top_msdc50_0_sel", 1, 1),
	FACTOR(CLK_TOP_AES_MSDCFDE, "top_aes_msdcfde_ck", "top_aes_msdcfde_sel", 1, 1),
	FACTOR(CLK_TOP_MSDC_1P, "top_msdc_1p_ck", "top_msdc_1p_sel", 1, 1),
	FACTOR(CLK_TOP_MSDC30_1, "top_msdc30_1_ck", "top_msdc30_1_sel", 1, 1),
	FACTOR(CLK_TOP_MSDC30_1_HCLK, "top_msdc30_1_h_ck", "top_msdc30_1_h_sel", 1, 1),
	FACTOR(CLK_TOP_AUD_INTBUS, "top_aud_intbus_ck", "top_aud_intbus_sel", 1, 1),
	FACTOR(CLK_TOP_ATB, "top_atb_ck", "top_atb_sel", 1, 1),
	FACTOR(CLK_TOP_DISP_PWM, "top_disp_pwm_ck", "disp_pwm_sel", 1, 1),
	FACTOR(CLK_TOP_USB_TOP, "top_usb_ck", "top_usb_sel", 1, 1),
	FACTOR(CLK_TOP_USB_XHCI, "top_usb_xhci_ck", "top_usb_xhci_sel", 1, 1),
	FACTOR(CLK_TOP_I2C, "top_i2c_ck", "top_i2c_sel", 1, 1),
	FACTOR(CLK_TOP_SENINF, "top_seninf_ck", "top_seninf_sel", 1, 1),
	FACTOR(CLK_TOP_SENINF1, "top_seninf1_ck", "top_seninf1_sel", 1, 1),
	FACTOR(CLK_TOP_SENINF2, "top_seninf2_ck", "top_seninf2_sel", 1, 1),
	FACTOR(CLK_TOP_SENINF3, "top_seninf3_ck", "top_seninf3_sel", 1, 1),
	FACTOR(CLK_TOP_AUD_ENGEN1, "top_aud_engen1_ck", "top_aud_engen1_sel", 1, 1),
	FACTOR(CLK_TOP_AUD_ENGEN2, "top_aud_engen2_ck", "top_aud_engen2_sel", 1, 1),
	FACTOR(CLK_TOP_AES_UFSFDE, "top_aes_ufsfde_ck", "top_aes_ufsfde_sel", 1, 1),
	FACTOR(CLK_TOP_UFS, "top_ufs_ck", "top_ufs_sel", 1, 1),
	FACTOR(CLK_TOP_UFS_MBIST, "top_ufs_mbist_ck", "top_ufs_mbist_sel", 1, 1),
	FACTOR(CLK_TOP_AUD_1, "top_aud_1_ck", "top_aud_1_sel", 1, 1),
	FACTOR(CLK_TOP_AUD_2, "top_aud_2_ck", "top_aud_2_sel", 1, 1),
	FACTOR(CLK_TOP_DPMAIF_MAIN, "top_dpmaif_main_ck", "top_dpmaif_main_sel", 1, 1),
	FACTOR(CLK_TOP_VENC, "top_venc_ck", "top_venc_sel", 1, 1),
	FACTOR(CLK_TOP_VDEC, "top_vdec_ck", "top_vdec_sel", 1, 1),
	FACTOR(CLK_TOP_PWM, "top_pwm_ck", "top_pwm_sel", 1, 1),
	FACTOR(CLK_TOP_AUDIO_H, "top_audio_h_ck", "top_audio_h_sel", 1, 1),
	FACTOR(CLK_TOP_MCUPM, "top_mcupm_ck", "top_mcupm_sel", 1, 1),
	FACTOR(CLK_TOP_MEM_SUB, "top_mem_sub_ck", "top_mem_sub_sel", 1, 1),
	FACTOR(CLK_TOP_MEM_SUB_P, "top_mem_subp_ck", "top_mem_subp_sel", 1, 1),
	FACTOR(CLK_TOP_MEM_SUB_UFS, "top_mem_sub_ufs_ck", "top_mem_sub_ufs_sel", 1, 1),
	FACTOR(CLK_TOP_EMI_N, "top_emi_n_ck", "top_emi_n_sel", 1, 1),
	FACTOR(CLK_TOP_DSI_OCC, "top_dsi_occ_ck", "top_dsi_occ_sel", 1, 1),
	FACTOR(CLK_TOP_AP2CONN_HOST, "top_ap2conn_host_ck", "top_ap2conn_host_sel", 1, 1),
	FACTOR(CLK_TOP_IMG1, "top_img1_ck", "top_img1_sel", 1, 1),
	FACTOR(CLK_TOP_IPE, "top_ipe_ck", "top_ipe_sel", 1, 1),
	FACTOR(CLK_TOP_CAM, "top_cam_ck", "top_cam_sel", 1, 1),
	FACTOR(CLK_TOP_CCUSYS, "top_ccusys_ck", "top_ccusys_sel", 1, 1),
	FACTOR(CLK_TOP_CAMTM, "top_camtm_ck", "top_camtm_sel", 1, 1),
	FACTOR(CLK_TOP_CCU_AHB, "top_ccu_ahb_ck", "top_ccu_ahb_sel", 1, 1),
	FACTOR(CLK_TOP_CCUTM, "top_ccutm_ck", "top_ccutm_sel", 1, 1),
	FACTOR(CLK_TOP_MSDC_1P_RX, "top_msdc_1p_rx_ck", "top_msdc_1p_rx_sel", 1, 1),
	FACTOR(CLK_TOP_DSP, "top_dsp_ck", "top_dsp_sel", 1, 1),
	FACTOR(CLK_TOP_EMI_INF_546, "top_emi_inf_546_ck", "top_md_emi_sel", 1, 1),
	FACTOR(CLK_TOP_SR_PKA, "top_sr_pka_ck", "sr_pka_sel", 1, 1),
	FACTOR(CLK_TOP_SR_DMA, "top_sr_dma_ck", "sr_dma_sel", 1, 1),
	FACTOR(CLK_TOP_SR_KDF, "top_sr_kdf_ck", "sr_kdf_sel", 1, 1),
	FACTOR(CLK_TOP_SR_RNG, "top_sr_rng_ck", "sr_rng_sel", 1, 1),
	FACTOR(CLK_TOP_DXCC, "top_dxcc_ck", "dxcc_sel", 1, 1),
	FACTOR(CLK_TOP_MFG_REF, "top_mfg_ref_ck", "top_mfg_ref_sel", 1, 1),
	FACTOR(CLK_TOP_MFG_INT0, "top_mfg_int0_ck", "top_mfg_int0_sel", 1, 1),
	FACTOR(CLK_TOP_MFG1_INT1, "top_mfg1_int1_ck", "top_mfg1_int1_sel", 1, 1),
	FACTOR(CLK_TOP_MFGSC_REF, "top_mfgsc_ref_ck", "top_mfgsc_ref_sel", 1, 1),
	FACTOR(CLK_TOP_ULPOSC, "top_ulposc_ck", "top_osc_ck", 1, 1),
	FACTOR(CLK_TOP_ULPOSC_CORE, "top_ulposc_core_ck", "top_osc_2", 1, 1),
};

static const char * const top_axi_parents[] = {
	"top_tck_26m_mx9_ck",
	"top_mainpll_d4_d4",
	"top_mainpll_d7_d2",
	"top_mainpll_d4_d2",
	"top_mainpll_d5_d2",
	"top_mainpll_d6_d2",
	"top_osc_d4",
};

static const char * const top_axip_parents[] = {
	"top_tck_26m_mx9_ck",
	"top_mainpll_d4_d4",
	"top_mainpll_d7_d2",
	"top_osc_d4",
};

static const char * const top_axi_ufs_parents[] = {
	"top_tck_26m_mx9_ck",
	"top_mainpll_d4_d8",
	"top_mainpll_d7_d4",
	"top_osc_d8",
};

static const char * const top_bus_aximem_parents[] = {
	"top_tck_26m_mx9_ck",
	"top_mainpll_d7_d2",
	"top_mainpll_d5_d2",
	"top_mainpll_d4_d2",
	"top_mainpll_d6",
};

static const char * const top_disp0_parents[] = {
	"top_tck_26m_mx9_ck",
	"top_univpll_d5_d2",
	"top_mainpll_d4_d2",
	"top_mainpll_d6",
	"top_univpll_d6",
	"top_mmpll_d6",
	"top_univpll_d4",
};

static const char * const top_mminfra_parents[] = {
	"top_tck_26m_mx9_ck",
	"top_osc_d2",
	"top_mainpll_d5_d2",
	"top_mmpll_d6_d2",
	"top_mainpll_d4_d2",
	"top_mmpll_d4_d2",
	"top_mainpll_d6",
	"top_mmpll_d7",
	"top_univpll_d6",
	"top_mainpll_d5",
	"top_mmpll_d6",
	"top_univpll_d5",
	"top_mainpll_d4",
	"top_univpll_d4",
	"top_mmpll_d4",
	"top_mmpll_d5_d2",
};

static const char * const top_mmup_parents[] = {
	"top_tck_26m_mx9_ck",
	"top_mainpll_d5_d2",
	"top_mmpll_d4_d2",
	"top_mainpll_d4",
	"top_univpll_d4",
	"top_mmpll_d4",
	"top_mainpll_d3",
};

static const char * const top_camtg_parents[] = {
	"top_tck_26m_mx9_ck",
	"top_uvpll192m_d8",
	"top_univpll_d6_d8",
	"top_uvpll192m_d4",
	"top_osc_d16",
	"top_osc_d20",
	"top_osc_d10",
	"top_univpll_d6_d16",
	"top_ufspll_d16",
	"top_f26m_d2",
	"top_uvpll192m_d10",
	"top_uvpll192m_d16",
	"top_uvpll192m_d32",
};

static const char * const top_camtg2_parents[] = {
	"top_tck_26m_mx9_ck",
	"top_uvpll192m_d8",
	"top_univpll_d6_d8",
	"top_uvpll192m_d4",
	"top_osc_d16",
	"top_osc_d20",
	"top_osc_d10",
	"top_univpll_d6_d16",
	"top_ufspll_d16",
	"top_f26m_d2",
	"top_uvpll192m_d10",
	"top_uvpll192m_d16",
	"top_uvpll192m_d32",
};

static const char * const top_camtg3_parents[] = {
	"top_tck_26m_mx9_ck",
	"top_uvpll192m_d8",
	"top_univpll_d6_d8",
	"top_uvpll192m_d4",
	"top_osc_d16",
	"top_osc_d20",
	"top_osc_d10",
	"top_univpll_d6_d16",
	"top_ufspll_d16",
	"top_f26m_d2",
	"top_uvpll192m_d10",
	"top_uvpll192m_d16",
	"top_uvpll192m_d32",
};

static const char * const top_camtg4_parents[] = {
	"top_tck_26m_mx9_ck",
	"top_uvpll192m_d8",
	"top_univpll_d6_d8",
	"top_uvpll192m_d4",
	"top_osc_d16",
	"top_osc_d20",
	"top_osc_d10",
	"top_univpll_d6_d16",
	"top_ufspll_d16",
	"top_f26m_d2",
	"top_uvpll192m_d10",
	"top_uvpll192m_d16",
	"top_uvpll192m_d32",
};

static const char * const top_camtg5_parents[] = {
	"top_tck_26m_mx9_ck",
	"top_uvpll192m_d8",
	"top_univpll_d6_d8",
	"top_uvpll192m_d4",
	"top_osc_d16",
	"top_osc_d20",
	"top_osc_d10",
	"top_univpll_d6_d16",
	"top_ufspll_d16",
	"top_f26m_d2",
	"top_uvpll192m_d10",
	"top_uvpll192m_d16",
	"top_uvpll192m_d32",
};

static const char * const top_camtg6_parents[] = {
	"top_tck_26m_mx9_ck",
	"top_uvpll192m_d8",
	"top_univpll_d6_d8",
	"top_uvpll192m_d4",
	"top_osc_d16",
	"top_osc_d20",
	"top_osc_d10",
	"top_univpll_d6_d16",
	"top_ufspll_d16",
	"top_f26m_d2",
	"top_uvpll192m_d10",
	"top_uvpll192m_d16",
	"top_uvpll192m_d32",
};

static const char * const top_uart_parents[] = {
	"top_tck_26m_mx9_ck",
	"top_univpll_d6_d8",
};

static const char * const top_spi0_parents[] = {
	"top_tck_26m_mx9_ck",
	"top_univpll_d6_d2",
	"top_uvpll192m_ck",
	"top_mainpll_d6_d2",
	"top_univpll_d4_d4",
	"top_mainpll_d4_d4",
	"top_univpll_d5_d4",
	"top_univpll_d6_d4",
};

static const char * const top_spi1_parents[] = {
	"top_tck_26m_mx9_ck",
	"top_univpll_d6_d2",
	"top_uvpll192m_ck",
	"top_mainpll_d6_d2",
	"top_univpll_d4_d4",
	"top_mainpll_d4_d4",
	"top_univpll_d5_d4",
	"top_univpll_d6_d4",
};

static const char * const top_spi2_parents[] = {
	"top_tck_26m_mx9_ck",
	"top_univpll_d6_d2",
	"top_uvpll192m_ck",
	"top_mainpll_d6_d2",
	"top_univpll_d4_d4",
	"top_mainpll_d4_d4",
	"top_univpll_d5_d4",
	"top_univpll_d6_d4",
};

static const char * const top_spi3_parents[] = {
	"top_tck_26m_mx9_ck",
	"top_univpll_d6_d2",
	"top_uvpll192m_ck",
	"top_mainpll_d6_d2",
	"top_univpll_d4_d4",
	"top_mainpll_d4_d4",
	"top_univpll_d5_d4",
	"top_univpll_d6_d4",
};

static const char * const top_spi4_parents[] = {
	"top_tck_26m_mx9_ck",
	"top_univpll_d6_d2",
	"top_uvpll192m_ck",
	"top_mainpll_d6_d2",
	"top_univpll_d4_d4",
	"top_mainpll_d4_d4",
	"top_univpll_d5_d4",
	"top_univpll_d6_d4",
};

static const char * const top_spi5_parents[] = {
	"top_tck_26m_mx9_ck",
	"top_univpll_d6_d2",
	"top_uvpll192m_ck",
	"top_mainpll_d6_d2",
	"top_univpll_d4_d4",
	"top_mainpll_d4_d4",
	"top_univpll_d5_d4",
	"top_univpll_d6_d4",
};

static const char * const top_spi6_parents[] = {
	"top_tck_26m_mx9_ck",
	"top_univpll_d6_d2",
	"top_uvpll192m_ck",
	"top_mainpll_d6_d2",
	"top_univpll_d4_d4",
	"top_mainpll_d4_d4",
	"top_univpll_d5_d4",
	"top_univpll_d6_d4",
};

static const char * const top_spi7_parents[] = {
	"top_tck_26m_mx9_ck",
	"top_univpll_d6_d2",
	"top_uvpll192m_ck",
	"top_mainpll_d6_d2",
	"top_univpll_d4_d4",
	"top_mainpll_d4_d4",
	"top_univpll_d5_d4",
	"top_univpll_d6_d4",
};

static const char * const top_msdc_0p_parents[] = {
	"top_tck_26m_mx9_ck",
	"top_msdcpll_ck",
	"top_univpll_d4_d2",
};

static const char * const top_msdc5hclk_parents[] = {
	"top_tck_26m_mx9_ck",
	"top_mainpll_d4_d2",
	"top_mainpll_d6_d2",
};

static const char * const top_msdc50_0_parents[] = {
	"top_tck_26m_mx9_ck",
	"top_msdcpll_ck",
	"top_msdcpll_d2",
	"top_mainpll_d6_d2",
	"top_mainpll_d6",
	"top_univpll_d4_d4",
};

static const char * const top_aes_msdcfde_parents[] = {
	"top_tck_26m_mx9_ck",
	"top_mainpll_d4_d2",
	"top_mainpll_d6",
	"top_mainpll_d4_d4",
	"top_msdcpll_ck",
};

static const char * const top_msdc_1p_parents[] = {
	"top_tck_26m_mx9_ck",
	"top_msdcpll_ck",
	"top_univpll_d4_d2",
};

static const char * const top_msdc30_1_parents[] = {
	"top_tck_26m_mx9_ck",
	"top_univpll_d6_d2",
	"top_mainpll_d6_d2",
	"top_mainpll_d7_d2",
	"top_msdcpll_d2",
};

static const char * const top_msdc30_1_h_parents[] = {
	"top_tck_26m_mx9_ck",
	"top_mainpll_d4_d4",
	"top_mainpll_d6_d4",
};

static const char * const top_aud_intbus_parents[] = {
	"top_tck_26m_mx9_ck",
	"top_mainpll_d4_d4",
	"top_mainpll_d7_d4",
};

static const char * const top_atb_parents[] = {
	"top_tck_26m_mx9_ck",
	"top_mainpll_d4_d2",
	"top_mainpll_d5_d2",
};

static const char * const top_usb_parents[] = {
	"top_tck_26m_mx9_ck",
	"top_univpll_d5_d4",
	"top_univpll_d6_d4",
};

static const char * const top_usb_xhci_parents[] = {
	"top_tck_26m_mx9_ck",
	"top_univpll_d5_d4",
	"top_univpll_d6_d4",
};

static const char * const top_i2c_parents[] = {
	"top_tck_26m_mx9_ck",
	"top_mainpll_d4_d8",
	"top_univpll_d5_d4",
	"top_mainpll_d4_d4",
};

static const char * const top_seninf_parents[] = {
	"top_tck_26m_mx9_ck",
	"top_osc_d2",
	"top_osc_ck",
	"top_univpll_d4_d2",
	"top_mmpll_d4_d2",
	"top_mmpll_d7",
	"top_univpll_d6",
	"top_univpll_d5",
};

static const char * const top_seninf1_parents[] = {
	"top_tck_26m_mx9_ck",
	"top_osc_d2",
	"top_osc_ck",
	"top_univpll_d4_d2",
	"top_mmpll_d4_d2",
	"top_mmpll_d7",
	"top_univpll_d6",
	"top_univpll_d5",
};

static const char * const top_seninf2_parents[] = {
	"top_tck_26m_mx9_ck",
	"top_osc_d2",
	"top_osc_ck",
	"top_univpll_d4_d2",
	"top_mmpll_d4_d2",
	"top_mmpll_d7",
	"top_univpll_d6",
	"top_univpll_d5",
};

static const char * const top_seninf3_parents[] = {
	"top_tck_26m_mx9_ck",
	"top_osc_d2",
	"top_osc_ck",
	"top_univpll_d4_d2",
	"top_mmpll_d4_d2",
	"top_mmpll_d7",
	"top_univpll_d6",
	"top_univpll_d5",
};

static const char * const top_aud_engen1_parents[] = {
	"top_tck_26m_mx9_ck",
	"top_apll1_d2",
	"top_apll1_d4",
	"top_apll1_d8",
};

static const char * const top_aud_engen2_parents[] = {
	"top_tck_26m_mx9_ck",
	"top_apll2_d2",
	"top_apll2_d4",
	"top_apll2_d8",
};

static const char * const top_aes_ufsfde_parents[] = {
	"top_tck_26m_mx9_ck",
	"top_mainpll_d4",
	"top_mainpll_d4_d2",
	"top_mainpll_d6",
	"top_mainpll_d4_d4",
	"top_univpll_d4_d2",
	"top_univpll_d6",
};

static const char * const top_ufs_parents[] = {
	"top_tck_26m_mx9_ck",
	"top_mainpll_d4_d8",
	"top_mainpll_d4_d4",
	"top_mainpll_d5_d2",
	"top_mainpll_d6_d2",
	"top_univpll_d6_d2",
	"top_msdcpll_d2",
};

static const char * const top_ufs_mbist_parents[] = {
	"top_tck_26m_mx9_ck",
	"top_mainpll_d4_d2",
	"top_univpll_d4_d2",
	"top_ufspll_d2",
};

static const char * const top_aud_1_parents[] = {
	"top_tck_26m_mx9_ck",
	"top_apll1_ck",
};

static const char * const top_aud_2_parents[] = {
	"top_tck_26m_mx9_ck",
	"top_apll2_ck",
};

static const char * const top_dpmaif_main_parents[] = {
	"top_tck_26m_mx9_ck",
	"top_univpll_d6",
	"top_mainpll_d5",
	"top_mainpll_d6",
	"top_mainpll_d4_d2",
	"top_univpll_d4_d2",
};

static const char * const top_venc_parents[] = {
	"top_tck_26m_mx9_ck",
	"top_mmpll_d4_d2",
	"top_mainpll_d6",
	"top_univpll_d4_d2",
	"top_mainpll_d4_d2",
	"top_univpll_d6",
	"top_mmpll_d6",
	"top_mainpll_d5_d2",
	"top_mainpll_d6_d2",
	"top_mmpll_d9",
	"top_mmpll_d4",
	"top_mainpll_d4",
	"top_univpll_d4",
	"top_univpll_d5",
	"top_univpll_d5_d2",
	"top_mainpll_d5",
};

static const char * const top_vdec_parents[] = {
	"top_tck_26m_mx9_ck",
	"top_uvpll192m_d2",
	"top_univpll_d5_d4",
	"top_mainpll_d5",
	"top_mainpll_d5_d2",
	"top_mmpll_d6_d2",
	"top_univpll_d5_d2",
	"top_mainpll_d4_d2",
	"top_univpll_d4_d2",
	"top_univpll_d7",
	"top_mmpll_d7",
	"top_mmpll_d6",
	"top_univpll_d6",
	"top_mainpll_d4",
	"top_mmpll_d4_d2",
	"top_mmpll_d5_d2",
};

static const char * const top_pwm_parents[] = {
	"top_tck_26m_mx9_ck",
	"top_univpll_d4_d8",
};

static const char * const top_audio_h_parents[] = {
	"top_tck_26m_mx9_ck",
	"top_univpll_d7_d2",
	"top_apll1_ck",
	"top_apll2_ck",
};

static const char * const top_mcupm_parents[] = {
	"top_tck_26m_mx9_ck",
	"top_univpll_d6_d2",
	"top_mainpll_d5_d2",
	"top_mainpll_d6_d2",
};

static const char * const top_mem_sub_parents[] = {
	"top_tck_26m_mx9_ck",
	"top_univpll_d4_d4",
	"top_mainpll_d6_d2",
	"top_mainpll_d5_d2",
	"top_mainpll_d4_d2",
	"top_mainpll_d6",
	"top_mmpll_d7",
	"top_mainpll_d5",
	"top_univpll_d5",
	"top_mainpll_d4",
	"top_univpll_d4",
};

static const char * const top_mem_subp_parents[] = {
	"top_tck_26m_mx9_ck",
	"top_univpll_d4_d4",
	"top_mainpll_d5_d2",
	"top_mainpll_d4_d2",
	"top_mainpll_d6",
	"top_mainpll_d5",
	"top_univpll_d5",
	"top_mainpll_d4",
};

static const char * const top_mem_sub_ufs_parents[] = {
	"top_tck_26m_mx9_ck",
	"top_univpll_d4_d4",
	"top_mainpll_d5_d2",
	"top_mainpll_d4_d2",
	"top_mainpll_d6",
	"top_mainpll_d5",
	"top_univpll_d5",
	"top_mainpll_d4",
};

static const char * const top_emi_n_parents[] = {
	"top_tck_26m_mx9_ck",
	"top_osc_ck",
	"top_univpll_d5",
	"top_mainpll_d3",
};

static const char * const top_dsi_occ_parents[] = {
	"top_tck_26m_mx9_ck",
	"top_univpll_d6_d2",
	"top_univpll_d5_d2",
	"top_univpll_d4_d2",
};

static const char * const top_ap2conn_host_parents[] = {
	"top_tck_26m_mx9_ck",
	"top_mainpll_d7_d4",
};

static const char * const top_img1_parents[] = {
	"top_tck_26m_mx9_ck",
	"top_univpll_d4",
	"top_mmpll_d5",
	"top_mmpll_d6",
	"top_univpll_d6",
	"top_mmpll_d7",
	"top_mmpll_d4_d2",
	"top_univpll_d4_d2",
	"top_mainpll_d4_d2",
	"top_mmpll_d6_d2",
	"top_mmpll_d5_d2",
};

static const char * const top_ipe_parents[] = {
	"top_tck_26m_mx9_ck",
	"top_univpll_d4",
	"top_mmpll_d5",
	"top_mmpll_d6",
	"top_univpll_d6",
	"top_mainpll_d6",
	"top_mmpll_d4_d2",
	"top_univpll_d4_d2",
	"top_mainpll_d4_d2",
	"top_mmpll_d6_d2",
	"top_mmpll_d5_d2",
};

static const char * const top_cam_parents[] = {
	"top_tck_26m_mx9_ck",
	"top_mainpll_d4",
	"top_mmpll_d4",
	"top_univpll_d4",
	"top_univpll_d5",
	"top_mmpll_d7",
	"top_mmpll_d6",
	"top_univpll_d6",
	"top_univpll_d4_d2",
	"top_mmpll_d9",
	"top_mmpll_d5_d2",
	"top_osc_d2",
};

static const char * const top_ccusys_parents[] = {
	"top_tck_26m_mx9_ck",
	"top_osc_d2",
	"top_univpll_d7_d2",
	"top_mmpll_d5_d2",
	"top_univpll_d4_d2",
	"top_univpll_d6",
	"top_mmpll_d6",
	"top_mainpll_d4",
	"top_univpll_d4",
	"top_mmpll_d4",
	"top_mainpll_d3",
	"top_univpll_d3",
};

static const char * const top_camtm_parents[] = {
	"top_tck_26m_mx9_ck",
	"top_osc_d2",
	"top_univpll_d6_d2",
	"top_univpll_d6_d4",
};

static const char * const top_ccu_ahb_parents[] = {
	"top_tck_26m_mx9_ck",
	"top_osc_d2",
	"top_mmpll_d5_d2",
};

static const char * const top_ccutm_parents[] = {
	"top_tck_26m_mx9_ck",
	"top_univpll_d6_d4",
	"top_osc_d2",
	"top_univpll_d7_d2",
	"top_univpll_d6_d2",
};

static const char * const top_msdc_1p_rx_parents[] = {
	"top_tck_26m_mx9_ck",
	"top_univpll_d6_d2",
	"top_mainpll_d6_d2",
	"top_mainpll_d7_d2",
	"top_msdcpll_d2",
};

static const char * const top_dsp_parents[] = {
	"top_tck_26m_mx9_ck",
	"top_univpll_d7_d2",
	"top_univpll_d6_d2",
	"top_univpll_d5_d2",
	"top_mainpll_d4_d2",
	"top_mainpll_d7",
	"top_mainpll_d6",
	"top_univpll_d5",
};

static const char * const top_md_emi_parents[] = {
	"top_tck_26m_mx9_ck",
	"top_mainpll_d4",
};

static const char * const top_mfg_ref_parents[] = {
	"top_tck_26m_mx9_ck",
	"top_univpll_d6",
	"top_mainpll_d5_d2",
};

static const char * const top_mfgsc_ref_parents[] = {
	"top_tck_26m_mx9_ck",
	"top_univpll_d6",
	"top_mainpll_d5_d2",
};

static const char * const top_mfg_int0_parents[] = {
	"top_mfg_ref_ck",
	"top_mfgpll_ck",
};

static const char * const top_mfg1_int1_parents[] = {
	"top_mfgsc_ref_ck",
	"top_mfgscpll_ck",
};

static const char * const top_apll_SI0_m_parents[] = {
	"top_aud_1_sel",
	"top_aud_2_sel",
};

static const char * const top_apll_SI1_m_parents[] = {
	"top_aud_1_sel",
	"top_aud_2_sel",
};

static const char * const top_apll_SI2_m_parents[] = {
	"top_aud_1_sel",
	"top_aud_2_sel",
};

static const char * const top_apll_SI3_m_parents[] = {
	"top_aud_1_sel",
	"top_aud_2_sel",
};

static const char * const top_apll_SI4_m_parents[] = {
	"top_aud_1_sel",
	"top_aud_2_sel",
};

static const char * const top_apll_SI6_m_parents[] = {
	"top_aud_1_sel",
	"top_aud_2_sel",
};

static const char * const top_apll_SO0_m_parents[] = {
	"top_aud_1_sel",
	"top_aud_2_sel",
};

static const char * const top_apll_SO1_m_parents[] = {
	"top_aud_1_sel",
	"top_aud_2_sel",
};

static const char * const top_apll_SO2_m_parents[] = {
	"top_aud_1_sel",
	"top_aud_2_sel",
};

static const char * const top_apll_SO3_m_parents[] = {
	"top_aud_1_sel",
	"top_aud_2_sel",
};

static const char * const top_apll_SO4_m_parents[] = {
	"top_aud_1_sel",
	"top_aud_2_sel",
};

static const char * const top_apll_SO6_m_parents[] = {
	"top_aud_1_sel",
	"top_aud_2_sel",
};

static const char * const top_apll_fmi2s_m_parents[] = {
	"top_aud_1_sel",
	"top_aud_2_sel",
};

static const char * const top_apll_td_m_parents[] = {
	"top_aud_1_sel",
	"top_aud_2_sel",
};

static const struct mtk_mux top_muxes[] = {
	MUX_CLR_SET_UPD(CLK_TOP_AXI_SEL, "top_axi_sel", top_axi_parents,
		0x010, 0x014, 0x018, 0, 3, 0x004, 0),
	MUX_CLR_SET_UPD(CLK_TOP_AXIP_SEL, "top_axip_sel", top_axip_parents,
		0x010, 0x014, 0x018, 8, 2, 0x004, 1),
	MUX_CLR_SET_UPD(CLK_TOP_AXI_UFS_SEL, "top_axi_ufs_sel", top_axi_ufs_parents,
		0x010, 0x014, 0x018, 16, 2, 0x004, 2),
	MUX_CLR_SET_UPD(CLK_TOP_BUS_AXIMEM_SEL, "top_bus_aximem_sel", top_bus_aximem_parents,
		0x010, 0x014, 0x018, 24, 3, 0x004, 3),
	/* gated through the hardware voter: parent selection only */
	MUX_CLR_SET_UPD(CLK_TOP_DISP0_SEL, "top_disp0_sel", top_disp0_parents,
		0x020, 0x024, 0x028, 0, 3, 0x004, 4),
	/* gated through the hardware voter: parent selection only */
	MUX_CLR_SET_UPD(CLK_TOP_MMINFRA_SEL, "top_mminfra_sel", top_mminfra_parents,
		0x020, 0x024, 0x028, 8, 4, 0x004, 5),
	MUX_GATE_CLR_SET_UPD(CLK_TOP_MMUP_SEL, "top_mmup_sel", top_mmup_parents,
		0x020, 0x024, 0x028, 16, 3, 23, 0x004, 6),
	MUX_GATE_CLR_SET_UPD(CLK_TOP_CAMTG_SEL, "top_camtg_sel", top_camtg_parents,
		0x020, 0x024, 0x028, 24, 4, 31, 0x004, 7),
	MUX_GATE_CLR_SET_UPD(CLK_TOP_CAMTG2_SEL, "top_camtg2_sel", top_camtg2_parents,
		0x030, 0x034, 0x038, 0, 4, 7, 0x004, 8),
	MUX_GATE_CLR_SET_UPD(CLK_TOP_CAMTG3_SEL, "top_camtg3_sel", top_camtg3_parents,
		0x030, 0x034, 0x038, 8, 4, 15, 0x004, 9),
	MUX_GATE_CLR_SET_UPD(CLK_TOP_CAMTG4_SEL, "top_camtg4_sel", top_camtg4_parents,
		0x030, 0x034, 0x038, 16, 4, 23, 0x004, 10),
	MUX_GATE_CLR_SET_UPD(CLK_TOP_CAMTG5_SEL, "top_camtg5_sel", top_camtg5_parents,
		0x030, 0x034, 0x038, 24, 4, 31, 0x004, 11),
	MUX_GATE_CLR_SET_UPD(CLK_TOP_CAMTG6_SEL, "top_camtg6_sel", top_camtg6_parents,
		0x040, 0x044, 0x048, 0, 4, 7, 0x004, 12),
	MUX_GATE_CLR_SET_UPD(CLK_TOP_UART_SEL, "top_uart_sel", top_uart_parents,
		0x040, 0x044, 0x048, 8, 1, 15, 0x004, 13),
	MUX_GATE_CLR_SET_UPD(CLK_TOP_SPI0_SEL, "top_spi0_sel", top_spi0_parents,
		0x040, 0x044, 0x048, 16, 3, 23, 0x004, 14),
	MUX_GATE_CLR_SET_UPD(CLK_TOP_SPI1_SEL, "top_spi1_sel", top_spi1_parents,
		0x040, 0x044, 0x048, 24, 3, 31, 0x004, 15),
	MUX_GATE_CLR_SET_UPD(CLK_TOP_SPI2_SEL, "top_spi2_sel", top_spi2_parents,
		0x050, 0x054, 0x058, 0, 3, 7, 0x004, 16),
	MUX_GATE_CLR_SET_UPD(CLK_TOP_SPI3_SEL, "top_spi3_sel", top_spi3_parents,
		0x050, 0x054, 0x058, 8, 3, 15, 0x004, 17),
	MUX_GATE_CLR_SET_UPD(CLK_TOP_SPI4_SEL, "top_spi4_sel", top_spi4_parents,
		0x050, 0x054, 0x058, 16, 3, 23, 0x004, 18),
	MUX_GATE_CLR_SET_UPD(CLK_TOP_SPI5_SEL, "top_spi5_sel", top_spi5_parents,
		0x050, 0x054, 0x058, 24, 3, 31, 0x004, 19),
	MUX_GATE_CLR_SET_UPD(CLK_TOP_SPI6_SEL, "top_spi6_sel", top_spi6_parents,
		0x060, 0x064, 0x068, 0, 3, 7, 0x004, 20),
	MUX_GATE_CLR_SET_UPD(CLK_TOP_SPI7_SEL, "top_spi7_sel", top_spi7_parents,
		0x060, 0x064, 0x068, 8, 3, 15, 0x004, 21),
	MUX_GATE_CLR_SET_UPD(CLK_TOP_MSDC_0P_SEL, "top_msdc_0p_sel", top_msdc_0p_parents,
		0x060, 0x064, 0x068, 16, 2, 23, 0x004, 22),
	MUX_GATE_CLR_SET_UPD(CLK_TOP_MSDC50_0_HCLK_SEL, "top_msdc5hclk_sel", top_msdc5hclk_parents,
		0x060, 0x064, 0x068, 24, 2, 31, 0x004, 23),
	MUX_GATE_CLR_SET_UPD(CLK_TOP_MSDC50_0_SEL, "top_msdc50_0_sel", top_msdc50_0_parents,
		0x070, 0x074, 0x078, 0, 3, 7, 0x004, 24),
	MUX_GATE_CLR_SET_UPD(CLK_TOP_AES_MSDCFDE_SEL, "top_aes_msdcfde_sel",
		top_aes_msdcfde_parents, 0x070, 0x074, 0x078, 8, 3, 15, 0x004, 25),
	MUX_GATE_CLR_SET_UPD(CLK_TOP_MSDC_1P_SEL, "top_msdc_1p_sel", top_msdc_1p_parents,
		0x070, 0x074, 0x078, 16, 2, 23, 0x004, 26),
	MUX_GATE_CLR_SET_UPD(CLK_TOP_MSDC30_1_SEL, "top_msdc30_1_sel", top_msdc30_1_parents,
		0x070, 0x074, 0x078, 24, 3, 31, 0x004, 27),
	MUX_GATE_CLR_SET_UPD(CLK_TOP_MSDC30_1_HCLK_SEL, "top_msdc30_1_h_sel",
		top_msdc30_1_h_parents, 0x080, 0x084, 0x088, 0, 2, 7, 0x004, 28),
	MUX_GATE_CLR_SET_UPD(CLK_TOP_AUD_INTBUS_SEL, "top_aud_intbus_sel", top_aud_intbus_parents,
		0x080, 0x084, 0x088, 8, 2, 15, 0x004, 29),
	MUX_CLR_SET_UPD(CLK_TOP_ATB_SEL, "top_atb_sel", top_atb_parents,
		0x080, 0x084, 0x088, 16, 2, 0x004, 30),
	MUX_GATE_CLR_SET_UPD(CLK_TOP_USB_TOP_SEL, "top_usb_sel", top_usb_parents,
		0x090, 0x094, 0x098, 0, 2, 7, 0x008, 1),
	MUX_GATE_CLR_SET_UPD(CLK_TOP_USB_XHCI_SEL, "top_usb_xhci_sel", top_usb_xhci_parents,
		0x090, 0x094, 0x098, 8, 2, 15, 0x008, 2),
	MUX_GATE_CLR_SET_UPD(CLK_TOP_I2C_SEL, "top_i2c_sel", top_i2c_parents,
		0x090, 0x094, 0x098, 16, 2, 23, 0x008, 3),
	MUX_GATE_CLR_SET_UPD(CLK_TOP_SENINF_SEL, "top_seninf_sel", top_seninf_parents,
		0x090, 0x094, 0x098, 24, 3, 31, 0x008, 4),
	MUX_GATE_CLR_SET_UPD(CLK_TOP_SENINF1_SEL, "top_seninf1_sel", top_seninf1_parents,
		0x0a0, 0x0a4, 0x0a8, 0, 3, 7, 0x008, 5),
	MUX_GATE_CLR_SET_UPD(CLK_TOP_SENINF2_SEL, "top_seninf2_sel", top_seninf2_parents,
		0x0a0, 0x0a4, 0x0a8, 8, 3, 15, 0x008, 6),
	MUX_GATE_CLR_SET_UPD(CLK_TOP_SENINF3_SEL, "top_seninf3_sel", top_seninf3_parents,
		0x0a0, 0x0a4, 0x0a8, 16, 3, 23, 0x008, 7),
	MUX_GATE_CLR_SET_UPD(CLK_TOP_AUD_ENGEN1_SEL, "top_aud_engen1_sel", top_aud_engen1_parents,
		0x0a0, 0x0a4, 0x0a8, 24, 2, 31, 0x008, 8),
	MUX_GATE_CLR_SET_UPD(CLK_TOP_AUD_ENGEN2_SEL, "top_aud_engen2_sel", top_aud_engen2_parents,
		0x0b0, 0x0b4, 0x0b8, 0, 2, 7, 0x008, 9),
	MUX_GATE_CLR_SET_UPD(CLK_TOP_AES_UFSFDE_SEL, "top_aes_ufsfde_sel", top_aes_ufsfde_parents,
		0x0b0, 0x0b4, 0x0b8, 8, 3, 15, 0x008, 10),
	MUX_GATE_CLR_SET_UPD(CLK_TOP_UFS_SEL, "top_ufs_sel", top_ufs_parents,
		0x0b0, 0x0b4, 0x0b8, 16, 3, 23, 0x008, 11),
	MUX_GATE_CLR_SET_UPD(CLK_TOP_UFS_MBIST_SEL, "top_ufs_mbist_sel", top_ufs_mbist_parents,
		0x0b0, 0x0b4, 0x0b8, 24, 2, 31, 0x008, 12),
	MUX_GATE_CLR_SET_UPD(CLK_TOP_AUD_1_SEL, "top_aud_1_sel", top_aud_1_parents,
		0x0c0, 0x0c4, 0x0c8, 0, 1, 7, 0x008, 13),
	MUX_GATE_CLR_SET_UPD(CLK_TOP_AUD_2_SEL, "top_aud_2_sel", top_aud_2_parents,
		0x0c0, 0x0c4, 0x0c8, 8, 1, 15, 0x008, 14),
	MUX_CLR_SET_UPD(CLK_TOP_DPMAIF_MAIN_SEL, "top_dpmaif_main_sel", top_dpmaif_main_parents,
		0x0c0, 0x0c4, 0x0c8, 16, 3, 0x008, 15),
	/* gated through the hardware voter: parent selection only */
	MUX_CLR_SET_UPD(CLK_TOP_VENC_SEL, "top_venc_sel", top_venc_parents,
		0x0c0, 0x0c4, 0x0c8, 24, 4, 0x008, 16),
	/* gated through the hardware voter: parent selection only */
	MUX_CLR_SET_UPD(CLK_TOP_VDEC_SEL, "top_vdec_sel", top_vdec_parents,
		0x0d0, 0x0d4, 0x0d8, 0, 4, 0x008, 17),
	MUX_GATE_CLR_SET_UPD(CLK_TOP_PWM_SEL, "top_pwm_sel", top_pwm_parents,
		0x0d0, 0x0d4, 0x0d8, 8, 1, 15, 0x008, 18),
	MUX_GATE_CLR_SET_UPD(CLK_TOP_AUDIO_H_SEL, "top_audio_h_sel", top_audio_h_parents,
		0x0d0, 0x0d4, 0x0d8, 16, 2, 23, 0x008, 19),
	MUX_CLR_SET_UPD(CLK_TOP_MCUPM_SEL, "top_mcupm_sel", top_mcupm_parents,
		0x0d0, 0x0d4, 0x0d8, 24, 2, 0x008, 20),
	MUX_CLR_SET_UPD(CLK_TOP_MEM_SUB_SEL, "top_mem_sub_sel", top_mem_sub_parents,
		0x0e0, 0x0e4, 0x0e8, 0, 4, 0x008, 21),
	MUX_CLR_SET_UPD(CLK_TOP_MEM_SUBP_SEL, "top_mem_subp_sel", top_mem_subp_parents,
		0x0e0, 0x0e4, 0x0e8, 8, 3, 0x008, 22),
	MUX_CLR_SET_UPD(CLK_TOP_MEM_SUB_UFS_SEL, "top_mem_sub_ufs_sel", top_mem_sub_ufs_parents,
		0x0e0, 0x0e4, 0x0e8, 16, 3, 0x008, 23),
	MUX_CLR_SET_UPD(CLK_TOP_EMI_N_SEL, "top_emi_n_sel", top_emi_n_parents,
		0x0e0, 0x0e4, 0x0e8, 24, 2, 0x008, 24),
	MUX_GATE_CLR_SET_UPD(CLK_TOP_DSI_OCC_SEL, "top_dsi_occ_sel", top_dsi_occ_parents,
		0x0f0, 0x0f4, 0x0f8, 0, 2, 7, 0x008, 25),
	MUX_CLR_SET_UPD(CLK_TOP_AP2CONN_HOST_SEL, "top_ap2conn_host_sel", top_ap2conn_host_parents,
		0x0f0, 0x0f4, 0x0f8, 8, 1, 0x008, 26),
	/* gated through the hardware voter: parent selection only */
	MUX_CLR_SET_UPD(CLK_TOP_IMG1_SEL, "top_img1_sel", top_img1_parents,
		0x0f0, 0x0f4, 0x0f8, 16, 4, 0x008, 27),
	/* gated through the hardware voter: parent selection only */
	MUX_CLR_SET_UPD(CLK_TOP_IPE_SEL, "top_ipe_sel", top_ipe_parents,
		0x0f0, 0x0f4, 0x0f8, 24, 4, 0x008, 28),
	/* gated through the hardware voter: parent selection only */
	MUX_CLR_SET_UPD(CLK_TOP_CAM_SEL, "top_cam_sel", top_cam_parents,
		0x100, 0x104, 0x108, 0, 4, 0x008, 29),
	MUX_GATE_CLR_SET_UPD(CLK_TOP_CCUSYS_SEL, "top_ccusys_sel", top_ccusys_parents,
		0x100, 0x104, 0x108, 8, 4, 15, 0x008, 30),
	MUX_GATE_CLR_SET_UPD(CLK_TOP_CAMTM_SEL, "top_camtm_sel", top_camtm_parents,
		0x100, 0x104, 0x108, 16, 2, 23, 0x00c, 0),
	MUX_GATE_CLR_SET_UPD(CLK_TOP_CCU_AHB_SEL, "top_ccu_ahb_sel", top_ccu_ahb_parents,
		0x100, 0x104, 0x108, 24, 2, 31, 0x00c, 1),
	MUX_GATE_CLR_SET_UPD(CLK_TOP_CCUTM_SEL, "top_ccutm_sel", top_ccutm_parents,
		0x110, 0x114, 0x118, 0, 3, 7, 0x00c, 2),
	MUX_GATE_CLR_SET_UPD(CLK_TOP_MSDC_1P_RX_SEL, "top_msdc_1p_rx_sel", top_msdc_1p_rx_parents,
		0x110, 0x114, 0x118, 8, 3, 15, 0x00c, 3),
	MUX_CLR_SET_UPD(CLK_TOP_DSP_SEL, "top_dsp_sel", top_dsp_parents,
		0x110, 0x114, 0x118, 16, 3, 0x00c, 4),
	MUX_CLR_SET_UPD(CLK_TOP_EMI_INF_546_SEL, "top_md_emi_sel", top_md_emi_parents,
		0x110, 0x114, 0x118, 24, 1, 0x00c, 5),
	MUX_GATE_CLR_SET_UPD(CLK_TOP_MFG_REF_SEL, "top_mfg_ref_sel", top_mfg_ref_parents,
		0x190, 0x194, 0x198, 8, 2, 15, 0x00c, 11),
	MUX_GATE_CLR_SET_UPD(CLK_TOP_MFGSC_REF_SEL, "top_mfgsc_ref_sel", top_mfgsc_ref_parents,
		0x190, 0x194, 0x198, 16, 2, 23, 0x00c, 12),
	MUX_CLR_SET(CLK_TOP_MFG_INT0_SEL, "top_mfg_int0_sel", top_mfg_int0_parents,
		0x120, 0x124, 0x128, 16, 1),
	MUX_CLR_SET(CLK_TOP_MFG1_INT1_SEL, "top_mfg1_int1_sel", top_mfg1_int1_parents,
		0x120, 0x124, 0x128, 17, 1),
};

static const struct mtk_composite top_composites[] = {
	MUX(CLK_TOP_APLL_SI0_MCK_SEL, "top_apll_SI0_m_sel", top_apll_SI0_m_parents, 0x320, 16, 1),
	MUX(CLK_TOP_APLL_SI1_MCK_SEL, "top_apll_SI1_m_sel", top_apll_SI1_m_parents, 0x320, 17, 1),
	MUX(CLK_TOP_APLL_SI2_MCK_SEL, "top_apll_SI2_m_sel", top_apll_SI2_m_parents, 0x320, 18, 1),
	MUX(CLK_TOP_APLL_SI3_MCK_SEL, "top_apll_SI3_m_sel", top_apll_SI3_m_parents, 0x320, 19, 1),
	MUX(CLK_TOP_APLL_SI4_MCK_SEL, "top_apll_SI4_m_sel", top_apll_SI4_m_parents, 0x320, 20, 1),
	MUX(CLK_TOP_APLL_SI6_MCK_SEL, "top_apll_SI6_m_sel", top_apll_SI6_m_parents, 0x320, 21, 1),
	MUX(CLK_TOP_APLL_SO0_MCK_SEL, "top_apll_SO0_m_sel", top_apll_SO0_m_parents, 0x320, 22, 1),
	MUX(CLK_TOP_APLL_SO1_MCK_SEL, "top_apll_SO1_m_sel", top_apll_SO1_m_parents, 0x320, 23, 1),
	MUX(CLK_TOP_APLL_SO2_MCK_SEL, "top_apll_SO2_m_sel", top_apll_SO2_m_parents, 0x320, 24, 1),
	MUX(CLK_TOP_APLL_SO3_MCK_SEL, "top_apll_SO3_m_sel", top_apll_SO3_m_parents, 0x320, 25, 1),
	MUX(CLK_TOP_APLL_SO4_MCK_SEL, "top_apll_SO4_m_sel", top_apll_SO4_m_parents, 0x320, 26, 1),
	MUX(CLK_TOP_APLL_SO6_MCK_SEL, "top_apll_SO6_m_sel", top_apll_SO6_m_parents, 0x320, 27, 1),
	MUX(CLK_TOP_APLL_FMI2S_MCK_SEL, "top_apll_fmi2s_m_sel", top_apll_fmi2s_m_parents,
		0x320, 28, 1),
	MUX(CLK_TOP_APLL_TD_MCK_SEL, "top_apll_td_m_sel", top_apll_td_m_parents, 0x320, 29, 1),
	DIV_GATE(CLK_TOP_APLL12_CK_DIV_TD_M, "top_apll12_div_td_m", "top_apll_td_m_sel",
		0x320, 13, 0x33c, 8, 8),
};

static const struct mtk_gate_regs top_cg_regs = {
	.set_ofs = 0x320,
	.clr_ofs = 0x320,
	.sta_ofs = 0x320,
};

#define GATE_TOP(_id, _name, _parent, _shift)	\
	GATE_MTK(_id, _name, _parent, &top_cg_regs, _shift, &mtk_clk_gate_ops_no_setclr)

static const struct mtk_gate top_clks[] = {
	GATE_TOP(CLK_TOP_APLL12_DIV_SI1, "top_apll12_div_SI1", "top_aud_1_ck", 1),
	GATE_TOP(CLK_TOP_APLL12_DIV_SI2, "top_apll12_div_SI2", "top_aud_1_ck", 2),
	GATE_TOP(CLK_TOP_APLL12_DIV_SI4, "top_apll12_div_SI4", "top_aud_1_ck", 4),
	GATE_TOP(CLK_TOP_APLL12_DIV_SO1, "top_apll12_div_SO1", "top_aud_1_ck", 7),
	GATE_TOP(CLK_TOP_APLL12_DIV_SO2, "top_apll12_div_SO2", "top_aud_1_ck", 8),
	GATE_TOP(CLK_TOP_APLL12_DIV_SO4, "top_apll12_div_SO4", "top_aud_1_ck", 10),
	GATE_TOP(CLK_TOP_APLL12_DIV_FMI2S, "top_apll12_div_fmi2s", "top_aud_1_ck", 12),
};

static const struct mtk_clk_desc topck_desc = {
	.factor_clks = top_divs,
	.num_factor_clks = ARRAY_SIZE(top_divs),
	.mux_clks = top_muxes,
	.num_mux_clks = ARRAY_SIZE(top_muxes),
	.composite_clks = top_composites,
	.num_composite_clks = ARRAY_SIZE(top_composites),
	.clks = top_clks,
	.num_clks = ARRAY_SIZE(top_clks),
	.clk_lock = &mt6878_clk_lock,
};

static const struct of_device_id of_match_clk_mt6878_topck[] = {
	{ .compatible = "mediatek,mt6878-topckgen", .data = &topck_desc },
	{ /* sentinel */ }
};
MODULE_DEVICE_TABLE(of, of_match_clk_mt6878_topck);

static struct platform_driver clk_mt6878_topck_drv = {
	.probe = mtk_clk_simple_probe,
	.remove = mtk_clk_simple_remove,
	.driver = {
		.name = "clk-mt6878-topck",
		.of_match_table = of_match_clk_mt6878_topck,
	},
};
module_platform_driver(clk_mt6878_topck_drv);

MODULE_DESCRIPTION("MediaTek MT6878 top clock generators driver");
MODULE_LICENSE("GPL");
