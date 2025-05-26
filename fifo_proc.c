#include "xllfifo.h"

#define FIFO_DEV_ID	   	XPAR_AXI_FIFO_0_DEVICE_ID

#define WORD_SIZE 4			/* Size of words in bytes */

#define MAX_PACKET_LEN 4

#define NO_OF_PACKETS 64

#define MAX_DATA_BUFFER_SIZE NO_OF_PACKETS*MAX_PACKET_LEN

XLlFifo FifoInstance;

//u32 SourceBuffer[MAX_DATA_BUFFER_SIZE * WORD_SIZE];
//u32 DestinationBuffer[MAX_DATA_BUFFER_SIZE * WORD_SIZE];


int XLlFifoInit()
{
	XLlFifo_Config *Config;
	int Status;
	int i;
	int Error;
	Status = XST_SUCCESS;

	XLlFifo* InstancePtr = &FifoInstance;

	/* Initialize the Device Configuration Interface driver */
	Config = XLlFfio_LookupConfig(FIFO_DEV_ID);
	if (!Config) {
		xil_printf("No config found for %d\r\n", FIFO_DEV_ID);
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

//	/* Transmit the Data Stream */
//	Status = TxSend(InstancePtr, SourceBuffer);
//	if (Status != XST_SUCCESS){
//		xil_printf("Transmission of Data failed\n\r");
//		return XST_FAILURE;
//	}
//
//	/* Receive the Data Stream */
//	Status = RxReceive(InstancePtr, DestinationBuffer);
//	if (Status != XST_SUCCESS){
//		xil_printf("Receiving data failed");
//		return XST_FAILURE;
//	}
//
//	Error = 0;
//
//	/* Compare the data send with the data received */
//	xil_printf(" Comparing data ...\n\r");
//	for( i=0 ; i<MAX_DATA_BUFFER_SIZE ; i++ ){
//		if ( *(SourceBuffer + i) != *(DestinationBuffer + i) ){
//			Error = 1;
//			break;
//		}
//
//	}
//
//	if (Error != 0){
//		return XST_FAILURE;
//	}
//
//	return Status;
}


int Receive(u32* DestinationAddr)
{

	int i,j=0;
	int Status;
	u32 RxWord;
	static u32 ReceiveLength;

	XLlFifo* InstancePtr = &FifoInstance;

	print("Receiving");

	while(XLlFifo_iRxOccupancy(InstancePtr)) {
		/* Read Receive Length */
		ReceiveLength = (XLlFifo_iRxGetLen(InstancePtr))/WORD_SIZE;
		//xil_printf("ReceiveLength=%d\n\r", ReceiveLength);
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

int GetOccupancy()
{
	return XLlFifo_iRxOccupancy(&FifoInstance);
}
