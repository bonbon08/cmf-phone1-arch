// SPDX-License-Identifier: GPL-2.0
/*
 * Sound card of phones with the MediaTek MT6878
 *
 * The codecs come from the device tree, one dai-link node per port of the AFE.
 */

#include <linux/module.h>
#include <linux/of.h>
#include <linux/platform_device.h>

#include <sound/pcm_params.h>
#include <sound/soc.h>

#include "mtk-soc-card.h"
#include "mtk-soundcard-driver.h"

SND_SOC_DAILINK_DEFS(playback,
		     DAILINK_COMP_ARRAY(COMP_CPU("DL0")),
		     DAILINK_COMP_ARRAY(COMP_DUMMY()),
		     DAILINK_COMP_ARRAY(COMP_EMPTY()));

SND_SOC_DAILINK_DEFS(i2sout4,
		     DAILINK_COMP_ARRAY(COMP_CPU("I2SOUT4")),
		     DAILINK_COMP_ARRAY(COMP_DUMMY()),
		     DAILINK_COMP_ARRAY(COMP_EMPTY()));

/* the port has two slots of 32 bits, whatever the application plays */
static int mt6878_i2s_fixup(struct snd_soc_pcm_runtime *rtd, struct snd_pcm_hw_params *params)
{
	struct snd_interval *channels = hw_param_interval(params, SNDRV_PCM_HW_PARAM_CHANNELS);

	channels->min = 2;
	channels->max = 2;
	snd_mask_none(hw_param_mask(params, SNDRV_PCM_HW_PARAM_FORMAT));
	params_set_format(params, SNDRV_PCM_FORMAT_S32_LE);
	return 0;
}

static struct snd_soc_dai_link mt6878_dai_links[] = {
	{
		.name = "Playback",
		.stream_name = "Playback",
		.trigger = { SND_SOC_DPCM_TRIGGER_PRE, SND_SOC_DPCM_TRIGGER_PRE },
		.dynamic = 1,
		.playback_only = 1,
		SND_SOC_DAILINK_REG(playback),
	}, {
		.name = "I2SOUT4",
		.no_pcm = 1,
		.playback_only = 1,
		.dai_fmt = SND_SOC_DAIFMT_I2S | SND_SOC_DAIFMT_NB_NF | SND_SOC_DAIFMT_CBC_CFC,
		.be_hw_params_fixup = mt6878_i2s_fixup,
		SND_SOC_DAILINK_REG(i2sout4),
	},
};

static const struct snd_soc_dapm_widget mt6878_card_widgets[] = {
	SND_SOC_DAPM_SPK("Loudspeaker", NULL),
};

static const struct snd_kcontrol_new mt6878_card_controls[] = {
	SOC_DAPM_PIN_SWITCH("Loudspeaker"),
};

static struct snd_soc_card mt6878_card = {
	.owner = THIS_MODULE,
	.driver_name = "mt6878",	/* for UCM: the same profile for all models */
	.dapm_widgets = mt6878_card_widgets,
	.num_dapm_widgets = ARRAY_SIZE(mt6878_card_widgets),
	.controls = mt6878_card_controls,
	.num_controls = ARRAY_SIZE(mt6878_card_controls),
	.dai_link = mt6878_dai_links,
	.num_links = ARRAY_SIZE(mt6878_dai_links),
	.fully_routed = true,
};

static struct mtk_platform_card_data mt6878_card_data = {
	.card = &mt6878_card,
};

static const struct mtk_soundcard_pdata mt6878_card_pdata = {
	.card_name = "mt6878",
	.card_data = &mt6878_card_data,
};

static const struct of_device_id mt6878_card_of_match[] = {
	{ .compatible = "mediatek,mt6878-sound", .data = &mt6878_card_pdata },
	{ }
};
MODULE_DEVICE_TABLE(of, mt6878_card_of_match);

static struct platform_driver mt6878_card_driver = {
	.driver = {
		.name = "mt6878-sound",
		.of_match_table = mt6878_card_of_match,
		.pm = &snd_soc_pm_ops,
	},
	.probe = mtk_soundcard_common_probe,
};
module_platform_driver(mt6878_card_driver);

MODULE_DESCRIPTION("MediaTek MT6878 sound card driver");
MODULE_LICENSE("GPL");
