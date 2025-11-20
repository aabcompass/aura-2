#ifndef AXI_AURA_DATA_PROVIDER_H
#define AXI_AURA_DATA_PROVIDER_H

#include  "xil_types.h"
#include  "xil_io.h"
#include "xparameters.h"

#define REGW_CONT_MODE			0
#define REGW_COMMANDS			1
#define REGW_SET_GEN_MODE		2
#define REGW_GTU_LEN_IN_CLK		3
#define REGW_FRAMES_CNT			4
#define REGW_SET_CAP_SW_PHASE	5
#define REGW_AXIS_OUTPUTS_EN	6
#define REGW_SYNC_LEN_IN_CLK	7
#define REGW_SYNC_THR			8
#define REGW_PELTIER_CTRL		9
#define REGR_GET_STATUS			12
#define REGR_GET_PELTIER_TIMER	13
#define REGR_GET_BITSTREAM_VER	31

#define DATA_PROVIDER_BIT_START		0
#define DATA_PROVIDER_BIT_STOP		1

#define DATA_PROVIDER_PORT_RAW		0
#define DATA_PROVIDER_PORT_INTEGR	1

//REGW_PELTIER_CTRL
#define BIT_PELTIER_CTRL_DIRECT		0
#define BIT_PELTIER_CTRL_IS_DIR		1
#define BIT_PELTIER_CTRL_START		2
#define BITS_PELTIER_SET_TIMER		16

#define AuraDataProviderStart() {\
		Xil_Out32((XPAR_AURA_PROVIDER_0_BASEADDR) + (u32)(REGW_COMMANDS<<2), (u32)(1<<DATA_PROVIDER_BIT_START)); \
		Xil_Out32((XPAR_AURA_PROVIDER_0_BASEADDR) + (u32)(REGW_COMMANDS<<2), (u32)(0)); \
		}

#define AuraDataProviderStop() {\
		Xil_Out32((XPAR_AURA_PROVIDER_0_BASEADDR) + (u32)(REGW_COMMANDS<<2), (u32)(1<<DATA_PROVIDER_BIT_STOP)); \
		Xil_Out32((XPAR_AURA_PROVIDER_0_BASEADDR) + (u32)(REGW_COMMANDS<<2), (u32)(0)); \
		}

#define AuraDataProviderSetContMode(Data) \
		Xil_Out32((XPAR_AURA_PROVIDER_0_BASEADDR) + (u32)(REGW_CONT_MODE), (u32)(Data))


#define AuraDataProviderSetGenMode(Data) \
		Xil_Out32((XPAR_AURA_PROVIDER_0_BASEADDR) + (u32)(REGW_SET_GEN_MODE<<2), (u32)(Data))

#define AuraDataProviderSetGTULenInCLK(Data) \
		Xil_Out32((XPAR_AURA_PROVIDER_0_BASEADDR) + (u32)(REGW_GTU_LEN_IN_CLK<<2), (u32)(Data))

#define AuraDataProviderSetSyncInCLK(Data) \
		Xil_Out32((XPAR_AURA_PROVIDER_0_BASEADDR) + (u32)(REGW_SYNC_LEN_IN_CLK<<2), (u32)(Data))

#define AuraDataProviderSetSyncThr(Data) \
		Xil_Out32((XPAR_AURA_PROVIDER_0_BASEADDR) + (u32)(REGW_SYNC_THR<<2), (u32)(Data))

#define AuraDataProviderSetNFrames(Data) \
		Xil_Out32((XPAR_AURA_PROVIDER_0_BASEADDR) + (u32)(REGW_FRAMES_CNT<<2), (u32)(Data))

#define AuraDataProviderSetCAPSWPhase(Data) \
		Xil_Out32((XPAR_AURA_PROVIDER_0_BASEADDR) + (u32)(REGW_SET_CAP_SW_PHASE<<2), (u32)(Data))

#define AuraDataProviderIsReady() \
		(!Xil_In32(XPAR_AURA_PROVIDER_0_BASEADDR + (u32)(REGR_GET_STATUS<<2)))

#define AuraDataProviderEnOutputPorts(Data) \
		Xil_Out32((XPAR_AURA_PROVIDER_0_BASEADDR) + (u32)(REGW_AXIS_OUTPUTS_EN<<2), (u32)(Data))

#define AuraDataProviderEnPerlier(Data) \
		Xil_Out32((XPAR_AURA_PROVIDER_0_BASEADDR) + (u32)(REGW_PELTIER_CTRL<<2), (u32)(Data))

#define AuraDataProviderGetBitStreamVer() \
		Xil_In32(XPAR_AURA_PROVIDER_0_BASEADDR + (u32)(REGR_GET_BITSTREAM_VER<<2))



#endif
