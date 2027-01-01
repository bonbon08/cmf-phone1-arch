/* SPDX-License-Identifier: (GPL-2.0-only OR BSD-2-Clause) */
#ifndef _DT_BINDINGS_MEMORY_MEDIATEK_MT6878_MEMORY_PORT_H_
#define _DT_BINDINGS_MEMORY_MEDIATEK_MT6878_MEMORY_PORT_H_

#include <dt-bindings/memory/mtk-memory-port.h>

/*
 * The hardware numbers of the larbs have gaps and go beyond MTK_LARB_NR_MAX, so they are
 * renumbered here. Only the larbs of the display and of the command engines so far.
 */
#define SMI_L0_ID		0
#define SMI_L1_ID		1
/* hardware larb 41: the command engines (GCE), which have no SMI larb of their own */
#define SMI_L41_ID		21

/* larb 0 */
#define M4U_L0_P0_DISP_POSTMASK0	MTK_M4U_ID(SMI_L0_ID, 0)
#define M4U_L0_P1_DISP_OVL0_2L_HDR	MTK_M4U_ID(SMI_L0_ID, 1)
#define M4U_L0_P2_DISP_OVL0_2L_RDMA0	MTK_M4U_ID(SMI_L0_ID, 2)
#define M4U_L0_P3_DISP_OVL2_2L_HDR	MTK_M4U_ID(SMI_L0_ID, 3)
#define M4U_L0_P4_DISP_OVL2_2L_RDMA0	MTK_M4U_ID(SMI_L0_ID, 4)
#define M4U_L0_P5_DISP_UFBC_WDMA0	MTK_M4U_ID(SMI_L0_ID, 5)
#define M4U_L0_P6_DISP_FAKE0		MTK_M4U_ID(SMI_L0_ID, 6)

/* larb 1 */
#define M4U_L1_P0_DISP_OVL1_2L_HDR	MTK_M4U_ID(SMI_L1_ID, 0)
#define M4U_L1_P1_DISP_OVL1_2L_RDMA0	MTK_M4U_ID(SMI_L1_ID, 1)
#define M4U_L1_P2_DISP_OVL3_2L_HDR	MTK_M4U_ID(SMI_L1_ID, 2)
#define M4U_L1_P3_DISP_OVL3_2L_RDMA0	MTK_M4U_ID(SMI_L1_ID, 3)
#define M4U_L1_P4_DISP_WDMA1		MTK_M4U_ID(SMI_L1_ID, 4)
#define M4U_L1_P5_DISP_FAKE1		MTK_M4U_ID(SMI_L1_ID, 5)

/* command engines */
#define M4U_L41_P0_GCE_D		MTK_M4U_ID(SMI_L41_ID, 0)
#define M4U_L41_P1_GCE_M		MTK_M4U_ID(SMI_L41_ID, 1)

#endif
