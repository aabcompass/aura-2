/**
 * @project   AURA-1 / AURA-2 / SONET
 * @brief     [Main program]
 *
 * @author    aabcompass
 */
#include "xcanps.h"
#include "canbus.h"
#include "sonet.h"
#include "unican.h"


//#define CAN_DEVICE_ID	XPAR_XCANPS_0_DEVICE_ID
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

/* Driver instance */
static XCanPs Can[2];
XCanPs *CanInstPtr = &Can[0];


int CanPsConfig()
{
	CanPsConfigByID(CAN_BUS_AURA_INTERFACE_0);
	CanPsConfigByID(CAN_BUS_AURA_INTERFACE_1);
}


int CanPsConfigByID(u32 id)
{
	int Status,i;

	XCanPs_Config *ConfigPtr[2];

	/*
	 * Initialize the Can device.
	 */
	ConfigPtr[id] = XCanPs_LookupConfig(/*CAN_DEVICE_ID*/id);
	if (CanInstPtr+id == NULL) {
		return XST_FAILURE;
	}
	Status = XCanPs_CfgInitialize(CanInstPtr+id,
					ConfigPtr[id],
					ConfigPtr[id]->BaseAddr);
	if (Status != XST_SUCCESS) {
		return XST_FAILURE;
	}

	/*
	 * Run self-test on the device, which verifies basic sanity of the
	 * device and the driver.
	 */
	Status = XCanPs_SelfTest(CanInstPtr+id);
	if (Status != XST_SUCCESS) {
		return XST_FAILURE;
	}

	/*
	 * Enter Configuration Mode so we can setup Baud Rate Prescaler
	 * Register (BRPR) and Bit Timing Register (BTR).
	 */
	XCanPs_EnterMode(CanInstPtr+id, XCANPS_MODE_CONFIG);
	while(XCanPs_GetMode(CanInstPtr+id) != XCANPS_MODE_CONFIG);

	/*
	 * Setup Baud Rate Prescaler Register (BRPR) and
	 * Bit Timing Register (BTR).
	 */
	XCanPs_SetBaudRatePrescaler(CanInstPtr+id, TEST_BRPR_BAUD_PRESCALAR);
	XCanPs_SetBitTiming(CanInstPtr+id, TEST_BTR_SYNCJUMPWIDTH,
				TEST_BTR_SECOND_TIMESEGMENT,

				TEST_BTR_FIRST_TIMESEGMENT);

	/******************************************************************/
	/*                  ДОБАВЛЕННЫЙ КОД ДЛЯ ФИЛЬТРОВ                    */
	/******************************************************************/

	/* 1. Отключаем все 4 фильтра перед настройкой */
	XCanPs_AcceptFilterDisable(CanInstPtr+id, XCANPS_AFR_UAF1_MASK);
	XCanPs_AcceptFilterDisable(CanInstPtr+id, XCANPS_AFR_UAF2_MASK);
	XCanPs_AcceptFilterDisable(CanInstPtr+id, XCANPS_AFR_UAF3_MASK);
	XCanPs_AcceptFilterDisable(CanInstPtr+id, XCANPS_AFR_UAF4_MASK);

	/* 2. Задаем ID и маску для первого фильтра (индекс 0) */
	// Для 29-битных ID, значения просто передаются в функцию.
	// Драйвер сам разместит их в нужных битах регистров AFIR1/AFMR1.
	u32 Id   = CANBUS_SONET_ADDR;
	u32 Mask = CANBUS_SONET_ADDR_MASK;

	Status = XCanPs_AcceptFilterSet(CanInstPtr+id, XCANPS_AFR_UAF1_MASK, Mask, Id);
	if (Status != XST_SUCCESS) {
		return XST_FAILURE;
	}

	/* 3. Включаем первый фильтр */
	XCanPs_AcceptFilterEnable(CanInstPtr+id, XCANPS_AFR_UAF1_MASK);

	xil_printf("XCanPs_AcceptFilterGetEnabled returned 0x%08x\n\r", XCanPs_AcceptFilterGetEnabled(CanInstPtr+id));

	/******************************************************************/
	/*                     КОНЕЦ КОДА ДЛЯ ФИЛЬТРОВ                      */
	/******************************************************************/


	XCanPs_EnterMode(CanInstPtr+id, XCANPS_MODE_NORMAL);
	while(XCanPs_GetMode(CanInstPtr+id) != XCANPS_MODE_NORMAL);

	return Status;
}

int SendFrame(u32 ID_29bit, u8* data, u32 len, int if_id)
{
	/*
	 * Create correct values for Identifier and Data Length Code Register.
	 */
	int i;
	TxFrame[0] = (u32)XCanPs_CreateIdValue((ID_29bit>>18), 0, 1, ID_29bit&((2<<18)-1), 0);
	TxFrame[1] = (u32)XCanPs_CreateDlcValue(len);
	memcpy(&TxFrame[2], data, 8);

	while (XCanPs_IsTxFifoFull(CanInstPtr+if_id) == TRUE);


	//for(i=0;i<4;i++)
	//	xil_printf("%d. %08x\n\r", i, TxFrame[i]);

	return XCanPs_Send(CanInstPtr+if_id, TxFrame);
}




int RecvFrame(int if_id)
{
	//u8 *FramePtr;
	int Status;
	int Index, i;
	/*
	 * Receive a frame and verify its contents.
	 */
	Status = XCanPs_Recv(CanInstPtr+if_id, RxFrame);
	if (Status == XST_SUCCESS) {
		//xil_printf("if: %d\n\r", if_id);
		//for(i=0;i<4;i++)
		//	xil_printf("%d. %08x\n\r", i, RxFrame[i]);
	}
#ifdef PROTOCOL_UNICAN
	ProcessUNICANFrame((u8*)RxFrame, if_id);
#elif PROTOCOL_HICAN
	ProcessHicanframe((u8*)RxFrame);
#else
#error "CanBus protocol is not defined"
#endif

	return Status;
}

u32 IsCanEmpty(int if_id)
{
	return XCanPs_IsRxEmpty(CanInstPtr+if_id);
}


