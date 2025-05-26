#include "xqspips.h"
#include <stdio.h>

#define QSPI_DEVICE_ID XPAR_XQSPIPS_0_DEVICE_ID

//int qspi_test() {
//    XQspiPs QspiInstance;
//    XQspiPs_Config *QspiConfig;
//    u8 id_buf[4] = {0,0,0,0};
//
//    print("QSPI initialization....\n\r");
//    // Инициализация QSPI
//    QspiConfig = XQspiPs_LookupConfig(QSPI_DEVICE_ID);
//    if (XQspiPs_CfgInitialize(&QspiInstance, QspiConfig, QspiConfig->BaseAddress) != XST_SUCCESS) {
//        print("QSPI initialization failed.\n");
//        return -1;
//    }
//
//    // Чтение JEDEC ID
//    XQspiPs_PolledTransfer(&QspiInstance, id_buf, id_buf, 4);
//
//    xil_printf("JEDEC ID: %02X %02X %02X\n", id_buf[1], id_buf[2], id_buf[3]);
//
//    return 0;
//}
