#include "xparameters.h"
#include "xqspips.h"
#include "xil_printf.h"
#include "xstatus.h"

// Define QSPI Device ID (from xparameters.h)
#define QSPI_DEVICE_ID      XPAR_XQSPIPS_0_DEVICE_ID

// QSPI Flash Commands
#define READ_ID_CMD         0x9F // JEDEC Read ID
#define REMS_CMD            0x90 // Read Electronic Manufacturer & Device ID

// Buffer sizes and command structure for REMS
#define REMS_COMMAND_SIZE         1  // Command byte (0x90)
#define REMS_ADDR_BYTES           3  // 3 address bytes (typically 0x000000)
#define REMS_DUMMY_BYTES_AFTER_ADDR 1  // 1 dummy byte after address before data
#define REMS_DATA_SIZE            2  // Manufacturer ID (1 byte) + Device ID (1 byte)

// Total bytes in the REMS transaction for PolledTransfer
// We send: CMD + ADDR_BYTES + DUMMY_BYTE_AFTER_ADDR
// We then need to clock for REMS_DATA_SIZE bytes to receive them.
// So, total bytes clocked = CMD + ADDR + DUMMY_AFTER_ADDR + DATA_SIZE
#define TOTAL_REMS_XFER_SIZE (REMS_COMMAND_SIZE + REMS_ADDR_BYTES + REMS_DUMMY_BYTES_AFTER_ADDR + REMS_DATA_SIZE)

// QSPI Instance
static XQspiPs QspiInstance;

// Buffers
// For REMS:
// WriteBuffer: holds the command, address bytes, dummy byte, and then further dummy bytes for clocking in the ID
// ReadBuffer: stores the data read from flash
u8 WriteBuffer_REMS[TOTAL_REMS_XFER_SIZE];
u8 ReadBuffer_REMS[TOTAL_REMS_XFER_SIZE];

// Helper function to send a simple QSPI command (typically 1 byte)
// Assumes XQSPIPS_MANUAL_START_OPTION and XQSPIPS_HOLD_B_DRIVE_OPTION are set
static int SendFlashCommand(XQspiPs *QspiInstancePtr, u8 CommandByte) {
    u8 TxBuffer[1];
    u8 RxBuffer[1]; // We don't care about Rx data for these simple commands
    int Status;

    TxBuffer[0] = CommandByte;

    Status = XQspiPs_PolledTransfer(QspiInstancePtr, TxBuffer, RxBuffer, 1);
    if (Status != XST_SUCCESS) {
        xil_printf("ERROR: Failed to send command 0x%02X. Status: %d\n\r", CommandByte, Status);
    }
    return Status;
}

// Function to perform a software reset on the S25FL256S
static int SoftwareResetFlash(XQspiPs *QspiInstancePtr) {
    int Status;

    xil_printf("Performing flash software reset...\n\r");

    // Send Reset Enable (0x66)
    Status = SendFlashCommand(QspiInstancePtr, 0x66);
    if (Status != XST_SUCCESS) {
        xil_printf("Flash Reset Enable (0x66) failed.\n\r");
        return Status;
    }
    xil_printf("Flash Reset Enable (0x66) sent.\n\r");

    // Send Reset Memory (0x99)
    Status = SendFlashCommand(QspiInstancePtr, 0x99);
    if (Status != XST_SUCCESS) {
        xil_printf("Flash Reset Memory (0x99) failed.\n\r");
        return Status;
    }
    xil_printf("Flash Reset Memory (0x99) sent.\n\r");

    // Wait for flash recovery time (tRST). Datasheet: S25FL256S typical 35us, max 50ms.
    // Use a simple busy loop. Adjust count for your CPU clock if needed for ~50ms.
    // For 111 MHz, 50ms is approx 5.5 million cycles.
    // This loop is very approximate.
    xil_printf("Waiting for flash reset recovery (approx 50ms)...\n\r");
    for (volatile int i = 0; i < 6000000; ++i) {
        // Busy wait
    }
    xil_printf("Flash reset sequence complete.\n\r");
    return XST_SUCCESS;
}

// Helper function to Read Status Register 1 (SR1V) - Command 0x05
// Returns XST_SUCCESS or XST_FAILURE, and fills *StatusRegVal
static int ReadFlashStatusRegister1(XQspiPs *QspiInstancePtr, u8 *StatusRegVal) {
    u8 TxBuffer[1];
    u8 RxBuffer[2]; // Command (1 byte) + Status Data (1 byte) = 2 bytes total transaction
    int Status;

    TxBuffer[0] = 0x05; // Read Status Register-1 command

    // Pre-fill RxBuffer to clearly see what's received
    RxBuffer[0] = 0xAA; // Will contain echo of command or garbage
    RxBuffer[1] = 0xBB; // Should receive the status register value

    Status = XQspiPs_PolledTransfer(QspiInstancePtr, TxBuffer, RxBuffer, 2);
    if (Status != XST_SUCCESS) {
        xil_printf("ERROR: PolledTransfer for Read Status Register 1 (0x05) failed. Status: %d\n\r", Status);
        return XST_FAILURE;
    }

    *StatusRegVal = RxBuffer[1]; // The actual status data
    xil_printf("Read Status Register 1 (0x05) successful. Raw Rx: 0x%02X 0x%02X. SR1V: 0x%02X\n\r",
               RxBuffer[0], RxBuffer[1], *StatusRegVal);
    return XST_SUCCESS;
}

// Helper function to Read Configuration Register 1 (CR1V) - Command 0x35
// Returns XST_SUCCESS or XST_FAILURE, and fills *ConfigRegVal
static int ReadFlashConfigRegister1(XQspiPs *QspiInstancePtr, u8 *ConfigRegVal) {
    u8 TxBuffer[1];
    u8 RxBuffer[2]; // Command (1 byte) + Config Data (1 byte) = 2 bytes total transaction
    int Status;

    TxBuffer[0] = 0x35; // Read Configuration Register-1 command

    RxBuffer[0] = 0xCC;
    RxBuffer[1] = 0xDD;

    Status = XQspiPs_PolledTransfer(QspiInstancePtr, TxBuffer, RxBuffer, 2);
    if (Status != XST_SUCCESS) {
        xil_printf("ERROR: PolledTransfer for Read Config Register 1 (0x35) failed. Status: %d\n\r", Status);
        return XST_FAILURE;
    }

    *ConfigRegVal = RxBuffer[1]; // The actual config data
    xil_printf("Read Config Register 1 (0x35) successful. Raw Rx: 0x%02X 0x%02X. CR1V: 0x%02X\n\r",
               RxBuffer[0], RxBuffer[1], *ConfigRegVal);
    return XST_SUCCESS;
}

int main_rems() {
    int Status;
    XQspiPs_Config *QspiConfig;

    xil_printf("--- QSPI REMS Read Test for S25FL256S ---\n\r");

    // 1. Initialize the QSPI driver
    QspiConfig = XQspiPs_LookupConfig(QSPI_DEVICE_ID);
    if (NULL == QspiConfig) {
        xil_printf("ERROR: XQspiPs_LookupConfig failed.\n\r");
        return XST_FAILURE;
    }

    Status = XQspiPs_CfgInitialize(&QspiInstance, QspiConfig, QspiConfig->BaseAddress);
    if (Status != XST_SUCCESS) {
        xil_printf("ERROR: XQspiPs_CfgInitialize failed. Status: %d\n\r", Status);
        return XST_FAILURE;
    }

    // 2. Perform self-test
    Status = XQspiPs_SelfTest(&QspiInstance);
    if (Status != XST_SUCCESS) {
        xil_printf("ERROR: QSPI Self Test failed. Status: %d\n\r", Status);
        return XST_FAILURE;
    }
    xil_printf("QSPI Self Test Passed.\n\r");

    // 3. Set QSPI options
    Status = XQspiPs_SetOptions(&QspiInstance, XQSPIPS_MANUAL_START_OPTION |
                                              XQSPIPS_HOLD_B_DRIVE_OPTION);
    if (Status != XST_SUCCESS) {
        xil_printf("ERROR: XQspiPs_SetOptions failed. Status: %d\n\r", Status);
        return XST_FAILURE;
    }

    // 4. Set QSPI Clock Prescaler
    xil_printf("QSPI Input Clock Freq: %u Hz\n\r", QspiConfig->InputClockHz);
    Status = XQspiPs_SetClkPrescaler(&QspiInstance, XQSPIPS_CLK_PRESCALE_32); // Adjust as needed
    if (Status != XST_SUCCESS) {
        xil_printf("ERROR: XQspiPs_SetClkPrescaler failed. Status: %d\n\r", Status);
        return XST_FAILURE;
    }
     xil_printf("QSPI Prescaler set. Effective QSPI clock: ~%u Hz\n\r",
                   QspiConfig->InputClockHz / (2 * (XQspiPs_GetClkPrescaler(&QspiInstance) + 1)));



    Status = SoftwareResetFlash(&QspiInstance);
    if (Status != XST_SUCCESS) {
        xil_printf("Software Reset Flash failed. Aborting.\n\r");
        return XST_FAILURE;
    }
    u8 status_reg1_val;
        u8 config_reg1_val;

        xil_printf("Reading Flash Status and Configuration Registers...\n\r");

        Status = ReadFlashStatusRegister1(&QspiInstance, &status_reg1_val);
        if (Status == XST_SUCCESS) {
            xil_printf("  Flash Status Register 1 (SR1V) = 0x%02X\n\r", status_reg1_val);
            // For S25FL-S family (e.g., S25FL256S), SR1V bit 0 is WIP (Write In Progress)
            // (Some other flash families use SR1V bit 0 for SRWD)
            if (status_reg1_val & 0x01) { // Check WIP bit
                xil_printf("    WARNING: Flash is BUSY (WIP=1)!\n\r");
            } else {
                xil_printf("    Flash is READY (WIP=0).\n\r");
            }
            if (status_reg1_val & 0x02) { // Check WEL bit
                xil_printf("    Write Enable Latch (WEL) is SET.\n\r");
            } else {
                xil_printf("    Write Enable Latch (WEL) is CLEAR.\n\r");
            }
            // Other bits in SR1V are protection bits (BP0-BP2, TBPROT, SEC, SRP0)
            // Usually 0x00 after reset if no protection is set.
        } else {
            xil_printf("  Failed to read Status Register 1. Aborting further REMS tests.\n\r");
            return XST_FAILURE;
        }

        Status = ReadFlashConfigRegister1(&QspiInstance, &config_reg1_val);
        if (Status == XST_SUCCESS) {
            xil_printf("  Flash Configuration Register 1 (CR1V) = 0x%02X\n\r", config_reg1_val);
            // CR1V bit 1 is QUAD (0 = SPI, 1 = QPI)
            if (config_reg1_val & 0x02) {
                xil_printf("    CRITICAL: Flash is in QUAD (QPI) mode (CR1V.QUAD=1)!\n\r");
                xil_printf("    This is likely why standard SPI REMS (0x90) is failing.\n\r");
            } else {
                xil_printf("    Flash is in SPI mode (CR1V.QUAD=0).\n\r");
            }
            // CR1V bits 5:4 are LC1:LC0 (Latency Code for dummy cycles on array reads)
            // Default is 00b. Usually doesn't affect ID/Status/Config reads.
            u8 latency_code = (config_reg1_val >> 4) & 0x03;
            xil_printf("    Latency Code (LC1:LC0) = %d (0x%X)\n\r", latency_code, latency_code);

        } else {
            xil_printf("  Failed to read Configuration Register 1. Aborting further REMS tests.\n\r");
            return XST_FAILURE;
        }

        // Now proceed with your separate REMS read attempts for Manufacturer and Device ID
        // (The code for this part from the previous step)
        // --- Test reading Manufacturer ID (A0=0) ---
        xil_printf("Attempting to read Manufacturer ID (REMS, Addr LSB=0x00)...\n\r");
        // ... (your existing code for reading MFR ID with Addr LSB=0) ...

        // --- Test reading Device ID (A0=1) ---
        xil_printf("Attempting to read Device ID (REMS, Addr LSB=0x01)...\n\r");
        // ... (your existing code for reading DEV ID with Addr LSB=1) ...

        xil_printf("--- QSPI REMS Test with Register Checks Complete ---\n\r");
        return XST_SUCCESS;}
