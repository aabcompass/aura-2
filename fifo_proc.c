/**
 * @project   AURA-1 / AURA-2 / SONET
 * @brief     [Main program]
 *
 * @author    aabcompass
 */
#include "xllfifo.h"
#include "sonet.h"

#define FIFO_RAW_DEV_ID	   	XPAR_AXI_FIFO_0_DEVICE_ID
#define FIFO_INT_DEV_ID	   	XPAR_AXI_FIFO_1_DEVICE_ID

#define WORD_SIZE 4			/* Size of words in bytes */

#define MAX_PACKET_LEN 4

#define NO_OF_PACKETS 64

#define MAX_DATA_BUFFER_SIZE NO_OF_PACKETS*MAX_PACKET_LEN

XLlFifo FifoInstance_raw, FifoInstance_int;

//u32 SourceBuffer[MAX_DATA_BUFFER_SIZE * WORD_SIZE];
//u32 DestinationBuffer[MAX_DATA_BUFFER_SIZE * WORD_SIZE];


int XLlFifoInit(XLlFifo* pFifoInstance, int dev_id)
{
	XLlFifo_Config *Config;
	int Status;
	int i;
	int Error;
	Status = XST_SUCCESS;

	XLlFifo* InstancePtr = pFifoInstance;//&FifoInstance;

	/* Initialize the Device Configuration Interface driver */
	Config = XLlFfio_LookupConfig(/*FIFO_DEV_ID*/dev_id);
	if (!Config) {
		xil_printf("No config found for %d\r\n", dev_id);
		return XST_FAILURE;
	}

	/*
	 * This is where the virtual address would be used, this example
	 * uses physical address.
	 */
	Status = XLlFifo_CfgInitialize(InstancePtr, Config, Config->BaseAddress);
	if (Status != XST_SUCCESS) {
		xil_printf("Initialization failed\n\r");
		return Status;
	}

	/* Check for the Reset value */
	Status = XLlFifo_Status(InstancePtr);
	XLlFifo_IntClear(InstancePtr,0xffffffff);
	Status = XLlFifo_Status(InstancePtr);
	if(Status != 0x0) {
		xil_printf("\n ERROR : Reset value of ISR0 : 0x%x\t"
			    "Expected : 0x0\n\r",
			    XLlFifo_Status(InstancePtr));
		return XST_FAILURE;
	}
	return XST_SUCCESS;
}

int XLlFifosInit()
{
	XStatus Status;
	Status = XLlFifoInit(&FifoInstance_raw, FIFO_RAW_DEV_ID);
	if(Status != XST_SUCCESS) return XST_FAILURE;
	Status = XLlFifoInit(&FifoInstance_int, FIFO_INT_DEV_ID);
	if(Status != XST_SUCCESS) return XST_FAILURE;
	return XST_SUCCESS;
}

int Receive(u32* DestinationAddr, int channel_num) //channel_num: 0 - raw, 1 - integrating
{

	int i,j=0;
	int Status;
	u32 RxWord;
	static u32 ReceiveLength;
	XLlFifo* InstancePtr;

	if(channel_num == CHANNEL_RAW)
		InstancePtr = &FifoInstance_raw;
	else if(channel_num == CHANNEL_INT)
		InstancePtr = &FifoInstance_int;

	xil_printf("Receiving from channel %d...", channel_num);

	while(XLlFifo_iRxOccupancy(InstancePtr)) {
		/* Read Receive Length */
		print("XLlFifo_iRxGetLen...\n\r");
		ReceiveLength = (XLlFifo_iRxGetLen(InstancePtr))/WORD_SIZE;
		xil_printf("ReceiveLength=%d\n\r", ReceiveLength);
		print(".");

		for (i=0; i < ReceiveLength; i++) {
			RxWord = XLlFifo_RxGetWord(InstancePtr);
			*(DestinationAddr+(j++)) = RxWord;
		}
	}

	Status = XLlFifo_IsRxDone(InstancePtr);
	if(Status != TRUE){
		xil_printf("Failing in receive complete ... \r\n");
		return XST_FAILURE;
	}

	return XST_SUCCESS;
}

int ReceiveSpecifiedAmount(u32* DestinationAddr, int channel_num, int n_frames) //channel_num: 0 - raw, 1 - integrating
{

	int i,j=0, n_received=0;
	int Status;
	u32 RxWord;
	static u32 ReceiveLength;
	XLlFifo* InstancePtr;

	if(channel_num == CHANNEL_RAW)
		InstancePtr = &FifoInstance_raw;
	else if(channel_num == CHANNEL_INT)
		InstancePtr = &FifoInstance_int;

	print("Receiving");

	while(XLlFifo_iRxOccupancy(InstancePtr)) {
		/* Read Receive Length */
		ReceiveLength = (XLlFifo_iRxGetLen(InstancePtr))/WORD_SIZE;
		xil_printf("ReceiveLength=%d\n\r", ReceiveLength);
		print(".");

		for (i=0; i < ReceiveLength; i++) {
			RxWord = XLlFifo_RxGetWord(InstancePtr);
			*(DestinationAddr+(j++)) = RxWord;
		}
		n_received++;
		if(n_received >= n_frames)
			break;
	}

	Status = XLlFifo_IsRxDone(InstancePtr);
	if(Status != TRUE){
		xil_printf("Failing in receive complete ... \r\n");
		return XST_FAILURE;
	}

	return XST_SUCCESS;
}

int GetOccupancy(int channel_num);

int GetOccupancy(int channel_num)
{
	XLlFifo* InstancePtr;

	if(channel_num == CHANNEL_RAW)
		InstancePtr = &FifoInstance_raw;
	else if(channel_num == CHANNEL_INT)
		InstancePtr = &FifoInstance_int;
	return XLlFifo_iRxOccupancy(InstancePtr);
}
