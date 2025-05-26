#include "xparameters.h"
#include "xil_printf.h"
#include "xstatus.h"
#include "xuartps_hw.h"

#include "sonet.h"

//#include "xiicps.h"

#define NO_BITSTREAM
#define PERIPH_ADDR  0x43C00000

//#define IIC_B_OFFSET 0x00010000

void main(void)
{
	int i;
	//char c[]="Hello World";
	char c_uart[] = {0, 0};


	int Status;
	u8 r_val=255;

	//main_flash_rw_test();
	//while(1);
	//main_gemini();
	//xil_printf("BOOT.bin file size = %d", get_file_size());
	/* Run the Qspi Interrupt init.*/
	Status = QspiFlashPolled_init();
	if (Status != XST_SUCCESS) {
		xil_printf("QSPI FLASH Polled Example Test Failed\r\n");
		return XST_FAILURE;
	}

#ifndef NO_BITSTREAM
	AuraDataProviderInit();
	XLlFifoInit();
#endif

	CanPsConfig();
	MountFS_ab();
	FillFrame();

	print("\n\rAURA-C started\n\r");
	xil_printf("sizeof(Z_DATA_TYPE_SON_L1_V0)=%d\n\r", sizeof(Z_DATA_TYPE_SON_L1_V0));
	while(1)
	{
		if(XUartPs_IsReceiveData(XPAR_PS7_UART_0_BASEADDR/*STDOUT_BASEADDRESS*/))
		{
			c_uart[0] = XUartPs_RecvByte(XPAR_PS7_UART_0_BASEADDR/*STDOUT_BASEADDRESS*/);
			print(c_uart);
			ProcessUartCommands(c_uart[0]);
			//my_print("*");
		}
		Processing();
		if(!IsCanEmpty())
			RecvFrame();
	}

	//xil_printf("sizeof(sonet_frame)=%d \r\n", sizeof(sonet_frame));


	xil_printf("Writing to AD5245 %d\r\n", r_val);
	Status = WriteToTheDigitalR(0x00001, r_val);
	Status = WriteToTheDigitalR(0x10001, r_val);
	Status = WriteToTheDigitalR(0x10000, r_val);
}




