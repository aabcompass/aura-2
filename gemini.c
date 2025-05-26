#include "xqspips.h"
#include "xqspips_hw.h"
#include "xparameters.h" // For device IDs
#include "xil_printf.h"
#include "sleep.h"       // For usleep

// s25fl256s Specific Commands
#define S25FL_CMD_WRITE_ENABLE          0x06
#define S25FL_CMD_WRITE_DISABLE         0x04

#define S25FL_CMD_READ_STATUS_REG1      0x05
#define S25FL_CMD_WRITE_STATUS_REG1     0x01 // Note: Some flashes combine SR1 & CR1 write

#define S25FL_CMD_READ_CONFIG_REG1      0x35 // Check datasheet if QE is here
#define S25FL_CMD_WRITE_CONFIG_REG1     0x01 // if writing CR needs 01 + value

#define S25FL_CMD_ENTER_4BYTE_ADDR      0xB7
#define S25FL_CMD_EXIT_4BYTE_ADDR       0xE9

// Read command for Linear Mode (4-Byte Address Quad I/O Read)
#define S25FL_CMD_4QIOR                 0xEC // 4-byte address, Quad I/O Fast Read

// Status Register 1 bits
#define S25FL_SR1_BUSY_MASK             0x01 // busy bit
#define S25FL_SR1_QUAD_ENABLE_MASK      0x02 // QE bit (Bit 1)

#define QSPI_DEVICE_ID                  XPAR_XQSPIPS_0_DEVICE_ID
#define QSPI_FLASH_LINEAR_BASEADDR      0xFC000000

// Buffer for QSPI commands
#define SEND_BUF_SIZE 5
#define XQSPIPS_HEADER_SIZE 1

u8 WriteBuffer_gemini[SEND_BUF_SIZE + XQSPIPS_HEADER_SIZE];
u8 ReadBuffer_gemini[SEND_BUF_SIZE + XQSPIPS_HEADER_SIZE];

XQspiPs QspiInstance;

#ifndef XQSPIPS_LQSPI_CR_INST_CODE_SHIFT
    #define XQSPIPS_LQSPI_CR_INST_CODE_SHIFT 24U
#endif
#ifndef XQSPIPS_LQSPI_CR_ADDR_TYPE_SHIFT
    #define XQSPIPS_LQSPI_CR_ADDR_TYPE_SHIFT 20U
#endif
#ifndef XQSPIPS_LQSPI_CR_DATA_TYPE_SHIFT
    #define XQSPIPS_LQSPI_CR_DATA_TYPE_SHIFT 17U
#endif
#ifndef XQSPIPS_LQSPI_CR_DUMMY_CYCLES_SHIFT
    #define XQSPIPS_LQSPI_CR_DUMMY_CYCLES_SHIFT 13U
#endif
#ifndef XQSPIPS_LQSPI_CR_MODE_EN_SHIFT
    #define XQSPIPS_LQSPI_CR_MODE_EN_SHIFT 12U
#endif
#ifndef XQSPIPS_LQSPI_CR_ADDR_3_4_BYTE_SHIFT  // Corrected name from _ADDR_4_BYTE_SHIFT
    #define XQSPIPS_LQSPI_CR_ADDR_3_4_BYTE_SHIFT 6U
#endif

// Values for ADDR_TYPE and DATA_TYPE fields (not shifts, but the values for those fields)
#define XQSPIPS_LQSPI_CR_ADDR_STANDARD  (0U)
#define XQSPIPS_LQSPI_CR_ADDR_DUAL      (1U)
#define XQSPIPS_LQSPI_CR_ADDR_QUAD      (2U) // Value is 0b10

#define XQSPIPS_LQSPI_CR_DATA_STANDARD  (0U)
#define XQSPIPS_LQSPI_CR_DATA_DUAL      (1U)
#define XQSPIPS_LQSPI_CR_DATA_QUAD      (2U) // Value is 0b10


// For QSPI_CR Register (Offset 0x00) - these are masks
#ifndef XQSPIPS_CR_LQSPI_EN_MASK
    #define XQSPIPS_CR_LQSPI_EN_MASK    0x40000000U
#endif
#ifndef XQSPIPS_CR_MAN_START_EN_MASK
    #define XQSPIPS_CR_MAN_START_EN_MASK 0x00004000U
#endif
#ifndef XQSPIPS_LQSPI_CR_OFFSET // Ensure this is defined
    #define XQSPIPS_LQSPI_CR_OFFSET 0x000000A0U
#endif
#ifndef XQSPIPS_CR_OFFSET // Ensure this is defined
    #define XQSPIPS_CR_OFFSET 0x00000000U
#endif

// Helper function to send generic commands
int QspiFlashSendCommand(XQspiPs *QspiPtr, u8 Command, u8 *Buffer, u32 ByteCount) {
    // WriteBuffer[0] is the command
    WriteBuffer_gemini[0] = Command;
    for (u32 i = 0; i < ByteCount; i++) {
        WriteBuffer_gemini[XQSPIPS_HEADER_SIZE + i] = Buffer[i];
    }

    XQspiPs_PolledTransfer(QspiPtr, WriteBuffer_gemini, NULL, ByteCount + XQSPIPS_HEADER_SIZE);
    return XST_SUCCESS;
}

// Helper function to send command and read data
int QspiFlashReadCommand(XQspiPs *QspiPtr, u8 Command, u8 *Buffer, u32 ByteCount) {
    WriteBuffer_gemini[0] = Command;
    // For read, transmit command then receive data
    XQspiPs_PolledTransfer(QspiPtr, WriteBuffer_gemini, ReadBuffer_gemini, ByteCount + XQSPIPS_HEADER_SIZE);
    for (u32 i = 0; i < ByteCount; i++) {
        Buffer[i] = ReadBuffer_gemini[XQSPIPS_HEADER_SIZE + i];
    }
    return XST_SUCCESS;
}

// Helper to wait for flash busy
int WaitForFlashReady(XQspiPs *QspiPtr) {
    u8 StatusReg;
    int Retries = 1000000; // Generous timeout
    do {
        QspiFlashReadCommand(QspiPtr, S25FL_CMD_READ_STATUS_REG1, &StatusReg, 1);
        if ((StatusReg & S25FL_SR1_BUSY_MASK) == 0) {
            return XST_SUCCESS;
        }
        usleep(1); // Small delay
        Retries--;
    } while (Retries > 0);
    xil_printf("Error: Flash busy timeout!\r\n");
    return XST_FAILURE;
}

// Function to set a register (e.g., Status Register)
int QspiFlashSetReg(XQspiPs *QspiPtr, u8 CommandWriteReg, u8 Value) {
    WaitForFlashReady(QspiPtr);
    QspiFlashSendCommand(QspiPtr, S25FL_CMD_WRITE_ENABLE, NULL, 0);
    WaitForFlashReady(QspiPtr); // Ensure WEN is processed
    QspiFlashSendCommand(QspiPtr, CommandWriteReg, &Value, 1);
    WaitForFlashReady(QspiPtr); // Wait for write to complete
    return XST_SUCCESS;
}

#define COMMAND_OFFSET		0 /* FLASH instruction */
#define ADDRESS_1_OFFSET	1 /* MSB byte of address to read or write */
#define ADDRESS_2_OFFSET	2 /* Middle byte of address to read or write */
#define ADDRESS_3_OFFSET	3 /* LSB byte of address to read or write */
#define DATA_OFFSET		4 /* Start of Data for Read/Write */
#define DUMMY_OFFSET		4 /* Dummy byte offset for fast, dual and quad */
#define  READ_ID			0x9F
#define RD_ID_SIZE		4 /* Read ID command + 3 bytes ID response */

int FlashReadID_ab(void)
{
	int Status;

	/* Read ID in Auto mode.*/
	WriteBuffer_gemini[COMMAND_OFFSET]   = READ_ID;
	WriteBuffer_gemini[ADDRESS_1_OFFSET] = 0x23;		/* 3 dummy bytes */
	WriteBuffer_gemini[ADDRESS_2_OFFSET] = 0x08;
	WriteBuffer_gemini[ADDRESS_3_OFFSET] = 0x09;

	Status = XQspiPs_PolledTransfer(&QspiInstance, WriteBuffer_gemini, ReadBuffer_gemini,
				RD_ID_SIZE);
	if (Status != XST_SUCCESS) {
		return XST_FAILURE;
	}

	xil_printf("FlashID=0x%x 0x%x 0x%x\n\r", ReadBuffer_gemini[1], ReadBuffer_gemini[2],
		   ReadBuffer_gemini[3]);

	return XST_SUCCESS;
}


int main_gemini() {
    int Status;
    XQspiPs_Config *QspiConfig;
    u8 StatusReg1;
    u32 LqspiConfigReg;

    xil_printf("QSPI Linear Mode Test for s25fl256s\r\n");

    // 1. Initialize QSPI Peripheral
    QspiConfig = XQspiPs_LookupConfig(QSPI_DEVICE_ID);
    if (NULL == QspiConfig) {
        xil_printf("Error: QSPI LookupConfig failed!\r\n");
        return XST_FAILURE;
    }

    Status = XQspiPs_CfgInitialize(&QspiInstance, QspiConfig, QspiConfig->BaseAddress);
    if (Status != XST_SUCCESS) {
        xil_printf("Error: QSPI CfgInitialize failed!\r\n");
        return XST_FAILURE;
    }

    // Perform self-test to ensure hardware is functional
    Status = XQspiPs_SelfTest(&QspiInstance);
    if (Status != XST_SUCCESS) {
        xil_printf("Error: QSPI SelfTest failed!\r\n");
        return XST_FAILURE;
    }

    // Set QSPI options: Manual Start, Manual CS, Prescaler (e.g., divide by 8 for 100MHz -> 12.5MHz)
    // Adjust prescaler based on your QSPI clock and flash max frequency
    XQspiPs_SetOptions(&QspiInstance, XQSPIPS_MANUAL_START_OPTION | \
                                      XQSPIPS_FORCE_SSELECT_OPTION | \
                                      XQSPIPS_HOLD_B_DRIVE_OPTION); // HOLD_B is important for Quad mode

    // Set clock: QSPI_CLK = PERIPH_CLK / (Prescaler+1)
    // Example: If QSPI_REF_CLK is 100MHz, DivBy8 gives 12.5MHz. Max for s25fl256s can be much higher.
    // For initial setup, a slower clock is safer.
    XQspiPs_SetClkPrescaler(&QspiInstance, XQSPIPS_CLK_PRESCALE_32);

    // De-select the flash
    XQspiPs_SetSlaveSelect(&QspiInstance);

    xil_printf("QSPI Initialized.\r\n");

    FlashReadID_ab();

    // 2. Configure Flash Device (s25fl256s)

    // Enable Quad Mode (Set QE bit in Status Register 1)
    // Read Status Register 1
    WaitForFlashReady(&QspiInstance);
    QspiFlashReadCommand(&QspiInstance, S25FL_CMD_READ_STATUS_REG1, &StatusReg1, 1);
    xil_printf("Status Register 1 before QE set: 0x%02X\r\n", StatusReg1);

    if ((StatusReg1 & S25FL_SR1_QUAD_ENABLE_MASK) == 0) {
        xil_printf("QE bit not set. Setting QE bit...\r\n");
        StatusReg1 |= S25FL_SR1_QUAD_ENABLE_MASK;
        QspiFlashSetReg(&QspiInstance, S25FL_CMD_WRITE_STATUS_REG1, StatusReg1);

        // Verify QE bit
        WaitForFlashReady(&QspiInstance);
        QspiFlashReadCommand(&QspiInstance, S25FL_CMD_READ_STATUS_REG1, &StatusReg1, 1);
        if ((StatusReg1 & S25FL_SR1_QUAD_ENABLE_MASK) == 0) {
            xil_printf("Error: Failed to set QE bit! SR1: 0x%02X\r\n", StatusReg1);
            return XST_FAILURE;
        }
        xil_printf("QE bit set successfully. SR1: 0x%02X\r\n", StatusReg1);
    } else {
        xil_printf("QE bit already set. SR1: 0x%02X\r\n", StatusReg1);
    }

    // Enter 4-Byte Addressing Mode (Volatile, needs to be done on each boot)
    // Note: For s25fl256s, the non-volatile bit ADS in CR3[0] could also be used.
    //       Using EN4B (0xB7) command is simpler for volatile setup.
    xil_printf("Entering 4-Byte Address Mode...\r\n");
    WaitForFlashReady(&QspiInstance);
    QspiFlashSendCommand(&QspiInstance, S25FL_CMD_WRITE_ENABLE, NULL, 0);
    WaitForFlashReady(&QspiInstance);
    QspiFlashSendCommand(&QspiInstance, S25FL_CMD_ENTER_4BYTE_ADDR, NULL, 0);
    WaitForFlashReady(&QspiInstance); // Ensure command is processed
    xil_printf("Entered 4-Byte Address Mode.\r\n");


    // 3. Configure Zynq QSPI Controller for Linear Mode

    // Read command: 0xEC (4-QIOR - Quad I/O Fast Read, 4-byte address)
    // Dummy cycles: For 0xEC, s25fl256s typically needs 6 dummy cycles by default.
    //               This can be configured in the flash's Configuration Register 2 (CR2NV/CR2V Bits 2:0 for Read Dummy Cycle)
    //               Let's assume default 6 dummy clocks. (Check s25fl256s datasheet, Table for 0xEC command)
    // Mode bits: 0xEC typically does NOT use mode bits after address unless MBR (Mode Bit Reset) in CR2 is set.
    //            Assume default (MBR=0), so no mode bits.

    // Build LQSPI Configuration Register value
    // Bits 31-24: INST code (0xEC)
    // Bit 23:     Reserved
    // Bits 22-19: ADDR_BYTES (0b0011 for 4 bytes) -> This encoding is WRONG for the API.
    //             The API `XQspiPs_SetLqspiConfigReg` takes separate parameters.

    // This function is not directly available in standard xqspips.h for Zynq-7000.
    // We need to write to the LQSPI_CFG register (offset 0xA0) manually.
    // XQspiPs_LqspiRead() is for initiating reads, not configuring.
    // The function `XQspiPs_SetLqspiConfigReg()` is available in newer drivers or ZynqMP.
    // For Zynq-7000, you'd directly write to XQSPIPS_LQSPI_CR_OFFSET (0xA0)
    // And then enable LQSPI mode in XQSPIPS_CR_OFFSET (0x00)

    // LQSPI_CFG register fields (Offset 0xA0 from QSPI base)
    // INST_CODE      [31:24] : Instruction for read (e.g., 0xEC)
    // ADDR_TYPE      [21:20] : 00=standard, 01=dual, 10=quad, 11=reserved (address transmission type)
    // DATA_TYPE      [18:17] : 00=standard, 01=dual, 10=quad, 11=reserved (data transmission type)
    // DUMMY_CYCLES   [15:13] : Number of dummy clock cycles (000 = 0, 001 = 1 ... 111 = 7)
    //                        The actual number might be (val+1)*2 or directly val. CHECK TRM!
    //                        Zynq-7000 TRM UG585 v1.12.2 Table 17-4: LQSPI_CFG
    //                        Bits 15:13 DUMMY_CLK_CYC: Number of dummy clock cycles (0 to 7)
    //                        For 0xEC, if it's 6 dummy cycles, this field is 0b110.
    // MODE_EN        [12]    : Mode bit enable (0=disable, 1=enable)
    // MODE_ON        [11]    : Send mode bits every time (1) or only after 0xA5 (0)
    // MODE_DATA      [7:0]   : Mode data to send (e.g. 0xA0, 0xA5 for continuous read)
    // TWO_MEM        [9]     : Two memories enable for stacked config (0 = single flash)
    // SEP_BUS        [8]     : Separate bus enable for stacked config (0 = shared bus)
    // ADDR_3_4_BYTE  [6]     : 0 = 3-byte address, 1 = 4-byte address

    LqspiConfigReg = (S25FL_CMD_4QIOR << XQSPIPS_LQSPI_CR_INST_CODE_SHIFT) |      // Instruction
                     (XQSPIPS_LQSPI_CR_ADDR_QUAD << XQSPIPS_LQSPI_CR_ADDR_TYPE_SHIFT) | // Address on 4 lines
                     (XQSPIPS_LQSPI_CR_DATA_QUAD << XQSPIPS_LQSPI_CR_DATA_TYPE_SHIFT) | // Data on 4 lines
                     (6 << XQSPIPS_LQSPI_CR_DUMMY_CYCLES_SHIFT) |         // 6 Dummy Cycles
                     (0 << XQSPIPS_LQSPI_CR_MODE_EN_SHIFT) |              // Mode bits disabled (for 0xEC default)
                     // (0xA0 << XQSPIPS_LQSPI_CR_MODE_DATA_SHIFT) | // Mode data (if enabled)
                     (1 << XQSPIPS_LQSPI_CR_ADDR_3_4_BYTE_SHIFT);        // 4-byte addressing

    XQspiPs_WriteReg(QspiInstance.Config.BaseAddress, XQSPIPS_LQSPI_CR_OFFSET, LqspiConfigReg);
    xil_printf("LQSPI_CFG (0xA0) set to: 0x%08X\r\n", LqspiConfigReg);

    // Enable LQSPI mode in the main QSPI Configuration Register (CR, offset 0x00)
    // Set CR[LQSPI_EN] (bit 30) and clear CR[MAN_START_EN] (bit 14)
    u32 ConfigReg = XQspiPs_ReadReg(QspiInstance.Config.BaseAddress, XQSPIPS_CR_OFFSET);
    ConfigReg |= XQSPIPS_CR_LQSPI_EN_MASK;    // Enable Linear QSPI mode
    ConfigReg &= ~XQSPIPS_CR_MAN_START_EN_MASK; // Disable manual start
    XQspiPs_WriteReg(QspiInstance.Config.BaseAddress, XQSPIPS_CR_OFFSET, ConfigReg);
    xil_printf("QSPI_CR (0x00) set to: 0x%08X\r\n", ConfigReg);

    xil_printf("QSPI configured for Linear Mode.\r\n");

    // 4. Access Flash via Linear Address Space
    volatile u8 *FlashPtr = (volatile u8 *)QSPI_FLASH_LINEAR_BASEADDR;

    // Example: Read first few bytes
    xil_printf("Reading from QSPI Linear Address Space (0x%08X):\r\n", (u32)FlashPtr);
    for (int i = 0; i < 16; i++) {
        xil_printf("0x%02X ", FlashPtr[i]);
        if ((i+1)%8 == 0) xil_printf("\r\n");
    }
    if (16%8 !=0) xil_printf("\r\n");

    // Example: Read from an offset (e.g., 17MB, which requires 4-byte addressing)
    u32 offset = 0x1100000; // 17MB
    xil_printf("Reading from QSPI Linear Address Space (0x%08X + 0x%X):\r\n", (u32)FlashPtr, offset);
    for (int i = 0; i < 16; i++) {
        xil_printf("0x%02X ", FlashPtr[offset + i]);
        if ((i+1)%8 == 0) xil_printf("\r\n");
    }
    if (16%8 !=0) xil_printf("\r\n");

    xil_printf("QSPI Linear Mode Test Complete.\r\n");

    // To disable Linear mode and go back to I/O mode:
    // ConfigReg = XQspiPs_ReadReg(QspiInstance.Config.BaseAddress, XQSPIPS_CR_OFFSET);
    // ConfigReg &= ~XQSPIPS_CR_LQSPI_EN_MASK; // Disable Linear QSPI
    // ConfigReg |= XQSPIPS_CR_MAN_START_EN_MASK; // Re-enable manual start for polled transfers
    // XQspiPs_WriteReg(QspiInstance.Config.BaseAddress, XQSPIPS_CR_OFFSET, ConfigReg);
    //
    // And optionally send EXIT 4-BYTE ADDR command (0xE9) if needed
    // WaitForFlashReady(&QspiInstance);
    // QspiFlashSendCommand(&QspiInstance, S25FL_CMD_WRITE_ENABLE, NULL, 0);
    // WaitForFlashReady(&QspiInstance);
    // QspiFlashSendCommand(&QspiInstance, S25FL_CMD_EXIT_4BYTE_ADDR, NULL, 0);
    // WaitForFlashReady(&QspiInstance);
    // xil_printf("Exited 4-Byte Address Mode, back to I/O mode.\r\n");


    return XST_SUCCESS;
}
