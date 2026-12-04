// SPDX-License-Identifier: GPL-2.0-only
/*
 * MediaTek MT6375 charger ADC (CMF Phone 1 / Tetris).
 *
 * Mainline-style port of the vendor drivers/iio/adc/mt6375-adc.c, built like mainline's
 * mt6370-adc.c: a cell of the MT6375 core (mainline/drivers/mfd/mt6375.c) on its regmap.
 * A read starts a one-shot conversion of the channel, waits for it and reads the 16-bit
 * result. Scales are in IIO units (mV, mA, milli degrees C); the vendor driver reports
 * uV and uA.
 *
 * Left out: the triggered buffer (nothing in the vendor tree uses it) and the gauge's
 * FGCIC1 channel, which the gauge converts itself.
 */

#include <linux/bits.h>
#include <linux/bitfield.h>
#include <linux/delay.h>
#include <linux/iio/iio.h>
#include <linux/kernel.h>
#include <linux/mod_devicetable.h>
#include <linux/module.h>
#include <linux/mutex.h>
#include <linux/platform_device.h>
#include <linux/regmap.h>
#include <linux/sysfs.h>

#include <dt-bindings/iio/adc/mediatek,mt6375-adc.h>

#define MT6375_REG_ADC_VBATMON	0x19C	/* result of the VBATMON channel */
#define MT6375_REG_ADC_CFG1	0x1A4
#define MT6375_REG_ADC_CFG3	0x1A6
#define MT6375_REG_ADC_CHEN	0x1A7	/* two bytes: continuous conversion per channel */
#define MT6375_REG_ADC_CH1	0x1AA	/* results from channel 1 on, two bytes each */

#define MT6375_ADCEN_MASK	BIT(7)
#define MT6375_ZCVEN_MASK	BIT(6)
#define MT6375_ONESHOT_MASK	GENMASK(7, 4)

/* the vendor waits two conversions, then polls the one-shot field until it clears */
#define MT6375_ADC_CONV_US	(2200 * 2)
#define MT6375_ADC_POLL_US	100
#define MT6375_ADC_TIMEOUT_US	1000

struct mt6375_adc {
	struct device *dev;
	struct regmap *regmap;
	/* one conversion at a time: all channels share the one-shot selector */
	struct mutex lock;
};

static int mt6375_adc_read_channel(struct mt6375_adc *adc, unsigned int chan, int *val)
{
	unsigned int addr, regval;
	__be16 raw;
	int ret;

	mutex_lock(&adc->lock);
	ret = regmap_write(adc->regmap, MT6375_REG_ADC_CFG3,
			   FIELD_PREP(MT6375_ONESHOT_MASK, chan));
	if (ret)
		goto out;

	usleep_range(MT6375_ADC_CONV_US, MT6375_ADC_CONV_US * 3 / 2);

	ret = regmap_read_poll_timeout(adc->regmap, MT6375_REG_ADC_CFG3, regval,
				       !(regval & MT6375_ONESHOT_MASK), MT6375_ADC_POLL_US,
				       MT6375_ADC_TIMEOUT_US);
	if (ret) {
		dev_err(adc->dev, "channel %u: conversion timed out\n", chan);
		goto out;
	}

	if (chan == MT6375_ADC_VBATMON)
		addr = MT6375_REG_ADC_VBATMON;
	else
		addr = MT6375_REG_ADC_CH1 + (chan - 1) * sizeof(raw);

	ret = regmap_raw_read(adc->regmap, addr, &raw, sizeof(raw));
	if (ret)
		goto out;

	*val = be16_to_cpu(raw);
	ret = IIO_VAL_INT;
out:
	mutex_unlock(&adc->lock);
	return ret;
}

/* LSB of each channel in uV or uA, as in the vendor driver */
static int mt6375_adc_lsb(unsigned int chan)
{
	switch (chan) {
	case MT6375_ADC_VBATMON:
	case MT6375_ADC_VSYS:
	case MT6375_ADC_VBAT:
	case MT6375_ADC_VREFTS:
	case MT6375_ADC_TS:
		return 1250;
	case MT6375_ADC_CHGVIN:
		return 6250;
	case MT6375_ADC_PDVBUS:
		return 25000;
	default:
		return 2500;
	}
}

static int mt6375_adc_read_raw(struct iio_dev *indio_dev, struct iio_chan_spec const *chan,
			       int *val, int *val2, long mask)
{
	struct mt6375_adc *adc = iio_priv(indio_dev);

	switch (mask) {
	case IIO_CHAN_INFO_RAW:
		return mt6375_adc_read_channel(adc, chan->channel, val);
	case IIO_CHAN_INFO_SCALE:
		if (chan->type == IIO_TEMP) {
			/* 1 degree C per LSB */
			*val = 1000;
			return IIO_VAL_INT;
		}
		*val = mt6375_adc_lsb(chan->channel);
		*val2 = 1000;
		return IIO_VAL_FRACTIONAL;
	case IIO_CHAN_INFO_OFFSET:
		*val = -56;
		return IIO_VAL_INT;
	default:
		return -EINVAL;
	}
}

static const char * const mt6375_adc_labels[MT6375_ADC_MAX] = {
	[MT6375_ADC_VBATMON]	= "vbatmon",
	[MT6375_ADC_CHGVIN]	= "chgvin",
	[MT6375_ADC_USBDP]	= "usbdp",
	[MT6375_ADC_VSYS]	= "vsys",
	[MT6375_ADC_VBAT]	= "vbat",
	[MT6375_ADC_IBUS]	= "ibus",
	[MT6375_ADC_IBAT]	= "ibat",
	[MT6375_ADC_USBDM]	= "usbdm",
	[MT6375_ADC_TEMPJC]	= "temp_jc",
	[MT6375_ADC_VREFTS]	= "vrefts",
	[MT6375_ADC_TS]		= "ts",
	[MT6375_ADC_PDVBUS]	= "pdvbus",
	[MT6375_ADC_CC1]	= "cc1",
	[MT6375_ADC_CC2]	= "cc2",
	[MT6375_ADC_SBU1]	= "sbu1",
	[MT6375_ADC_SBU2]	= "sbu2",
};

static int mt6375_adc_read_label(struct iio_dev *indio_dev, struct iio_chan_spec const *chan,
				 char *label)
{
	return sysfs_emit(label, "%s\n", mt6375_adc_labels[chan->channel]);
}

static const struct iio_info mt6375_adc_info = {
	.read_raw = mt6375_adc_read_raw,
	.read_label = mt6375_adc_read_label,
};

#define MT6375_ADC_CHAN(_idx, _type, _extra) {			\
	.type = _type,						\
	.channel = MT6375_ADC_##_idx,				\
	.scan_index = MT6375_ADC_##_idx,			\
	.datasheet_name = #_idx,				\
	.indexed = 1,						\
	.info_mask_separate = BIT(IIO_CHAN_INFO_RAW) |		\
			      BIT(IIO_CHAN_INFO_SCALE) | _extra,	\
}

static const struct iio_chan_spec mt6375_adc_channels[] = {
	MT6375_ADC_CHAN(VBATMON, IIO_VOLTAGE, 0),
	MT6375_ADC_CHAN(CHGVIN, IIO_VOLTAGE, 0),
	MT6375_ADC_CHAN(USBDP, IIO_VOLTAGE, 0),
	MT6375_ADC_CHAN(VSYS, IIO_VOLTAGE, 0),
	MT6375_ADC_CHAN(VBAT, IIO_VOLTAGE, 0),
	MT6375_ADC_CHAN(IBUS, IIO_CURRENT, 0),
	MT6375_ADC_CHAN(IBAT, IIO_CURRENT, 0),
	MT6375_ADC_CHAN(USBDM, IIO_VOLTAGE, 0),
	MT6375_ADC_CHAN(TEMPJC, IIO_TEMP, BIT(IIO_CHAN_INFO_OFFSET)),
	MT6375_ADC_CHAN(VREFTS, IIO_VOLTAGE, 0),
	MT6375_ADC_CHAN(TS, IIO_VOLTAGE, 0),
	MT6375_ADC_CHAN(PDVBUS, IIO_VOLTAGE, 0),
	MT6375_ADC_CHAN(CC1, IIO_VOLTAGE, 0),
	MT6375_ADC_CHAN(CC2, IIO_VOLTAGE, 0),
	MT6375_ADC_CHAN(SBU1, IIO_VOLTAGE, 0),
	MT6375_ADC_CHAN(SBU2, IIO_VOLTAGE, 0),
};

static int mt6375_adc_reset(struct mt6375_adc *adc)
{
	const __be16 none = 0;
	int ret;

	/* ADC on, zero-current voltage sampling off, no continuous channels */
	ret = regmap_update_bits(adc->regmap, MT6375_REG_ADC_CFG1,
				 MT6375_ADCEN_MASK | MT6375_ZCVEN_MASK, MT6375_ADCEN_MASK);
	if (ret)
		return ret;

	return regmap_raw_write(adc->regmap, MT6375_REG_ADC_CHEN, &none, sizeof(none));
}

static int mt6375_adc_probe(struct platform_device *pdev)
{
	struct device *dev = &pdev->dev;
	struct iio_dev *indio_dev;
	struct mt6375_adc *adc;
	int ret;

	indio_dev = devm_iio_device_alloc(dev, sizeof(*adc));
	if (!indio_dev)
		return -ENOMEM;

	adc = iio_priv(indio_dev);
	adc->dev = dev;
	adc->regmap = dev_get_regmap(dev->parent, NULL);
	if (!adc->regmap)
		return dev_err_probe(dev, -ENODEV, "no regmap from the MT6375 core\n");

	mutex_init(&adc->lock);

	ret = mt6375_adc_reset(adc);
	if (ret)
		return dev_err_probe(dev, ret, "cannot set up the ADC\n");

	indio_dev->name = "mt6375-adc";
	indio_dev->info = &mt6375_adc_info;
	indio_dev->modes = INDIO_DIRECT_MODE;
	indio_dev->channels = mt6375_adc_channels;
	indio_dev->num_channels = ARRAY_SIZE(mt6375_adc_channels);

	return devm_iio_device_register(dev, indio_dev);
}

static const struct of_device_id mt6375_adc_of_match[] = {
	{ .compatible = "mediatek,mt6375-adc" },
	{ }
};
MODULE_DEVICE_TABLE(of, mt6375_adc_of_match);

static struct platform_driver mt6375_adc_driver = {
	.driver = {
		.name = "mt6375-adc",
		.of_match_table = mt6375_adc_of_match,
	},
	.probe = mt6375_adc_probe,
};
module_platform_driver(mt6375_adc_driver);

MODULE_DESCRIPTION("MediaTek MT6375 charger ADC");
MODULE_LICENSE("GPL");
