#include "xcanps.h"
#include "canbus.h"
#include "sonet.h"
#include "unican.h"


#define CAN_DEVICE_ID	XPAR_XCANPS_0_DEVICE_ID
/*
 * Maximum CAN frame length in words.
 */
#define XCANPS_MAX_FRAME_SIZE_IN_WORDS (XCANPS_MAX_FRAME_SIZE / sizeof(u32))

#define FRAME_DATA_LENGTH 		2  /* Frame Data field length */

/*
 * Message Id Constant.
 */
//#define TEST0_MESSAGE_ID			2000
//#define MESSAGE_ID			((CANBUS_OURS_ADDR<<14) | CANBUS_BCK_ADDR)



/*
 * Timing parameters to be set in the Bit Timing Register (BTR).
 * These values are for a 40 Kbps baudrate assuming the CAN input clock
 frequency
 * is 24 MHz.
 */

#define CAN_250K

#ifdef CAN_250K

#define TEST_BTR_SYNCJUMPWIDTH		1
#define TEST_BTR_FIRST_TIMESEGMENT	5
#define TEST_BTR_SECOND_TIMESEGMENT	4

#define TEST_BRPR_BAUD_PRESCALAR	7/*(29*4+2)*/

#else /*CAN_1M*/

#define TEST_BTR_SYNCJUMPWIDTH		1
#define TEST_BTR_FIRST_TIMESEGMENT	8
#define TEST_BTR_SECOND_TIMESEGMENT	1

#define TEST_BRPR_BAUD_PRESCALAR	1


#endif


/*
 * The Baud rate Prescalar value in the Baud Rate Prescaler Register (BRPR)
 * needs to be set based on the input clock  frequency to the CAN core and
 * the desired CAN baud rate.
 * This value is for a 40 Kbps baudrate assuming the CAN input clock frequency
 * is 24 MHz.
 */
/**************************** Type Definitions *******************************/

/***************** Macros (Inline Functions) Definitions *********************/

/************************** Function Prototypes ******************************/

/************************** Variable Definitions *****************************/

/*
 * Buffers to hold frames to send and receive. These are declared as global so
 * that they are not on the stack.
 * These buffers need to be 32-bit aligned
 */
static u32 TxFrame[XCANPS_MAX_FRAME_SIZE_IN_WORDS];
static u32 RxFrame[XCANPS_MAX_FRAME_SIZE_IN_WORDS];

u32 current_interface = 0;

/* Driver instance */
static XCanPs Can34[2];
XCanPs *Can34InstPtr[2];
//XCanPs *Can3InstPtr = &Can3;
//XCanPs *Can4InstPtr = &Can4;


int CanPsConfig()
{
	Can34InstPtr[0] = &Can34[0];
	Can34InstPtr[1] = &Can34[1];
	CanPsConfigByID();//XPAR_XCANPS_1_DEVICE_ID
	CanPsTune();
}


int CanPsConfigByID()
{
	int Status,i;

	XCanPs_Config *ConfigPtr;

	for(i=0;i<2;i++)
	{
		/*
		 * Initialize the Can device.
		 */
		ConfigPtr = XCanPs_LookupConfig(/*CAN_DEVICE_ID*//*id*/1-i);
		if (Can34InstPtr[i] == NULL) {
			return XST_FAILURE;
		}
		Status = XCanPs_CfgInitialize(Can34InstPtr[i],
						ConfigPtr,
						ConfigPtr->BaseAddr);
		if (Status != XST_SUCCESS) {
			return XST_FAILURE;
		}
	}
}

int CanPsTune()
{
	int Status,i;

	for(i=0;i<2;i++)
	{
		/*
		 * Run self-test on the device, which verifies basic sanity of the
		 * device and the driver.
		 */
		Status = XCanPs_SelfTest(Can34InstPtr[i]);
		if (Status != XST_SUCCESS) {
			return XST_FAILURE;
		}

		/*
		 * Enter Configuration Mode so we can setup Baud Rate Prescaler
		 * Register (BRPR) and Bit Timing Register (BTR).
		 */
		XCanPs_EnterMode(Can34InstPtr[i], XCANPS_MODE_CONFIG);
		while(XCanPs_GetMode(Can34InstPtr[i]) != XCANPS_MODE_CONFIG);

		/*
		 * Setup Baud Rate Prescaler Register (BRPR) and
		 * Bit Timing Register (BTR).
		 */
		XCanPs_SetBaudRatePrescaler(Can34InstPtr[i], TEST_BRPR_BAUD_PRESCALAR);
		XCanPs_SetBitTiming(Can34InstPtr[i], TEST_BTR_SYNCJUMPWIDTH,
					TEST_BTR_SECOND_TIMESEGMENT,

					TEST_BTR_FIRST_TIMESEGMENT);

		/******************************************************************/
		/*                  ДОБАВЛЕННЫЙ КОД ДЛЯ ФИЛЬТРОВ                    */
		/******************************************************************/

		/* 1. Отключаем все 4 фильтра перед настройкой */
		XCanPs_AcceptFilterDisable(Can34InstPtr[i], XCANPS_AFR_UAF1_MASK);
		XCanPs_AcceptFilterDisable(Can34InstPtr[i], XCANPS_AFR_UAF2_MASK);
		XCanPs_AcceptFilterDisable(Can34InstPtr[i], XCANPS_AFR_UAF3_MASK);
		XCanPs_AcceptFilterDisable(Can34InstPtr[i], XCANPS_AFR_UAF4_MASK);

		/* 2. Задаем ID и маску для первого фильтра (индекс 0) */
		// Для 29-битных ID, значения просто передаются в функцию.
		// Драйвер сам разместит их в нужных битах регистров AFIR1/AFMR1.
		u32 Id   = CANBUS_SONET_ADDR;
		u32 Mask = CANBUS_SONET_ADDR_MASK;

		Status = XCanPs_AcceptFilterSet(Can34InstPtr[i], XCANPS_AFR_UAF1_MASK, Mask, Id);
		if (Status != XST_SUCCESS) {
			return XST_FAILURE;
		}

		/* 3. Включаем первый фильтр */
		XCanPs_AcceptFilterEnable(Can34InstPtr[i], XCANPS_AFR_UAF1_MASK);

		xil_printf("XCanPs_AcceptFilterGetEnabled returned 0x%08x\n\r", XCanPs_AcceptFilterGetEnabled(Can34InstPtr[i]));

		/******************************************************************/
		/*                     КОНЕЦ КОДА ДЛЯ ФИЛЬТРОВ                      */
		/******************************************************************/


		XCanPs_EnterMode(Can34InstPtr[i], XCANPS_MODE_NORMAL);
		while(XCanPs_GetMode(Can34InstPtr[i]) != XCANPS_MODE_NORMAL);

	}

	return Status;
}

int SendFrame(u32 ID_29bit, u8* data, u32 len)
{
	/*
	 * Create correct values for Identifier and Data Length Code Register.
	 */
	int i;
	TxFrame[0] = (u32)XCanPs_CreateIdValue((ID_29bit>>18), 0, 1, ID_29bit&((2<<18)-1), 0);
	TxFrame[1] = (u32)XCanPs_CreateDlcValue(len);
	memcpy(&TxFrame[2], data, 8);

	while (XCanPs_IsTxFifoFull(Can34InstPtr[current_interface]) == TRUE);


	//for(i=0;i<4;i++)
	//	xil_printf("%d. %08x\n\r", i, TxFrame[i]);

	return XCanPs_Send(Can34InstPtr[current_interface], TxFrame);
}




void RecvFrame()
{
	//u8 *FramePtr;
	int Status;

	if(!XCanPs_IsRxEmpty(Can34InstPtr[0]))
	{
		Status = XCanPs_Recv(Can34InstPtr[0], RxFrame);
		if (Status == XST_SUCCESS) {
			//for(i=0;i<4;i++)
			//	xil_printf("%d. %08x\n\r", i, RxFrame[i]);
		}
		#ifdef PROTOCOL_UNICAN
			ProcessUNICANFrame((u8*)RxFrame);
		#elif PROTOCOL_HICAN
			ProcessHicanframe((u8*)RxFrame);
		#else
		#error "CanBus protocol is not defined"
		#endif
		current_interface = 0;
	}
	else if(!XCanPs_IsRxEmpty(Can34InstPtr[1]))
	{
		Status = XCanPs_Recv(Can34InstPtr[1], RxFrame);
		if (Status == XST_SUCCESS) {
			//for(i=0;i<4;i++)
			//	xil_printf("%d. %08x\n\r", i, RxFrame[i]);
		}
		#ifdef PROTOCOL_UNICAN
			ProcessUNICANFrame((u8*)RxFrame);
		#elif PROTOCOL_HICAN
			ProcessHicanframe((u8*)RxFrame);
		#else
		#error "CanBus protocol is not defined"
		#endif
		current_interface = 1;
	}
}

u32 IsCanEmpty()
{
	return XCanPs_IsRxEmpty(Can34InstPtr[0]) && XCanPs_IsRxEmpty(Can34InstPtr[1]);
}


