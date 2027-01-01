// SPDX-License-Identifier: GPL-2.0-only
/*
 * MediaTek MT6363 and MT6369 SPMI PMICs: the core reads the chip ID, provides the PMIC's
 * interrupt controller and creates the function devices (regulators) from the device tree.
 * The interrupt tables come from the MediaTek vendor driver (mtk-spmi-pmic.c).
 *
 * The interrupts of all groups are summed up in one top status register; the PMIC signals
 * them to the SoC through the SPMI controller, given as the PMIC node's "interrupts". Without
 * that the interrupt controller still maps and masks the interrupts, but none is delivered.
 */

#include <linux/bits.h>
#include <linux/interrupt.h>
#include <linux/irq.h>
#include <linux/irqdomain.h>
#include <linux/module.h>
#include <linux/mutex.h>
#include <linux/of.h>
#include <linux/of_irq.h>
#include <linux/of_platform.h>
#include <linux/regmap.h>
#include <linux/spmi.h>

#define MTK_SPMI_PMIC_SWCID		0x0b
#define MTK_SPMI_PMIC_RCS_INT_DONE	0x41b

/* each group has its enable registers 3 apart (set/clear in between), status 1 apart */
#define MTK_SPMI_PMIC_EN_STRIDE		3
#define MTK_SPMI_PMIC_STA_STRIDE	1

struct mtk_spmi_pmic_irq_group {
	u8 hwirq_base;
	u8 num_regs;
	u16 en_reg;
	u16 sta_reg;
	u8 top_bit;
};

struct mtk_spmi_pmic_data {
	const struct mtk_spmi_pmic_irq_group *groups;
	unsigned int num_groups;
	unsigned int num_irqs;
	u16 top_status_reg;
};

struct mtk_spmi_pmic {
	struct device *dev;
	struct spmi_device *sdev;
	struct regmap *regmap;
	const struct mtk_spmi_pmic_data *data;
	struct irq_domain *domain;
	struct mutex irq_lock;
	unsigned long *irq_enable;
	unsigned long *irq_cache;
};

static const struct mtk_spmi_pmic_irq_group mt6363_irq_groups[] = {
	{ .hwirq_base = 0,  .num_regs = 2, .en_reg = 0x1411, .sta_reg = 0x141d, .top_bit = 0 }, /* BUCK */
	{ .hwirq_base = 16, .num_regs = 4, .en_reg = 0x1b11, .sta_reg = 0x1b29, .top_bit = 1 }, /* LDO */
	{ .hwirq_base = 48, .num_regs = 2, .en_reg = 0x090f, .sta_reg = 0x091b, .top_bit = 2 }, /* PSC */
	{ .hwirq_base = 64, .num_regs = 2, .en_reg = 0x0037, .sta_reg = 0x0043, .top_bit = 3 }, /* MISC */
	{ .hwirq_base = 80, .num_regs = 2, .en_reg = 0x0f92, .sta_reg = 0x0f9e, .top_bit = 4 }, /* HK */
	{ .hwirq_base = 88, .num_regs = 3, .en_reg = 0x0c24, .sta_reg = 0x0c36, .top_bit = 6 }, /* BM */
};

static const struct mtk_spmi_pmic_data mt6363_data = {
	.groups = mt6363_irq_groups,
	.num_groups = ARRAY_SIZE(mt6363_irq_groups),
	.num_irqs = 108,
	.top_status_reg = 0x4e,
};

static const struct mtk_spmi_pmic_irq_group mt6369_irq_groups[] = {
	{ .hwirq_base = 0,  .num_regs = 1, .en_reg = 0x1411, .sta_reg = 0x1417, .top_bit = 0 }, /* BUCK */
	{ .hwirq_base = 8,  .num_regs = 3, .en_reg = 0x1b10, .sta_reg = 0x1b22, .top_bit = 1 }, /* LDO */
	{ .hwirq_base = 32, .num_regs = 2, .en_reg = 0x003a, .sta_reg = 0x0046, .top_bit = 3 }, /* MISC */
	{ .hwirq_base = 48, .num_regs = 1, .en_reg = 0x0f92, .sta_reg = 0x0f9e, .top_bit = 4 }, /* HK */
	{ .hwirq_base = 56, .num_regs = 1, .en_reg = 0x231d, .sta_reg = 0x2323, .top_bit = 7 }, /* AUD */
};

static const struct mtk_spmi_pmic_data mt6369_data = {
	.groups = mt6369_irq_groups,
	.num_groups = ARRAY_SIZE(mt6369_irq_groups),
	.num_irqs = 60,
	.top_status_reg = 0x51,
};

static const struct mtk_spmi_pmic_irq_group *
mtk_spmi_pmic_irq_group(const struct mtk_spmi_pmic_data *data, unsigned int hwirq)
{
	unsigned int i = data->num_groups;

	while (--i && hwirq < data->groups[i].hwirq_base)
		;
	return &data->groups[i];
}

static void mtk_spmi_pmic_irq_enable(struct irq_data *d)
{
	struct mtk_spmi_pmic *pmic = irq_data_get_irq_chip_data(d);

	__set_bit(irqd_to_hwirq(d), pmic->irq_enable);
}

static void mtk_spmi_pmic_irq_disable(struct irq_data *d)
{
	struct mtk_spmi_pmic *pmic = irq_data_get_irq_chip_data(d);

	__clear_bit(irqd_to_hwirq(d), pmic->irq_enable);
}

static void mtk_spmi_pmic_irq_lock(struct irq_data *d)
{
	struct mtk_spmi_pmic *pmic = irq_data_get_irq_chip_data(d);

	mutex_lock(&pmic->irq_lock);
}

/* the enable registers are written here, where sleeping (SPMI) is allowed */
static void mtk_spmi_pmic_irq_sync_unlock(struct irq_data *d)
{
	struct mtk_spmi_pmic *pmic = irq_data_get_irq_chip_data(d);
	const struct mtk_spmi_pmic_irq_group *grp;
	unsigned int hwirq, offset, reg;
	bool on;

	for (hwirq = 0; hwirq < pmic->data->num_irqs; hwirq++) {
		on = test_bit(hwirq, pmic->irq_enable);
		if (on == test_bit(hwirq, pmic->irq_cache))
			continue;
		grp = mtk_spmi_pmic_irq_group(pmic->data, hwirq);
		offset = hwirq - grp->hwirq_base;
		reg = grp->en_reg + offset / BITS_PER_BYTE * MTK_SPMI_PMIC_EN_STRIDE;
		regmap_update_bits(pmic->regmap, reg, BIT(offset % BITS_PER_BYTE),
				   on ? BIT(offset % BITS_PER_BYTE) : 0);
		__assign_bit(hwirq, pmic->irq_cache, on);
	}
	mutex_unlock(&pmic->irq_lock);
}

static const struct irq_chip mtk_spmi_pmic_irq_chip = {
	.name = "mtk-spmi-pmic",
	.flags = IRQCHIP_SKIP_SET_WAKE,
	.irq_enable = mtk_spmi_pmic_irq_enable,
	.irq_disable = mtk_spmi_pmic_irq_disable,
	.irq_bus_lock = mtk_spmi_pmic_irq_lock,
	.irq_bus_sync_unlock = mtk_spmi_pmic_irq_sync_unlock,
};

static void mtk_spmi_pmic_handle_group(struct mtk_spmi_pmic *pmic,
				       const struct mtk_spmi_pmic_irq_group *grp)
{
	unsigned int i, reg, status, virq;
	unsigned long pending;
	int bit;

	for (i = 0; i < grp->num_regs; i++) {
		reg = grp->sta_reg + i * MTK_SPMI_PMIC_STA_STRIDE;
		if (regmap_read(pmic->regmap, reg, &status) || !status)
			continue;
		pending = status;
		for_each_set_bit(bit, &pending, BITS_PER_BYTE) {
			virq = irq_find_mapping(pmic->domain,
						grp->hwirq_base + i * BITS_PER_BYTE + bit);
			if (virq)
				handle_nested_irq(virq);
		}
		regmap_write(pmic->regmap, reg, status);
	}
}

static irqreturn_t mtk_spmi_pmic_irq_thread(int irq, void *dev_id)
{
	struct mtk_spmi_pmic *pmic = dev_id;
	unsigned int i, top;
	int ret;

	ret = regmap_read(pmic->regmap, pmic->data->top_status_reg, &top);
	if (ret)
		return IRQ_NONE;

	for (i = 0; i < pmic->data->num_groups; i++)
		if (top & BIT(pmic->data->groups[i].top_bit))
			mtk_spmi_pmic_handle_group(pmic, &pmic->data->groups[i]);

	/* tell the PMIC that the SPMI request (RCS) has been served */
	regmap_write(pmic->regmap, MTK_SPMI_PMIC_RCS_INT_DONE, 1);

	return IRQ_HANDLED;
}

static int mtk_spmi_pmic_irq_map(struct irq_domain *d, unsigned int virq, irq_hw_number_t hw)
{
	struct mtk_spmi_pmic *pmic = d->host_data;

	irq_set_chip_data(virq, pmic);
	irq_set_chip_and_handler(virq, &mtk_spmi_pmic_irq_chip, handle_level_irq);
	irq_set_nested_thread(virq, 1);
	irq_set_noprobe(virq);

	return 0;
}

/* three cells as for the SPMI controller: SPMI slave ID, PMIC interrupt, trigger type */
static int mtk_spmi_pmic_irq_xlate(struct irq_domain *d, struct device_node *node,
				   const u32 *intspec, unsigned int intsize,
				   unsigned long *out_hwirq, unsigned int *out_type)
{
	struct mtk_spmi_pmic *pmic = d->host_data;

	if (intsize != 3 || intspec[0] != pmic->sdev->usid ||
	    intspec[1] >= pmic->data->num_irqs)
		return -EINVAL;

	*out_hwirq = intspec[1];
	*out_type = intspec[2] & IRQ_TYPE_SENSE_MASK;

	return 0;
}

static const struct irq_domain_ops mtk_spmi_pmic_irq_domain_ops = {
	.map = mtk_spmi_pmic_irq_map,
	.xlate = mtk_spmi_pmic_irq_xlate,
};

static void mtk_spmi_pmic_irq_domain_remove(void *data)
{
	irq_domain_remove(data);
}

static int mtk_spmi_pmic_irq_init(struct mtk_spmi_pmic *pmic)
{
	const struct mtk_spmi_pmic_data *data = pmic->data;
	struct device *dev = pmic->dev;
	unsigned int i, j, pending;
	int irq, ret;

	ret = devm_mutex_init(dev, &pmic->irq_lock);
	if (ret)
		return ret;

	pmic->irq_enable = devm_bitmap_zalloc(dev, data->num_irqs, GFP_KERNEL);
	pmic->irq_cache = devm_bitmap_zalloc(dev, data->num_irqs, GFP_KERNEL);
	if (!pmic->irq_enable || !pmic->irq_cache)
		return -ENOMEM;

	/* start with all interrupts masked and nothing pending */
	for (i = 0; i < data->num_groups; i++) {
		for (j = 0; j < data->groups[i].num_regs; j++) {
			regmap_write(pmic->regmap, data->groups[i].en_reg +
				     j * MTK_SPMI_PMIC_EN_STRIDE, 0);
			regmap_write(pmic->regmap, data->groups[i].sta_reg +
				     j * MTK_SPMI_PMIC_STA_STRIDE, 0xff);
		}
	}
	regmap_write(pmic->regmap, MTK_SPMI_PMIC_RCS_INT_DONE, 1);

	pmic->domain = irq_domain_create_linear(dev_fwnode(dev), data->num_irqs,
						&mtk_spmi_pmic_irq_domain_ops, pmic);
	if (!pmic->domain)
		return -ENOMEM;

	ret = devm_add_action_or_reset(dev, mtk_spmi_pmic_irq_domain_remove, pmic->domain);
	if (ret)
		return ret;

	irq = of_irq_get(dev->of_node, 0);
	if (irq == -EPROBE_DEFER)
		return irq;
	if (irq <= 0) {
		dev_info(dev, "no interrupt from the SPMI controller, PMIC interrupts not delivered\n");
		return 0;
	}

	ret = devm_request_threaded_irq(dev, irq, NULL, mtk_spmi_pmic_irq_thread,
					IRQF_ONESHOT, dev_name(dev), pmic);
	if (ret)
		return ret;

	/*
	 * The PMIC sends no further request until the last one is acknowledged. One sent after
	 * the acknowledgment above, but before the handler was there, is lost, and no interrupt
	 * (the power key's, for one) would ever come: acknowledge it now.
	 */
	if (!regmap_read(pmic->regmap, MTK_SPMI_PMIC_RCS_INT_DONE, &pending) && pending) {
		dev_info(dev, "acknowledging an interrupt request from before the handler\n");
		regmap_write(pmic->regmap, MTK_SPMI_PMIC_RCS_INT_DONE, 1);
	}

	return 0;
}

static const struct regmap_config mtk_spmi_pmic_regmap_config = {
	.reg_bits = 16,
	.val_bits = 8,
	.max_register = 0xffff,
	.fast_io = true,
};

static int mtk_spmi_pmic_probe(struct spmi_device *sdev)
{
	struct device *dev = &sdev->dev;
	struct mtk_spmi_pmic *pmic;
	unsigned int id;
	int ret;

	pmic = devm_kzalloc(dev, sizeof(*pmic), GFP_KERNEL);
	if (!pmic)
		return -ENOMEM;

	pmic->dev = dev;
	pmic->sdev = sdev;
	pmic->data = of_device_get_match_data(dev);
	if (!pmic->data)
		return -ENODEV;

	pmic->regmap = devm_regmap_init_spmi_ext(sdev, &mtk_spmi_pmic_regmap_config);
	if (IS_ERR(pmic->regmap))
		return PTR_ERR(pmic->regmap);

	ret = regmap_read(pmic->regmap, MTK_SPMI_PMIC_SWCID, &id);
	if (ret)
		return dev_err_probe(dev, ret, "cannot read the chip ID\n");
	if (!id)
		return dev_err_probe(dev, -ENODEV, "no PMIC at slave ID %u\n", sdev->usid);

	ret = mtk_spmi_pmic_irq_init(pmic);
	if (ret)
		return dev_err_probe(dev, ret, "cannot set up the interrupts\n");

	dev_dbg(dev, "chip ID 0x%02x\n", id);

	return devm_of_platform_populate(dev);
}

static const struct of_device_id mtk_spmi_pmic_of_match[] = {
	{ .compatible = "mediatek,mt6363", .data = &mt6363_data },
	{ .compatible = "mediatek,mt6369", .data = &mt6369_data },
	{ }
};
MODULE_DEVICE_TABLE(of, mtk_spmi_pmic_of_match);

static struct spmi_driver mtk_spmi_pmic_driver = {
	.probe = mtk_spmi_pmic_probe,
	.driver = {
		.name = "mtk-spmi-pmic",
		.of_match_table = mtk_spmi_pmic_of_match,
	},
};
module_spmi_driver(mtk_spmi_pmic_driver);

MODULE_DESCRIPTION("MediaTek MT6363/MT6369 SPMI PMIC core driver");
MODULE_LICENSE("GPL");
