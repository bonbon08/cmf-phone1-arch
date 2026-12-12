// SPDX-License-Identifier: GPL-2.0-only
/*
 * MediaTek MT6369 SPMI PMIC regulators: 2 bucks and 15 LDOs, a function of the PMIC core
 * (drivers/mfd/mtk-spmi-pmic.c), whose register map it uses. Register layout and voltage
 * tables from the MediaTek vendor driver. The overcurrent interrupts are not used yet.
 */

#include <linux/bits.h>
#include <linux/delay.h>
#include <linux/mod_devicetable.h>
#include <linux/module.h>
#include <linux/platform_device.h>
#include <linux/regmap.h>
#include <linux/regulator/driver.h>
#include <linux/regulator/mt6369-regulator.h>

/* the buck enable registers have set and clear registers behind them */
#define MT6369_SET_OFFSET		1
#define MT6369_CLR_OFFSET		2

#define MT6369_BUCK_TOP_UNLOCK_VALUE	0x5543

/* regulator-allowed-modes / regulator-initial-mode values */
#define MT6369_REGULATOR_MODE_NORMAL	0
#define MT6369_REGULATOR_MODE_FCCM	1
#define MT6369_REGULATOR_MODE_LP	2

/**
 * struct mt6369_regulator_info - MT6369 regulator information
 * @desc: regulator description
 * @lp_mode_reg: low-power mode register
 * @lp_mode_mask: low-power mode bit
 * @modeset_reg: forced PWM (FCCM) register of a buck, 0 for the LDOs
 * @modeset_mask: forced PWM bit of a buck
 */
struct mt6369_regulator_info {
	struct regulator_desc desc;
	u32 lp_mode_reg;
	u32 lp_mode_mask;
	u32 modeset_reg;
	u32 modeset_mask;
};

#define MT6369_BUCK(match, vreg, min, max, step, ranges, mode_reg, mode_bit)	\
[MT6369_ID_##vreg] = {								\
	.desc = {								\
		.name = match,							\
		.of_match = match,						\
		.ops = &mt6369_buck_ops,					\
		.type = REGULATOR_VOLTAGE,					\
		.id = MT6369_ID_##vreg,						\
		.owner = THIS_MODULE,						\
		.n_voltages = ((max) - (min)) / (step) + 1,			\
		.linear_ranges = ranges,					\
		.n_linear_ranges = ARRAY_SIZE(ranges),				\
		.enable_reg = MT6369_RG_BUCK_##vreg##_EN_ADDR,			\
		.enable_mask = BIT(MT6369_RG_BUCK_##vreg##_EN_SHIFT),		\
		.vsel_reg = MT6369_RG_BUCK_##vreg##_VOSEL_ADDR,			\
		.vsel_mask = MT6369_RG_BUCK_##vreg##_VOSEL_MASK,		\
		.of_map_mode = mt6369_map_mode,					\
	},									\
	.lp_mode_reg = MT6369_RG_BUCK_##vreg##_LP_ADDR,				\
	.lp_mode_mask = BIT(MT6369_RG_BUCK_##vreg##_LP_SHIFT),			\
	.modeset_reg = mode_reg,						\
	.modeset_mask = BIT(mode_bit),						\
}

#define MT6369_LDO_LINEAR(match, vreg, min, max, step, ranges)			\
[MT6369_ID_##vreg] = {								\
	.desc = {								\
		.name = match,							\
		.of_match = match,						\
		.ops = &mt6369_ldo_linear_ops,					\
		.type = REGULATOR_VOLTAGE,					\
		.id = MT6369_ID_##vreg,						\
		.owner = THIS_MODULE,						\
		.n_voltages = ((max) - (min)) / (step) + 1,			\
		.linear_ranges = ranges,					\
		.n_linear_ranges = ARRAY_SIZE(ranges),				\
		.enable_reg = MT6369_RG_LDO_##vreg##_EN_ADDR,			\
		.enable_mask = BIT(MT6369_RG_LDO_##vreg##_EN_SHIFT),		\
		.vsel_reg = MT6369_RG_LDO_##vreg##_VOSEL_ADDR,			\
		.vsel_mask = MT6369_RG_LDO_##vreg##_VOSEL_MASK,			\
		.of_map_mode = mt6369_map_mode,					\
	},									\
	.lp_mode_reg = MT6369_RG_LDO_##vreg##_LP_ADDR,				\
	.lp_mode_mask = BIT(MT6369_RG_LDO_##vreg##_LP_SHIFT),			\
}

#define MT6369_LDO(match, vreg, table)						\
[MT6369_ID_##vreg] = {								\
	.desc = {								\
		.name = match,							\
		.of_match = match,						\
		.ops = &mt6369_ldo_table_ops,					\
		.type = REGULATOR_VOLTAGE,					\
		.id = MT6369_ID_##vreg,						\
		.owner = THIS_MODULE,						\
		.n_voltages = ARRAY_SIZE(table),				\
		.volt_table = table,						\
		.enable_reg = MT6369_RG_LDO_##vreg##_EN_ADDR,			\
		.enable_mask = BIT(MT6369_RG_LDO_##vreg##_EN_SHIFT),		\
		.vsel_reg = MT6369_RG_##vreg##_VOSEL_ADDR,			\
		.vsel_mask = MT6369_RG_##vreg##_VOSEL_MASK,			\
		.of_map_mode = mt6369_map_mode,					\
	},									\
	.lp_mode_reg = MT6369_RG_LDO_##vreg##_LP_ADDR,				\
	.lp_mode_mask = BIT(MT6369_RG_LDO_##vreg##_LP_SHIFT),			\
}

static const struct linear_range mt6369_vbuck1_range[] = {
	REGULATOR_LINEAR_RANGE(0, 0, 191, 6250),
};

static const struct linear_range mt6369_vpa_range[] = {
	REGULATOR_LINEAR_RANGE(500000, 0, 62, 50000),
};

static const struct linear_range mt6369_ldo_range[] = {
	REGULATOR_LINEAR_RANGE(400000, 0, 127, 6250),
};

static const unsigned int mt6369_ldo_table1[] = {
	1800000, 1900000, 2000000, 2100000, 2200000, 2300000, 2400000, 2500000,
	2600000, 2700000, 2800000, 2900000, 3000000, 3100000, 3200000, 3300000,
};

static const unsigned int mt6369_ldo_table2[] = {
	1200000, 1300000, 1500000, 1700000, 1800000, 2000000, 2500000, 2600000,
	2700000, 2800000, 2900000, 3000000, 3100000, 3300000, 3400000, 3500000,
};

static const unsigned int mt6369_ldo_table3[] = {
	600000, 700000, 800000, 900000, 1000000, 1100000, 1200000, 1300000,
	1400000, 1500000, 1600000, 1700000, 1800000, 1900000, 2000000, 2100000,
};

static unsigned int mt6369_map_mode(unsigned int mode)
{
	switch (mode) {
	case MT6369_REGULATOR_MODE_NORMAL:
		return REGULATOR_MODE_NORMAL;
	case MT6369_REGULATOR_MODE_FCCM:
		return REGULATOR_MODE_FAST;
	case MT6369_REGULATOR_MODE_LP:
		return REGULATOR_MODE_IDLE;
	default:
		return REGULATOR_MODE_INVALID;
	}
}

static int mt6369_buck_enable(struct regulator_dev *rdev)
{
	return regmap_write(rdev->regmap, rdev->desc->enable_reg + MT6369_SET_OFFSET,
			    rdev->desc->enable_mask);
}

static int mt6369_buck_disable(struct regulator_dev *rdev)
{
	return regmap_write(rdev->regmap, rdev->desc->enable_reg + MT6369_CLR_OFFSET,
			    rdev->desc->enable_mask);
}

static unsigned int mt6369_regulator_get_mode(struct regulator_dev *rdev)
{
	struct mt6369_regulator_info *info = rdev_get_drvdata(rdev);
	unsigned int val;
	int ret;

	if (info->modeset_reg) {
		ret = regmap_read(rdev->regmap, info->modeset_reg, &val);
		if (ret)
			return REGULATOR_MODE_INVALID;
		if (val & info->modeset_mask)
			return REGULATOR_MODE_FAST;
	}

	ret = regmap_read(rdev->regmap, info->lp_mode_reg, &val);
	if (ret)
		return REGULATOR_MODE_INVALID;

	return val & info->lp_mode_mask ? REGULATOR_MODE_IDLE : REGULATOR_MODE_NORMAL;
}

/* the buck mode registers are behind a key */
static int mt6369_buck_set_fccm(struct regulator_dev *rdev, bool on)
{
	struct mt6369_regulator_info *info = rdev_get_drvdata(rdev);
	u8 key[2] = { MT6369_BUCK_TOP_UNLOCK_VALUE & 0xff, MT6369_BUCK_TOP_UNLOCK_VALUE >> 8 };
	u8 lock[2] = { 0, 0 };
	int ret, ret2;

	ret = regmap_bulk_write(rdev->regmap, MT6369_BUCK_TOP_KEY_PROT_LO, key, 2);
	if (ret)
		return ret;

	ret = regmap_update_bits(rdev->regmap, info->modeset_reg, info->modeset_mask,
				 on ? info->modeset_mask : 0);

	ret2 = regmap_bulk_write(rdev->regmap, MT6369_BUCK_TOP_KEY_PROT_LO, lock, 2);

	return ret ?: ret2;
}

static int mt6369_regulator_set_mode(struct regulator_dev *rdev, unsigned int mode)
{
	struct mt6369_regulator_info *info = rdev_get_drvdata(rdev);
	unsigned int cur = mt6369_regulator_get_mode(rdev);
	int ret;

	switch (mode) {
	case REGULATOR_MODE_FAST:
		if (!info->modeset_reg)
			return -EINVAL;
		return mt6369_buck_set_fccm(rdev, true);
	case REGULATOR_MODE_NORMAL:
		if (cur == REGULATOR_MODE_FAST)
			return mt6369_buck_set_fccm(rdev, false);
		if (cur != REGULATOR_MODE_IDLE)
			return 0;
		ret = regmap_update_bits(rdev->regmap, info->lp_mode_reg, info->lp_mode_mask, 0);
		udelay(100);
		return ret;
	case REGULATOR_MODE_IDLE:
		return regmap_update_bits(rdev->regmap, info->lp_mode_reg, info->lp_mode_mask,
					  info->lp_mode_mask);
	default:
		return -EINVAL;
	}
}

static const struct regulator_ops mt6369_buck_ops = {
	.list_voltage = regulator_list_voltage_linear_range,
	.map_voltage = regulator_map_voltage_linear_range,
	.set_voltage_sel = regulator_set_voltage_sel_regmap,
	.get_voltage_sel = regulator_get_voltage_sel_regmap,
	.set_voltage_time_sel = regulator_set_voltage_time_sel,
	.enable = mt6369_buck_enable,
	.disable = mt6369_buck_disable,
	.is_enabled = regulator_is_enabled_regmap,
	.set_mode = mt6369_regulator_set_mode,
	.get_mode = mt6369_regulator_get_mode,
};

static const struct regulator_ops mt6369_ldo_linear_ops = {
	.list_voltage = regulator_list_voltage_linear_range,
	.map_voltage = regulator_map_voltage_linear_range,
	.set_voltage_sel = regulator_set_voltage_sel_regmap,
	.get_voltage_sel = regulator_get_voltage_sel_regmap,
	.set_voltage_time_sel = regulator_set_voltage_time_sel,
	.enable = regulator_enable_regmap,
	.disable = regulator_disable_regmap,
	.is_enabled = regulator_is_enabled_regmap,
	.set_mode = mt6369_regulator_set_mode,
	.get_mode = mt6369_regulator_get_mode,
};

static const struct regulator_ops mt6369_ldo_table_ops = {
	.list_voltage = regulator_list_voltage_table,
	.map_voltage = regulator_map_voltage_iterate,
	.set_voltage_sel = regulator_set_voltage_sel_regmap,
	.get_voltage_sel = regulator_get_voltage_sel_regmap,
	.set_voltage_time_sel = regulator_set_voltage_time_sel,
	.enable = regulator_enable_regmap,
	.disable = regulator_disable_regmap,
	.is_enabled = regulator_is_enabled_regmap,
	.set_mode = mt6369_regulator_set_mode,
	.get_mode = mt6369_regulator_get_mode,
};

static const struct mt6369_regulator_info mt6369_regulators[] = {
	MT6369_BUCK("vbuck1", VBUCK1, 0, 1193750, 6250, mt6369_vbuck1_range,
		    MT6369_RG_VBUCK1_FCCM_ADDR, MT6369_RG_VBUCK1_FCCM_SHIFT),
	MT6369_BUCK("vpa", VPA, 500000, 3600000, 50000, mt6369_vpa_range,
		    MT6369_RG_VPA_MODESET_ADDR, MT6369_RG_VPA_MODESET_SHIFT),
	MT6369_LDO_LINEAR("vsram-core", VSRAM_CORE, 400000, 1193750, 6250, mt6369_ldo_range),
	MT6369_LDO_LINEAR("vdigrf", VDIGRF, 400000, 1193750, 6250, mt6369_ldo_range),
	MT6369_LDO("vaux18", VAUX18, mt6369_ldo_table1),
	MT6369_LDO("vusb", VUSB, mt6369_ldo_table2),
	MT6369_LDO("vibr", VIBR, mt6369_ldo_table2),
	MT6369_LDO("vio28", VIO28, mt6369_ldo_table2),
	MT6369_LDO("vfp", VFP, mt6369_ldo_table2),
	MT6369_LDO("vtp", VTP, mt6369_ldo_table2),
	MT6369_LDO("vmch", VMCH, mt6369_ldo_table2),
	MT6369_LDO("vmc", VMC, mt6369_ldo_table2),
	MT6369_LDO("vcn33-1", VCN33_1, mt6369_ldo_table2),
	MT6369_LDO("vcn33-2", VCN33_2, mt6369_ldo_table2),
	MT6369_LDO("vaud28", VAUD28, mt6369_ldo_table1),
	MT6369_LDO("vant18", VANT18, mt6369_ldo_table3),
	MT6369_LDO("vefuse", VEFUSE, mt6369_ldo_table2),
};

static int mt6369_regulator_probe(struct platform_device *pdev)
{
	struct regulator_config config = {};
	struct device *dev = &pdev->dev;
	struct regulator_dev *rdev;
	unsigned int i;

	config.dev = dev;
	config.regmap = dev_get_regmap(dev->parent, NULL);
	if (!config.regmap)
		return dev_err_probe(dev, -ENODEV, "no register map from the PMIC core\n");

	for (i = 0; i < ARRAY_SIZE(mt6369_regulators); i++) {
		config.driver_data = (void *)&mt6369_regulators[i];
		rdev = devm_regulator_register(dev, &mt6369_regulators[i].desc, &config);
		if (IS_ERR(rdev))
			return dev_err_probe(dev, PTR_ERR(rdev), "cannot register %s\n",
					     mt6369_regulators[i].desc.name);
	}

	return 0;
}

static const struct of_device_id mt6369_regulator_of_match[] = {
	{ .compatible = "mediatek,mt6369-regulator" },
	{ }
};
MODULE_DEVICE_TABLE(of, mt6369_regulator_of_match);

static struct platform_driver mt6369_regulator_driver = {
	.driver = {
		.name = "mt6369-regulator",
		.probe_type = PROBE_PREFER_ASYNCHRONOUS,
		.of_match_table = mt6369_regulator_of_match,
	},
	.probe = mt6369_regulator_probe,
};
module_platform_driver(mt6369_regulator_driver);

MODULE_DESCRIPTION("MediaTek MT6369 PMIC regulator driver");
MODULE_LICENSE("GPL");
