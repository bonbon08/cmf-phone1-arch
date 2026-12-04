/* SPDX-License-Identifier: (GPL-2.0-only OR BSD-2-Clause) */
/*
 * Channels of the MT6375 charger ADC, for io-channels of its consumers.
 * The numbers are the chip's one-shot channel selectors (as in the vendor driver).
 */

#ifndef _DT_BINDINGS_IIO_ADC_MEDIATEK_MT6375_ADC_H
#define _DT_BINDINGS_IIO_ADC_MEDIATEK_MT6375_ADC_H

#define MT6375_ADC_VBATMON	0
#define MT6375_ADC_CHGVIN	1
#define MT6375_ADC_USBDP	2
#define MT6375_ADC_VSYS		3
#define MT6375_ADC_VBAT		4
#define MT6375_ADC_IBUS		5
#define MT6375_ADC_IBAT		6
#define MT6375_ADC_USBDM	7
#define MT6375_ADC_TEMPJC	8
#define MT6375_ADC_VREFTS	9
#define MT6375_ADC_TS		10
#define MT6375_ADC_PDVBUS	11
#define MT6375_ADC_CC1		12
#define MT6375_ADC_CC2		13
#define MT6375_ADC_SBU1		14
#define MT6375_ADC_SBU2		15
#define MT6375_ADC_MAX		16

#endif
