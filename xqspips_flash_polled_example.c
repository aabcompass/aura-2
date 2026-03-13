/**
 * @project   AURA-1 / AURA-2 / SONET
 * @brief     [Main program]
 *
 * @author    aabcompass
 */

/***************************** Include Files *********************************/

#include "xparameters.h"	/* SDK generated parameters */
#include "xqspips.h"		/* QSPI device driver */
#include "xil_printf.h"

/************************** Constant Definitions *****************************/

#include "xqspips_flash_polled_example.h"
/************************** Variable Definitions *****************************/

/*
 * The instances to support the device drivers are global such that they
 * are initialized to zero each time the program runs. They could be local
 * but should at least be static so they are zeroed.
 */
static XQspiPs QspiInstance;

/*
 * The following variable allows a test value to be added to the values that
 * are written to the FLASH such that unique values can be generated to
 * guarantee the writes to the FLASH were successful
 */
int Test = 5;

/*
 * The following variables are used to read and write to the flash and they
 * are global to avoid having large buffers on the stack
 */
u8 ReadBuffer[MAX_DATA + DATA_OFFSET + DUMMY_SIZE];
u8 WriteBuffer[PAGE_SIZE + DATA_OFFSET];

/*****************************************************************************/
/**
*
* Main function to call the QSPI Flash example.
*
*
* @return	XST_SUCCESS if successful, otherwise XST_FAILURE.
*
* @note		None
*
******************************************************************************/
//int main(void)
//{
//	int Status;
//
//	xil_printf("QSPI FLASH Polled Example Test \r\n");
//
//	/* Run the Qspi Interrupt example.*/
//	Status = QspiFlashPolled_init(&QspiInstance, QSPI_DEVICE_ID);
//	if (Status != XST_SUCCESS) {
//		xil_printf("QSPI FLASH Polled Example Test Failed\r\n");
//		return XST_FAILURE;
//	}
//
//	xil_printf("Successfully ran QSPI FLASH Polled Example Test\r\n");
//	return XST_SUCCESS;
//}

/*****************************************************************************/
/**
*
* This function reads serial FLASH ID connected to the SPI interface.
*
*
* @return	XST_SUCCESS if read id, otherwise XST_FAILURE.
*
* @note		None.
*
******************************************************************************/
int FlashReadID(void)
{
	int Status;

	/* Read ID in Auto mode.*/
	WriteBuffer[COMMAND_OFFSET]   = READ_ID;
	//WriteBuffer[ADDRESS_1_OFFSET] = 0x23;		/* 3 dummy bytes */
	//WriteBuffer[ADDRESS_2_OFFSET] = 0x08;
	//WriteBuffer[ADDRESS_3_OFFSET] = 0x09;

	Status = XQspiPs_PolledTransfer(&QspiInstance, WriteBuffer, ReadBuffer,
				RD_ID_SIZE);
	if (Status != XST_SUCCESS) {
		return XST_FAILURE;
	}

	xil_printf("FlashID=0x%x 0x%x 0x%x\n\r", ReadBuffer[1], ReadBuffer[2],
		   ReadBuffer[3]);

	return XST_SUCCESS;
}


//int FlashReadREMS(void)
//{
//	int Status;
//
//	/* Read ID in Auto mode.*/
//	WriteBuffer[COMMAND_OFFSET]   = 0x90;
//	WriteBuffer[ADDRESS_1_OFFSET] = 0x00;		/* 3 dummy bytes */
//	WriteBuffer[ADDRESS_2_OFFSET] = 0x00;
//	WriteBuffer[ADDRESS_3_OFFSET] = 0x00;
//	WriteBuffer[ADDRESS_4_OFFSET] = 0x00;
//	Status = XQspiPs_PolledTransfer(&QspiInstance, WriteBuffer, ReadBuffer,
//				7);
//	if (Status != XST_SUCCESS) {
//		return XST_FAILURE;
//	}
//
//	xil_printf("REMS=0x%x 0x%x 0x%x\n\r", ReadBuffer[1], ReadBuffer[2],
//		   ReadBuffer[3]);
//
//	return XST_SUCCESS;
//}

int FlashRegFromS25FL(u8 cmd)
{
	int Status;

	/* Read ID in Auto mode.*/
	WriteBuffer[COMMAND_OFFSET]   = cmd;
	//WriteBuffer[ADDRESS_1_OFFSET] = 0x23;		/* 3 dummy bytes */
	//WriteBuffer[ADDRESS_2_OFFSET] = 0x08;
	//WriteBuffer[ADDRESS_3_OFFSET] = 0x09;

	Status = XQspiPs_PolledTransfer(&QspiInstance, WriteBuffer, ReadBuffer,
				RD_ID_SIZE);
	if (Status != XST_SUCCESS) {
		return XST_FAILURE;
	}

	xil_printf("reg[0x%02x]=0x%x 0x%x 0x%x\n\r", cmd, ReadBuffer[1], ReadBuffer[2],
		   ReadBuffer[3]);

	return XST_SUCCESS;
}

void ScanAllRegsFromS25FL()
{
	int i;
	for (i=0;i<0xFF;i++) {
		FlashRegFromS25FL(i);
	}
}

/*****************************************************************************/
/**
*
* The purpose of this function is to illustrate how to use the XQspiPs
* device driver in polled mode. This function writes and reads data
* from a serial FLASH.
*
* @param	QspiInstancePtr is a pointer to the QSPIPS driver to use.
* @param	QspiDeviceId is the XPAR_<QSPIPS_instance>_DEVICE_ID value
*		from xparameters.h.
*
* @return	XST_SUCCESS if successful, else XST_FAILURE.
*
* @note		None.
*
*****************************************************************************/
int QspiFlashPolled_init()
{
	int Status;
	//u8 *BufferPtr;
	u8 UniqueValue;
	int Count;
	//int Page;
	XQspiPs_Config *QspiConfig;

	XQspiPs * QspiInstancePtr = &QspiInstance;
	u16 QspiDeviceId = QSPI_DEVICE_ID;

	u32 options;

	/* Initialize the QSPI driver so that it's ready to use*/
	QspiConfig = XQspiPs_LookupConfig(QspiDeviceId);
	if (QspiConfig == NULL) {
		return XST_FAILURE;
	}

	Status = XQspiPs_CfgInitialize(QspiInstancePtr, QspiConfig,
					QspiConfig->BaseAddress);
	if (Status != XST_SUCCESS) {
		return XST_FAILURE;
	}

	/* Perform a self-test to check hardware build*/
	Status = XQspiPs_SelfTest(QspiInstancePtr);
	if (Status != XST_SUCCESS) {
		return XST_FAILURE;
	}

	/*
	 * Initialize the write buffer for a pattern to write to the FLASH
	 * and the read buffer to zero so it can be verified after the read,
	 * the test value that is added to the unique value allows the value
	 * to be changed in a debug environment to guarantee
	 */
	for (UniqueValue = UNIQUE_VALUE, Count = 0; Count < PAGE_SIZE;
	     Count++, UniqueValue++) {
		WriteBuffer[DATA_OFFSET + Count] = (u8)(UniqueValue + Test);
	}
	memset(ReadBuffer, 0x00, sizeof(ReadBuffer));

	/*
	 * Set Manual Start and Manual Chip select options and drive HOLD_B
	 * pin high.
	 */
	XQspiPs_SetOptions(QspiInstancePtr, XQSPIPS_MANUAL_START_OPTION |
			XQSPIPS_FORCE_SSELECT_OPTION |
			XQSPIPS_HOLD_B_DRIVE_OPTION/* | XQSPIPS_LQSPI_MODE_OPTION*/);

	/* Set the prescaler for QSPI clock*/
	XQspiPs_SetClkPrescaler(QspiInstancePtr, XQSPIPS_CLK_PRESCALE_8);

	/* Assert the FLASH chip select.*/
	XQspiPs_SetSlaveSelect(QspiInstancePtr);


	FlashReadID();
	//FlashReadREMS();
	FlashRegFromS25FL(0x90);
	//ScanAllRegsFromS25FL();

	//FlashQuadEnable(QspiInstancePtr);
	QspiEnableQuadMode();
	//options = XQspiPs_GetOptions(&QspiInstance);
	//XQspiPs_SetOptions(&QspiInstance, XQSPIPS_LQSPI_MODE_OPTION);

	xil_printf("now options: 0x%08x\n\r", XQspiPs_GetOptions(&QspiInstance));

	return XST_SUCCESS;

	/* Erase the flash.*/
	FlashErase(QspiInstancePtr, TEST_ADDRESS, MAX_DATA);
	//print("FlashErase...");
	//FlashErase(QspiInstancePtr, 0, QSPI_SIZE);
	//print("Ok\n\r");

//	/*
//	 * Write the data in the write buffer to the serial FLASH a page at a
//	 * time, starting from TEST_ADDRESS
//	 */
//	for (Page = 0; Page < PAGE_COUNT; Page++) {
//		FlashWrite(QspiInstancePtr, (Page * PAGE_SIZE) + TEST_ADDRESS,
//			   PAGE_SIZE, WRITE_CMD);
//	}
//
//	/*
//	 * Read the contents of the FLASH from TEST_ADDRESS, using Normal Read
//	 * command. Change the prescaler as the READ command operates at a
//	 * lower frequency.
//	 */
//	FlashRead(QspiInstancePtr, TEST_ADDRESS, MAX_DATA, READ_CMD);
//
//	/*
//	 * Setup a pointer to the start of the data that was read into the read
//	 * buffer and verify the data read is the data that was written
//	 */
//	BufferPtr = &ReadBuffer[DATA_OFFSET];
//
//	for (UniqueValue = UNIQUE_VALUE, Count = 0; Count < MAX_DATA;
//	     Count++, UniqueValue++) {
//		if (BufferPtr[Count] != (u8)(UniqueValue + Test)) {
//			return XST_FAILURE;
//		}
//	}
//
//	/*
//	 * Read the contents of the FLASH from TEST_ADDRESS, using Fast Read
//	 * command
//	 */
//	memset(ReadBuffer, 0x00, sizeof(ReadBuffer));
//	FlashRead(QspiInstancePtr, TEST_ADDRESS, MAX_DATA, FAST_READ_CMD);
//
//	/*
//	 * Setup a pointer to the start of the data that was read into the read
//	 * buffer and verify the data read is the data that was written
//	 */
//	BufferPtr = &ReadBuffer[DATA_OFFSET + DUMMY_SIZE];
//
//	for (UniqueValue = UNIQUE_VALUE, Count = 0; Count < MAX_DATA;
//	     Count++, UniqueValue++) {
//		if (BufferPtr[Count] != (u8)(UniqueValue + Test)) {
//			return XST_FAILURE;
//		}
//	}
//
//	/*
//	 * Read the contents of the FLASH from TEST_ADDRESS, using Dual Read
//	 * command
//	 */
//	memset(ReadBuffer, 0x00, sizeof(ReadBuffer));
//	FlashRead(QspiInstancePtr, TEST_ADDRESS, MAX_DATA, DUAL_READ_CMD);
//
//	/*
//	 * Setup a pointer to the start of the data that was read into the read
//	 * buffer and verify the data read is the data that was written
//	 */
//	BufferPtr = &ReadBuffer[DATA_OFFSET + DUMMY_SIZE];
//
//	for (UniqueValue = UNIQUE_VALUE, Count = 0; Count < MAX_DATA;
//	     Count++, UniqueValue++) {
//		if (BufferPtr[Count] != (u8)(UniqueValue + Test)) {
//			return XST_FAILURE;
//		}
//	}
//
//	/*
//	 * Read the contents of the FLASH from TEST_ADDRESS, using Quad Read
//	 * command
//	 */
//	memset(ReadBuffer, 0x00, sizeof(ReadBuffer));
//	FlashRead(QspiInstancePtr, TEST_ADDRESS, MAX_DATA, QUAD_READ_CMD);
//
//	/*
//	 * Setup a pointer to the start of the data that was read into the read
//	 * buffer and verify the data read is the data that was written
//	 */
//	BufferPtr = &ReadBuffer[DATA_OFFSET + DUMMY_SIZE];
//
//	for (UniqueValue = UNIQUE_VALUE, Count = 0; Count < MAX_DATA;
//	     Count++, UniqueValue++) {
//		if (BufferPtr[Count] != (u8)(UniqueValue + Test)) {
//			return XST_FAILURE;
//		}
//	}
//
//	/*
//	 * Initialize the write buffer for a pattern to write to the FLASH
//	 * and the read buffer to zero so it can be verified after the read,
//	 * the test value that is added to the unique value allows the value
//	 * to be changed in a debug environment to guarantee
//	 */
//	for (UniqueValue = UNIQUE_VALUE, Count = 0; Count < PAGE_SIZE;
//	     Count++, UniqueValue++) {
//		WriteBuffer[DATA_OFFSET + Count] = (u8)(UniqueValue + Test);
//	}
//	memset(ReadBuffer, 0x00, sizeof(ReadBuffer));
//
//	/*
//	 * Set Auto Start and Manual Chip select options and drive HOLD_B
//	 * pin high.
//	 */
//	XQspiPs_SetOptions(QspiInstancePtr, XQSPIPS_FORCE_SSELECT_OPTION |
//			XQSPIPS_HOLD_B_DRIVE_OPTION);
//
//	/* Erase the flash.*/
//	FlashErase(QspiInstancePtr, TEST_ADDRESS, MAX_DATA);
//
//	/*
//	 * Write the data in the write buffer to the serial FLASH a page at a
//	 * time, starting from TEST_ADDRESS
//	 */
//	for (Page = 0; Page < PAGE_COUNT; Page++) {
//		FlashWrite(QspiInstancePtr, (Page * PAGE_SIZE) + TEST_ADDRESS,
//			   PAGE_SIZE, WRITE_CMD);
//	}
//
//	/*
//	 * Read the contents of the FLASH from TEST_ADDRESS, using Normal Read
//	 * command. Change the prescaler as the READ command operates at a
//	 * lower frequency.
//	 */
//	FlashRead(QspiInstancePtr, TEST_ADDRESS, MAX_DATA, READ_CMD);
//
//	/*
//	 * Setup a pointer to the start of the data that was read into the read
//	 * buffer and verify the data read is the data that was written
//	 */
//	BufferPtr = &ReadBuffer[DATA_OFFSET];
//
//	for (UniqueValue = UNIQUE_VALUE, Count = 0; Count < MAX_DATA;
//	     Count++, UniqueValue++) {
//		if (BufferPtr[Count] != (u8)(UniqueValue + Test)) {
//			return XST_FAILURE;
//		}
//	}
//
//	/*
//	 * Read the contents of the FLASH from TEST_ADDRESS, using Fast Read
//	 * command
//	 */
//	memset(ReadBuffer, 0x00, sizeof(ReadBuffer));
//	FlashRead(QspiInstancePtr, TEST_ADDRESS, MAX_DATA, FAST_READ_CMD);
//
//	/*
//	 * Setup a pointer to the start of the data that was read into the read
//	 * buffer and verify the data read is the data that was written
//	 */
//	BufferPtr = &ReadBuffer[DATA_OFFSET + DUMMY_SIZE];
//
//	for (UniqueValue = UNIQUE_VALUE, Count = 0; Count < MAX_DATA;
//	     Count++, UniqueValue++) {
//		if (BufferPtr[Count] != (u8)(UniqueValue + Test)) {
//			return XST_FAILURE;
//		}
//	}
//
//	/*
//	 * Read the contents of the FLASH from TEST_ADDRESS, using Dual Read
//	 * command
//	 */
//	memset(ReadBuffer, 0x00, sizeof(ReadBuffer));
//	FlashRead(QspiInstancePtr, TEST_ADDRESS, MAX_DATA, DUAL_READ_CMD);
//
//	/*
//	 * Setup a pointer to the start of the data that was read into the read
//	 * buffer and verify the data read is the data that was written
//	 */
//	BufferPtr = &ReadBuffer[DATA_OFFSET + DUMMY_SIZE];
//
//	for (UniqueValue = UNIQUE_VALUE, Count = 0; Count < MAX_DATA;
//	     Count++, UniqueValue++) {
//		if (BufferPtr[Count] != (u8)(UniqueValue + Test)) {
//			return XST_FAILURE;
//		}
//	}
//
//	/*
//	 * Read the contents of the FLASH from TEST_ADDRESS, using Quad Read
//	 * command
//	 */
//	memset(ReadBuffer, 0x00, sizeof(ReadBuffer));
//	FlashRead(QspiInstancePtr, TEST_ADDRESS, MAX_DATA, QUAD_READ_CMD);
//
//	/*
//	 * Setup a pointer to the start of the data that was read into the read
//	 * buffer and verify the data read is the data that was written
//	 */
//	BufferPtr = &ReadBuffer[DATA_OFFSET + DUMMY_SIZE];
//
//	for (UniqueValue = UNIQUE_VALUE, Count = 0; Count < MAX_DATA;
//	     Count++, UniqueValue++) {
//		if (BufferPtr[Count] != (u8)(UniqueValue + Test)) {
//			return XST_FAILURE;
//		}
//	}
//
//	return XST_SUCCESS;
}

/*****************************************************************************/
/**
*
* This function writes to the  serial FLASH connected to the QSPI interface.
* All the data put into the buffer must be in the same page of the device with
* page boundaries being on 256 byte boundaries.
*
* @param	QspiPtr is a pointer to the QSPI driver component to use.
* @param	Address contains the address to write data to in the FLASH.
* @param	ByteCount contains the number of bytes to write.
* @param	Command is the command used to write data to the flash. QSPI
*		device supports only Page Program command to write data to the
*		flash.
*
* @return	None.
*
* @note		None.
*
******************************************************************************/
void FlashWrite(XQspiPs *QspiPtr, u32 Address, u32 ByteCount, u8 Command)
{
	u8 WriteEnableCmd = { WRITE_ENABLE_CMD };
	u8 ReadStatusCmd[] = { READ_STATUS_CMD, 0 };  /* must send 2 bytes */
	u8 FlashStatus[2];

	/*
	 * Send the write enable command to the FLASH so that it can be
	 * written to, this needs to be sent as a separate transfer before
	 * the write
	 */
	XQspiPs_PolledTransfer(QspiPtr, &WriteEnableCmd, NULL,
				sizeof(WriteEnableCmd));


	/*
	 * Setup the write command with the specified address and data for the
	 * FLASH
	 */
	WriteBuffer[COMMAND_OFFSET]   = Command;
	WriteBuffer[ADDRESS_1_OFFSET] = (u8)((Address & 0xFF0000) >> 16);
	WriteBuffer[ADDRESS_2_OFFSET] = (u8)((Address & 0xFF00) >> 8);
	WriteBuffer[ADDRESS_3_OFFSET] = (u8)(Address & 0xFF);

	/*
	 * Send the write command, address, and data to the FLASH to be
	 * written, no receive buffer is specified since there is nothing to
	 * receive
	 */
	XQspiPs_PolledTransfer(QspiPtr, WriteBuffer, NULL,
				ByteCount + OVERHEAD_SIZE);

	/*
	 * Wait for the write command to the FLASH to be completed, it takes
	 * some time for the data to be written
	 */
	while (1) {
		/*
		 * Poll the status register of the FLASH to determine when it
		 * completes, by sending a read status command and receiving the
		 * status byte
		 */
		XQspiPs_PolledTransfer(QspiPtr, ReadStatusCmd, FlashStatus,
					sizeof(ReadStatusCmd));

		/*
		 * If the status indicates the write is done, then stop waiting,
		 * if a value of 0xFF in the status byte is read from the
		 * device and this loop never exits, the device slave select is
		 * possibly incorrect such that the device status is not being
		 * read
		 */
		FlashStatus[1] |= FlashStatus[0];
		if ((FlashStatus[1] & 0x01) == 0) {
			break;
		}
	}
}

void FlashWrite_ab(u32 address, char* data, u32 byteCount)
{
	int i;
	for(i=0;i<byteCount;i+=PAGE_SIZE)
	{
		memcpy(WriteBuffer+DATA_OFFSET, data+i, PAGE_SIZE);
		FlashWrite(&QspiInstance, address+i, PAGE_SIZE, WRITE_CMD);
		print(".");
	}
}


/*****************************************************************************/
/**
*
* This function reads from the  serial FLASH connected to the
* QSPI interface.
*
* @param	QspiPtr is a pointer to the QSPI driver component to use.
* @param	Address contains the address to read data from in the FLASH.
* @param	ByteCount contains the number of bytes to read.
* @param	Command is the command used to read data from the flash. QSPI
*		device supports one of the Read, Fast Read, Dual Read and Fast
*		Read commands to read data from the flash.
*
* @return	None.
*
* @note		None.
*
******************************************************************************/
void FlashRead(XQspiPs *QspiPtr, u32 Address, u32 ByteCount, u8 Command)
{
	/*
	 * Setup the write command with the specified address and data for the
	 * FLASH
	 */
	WriteBuffer[COMMAND_OFFSET]   = Command;
	WriteBuffer[ADDRESS_1_OFFSET] = (u8)((Address & 0xFF0000) >> 16);
	WriteBuffer[ADDRESS_2_OFFSET] = (u8)((Address & 0xFF00) >> 8);
	WriteBuffer[ADDRESS_3_OFFSET] = (u8)(Address & 0xFF);

	if ((Command == FAST_READ_CMD) || (Command == DUAL_READ_CMD) ||
	    (Command == QUAD_READ_CMD)) {
		ByteCount += DUMMY_SIZE;
	}
	/*
	 * Send the read command to the FLASH to read the specified number
	 * of bytes from the FLASH, send the read command and address and
	 * receive the specified number of bytes of data in the data buffer
	 */
	XQspiPs_PolledTransfer(QspiPtr, WriteBuffer, ReadBuffer,
				ByteCount + OVERHEAD_SIZE);
}


void FlashRead_ab(u32 address, char* data, u32 byteCount)
{
	int i;
	for(i=0;i<byteCount;i+=PAGE_SIZE)
	{
		FlashRead(&QspiInstance, address+i, PAGE_SIZE, READ_CMD);
		memcpy(data+i, ReadBuffer+DATA_OFFSET, PAGE_SIZE);
	}
}
/*****************************************************************************/
/**
*
* This function erases the sectors in the  serial FLASH connected to the
* QSPI interface.
*
* @param	QspiPtr is a pointer to the QSPI driver component to use.
* @param	Address contains the address of the first sector which needs to
*		be erased.
* @param	ByteCount contains the total size to be erased.
*
* @return	None.
*
* @note		None.
*
******************************************************************************/
void FlashErase(XQspiPs *QspiPtr, u32 Address, u32 ByteCount)
{
	u8 WriteEnableCmd = { WRITE_ENABLE_CMD };
	u8 ReadStatusCmd[] = { READ_STATUS_CMD, 0 };  /* must send 2 bytes */
	u8 FlashStatus[2];
	int Sector;
	u32 NumSect;

	/*
	 * If erase size is same as the total size of the flash, use bulk erase
	 * command
	 */
	if (ByteCount == (NUM_SECTORS * SECTOR_SIZE)) {
		/*
		 * Send the write enable command to the FLASH so that it can be
		 * written to, this needs to be sent as a separate transfer
		 * before the erase
		 */
		XQspiPs_PolledTransfer(QspiPtr, &WriteEnableCmd, NULL,
				  sizeof(WriteEnableCmd));

		/* Setup the bulk erase command*/
		WriteBuffer[COMMAND_OFFSET]   = BULK_ERASE_CMD;

		/*
		 * Send the bulk erase command; no receive buffer is specified
		 * since there is nothing to receive
		 */
		XQspiPs_PolledTransfer(QspiPtr, WriteBuffer, NULL,
					BULK_ERASE_SIZE);

		/* Wait for the erase command to the FLASH to be completed*/
		while (1) {
			/*
			 * Poll the status register of the device to determine
			 * when it completes, by sending a read status command
			 * and receiving the status byte
			 */
			XQspiPs_PolledTransfer(QspiPtr, ReadStatusCmd,
						FlashStatus,
						sizeof(ReadStatusCmd));

			/*
			 * If the status indicates the write is done, then stop
			 * waiting; if a value of 0xFF in the status byte is
			 * read from the device and this loop never exits, the
			 * device slave select is possibly incorrect such that
			 * the device status is not being read
			 */
			FlashStatus[1] |= FlashStatus[0];
			if ((FlashStatus[1] & 0x01) == 0) {
				break;
			}
		}

		return;
	}

	/*
	 * Calculate no. of sectors to erase based on byte count
	 */
	if (ByteCount % SECTOR_SIZE)
		NumSect = ByteCount/SECTOR_SIZE + 1;
	else
		NumSect = ByteCount/SECTOR_SIZE;

	/*
	 * If the erase size is less than the total size of the flash, use
	 * sector erase command
	 */
	for (Sector = 0; Sector < NumSect; Sector++) {
		/*
		 * Send the write enable command to the SEEPOM so that it can be
		 * written to, this needs to be sent as a separate transfer
		 * before the write
		 */
		XQspiPs_PolledTransfer(QspiPtr, &WriteEnableCmd, NULL,
					sizeof(WriteEnableCmd));

		/*
		 * Setup the write command with the specified address and data
		 * for the FLASH
		 */
		WriteBuffer[COMMAND_OFFSET]   = SEC_ERASE_CMD;
		WriteBuffer[ADDRESS_1_OFFSET] = (u8)(Address >> 16);
		WriteBuffer[ADDRESS_2_OFFSET] = (u8)(Address >> 8);
		WriteBuffer[ADDRESS_3_OFFSET] = (u8)(Address & 0xFF);

		/*
		 * Send the sector erase command and address; no receive buffer
		 * is specified since there is nothing to receive
		 */
		XQspiPs_PolledTransfer(QspiPtr, WriteBuffer, NULL,
					SEC_ERASE_SIZE);

		/*
		 * Wait for the sector erse command to the
		 * FLASH to be completed
		 */
		while (1) {
			/*
			 * Poll the status register of the device to determine
			 * when it completes, by sending a read status command
			 * and receiving the status byte
			 */
			XQspiPs_PolledTransfer(QspiPtr, ReadStatusCmd,
						FlashStatus,
						sizeof(ReadStatusCmd));

			/*
			 * If the status indicates the write is done, then stop
			 * waiting, if a value of 0xFF in the status byte is
			 * read from the device and this loop never exits, the
			 * device slave select is possibly incorrect such that
			 * the device status is not being read
			 */
			FlashStatus[1] |= FlashStatus[0];
			if ((FlashStatus[1] & 0x01) == 0) {
				break;
			}
		}

		Address += SECTOR_SIZE;
		print(".");
	}
}


void FlashErase_ab(u32 Address, u32 ByteCount, int type)
{
	xil_printf("Erasing from address 0x%08x bytes 0x%08x\n\r", Address, ByteCount);
	if(type == 0)
		FlashErase(&QspiInstance, Address, ByteCount);
	else if(type == 1)
		FlashErase_4KB_Parameter_Sector(QspiInstance, Address);
}


/*****************************************************************************/

/**
 *
 * This function enables quad mode in the serial flash connected to the
 * SPI interface.
 *
 * @param	QspiPtr is a pointer to the QSPI driver component to use.
 *
 * @return	None.
 *
 * @note		None.
 *
 ******************************************************************************/
void FlashQuadEnable(XQspiPs *QspiPtr)
{
	u8 WriteEnableCmd = {WRITE_ENABLE_CMD};
	u8 ReadStatusCmd[] = {READ_STATUS_CMD, 0};
	u8 QuadEnableCmd[] = {WRITE_STATUS_CMD, 0};
	u8 FlashStatus[2];


	if (ReadBuffer[1] == 0x9D) {

		XQspiPs_PolledTransfer(QspiPtr, ReadStatusCmd,
					FlashStatus,
					sizeof(ReadStatusCmd));

		QuadEnableCmd[1] = FlashStatus[1] | 1 << 6;

		XQspiPs_PolledTransfer(QspiPtr, &WriteEnableCmd, NULL,
				  sizeof(WriteEnableCmd));

		XQspiPs_PolledTransfer(QspiPtr, QuadEnableCmd, NULL,
					sizeof(QuadEnableCmd));
		while (1) {
			/*
			 * Poll the status register of the FLASH to determine when
			 * Quad Mode is enabled and the device is ready, by sending
			 * a read status command and receiving the status byte
			 */
			XQspiPs_PolledTransfer(QspiPtr, ReadStatusCmd, FlashStatus,
					sizeof(ReadStatusCmd));
			/*
			 * If 6th bit is set & 0th bit is reset, then Quad is Enabled
			 * and device is ready.
			 */
			if ((FlashStatus[0] == 0x40) && (FlashStatus[1] == 0x40)) {
				break;
			}
		}
	}
}

//==============
void QspiEnableQuadMode()
{
	XQspiPs *qspi = &QspiInstance;
	u8 cmd;

    // 1) Write Enable (0x06)
    cmd = 0x06;
    XQspiPs_PolledTransfer(qspi, &cmd, NULL, 1);

    // 2) Read Status Register 2 (0x35) – чтобы получить текущее значение QE-бита
    cmd = 0x35;
    u8 status2;
    XQspiPs_PolledTransfer(qspi, &cmd, &status2, 1);
    xil_printf("S25FL256S config reg-1: 0x%08x\n\r", status2);
    // 3) Если QE=0, пишем Status Register 2 с QE=1 (0x06, 0x31, newValue)
    if ((status2 & (1 << 1)) == 0) {  // бит 1 = QE
        // повторно Write Enable
        cmd = 0x06;
        XQspiPs_PolledTransfer(qspi, &cmd, NULL, 1);

        // команда Write Status Reg2 = 0x31, потом сам байт
        u8 tx[2] = { 0x31, status2 | (1 << 1) };
        XQspiPs_PolledTransfer(qspi, tx, NULL, 2);
    }

    // 2) Read Status Register 2 (0x35) – чтобы получить текущее значение QE-бита
     cmd = 0x35;

     XQspiPs_PolledTransfer(qspi, &cmd, &status2, 1);
     xil_printf("S25FL256S config reg-1: 0x%08x\n\r", status2);
     if ((status2 & (1 << 1)) == 0) {  // бит 1 = QE
    	 print("QE=0\n\r");
     }
}

//int QspiEnterLinearMode()
//{
//    int Status;
//    XQspiPs Qspi;
//    XQspiPs_Config *Config;
//
//    // --- 1) Lookup & init ---
//    //Config = XQspiPs_LookupConfig(QSPI_DEVICE_ID);
//    //Status = XQspiPs_CfgInitialize(&Qspi, Config, Config->BaseAddress);
//    //if (Status != XST_SUCCESS) return XST_FAILURE;
//
//    // --- 2) Предделитель & опции ---
//   // XQspiPs_SetClkPrescaler(&Qspi, XQSPIPS_CLK_PRESCALE_8);
////    XQspiPs_SetOptions(&Qspi,
////        XQSPIPS_MANUAL_START_OPTION    |  // ручной старт транзакций
////        XQSPIPS_HOLD_B_OPTION          |  // держать сигнал SCK после конца
////        XQSPIPS_HOLD_SS_OPTION);          // держать CS активным
////   XQspiPs_SetSlaveSelect(&Qspi, 0);
//
//    // --- 3) Включаем Quad-режим флеш (по желанию) ---
//    QspiEnableQuadMode(&Qspi);
//
//    // --- 4) Программируем IRR (Instruction Register) ---
//    //    0xEB = Fast Read Quad I/O
//    XQspiPs_WriteReg(Config->BaseAddress, XQSPIPS_IRR_OFFSET, 0xEB);
//
//    // --- 5) Программируем IFR (Instruction Frame Register) ---
//    //    32-битный адрес, 8 тактов dummy, 4-line data, 4-line addr, 1-line inst
//    u32 ifr = 0;
//    ifr |= IFR_INST_WIDTH_SINGLE   // instruction по 1-й линии
//        | IFR_ADDR_WIDTH_QUAD      // адрес – Quad
//        | IFR_DATA_WIDTH_QUAD      // data   – Quad
//        | IFR_ENBL_BLANK_CYCLE     // разрешаем dummy
//        | (8 << XQSPIPS_IFR_BLANK_SHIFT); // 8 dummy cycles
//    XQspiPs_WriteReg(Config->BaseAddress, XQSPIPS_IFR_OFFSET, ifr);
//
//    // --- 6) Enable Linear Mode в CR (Control Register) ---
//    u32 cr = XQspiPs_ReadReg(Config->BaseAddress, XQSPIPS_CR_OFFSET);
//    cr |= XQSPIPS_CR_ENABLE_MASK       // включить контроллер
//       | XQSPIPS_CR_ENABLE_LIN_MASK;  // разрешить linear (XIP)
//    XQspiPs_WriteReg(Config->BaseAddress, XQSPIPS_CR_OFFSET, cr);
//
//    return XST_SUCCESS;
//}

#define QSPI_BASE        0xE000D000U
#define QSPI_CR          (QSPI_BASE + 0x00U)
#define QSPI_LQSPI_CFG   (QSPI_BASE + 0xA0U)


/* Биты в CR */
#define CR_EN_MASK       0x00000001U     /* enable core            */
#define CR_LINEAR_MASK   0x00008000U     /* LQ_MODE (memory map)   */

#define XQSPIPS_IFR_WIDTH_INST_SHIFT   20

/* instruction width: 1-, 2- or 4-line */
#define IFR_INST_WIDTH_SINGLE   (0U << XQSPIPS_IFR_WIDTH_INST_SHIFT)
#define IFR_INST_WIDTH_DUAL     (1U << XQSPIPS_IFR_WIDTH_INST_SHIFT)
#define IFR_INST_WIDTH_QUAD     (2U << XQSPIPS_IFR_WIDTH_INST_SHIFT)
#define IFR_ADDR_WIDTH_QUAD 	0x00080000
#define IFR_DATA_WIDTH_QUAD 	0x00020000
#define IFR_ENBL_BLANK_CYCLE	0x0000F000
#define XQSPIPS_IFR_BLANK_SHIFT 12




int QspiEnterLinearMode()
{
    uint32_t reg;

    /* 1. Остановить контроллер */
    reg  = *(volatile uint32_t*)QSPI_CR;
    reg &= ~CR_EN_MASK;
    *(volatile uint32_t*)QSPI_CR = reg;

    u32 ifr = IFR_INST_WIDTH_SINGLE
        | IFR_ADDR_WIDTH_QUAD
        | IFR_DATA_WIDTH_QUAD
        | IFR_ENBL_BLANK_CYCLE
        | (8 << XQSPIPS_IFR_BLANK_SHIFT);
    XQspiPs_WriteReg(QSPI_BASE, XQSPIPS_DR_OFFSET, ifr);

    /* 2. Запрограммировать LQSPI_CFG
         1-байт opcode, 3-байт адрес, 6 dummy, opcode 0xEB, enable */
    uint32_t cfg = 0;
    cfg |= 1   << 27;            /* INST_CNT   = 1  */
    cfg |= 3   << 19;            /* ADDR_CNT   = 3  */
    cfg |= 6   << 13;            /* DUMMY_CNT  = 6  */
    cfg |= 0x6B<< 1;             /* OPCODE     = 0x6B */
    //cfg |= 0xEB<< 1;             /* OPCODE     = 0xEB */
    cfg |= 1;                    /* MODE_EN           */
    *(volatile uint32_t*)QSPI_LQSPI_CFG = cfg;

    /* 3. Запустить контроллер + включить линейный режим */
    reg |= CR_EN_MASK | CR_LINEAR_MASK;
    *(volatile uint32_t*)QSPI_CR = reg;
}


/*****************************************************************************/
/**
*
* This function erases a single 4KB parameter sector in the S25FL256S
* serial FLASH connected to the QSPI interface using command 0x21.
*
* @param	QspiPtr is a pointer to the QSPI driver component to use.
* @param	Address contains an address within the 4KB parameter sector
*		    to be erased. Any address within the target 4KB sector is valid.
*
* @return	XST_SUCCESS if successful, else XST_FAILURE.
*
* @note		This command (0x21) is specific for 4KB parameter sectors.
*           The S25FL256S flash device always uses 3-byte addressing for this command,
*           regardless of the main array addressing mode (3-byte or 4-byte).
*           Ensure QspiPtr is initialized and chip select is asserted if manual.
*
******************************************************************************/
int FlashErase_4KB_Parameter_Sector(XQspiPs *QspiPtr, u32 Address)
{
	u8 WriteEnableCmd = { WRITE_ENABLE_CMD };
	int Status;

	/*
	 * Send the write enable command to the FLASH so that it can be
	 * erased. This needs to be sent as a separate transfer before
	 * the erase command.
	 */
	Status = XQspiPs_PolledTransfer(QspiPtr, &WriteEnableCmd, NULL,
				  sizeof(WriteEnableCmd));
	if (Status != XST_SUCCESS) {
		xil_printf("FlashErase_4KB_Parameter_Sector: Write Enable failed (Status: %d)\r\n", Status);
		return XST_FAILURE;
	}

	/*
	 * Setup the Parameter Sector Erase command (0x21) with the specified address.
	 * The command and address are placed in the global WriteBuffer.
	 */
	WriteBuffer[COMMAND_OFFSET]   = SECTOR_4KB_ERASE_CMD; /* Should be 0x21 */
	WriteBuffer[ADDRESS_1_OFFSET] = (u8)((Address & 0xFF0000) >> 16);
	WriteBuffer[ADDRESS_2_OFFSET] = (u8)((Address & 0xFF00) >> 8);
	WriteBuffer[ADDRESS_3_OFFSET] = (u8)(Address & 0xFF);

	/*
	 * Send the Parameter Sector Erase command and address.
	 * No receive buffer is specified since there is nothing to receive.
	 * The transaction size is PARAM_ERASE_CMD_SIZE (4 bytes: 1 command + 3 address bytes).
	 */
	Status = XQspiPs_PolledTransfer(QspiPtr, WriteBuffer, NULL,
			SECTOR_4KB_ERASE_CMD);
	if (Status != XST_SUCCESS) {
		xil_printf("FlashErase_4KB_Parameter_Sector: Erase command transfer failed (Status: %d)\r\n", Status);
		return XST_FAILURE;
	}

	/*
	 * Wait for the erase command to the FLASH to be completed.
	 * This is done by polling the WIP (Write In Progress) bit (bit 0) in the
	 * Status Register-1 (SR1).
	 */
	WriteBuffer[COMMAND_OFFSET] = READ_STATUS_CMD; /* Prepare for polling SR1 (command 0x05) */

	while (1) {
		/*
		 * Poll the status register of the FLASH.
		 * Send 1 byte command (READ_STATUS_CMD), receive 1 byte status.
		 * Total transaction 2 bytes. Status will be in ReadBuffer[1].
		 * (ReadBuffer[0] usually contains the echoed command byte).
		 */
		Status = XQspiPs_PolledTransfer(QspiPtr, WriteBuffer, ReadBuffer, 2);
		if (Status != XST_SUCCESS) {
			xil_printf("FlashErase_4KB_Parameter_Sector: Polling status failed (Status: %d)\r\n", Status);
			return XST_FAILURE;
		}

		/*
		 * Check the WIP bit (bit 0) of Status Register-1.
		 * If WIP is 0, the erase operation is complete.
		 */
		if ((ReadBuffer[1] & 0x01) == 0) {
			break; /* Erase complete */
		}
		// Optional: Add a small delay or timeout mechanism here if needed
	}

	xil_printf("4KB Parameter Sector Erase at 0x%08X successful.\r\n", Address);
	return XST_SUCCESS;
}


