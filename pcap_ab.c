/**
 * @project   AURA-1 / AURA-2 / SONET
 * @brief     [Main program]
 *
 * @author    aabcompass
 */
#include "xparameters.h"
#include "xdevcfg.h"

#define DCFG_DEVICE_ID		XPAR_XDCFG_0_DEVICE_ID

XDcfg *DcfgInstPtr;
static XDcfg DcfgInstance;

#define FSBL_XDCFG_IXR_ERROR_FLAGS_MASK		(XDCFG_IXR_AXI_WERR_MASK | \
						XDCFG_IXR_AXI_RTO_MASK |  \
						XDCFG_IXR_AXI_RERR_MASK | \
						XDCFG_IXR_RX_FIFO_OV_MASK | \
						XDCFG_IXR_DMA_CMD_ERR_MASK |\
						XDCFG_IXR_DMA_Q_OV_MASK |   \
						XDCFG_IXR_P2D_LEN_ERR_MASK |\
						XDCFG_IXR_PCFG_HMAC_ERR_MASK)

int InitPcap(void)
{
	XDcfg_Config *ConfigPtr;
	int Status = XST_SUCCESS;
	DcfgInstPtr = &DcfgInstance;

	/*
	 * Initialize the Device Configuration Interface driver.
	 */
	ConfigPtr = XDcfg_LookupConfig(DCFG_DEVICE_ID);

	Status = XDcfg_CfgInitialize(DcfgInstPtr, ConfigPtr,
					ConfigPtr->BaseAddr);
	if (Status != XST_SUCCESS) {
		xil_printf("XDcfg_CfgInitialize failed \n\r");
		return XST_FAILURE;
	}

	return XST_SUCCESS;
}

//int XDcfgPollDone(u32 MaskValue, u32 MaxCount)
//{
//	int Count = MaxCount;
//	u32 IntrStsReg = 0;
//
//	/*
//	 * poll for the DMA done
//	 */
//	IntrStsReg = XDcfg_IntrGetStatus(DcfgInstPtr);
//	while ((IntrStsReg & MaskValue) !=
//				MaskValue) {
//		IntrStsReg = XDcfg_IntrGetStatus(DcfgInstPtr);
//		xil_printf("0x%08x\n\r", IntrStsReg);
//		Count -=1;
//
//		if (IntrStsReg & FSBL_XDCFG_IXR_ERROR_FLAGS_MASK) {
//			xil_printf("FATAL errors in PCAP %lx\r\n",
//						IntrStsReg);
//
//				return XST_FAILURE;
//		}
//
//	}
//
//	XDcfg_IntrClear(DcfgInstPtr, IntrStsReg & MaskValue);
//
//	return XST_SUCCESS;
//}

u32 IsFPGADone()
{
//	XStatus Status = XDcfgPollDone(XDCFG_IXR_PCFG_DONE_MASK, 200);
//	if (Status != XST_SUCCESS) {
//		xil_printf("PCAP_FPGA_DONE_FAIL\r\n");
//		return XST_FAILURE;
//	}
//	return XST_SUCCESS;
//	u32 IntrStsReg = 0;
//	IntrStsReg = XDcfg_IntrGetStatus(DcfgInstPtr);
	return (XDcfg_IntrGetStatus(DcfgInstPtr) & XDCFG_IXR_PCFG_DONE_MASK);
}
