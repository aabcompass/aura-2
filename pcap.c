//@file pcap.c
#include "pcap.h" // Включите общий заголовочный файл
#include "ff.h" // Для FatFs

// Объявляем статическую переменную для драйвера PCAP
static XDcfg DcfgInstance;

// Эти макросы должны быть в .h файле
// #define PCAP_TRANSFER_TIMEOUT_US    1000000
// #define PCAP_CFG_RDY_TIMEOUT_US     5000000
// #define XDCFG_STATUS_ALL_CLEARABLE_MASK ... // Это тоже в .h

// Добавляем глобальную переменную для буфера чтения из файла
// Выравнивание по 4 байтам критично для DMA
#define BIG_ARRAY_SIZE 4096 // Например, 4KB, кратно 512 и 4
u8 big_array4bit[BIG_ARRAY_SIZE] __attribute__((aligned(4)));


int PcapConfig_Prepare() {
    XDcfg *DcfgPtr = &DcfgInstance; // Используем глобальный экземпляр
    int Status;
    XDcfg_Config *ConfigPtr;

    ConfigPtr = XDcfg_LookupConfig(XPAR_XDCFG_0_DEVICE_ID);
    if (ConfigPtr == NULL) {
        xil_printf("ERROR: PCAP_Prepare: XDcfg_LookupConfig failed.\r\n");
        return XST_FAILURE;
    }

    Status = XDcfg_CfgInitialize(DcfgPtr, ConfigPtr, ConfigPtr->BaseAddr);
    if (Status != XST_SUCCESS) {
        xil_printf("ERROR: PCAP_Prepare: XDcfg_CfgInitialize failed with status %d.\r\n", Status);
        return XST_FAILURE;
    }

    xil_printf("PCAP: Initializing DevCfg for bitstream loading...\r\n");

    // Очищаем соответствующие статусы в регистре статуса (если они очищаемы)
    XDcfg_SetStatusRegister(DcfgPtr, XDCFG_STATUS_CLEARABLE_MASK);
    // Очищаем все ошибки в регистре прерываний
    XDcfg_IntrClear(DcfgPtr, XDCFG_IXR_ERROR_FLAGS_MASK | XDCFG_IXR_DMA_DONE_MASK);

    XDcfg_SetControlRegister(DcfgPtr, XDCFG_CTRL_PCAP_MODE_MASK);
    xil_printf("XDcfg_GetControlRegister(DcfgPtr)=0x%08x\n\r", XDcfg_GetControlRegister(DcfgPtr));
    XDcfg_SetLockRegister(DcfgPtr, 0);

    xil_printf("PCAP: DevCfg prepared.\r\n");
    return XST_SUCCESS;
}


int PcapConfig_TransferSingleChunk(const u8 *ChunkData, u32 ChunkBytes) {
    XDcfg *DcfgPtr = &DcfgInstance; // Используем глобальный экземпляр
    int Status;
    u32 CurrentChunkWords;
    u32 Timeout;
    u32 CurrentIntStatus;

    if (ChunkBytes % 4 != 0) {
        xil_printf("ERROR: PcapConfig_TransferSingleChunk: ChunkBytes (%u) must be a multiple of 4 bytes.\r\n", ChunkBytes);
        return XST_FAILURE;
    }

    if (ChunkData == NULL || ChunkBytes == 0) {
        xil_printf("ERROR: PcapConfig_TransferSingleChunk: ChunkData is NULL or ChunkBytes is 0.\r\n");
        return XST_FAILURE;
    }

    CurrentChunkWords = ChunkBytes / 4;

    xil_printf("PCAP: Transferring single chunk, size %u bytes (%u words)...\r\n",
               ChunkBytes, CurrentChunkWords);

    Status = XDcfg_Transfer(DcfgPtr, (u32 *)ChunkData, CurrentChunkWords,
                            NULL, 0, XDCFG_NON_SECURE_PCAP_WRITE);
    if (Status != XST_SUCCESS) {
        xil_printf("ERROR: PcapConfig_TransferSingleChunk: XDcfg_Transfer failed with status %d.\r\n", Status);
        return XST_FAILURE;
    }

    Timeout = PCAP_TRANSFER_TIMEOUT_US;
    // Ожидаем либо XDCFG_IXR_DMA_DONE_MASK, либо XDCFG_IXR_D_P_DONE_MASK
    while (!((CurrentIntStatus = XDcfg_IntrGetStatus(DcfgPtr)) & (XDCFG_IXR_DMA_DONE_MASK | XDCFG_IXR_D_P_DONE_MASK)) && Timeout > 0) {
        Timeout--;
    }

    if (Timeout == 0) {
        xil_printf("ERROR: PcapConfig_TransferSingleChunk: DMA timeout. Interrupt Status: 0x%X\r\n", CurrentIntStatus);
        if (CurrentIntStatus & XDCFG_IXR_ERROR_FLAGS_MASK) {
             xil_printf("     AXI/DMA related Error detected in Interrupt Status.\r\n");
        }
        return XST_FAILURE;
    }

    XDcfg_IntrClear(DcfgPtr, XDCFG_IXR_DMA_DONE_MASK | XDCFG_IXR_D_P_DONE_MASK | XDCFG_IXR_ERROR_FLAGS_MASK);

    return XST_SUCCESS;
}


int PcapConfig_Finalize() {
    XDcfg *DcfgPtr = &DcfgInstance; // Используем глобальный экземпляр
    u32 Timeout;
    u32 CurrentStatusReg;
    u32 CurrentIntStatus;

    xil_printf("PCAP: Waiting for configuration ready (FPGA_DONE)...\r\n");

    Timeout = PCAP_CFG_RDY_TIMEOUT_US;
    while (!((CurrentStatusReg = XDcfg_GetStatusRegister(DcfgPtr)) & XDCFG_STATUS_PCFG_INIT_MASK) && Timeout > 0) {
        Timeout--;
    }

    if (Timeout == 0) {
        xil_printf("ERROR: PCAP_Finalize: PL Configuration Ready timeout. Status Register: 0x%X\r\n", CurrentStatusReg);
        return XST_FAILURE;
    }

    CurrentIntStatus = XDcfg_IntrGetStatus(DcfgPtr);

    if (CurrentIntStatus & (XDCFG_IXR_PCFG_HMAC_ERR_MASK | XDCFG_IXR_PCFG_SEU_ERR_MASK)) {
        xil_printf("ERROR: PCAP_Finalize: Bitstream integrity (HMAC/SEU) error detected! Interrupt Status: 0x%X\r\n", CurrentIntStatus);
        return XST_FAILURE;
    }
    if (CurrentIntStatus & XDCFG_IXR_ERROR_FLAGS_MASK) {
        xil_printf("ERROR: PCAP_Finalize: AXI or other critical error during configuration! Interrupt Status: 0x%X\r\n", CurrentIntStatus);
        return XST_FAILURE;
    }
    if (CurrentStatusReg & XDCFG_STATUS_ILLEGAL_APB_ACCESS_MASK) {
        xil_printf("ERROR: PCAP_Finalize: Illegal APB access detected! Status Register: 0x%X\r\n", CurrentStatusReg);
        return XST_FAILURE;
    }

    XDcfg_DisablePCAP(DcfgPtr);
    XDcfg_SetStatusRegister(DcfgPtr, XDCFG_STATUS_CLEARABLE_MASK);
    XDcfg_IntrClear(DcfgPtr, XDCFG_IXR_ALL_MASK);

    xil_printf("PCAP: Bitstream loaded successfully. PL is configured.\r\n");
    return XST_SUCCESS;
}

// Функции `PcapDumpRegisters` и `IsPlConfigured` (если она использует DcfgInstance напрямую)
// могут быть здесь же.

// Функция IsPlConfigured (Если она использует DcfgInstance напрямую)
int IsPlConfigured_Internal(void) { // Переименовал, чтобы не конфликтовать, если есть внешняя
    XDcfg *DcfgPtr = &DcfgInstance; // Используем глобальный экземпляр
    u32 StatusReg = XDcfg_GetStatusRegister(DcfgPtr);

    if (StatusReg & XDCFG_STATUS_PCFG_INIT_MASK) {
        xil_printf("FPGA_DONE is asserted (PL is configured and ready).\r\n");
        return 1;
    } else {
        xil_printf("FPGA_DONE is not asserted (PL is not configured or an error occurred). Current Status Register: 0x%X\r\n", StatusReg);
        u32 IntrStatusReg = XDcfg_IntrGetStatus(DcfgPtr);
        if (IntrStatusReg & (XDCFG_IXR_PCFG_HMAC_ERR_MASK | XDCFG_IXR_PCFG_SEU_ERR_MASK)) {
            xil_printf("  Integrity (HMAC/SEU) Error detected. Interrupt Status: 0x%X\r\n", IntrStatusReg);
        }
        if (IntrStatusReg & (XDCFG_IXR_AXI_WERR_MASK | XDCFG_IXR_AXI_RERR_MASK)) {
            xil_printf("  AXI Read/Write Error detected. Interrupt Status: 0x%X\r\n", IntrStatusReg);
        }
        if (StatusReg & XDCFG_STATUS_ILLEGAL_APB_ACCESS_MASK) {
             xil_printf("  Illegal APB Access Error detected. Status Register: 0x%X\r\n", StatusReg);
        }
        return 0;
    }
}

//#define BIG_ARRAY4BIT_SIZE	(8192/16)

//u8 big_array4bit[BIG_ARRAY4BIT_SIZE];
static FIL fil;		/* File object */

void LoadBitstream()
{
    u32 file_size;
    u32 i;
    u32 CurrentChunkBytes;
    FRESULT res;
    UINT br;
    int Status = XST_SUCCESS; // Общий статус операции

    PcapConfig_Prepare(); // Вызываем подготовку PCAP

    const char* bitstream_filename = "pl.bin";

    // Открытие файла один раз
    res = f_open(&fil, bitstream_filename, FA_READ);
    if (res != FR_OK) {
        xil_printf("ERROR: File %s open failed: %d\n\r", bitstream_filename, res);
        Status = XST_FAILURE;
        goto end_load_bitstream; // Переходим к финализации/очистке
    }
    else
    {
    	xil_printf("The file %s is opened\n\r", bitstream_filename);
    }

    file_size = f_size(&fil);
    xil_printf("Size of %s: %lu bytes\n\r", bitstream_filename, (unsigned long)file_size);

    if (file_size == 0) {
        xil_printf("ERROR: File is empty or size retrieval failed.\n\r");
        Status = XST_FAILURE;
        goto close_file_and_end;
    }
    // Проверка, что file_size кратен 4
    if (file_size % 4 != 0) {
        xil_printf("WARNING: Bitstream file size (%lu) is not a multiple of 4 bytes. This may cause issues.\n\r", (unsigned long)file_size);
        file_size = (file_size / 4) * 4; // Округляем вниз
    }

    xil_printf("PCAP: Starting bitstream transfer (%lu bytes, chunk size %u bytes)...\r\n", (unsigned long)file_size, BIG_ARRAY_SIZE);

    for(i = 0; i < file_size; i += CurrentChunkBytes) { // i увеличивается на фактически прочитанный chunk
        u32 RemainingBytes = file_size - i;
        CurrentChunkBytes = (RemainingBytes < BIG_ARRAY_SIZE) ? RemainingBytes : BIG_ARRAY_SIZE;

        // Если последний кусок не кратен 4 (что не должно произойти с bitstream, но на всякий случай)
        if (CurrentChunkBytes % 4 != 0) {
            xil_printf("WARNING: Adjusting last chunk size %u to be multiple of 4.\r\n", CurrentChunkBytes);
            CurrentChunkBytes = (CurrentChunkBytes / 4) * 4;
        }
        if (CurrentChunkBytes == 0 && RemainingBytes > 0) { // Если осталось меньше 4 байт
            xil_printf("ERROR: Remaining bytes too small for 4-byte aligned chunk. Aborting.\r\n");
            Status = XST_FAILURE;
            break;
        }

        // Перемещение по файлу
        res = f_lseek(&fil, i);
        if (res != FR_OK) {
            xil_printf("ERROR: f_lseek failed at offset %lu: %d\n\r", (unsigned long)i, res);
            Status = XST_FAILURE;
            break;
        }

        // Чтение данных в буфер
        res = f_read(&fil, (void*)big_array4bit, CurrentChunkBytes, &br);
        if (res != FR_OK || br != CurrentChunkBytes) {
            xil_printf("ERROR: f_read failed at offset %lu. Read: %u, Expected: %u, Result: %d\n\r",
                       (unsigned long)i, br, CurrentChunkBytes, res);
            Status = XST_FAILURE;
            break;
        }
        xil_printf("Read %u bytes from 0x%X\r\n", br, i);
        print("."); // Индикатор прогресса

        // Передача одного куска через PCAP
        Status = PcapConfig_TransferSingleChunk(big_array4bit, CurrentChunkBytes);
        if (Status != XST_SUCCESS) {
            xil_printf("ERROR: PCAP Transfer failed for chunk at offset 0x%X.\r\n", i);
            break; // Выход из цикла при ошибке PCAP
        }
    }

close_file_and_end:
    f_close(&fil); // Закрываем файл после цикла

end_load_bitstream:
    // Финализация PCAP (вызывается в любом случае, чтобы очистить состояние)
    int FinalizeStatus = PcapConfig_Finalize();
    if (FinalizeStatus != XST_SUCCESS) {
        xil_printf("ERROR: PCAP finalization failed.\r\n");
        Status = FinalizeStatus; // Обновляем общий статус
    }

    if (Status == XST_SUCCESS) {
        xil_printf("Overall Bitstream loading completed successfully.\r\n");
    } else {
        xil_printf("Overall Bitstream loading failed.\r\n");
    }

    // Проверка состояния FPGA_DONE
    IsPlConfigured_Internal(); // Используем внутреннюю функцию

    // ps7_post_config(); // Если это необходимо для вашего дизайна
    // SlcrUnlock(); // Если это необходимо
}

/******************************************************************************/
/**
*
* This function prints PCAP register status.
*
* @param	none
*
* @return	none
*
* @note		none
*
****************************************************************************/
void PcapDumpRegisters (void) {

	xil_printf( "PCAP register dump:\r\n");

	xil_printf( "PCAP CTRL 0x%x: 0x%08lx\r\n",
		XPS_DEV_CFG_APB_BASEADDR + XDCFG_CTRL_OFFSET,
		Xil_In32(XPS_DEV_CFG_APB_BASEADDR + XDCFG_CTRL_OFFSET));
	xil_printf( "PCAP LOCK 0x%x: 0x%08lx\r\n",
		XPS_DEV_CFG_APB_BASEADDR + XDCFG_LOCK_OFFSET,
		Xil_In32(XPS_DEV_CFG_APB_BASEADDR + XDCFG_LOCK_OFFSET));
	xil_printf( "PCAP CONFIG 0x%x: 0x%08lx\r\n",
		XPS_DEV_CFG_APB_BASEADDR + XDCFG_CFG_OFFSET,
		Xil_In32(XPS_DEV_CFG_APB_BASEADDR + XDCFG_CFG_OFFSET));
	xil_printf( "PCAP ISR 0x%x: 0x%08lx\r\n",
		XPS_DEV_CFG_APB_BASEADDR + XDCFG_INT_STS_OFFSET,
		Xil_In32(XPS_DEV_CFG_APB_BASEADDR + XDCFG_INT_STS_OFFSET));
	xil_printf( "PCAP IMR 0x%x: 0x%08lx\r\n",
		XPS_DEV_CFG_APB_BASEADDR + XDCFG_INT_MASK_OFFSET,
		Xil_In32(XPS_DEV_CFG_APB_BASEADDR + XDCFG_INT_MASK_OFFSET));
	xil_printf( "PCAP STATUS 0x%x: 0x%08lx\r\n",
		XPS_DEV_CFG_APB_BASEADDR + XDCFG_STATUS_OFFSET,
		Xil_In32(XPS_DEV_CFG_APB_BASEADDR + XDCFG_STATUS_OFFSET));
	xil_printf( "PCAP DMA SRC ADDR 0x%x: 0x%08lx\r\n",
		XPS_DEV_CFG_APB_BASEADDR + XDCFG_DMA_SRC_ADDR_OFFSET,
		Xil_In32(XPS_DEV_CFG_APB_BASEADDR + XDCFG_DMA_SRC_ADDR_OFFSET));
	xil_printf( "PCAP DMA DEST ADDR 0x%x: 0x%08lx\r\n",
		XPS_DEV_CFG_APB_BASEADDR + XDCFG_DMA_DEST_ADDR_OFFSET,
		Xil_In32(XPS_DEV_CFG_APB_BASEADDR + XDCFG_DMA_DEST_ADDR_OFFSET));
	xil_printf( "PCAP DMA SRC LEN 0x%x: 0x%08lx\r\n",
		XPS_DEV_CFG_APB_BASEADDR + XDCFG_DMA_SRC_LEN_OFFSET,
		Xil_In32(XPS_DEV_CFG_APB_BASEADDR + XDCFG_DMA_SRC_LEN_OFFSET));
	xil_printf( "PCAP DMA DEST LEN 0x%x: 0x%08lx\r\n",
			XPS_DEV_CFG_APB_BASEADDR + XDCFG_DMA_DEST_LEN_OFFSET,
			Xil_In32(XPS_DEV_CFG_APB_BASEADDR + XDCFG_DMA_DEST_LEN_OFFSET));
	xil_printf( "PCAP ROM SHADOW CTRL 0x%x: 0x%08lx\r\n",
		XPS_DEV_CFG_APB_BASEADDR + XDCFG_ROM_SHADOW_OFFSET,
		Xil_In32(XPS_DEV_CFG_APB_BASEADDR + XDCFG_ROM_SHADOW_OFFSET));
	xil_printf( "PCAP MBOOT 0x%x: 0x%08lx\r\n",
		XPS_DEV_CFG_APB_BASEADDR + XDCFG_MULTIBOOT_ADDR_OFFSET,
		Xil_In32(XPS_DEV_CFG_APB_BASEADDR + XDCFG_MULTIBOOT_ADDR_OFFSET));
	xil_printf( "PCAP SW ID 0x%x: 0x%08lx\r\n",
		XPS_DEV_CFG_APB_BASEADDR + XDCFG_SW_ID_OFFSET,
		Xil_In32(XPS_DEV_CFG_APB_BASEADDR + XDCFG_SW_ID_OFFSET));
	xil_printf( "PCAP UNLOCK 0x%x: 0x%08lx\r\n",
		XPS_DEV_CFG_APB_BASEADDR + XDCFG_UNLOCK_OFFSET,
		Xil_In32(XPS_DEV_CFG_APB_BASEADDR + XDCFG_UNLOCK_OFFSET));
	xil_printf( "PCAP MCTRL 0x%x: 0x%08lx\r\n",
		XPS_DEV_CFG_APB_BASEADDR + XDCFG_MCTRL_OFFSET,
		Xil_In32(XPS_DEV_CFG_APB_BASEADDR + XDCFG_MCTRL_OFFSET));
}

