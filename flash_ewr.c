#include "xparameters.h"
#include "xqspips.h"
#include "xil_printf.h"
#include "xstatus.h"
#include "sleep.h" // For usleep (if available and configured in BSP) or use a busy loop

// QSPI Device ID
#define QSPI_DEVICE_ID      XPAR_XQSPIPS_0_DEVICE_ID // Ensure this matches your xparameters.h

// Flash Commands
#define WRITE_ENABLE_CMD    0x06
#define WRITE_DISABLE_CMD   0x04
#define READ_STATUS_REG1_CMD 0x05
#define READ_CONFIG_REG1_CMD 0x35 // Though not used in this specific test flow
#define SECTOR_ERASE_4KB_CMD 0x20
#define PAGE_PROGRAM_CMD    0x02
#define FAST_READ_CMD       0x0B
#define READ_JEDEC_ID_CMD   0x9F // Though not used in this specific test flow

// Flash Properties
#define FLASH_SECTOR_SIZE       (4 * 1024)
#define FLASH_PAGE_SIZE         256
#define FLASH_TEST_ADDRESS      0x00010000 // Ensure this address is safe to erase/write
#define MAX_TEST_BYTES          32         // Max bytes for our test arrays

// Status Register Bits
#define SR_WIP_BIT              (1 << 0)  // Write In Progress
#define SR_WEL_BIT              (1 << 1)  // Write Enable Latch

static XQspiPs QspiInstance;
static u8 WriteDataBuffer[MAX_TEST_BYTES]; // Global to avoid large stack arrays in main
static u8 ReadDataBuffer[MAX_TEST_BYTES];  // Global

// ==============================================================================
// Helper Function: FlashExecInstruction (Generic QSPI command execution)
// ==============================================================================
static int FlashExecInstruction(XQspiPs *QspiInstancePtr, u8 Command,
                                u8 *TxDataAfterCmd, int NumTxDataBytesAfterCmd,
                                u8 *RxDataBuffer, int NumRxDataBytesToRead,
                                int TotalBytesInTransaction) {
    if (TotalBytesInTransaction <= 0) {
        xil_printf("ERROR: FlashExecInstruction TotalBytesInTransaction must be > 0.\n\r");
        return XST_FAILURE;
    }
    if ((1 + NumTxDataBytesAfterCmd + NumRxDataBytesToRead) > TotalBytesInTransaction && NumRxDataBytesToRead > 0) {
         // This check is a bit simplistic if there are dummy bytes involved that are not part of TxDataAfterCmd or RxDataBuffer
         // For now, assume TotalBytesInTransaction correctly accounts for all phases.
    }


    u8 FullWriteBuffer[TotalBytesInTransaction];
    u8 FullReadBuffer[TotalBytesInTransaction]; // XQspiPs_PolledTransfer needs a read buffer of this size
    int Status;

    // 1. Prepare the full write buffer
    FullWriteBuffer[0] = Command;

    if (TxDataAfterCmd && NumTxDataBytesAfterCmd > 0) {
        if ((1 + NumTxDataBytesAfterCmd) > TotalBytesInTransaction) {
            xil_printf("ERROR: Command + TxDataAfterCmd exceeds TotalBytesInTransaction.\n\r");
            return XST_FAILURE;
        }
        for (int i = 0; i < NumTxDataBytesAfterCmd; i++) {
            FullWriteBuffer[1 + i] = TxDataAfterCmd[i];
        }
    }

    // Fill the rest of FullWriteBuffer with 0x00 (dummy bytes sent by master during slave TX or processing)
    // Start filling from after Command and TxDataAfterCmd
    for (int i = (1 + NumTxDataBytesAfterCmd); i < TotalBytesInTransaction; i++) {
        FullWriteBuffer[i] = 0x00; // Or 0xFF, usually doesn't matter for dummy clocks
    }

    // 2. Perform the QSPI transfer
    Status = XQspiPs_PolledTransfer(QspiInstancePtr, FullWriteBuffer, FullReadBuffer, TotalBytesInTransaction);
    if (Status != XST_SUCCESS) {
        xil_printf("ERROR: FlashExecInstruction PolledTransfer failed for cmd 0x%02X. Status: %d\n\r", Command, Status);
        // xil_printf("  Sent: "); for(int k=0; k<TotalBytesInTransaction; k++) xil_printf("%02X ", FullWriteBuffer[k]); xil_printf("\n\r");
        return XST_FAILURE;
    }

    // 3. Copy received data (if any) to the output buffer
    if (RxDataBuffer && NumRxDataBytesToRead > 0) {
        // Data is assumed to be at the end of the FullReadBuffer
        int rx_data_start_index_in_full_read = TotalBytesInTransaction - NumRxDataBytesToRead;
        if (rx_data_start_index_in_full_read < 0) {
            xil_printf("ERROR: Calculated rx_data_start_index < 0. Logic error.\n\r");
            return XST_FAILURE;
        }
        for (int i = 0; i < NumRxDataBytesToRead; i++) {
            RxDataBuffer[i] = FullReadBuffer[rx_data_start_index_in_full_read + i];
        }
    }
    return XST_SUCCESS;
}

// ==============================================================================
// Flash Operation Functions (using FlashExecInstruction)
// ==============================================================================
static int ReadFlashStatusReg1(XQspiPs *QspiInstancePtr, u8 *StatusRegVal) {
    // Command (1 byte) + Status Data (1 byte) = 2 bytes total transaction
    return FlashExecInstruction(QspiInstancePtr, READ_STATUS_REG1_CMD,
                                NULL, 0,  // No TxDataAfterCmd
                                StatusRegVal, 1, // Rx 1 byte
                                2); // Total 2 bytes in transaction
}

static int WriteEnable(XQspiPs *QspiInstancePtr) {
    // Command (1 byte) = 1 byte total transaction
    return FlashExecInstruction(QspiInstancePtr, WRITE_ENABLE_CMD,
                                NULL, 0,  // No TxDataAfterCmd
                                NULL, 0,  // No RxData
                                1); // Total 1 byte in transaction
}

static int WriteDisable(XQspiPs *QspiInstancePtr) {
    return FlashExecInstruction(QspiInstancePtr, WRITE_DISABLE_CMD, NULL, 0, NULL, 0, 1);
}

static int IsFlashBusy(XQspiPs *QspiInstancePtr) {
    u8 StatusReg;
    if (ReadFlashStatusReg1(QspiInstancePtr, &StatusReg) != XST_SUCCESS) {
        xil_printf("IsFlashBusy: Failed to read status register, assuming busy.\n\r");
        return 1; // Assume busy on error
    }
    return (StatusReg & SR_WIP_BIT) ? 1 : 0;
}

static int PollUntilFlashReady(XQspiPs *QspiInstancePtr) {
    int Count = 0;
    const int TimeoutCount = 5000; // Approx 5 seconds if usleep(1000)
    // xil_printf("Polling flash busy status...\n\r"); // Can be verbose
    while (IsFlashBusy(QspiInstancePtr)) {
        usleep(1000); // 1ms delay. Requires #include "sleep.h" and BSP config.
                      // If usleep not available: for(volatile int d=0; d<50000; d++); (adjust loop for delay)
        Count++;
        if (Count > TimeoutCount) {
            xil_printf("ERROR: Flash busy timeout after %dms.\n\r", TimeoutCount);
            return XST_FAILURE;
        }
    }
    // xil_printf("Flash is ready (polled %d times).\n\r", Count); // Can be verbose
    return XST_SUCCESS;
}

static int SectorErase4KB(XQspiPs *QspiInstancePtr, u32 Address) {
    u8 AddrBytes[3];
    AddrBytes[0] = (Address >> 16) & 0xFF;
    AddrBytes[1] = (Address >> 8) & 0xFF;
    AddrBytes[2] = Address & 0xFF;

    // Command (1) + 3 ADDR bytes = 4 bytes total transaction
    return FlashExecInstruction(QspiInstancePtr, SECTOR_ERASE_4KB_CMD,
                                AddrBytes, 3, // Tx AddrBytes after command
                                NULL, 0,     // No RxData
                                1 + 3);      // Total 4 bytes
}

static int PageProgram(XQspiPs *QspiInstancePtr, u32 Address, u8 *Data, u16 NumBytes) {
    if (NumBytes == 0 || NumBytes > FLASH_PAGE_SIZE) {
        xil_printf("ERROR: Invalid number of bytes for PageProgram (%d).\n\r", NumBytes);
        return XST_FAILURE;
    }

    u8 TxPayload[3 + NumBytes]; // 3 Address bytes + Data
    TxPayload[0] = (Address >> 16) & 0xFF;
    TxPayload[1] = (Address >> 8) & 0xFF;
    TxPayload[2] = Address & 0xFF;
    for (int i = 0; i < NumBytes; i++) {
        TxPayload[3 + i] = Data[i];
    }

    // Command (1) + TxPayload (3 ADDR + NumBytes DATA)
    // Total Bytes = 1 + 3 + NumBytes
    return FlashExecInstruction(QspiInstancePtr, PAGE_PROGRAM_CMD,
                                TxPayload, 3 + NumBytes,
                                NULL, 0,
                                1 + 3 + NumBytes);
}

static int FastRead(XQspiPs *QspiInstancePtr, u32 Address, u8 *Buffer, u16 NumBytesToRead) {
    u8 TxPayloadAfterCmd[4]; // 3 Address bytes + 1 Dummy byte
    TxPayloadAfterCmd[0] = (Address >> 16) & 0xFF;
    TxPayloadAfterCmd[1] = (Address >> 8) & 0xFF;
    TxPayloadAfterCmd[2] = Address & 0xFF;
    TxPayloadAfterCmd[3] = 0x00; // Dummy byte for Fast Read

    // CMD (1) + ADDR (3) + DUMMY (1) + DATA (NumBytesToRead)
    // Total Bytes = 1 + 4 (TxPayloadAfterCmd) + NumBytesToRead
    return FlashExecInstruction(QspiInstancePtr, FAST_READ_CMD,
                                TxPayloadAfterCmd, 4,
                                Buffer, NumBytesToRead,
                                1 + 4 + NumBytesToRead);
}


// ==============================================================================
// Main Test Function
// ==============================================================================
int main_flash_rw_test() {
    int Status;
    XQspiPs_Config *QspiConfig;
    u8 StatusRegVal;

    xil_printf("--- QSPI Flash Erase/Write/Read Test (Variable Length PP) ---\n\r");

    // 1. Initialize QSPI
    QspiConfig = XQspiPs_LookupConfig(QSPI_DEVICE_ID);
    if (!QspiConfig) {
        xil_printf("ERROR: XQspiPs_LookupConfig failed for Device ID: 0x%X\n\r", QSPI_DEVICE_ID);
        return XST_FAILURE;
    }
    Status = XQspiPs_CfgInitialize(&QspiInstance, QspiConfig, QspiConfig->BaseAddress);
    if (Status != XST_SUCCESS) {
        xil_printf("ERROR: XQspiPs_CfgInitialize failed. Status: %d\n\r", Status);
        return XST_FAILURE;
    }
    Status = XQspiPs_SelfTest(&QspiInstance);
    if (Status != XST_SUCCESS) {
        xil_printf("ERROR: QSPI Self Test failed. Status: %d\n\r", Status);
        return XST_FAILURE;
    }
    Status = XQspiPs_SetOptions(&QspiInstance, XQSPIPS_MANUAL_START_OPTION | XQSPIPS_HOLD_B_DRIVE_OPTION);
    if (Status != XST_SUCCESS) {
        xil_printf("ERROR: XQspiPs_SetOptions failed. Status: %d\n\r", Status);
        return XST_FAILURE;
    }
    // Set your preferred prescaler, e.g., XQSPIPS_CLK_PRESCALE_8 or XQSPIPS_CLK_PRESCALE_4
    // Based on your previous output, input clock is ~111MHz.
    // XQSPIPS_CLK_PRESCALE_8 -> ~111/(2*4) = ~13.8 MHz
    // XQSPIPS_CLK_PRESCALE_4 -> ~111/(2*2.5) -> ~111/(2*3) = ~18.5 MHz (Prescaler is (RegVal+1)*2)
    // The driver uses XQspiPs_SetClkPrescaler(InstancePtr, XQSPIPS_CLK_PRESCALE_X);
    // XQSPIPS_CLK_PRESCALE_8  means RegVal = 3. Clock = Input/(2*(3+1)) = Input/8
    // XQSPIPS_CLK_PRESCALE_4  means RegVal = 1. Clock = Input/(2*(1+1)) = Input/4
    // Your "Effective clock: ~18518519 Hz" from "QSPI Input Clock Freq: 111111115 Hz"
    // means prescaler was 111111115 / (2 * 18518519) = 111111115 / 37037038 = ~3. So RegVal was 2 (XQSPIPS_CLK_PRESCALE_6)
    // Let's try XQSPIPS_CLK_PRESCALE_8 for safety, then XQSPIPS_CLK_PRESCALE_4 if that works.
    Status = XQspiPs_SetClkPrescaler(&QspiInstance, XQSPIPS_CLK_PRESCALE_8);
    if (Status != XST_SUCCESS) {
        xil_printf("ERROR: XQspiPs_SetClkPrescaler failed. Status: %d\n\r", Status);
        return XST_FAILURE;
    }
    xil_printf("QSPI Initialized. Input Clk: %u Hz, QSPI Clk: ~%u Hz\n\r",
               QspiConfig->InputClockHz,
               QspiConfig->InputClockHz / (2 * (XQspiPs_GetClkPrescaler(&QspiInstance) + 1)));


    // 2. Check initial status and ensure flash is ready
    if (PollUntilFlashReady(&QspiInstance) != XST_SUCCESS) return XST_FAILURE;
    Status = ReadFlashStatusReg1(&QspiInstance, &StatusRegVal);
    if (Status != XST_SUCCESS) return XST_FAILURE;
    xil_printf("Initial Flash Status Register 1: 0x%02X\n\r", StatusRegVal);


    // 3. Test Page Program with different lengths
    int bytes_to_program_tests[] = {1, 2, 3, 4, 5, 6, 7, 8, 12, 16, 20, 32};
    int num_length_tests = sizeof(bytes_to_program_tests) / sizeof(bytes_to_program_tests[0]);
    int overall_test_status = XST_SUCCESS;

    for (int test_idx = 0; test_idx < num_length_tests; test_idx++) {
        u16 current_num_bytes_to_program = bytes_to_program_tests[test_idx];
        if (current_num_bytes_to_program > MAX_TEST_BYTES) {
            xil_printf("Skipping test for %d bytes, exceeds MAX_TEST_BYTES (%d)\n\r",
                       current_num_bytes_to_program, MAX_TEST_BYTES);
            continue;
        }

        xil_printf("\n--- Testing Page Program with %u bytes ---\n\r", current_num_bytes_to_program);

        // A. Send WREN for Erase
        if (WriteEnable(&QspiInstance) != XST_SUCCESS) { overall_test_status = XST_FAILURE; break; }
        if (PollUntilFlashReady(&QspiInstance) != XST_SUCCESS) { overall_test_status = XST_FAILURE; break; } // Ensure WEL took (check not explicitly done here, but Poll waits for WIP=0)

        // B. Erase Sector
        xil_printf("Erasing 4KB sector at 0x%08lX for %u byte test...\n\r", (unsigned long)FLASH_TEST_ADDRESS, current_num_bytes_to_program);
        if (SectorErase4KB(&QspiInstance, FLASH_TEST_ADDRESS) != XST_SUCCESS) { overall_test_status = XST_FAILURE; break; }
        if (PollUntilFlashReady(&QspiInstance) != XST_SUCCESS) { overall_test_status = XST_FAILURE; break; }
        xil_printf("Sector erase complete.\n\r");

        // C. Prepare data for programming
        for (int i = 0; i < current_num_bytes_to_program; i++) {
            WriteDataBuffer[i] = (u8)(i + 0xC0 + test_idx); // Vary data slightly
        }

        // D. Send WREN for Page Program
        if (WriteEnable(&QspiInstance) != XST_SUCCESS) { overall_test_status = XST_FAILURE; break; }
        if (PollUntilFlashReady(&QspiInstance) != XST_SUCCESS) { overall_test_status = XST_FAILURE; break; }
        // Check WEL bit explicitly
        ReadFlashStatusReg1(&QspiInstance, &StatusRegVal);
        if (!(StatusRegVal & SR_WEL_BIT)) {
             xil_printf("ERROR: WEL not set before Page Program for %u bytes!\n\r", current_num_bytes_to_program);
             overall_test_status = XST_FAILURE; break;
        }


        // E. Page Program
        xil_printf("Programming %u bytes at 0x%08lX...\n\r", current_num_bytes_to_program, (unsigned long)FLASH_TEST_ADDRESS);
        if (PageProgram(&QspiInstance, FLASH_TEST_ADDRESS, WriteDataBuffer, current_num_bytes_to_program) != XST_SUCCESS) {
            overall_test_status = XST_FAILURE; break;
        }
        if (PollUntilFlashReady(&QspiInstance) != XST_SUCCESS) { overall_test_status = XST_FAILURE; break; }
        xil_printf("Page program (%u bytes) complete.\n\r", current_num_bytes_to_program);

        // F. Read back and verify data
        xil_printf("Reading back %u programmed bytes...\n\r", current_num_bytes_to_program);
        if (FastRead(&QspiInstance, FLASH_TEST_ADDRESS, ReadDataBuffer, current_num_bytes_to_program) != XST_SUCCESS) {
            overall_test_status = XST_FAILURE; break;
        }

        xil_printf("  Data Read: ");
        for (int i = 0; i < current_num_bytes_to_program; i++) xil_printf("0x%02X ", ReadDataBuffer[i]);
        xil_printf("\n\r  Expected:  ");
        for (int i = 0; i < current_num_bytes_to_program; i++) xil_printf("0x%02X ", WriteDataBuffer[i]);
        xil_printf("\n\r");

        int current_compare_status = XST_SUCCESS;
        for (int i = 0; i < current_num_bytes_to_program; i++) {
            if (ReadDataBuffer[i] != WriteDataBuffer[i]) {
                current_compare_status = XST_FAILURE;
                xil_printf("  MISMATCH at byte index %d: Expected 0x%02X, Got 0x%02X\n\r",
                           i, WriteDataBuffer[i], ReadDataBuffer[i]);
            }
        }

        if (current_compare_status == XST_SUCCESS) {
            xil_printf("  SUCCESS: %u byte program and verify matches!\n\r", current_num_bytes_to_program);
        } else {
            xil_printf("  ERROR: %u byte program FAILED data verification!\n\r", current_num_bytes_to_program);
            overall_test_status = XST_FAILURE; // Mark overall test as failed
            // break; // Optional: stop on first length failure, or continue all lengths
        }
    } // End of loop for different program lengths

    // 4. Disable Write (Good practice)
    if (WriteDisable(&QspiInstance) != XST_SUCCESS) {
        xil_printf("Warning: Write Disable command failed.\n\r");
    }

    if (overall_test_status == XST_SUCCESS) {
        xil_printf("\n--- All QSPI Flash Page Program Length Tests PASSED ---\n\r");
    } else {
        xil_printf("\n--- One or more QSPI Flash Page Program Length Tests FAILED ---\n\r");
    }
    return overall_test_status;
}

