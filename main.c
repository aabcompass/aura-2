/**
 * @project   AURA-1 / AURA-2 / SONET
 * @brief     [Main program]
 *
 * @author    aabcompass
 */
#include "xparameters.h"
#include "xil_printf.h"
#include "xstatus.h"
#include "xuartps_hw.h"
#include "xwdtps.h"

#include "axi_aura_data_provider.h"
#include "axi_time_register.h"
#include "sonet.h"
#include "sd_sci_data.h"
#include "canbus.h"

//#include "xiicps.h"

#define NO_BITSTREAM
#define PERIPH_ADDR  0x43C00000

//#define IIC_B_OFFSET 0x00010000

/******************************************************************************/
/**
*
* This function Polls for the DMA done or FPGA done.
*
* @param	none
*
* @return
*		- XST_SUCCESS if polling for DMA/FPGA done is successful
*		- XST_FAILURE if polling for DMA/FPGA done fails
*
* @note		none
*
****************************************************************************/

u32 no_bitstream = 0;
XWdtPs Watchdog;		/* Instance of WatchDog Timer	*/
#define WDT_DEVICE_ID		XPAR_XWDTPS_0_DEVICE_ID

int InitAndStopWatchDog(void)
{
	u32 Status = XST_SUCCESS;
	XWdtPs_Config *ConfigPtr; 	/* Config structure of the WatchDog Timer */
	//u32 CounterValue = 1;

	ConfigPtr = XWdtPs_LookupConfig(WDT_DEVICE_ID);
	Status = XWdtPs_CfgInitialize(&Watchdog,
				ConfigPtr,
				ConfigPtr->BaseAddress);
	if (Status != XST_SUCCESS) {
		print("Watchdog Driver init Failed \n\r");
		return XST_FAILURE;
	}

	/*
	 * Setting the divider value
	 */
	//XWdtPs_SetControlValue(&Watchdog,
	//		XWDTPS_CLK_PRESCALE,
	//		XWDTPS_CCR_PSCALE_4096);
	/*
	 * Convert time to  Watchdog counter reset value
	 */
	//CounterValue = ConvertTime_WdtCounter(WDT_EXPIRE_TIME);

	/*
	 * Set the Watchdog counter reset value
	 */
	//XWdtPs_SetControlValue(&Watchdog,
	//		XWDTPS_COUNTER_RESET,
	//		CounterValue);
	/*
	 * enable reset output, as we are only using this as a basic counter
	 */
	XWdtPs_EnableOutput(&Watchdog, XWDTPS_RESET_SIGNAL);

	/*
	 * Start the Watchdog timer
	 */
	XWdtPs_Stop(&Watchdog);

	//XWdtPs_RestartWdt(&Watchdog);

	return XST_SUCCESS;
}


void main(void)
{

	int i, isFPGADone;
	//char c[]="Hello World";
	char c_uart[] = {0, 0};


	int Status;
	u8 r_val=255;

	xil_printf("\rMain program ver: %s\n\r", VER_INFO);

	InitPcap();

	isFPGADone = IsFPGADone();
	if(!isFPGADone) {
		no_bitstream = 1;
		print("FPGA IS NOT PROGRAMMED!!! \n\r");
	}


	//main_flash_rw_test();
	//while(1);
	//main_gemini();
	//xil_printf("BOOT.bin file size = %d", get_file_size());
	/* Run the Qspi Interrupt init.*/
	Status = QspiFlashPolled_init();
	if (Status != XST_SUCCESS) {
		xil_printf("QSPI FLASH Polled Example Test Failed\r\n");
	}

	if(!no_bitstream) {
		AuraDataProviderInit();
		XLlFifosInit();
		InitIntegrator();
		InitIntegrator_2frames();
	}

	BootMarkElfStarted(!no_bitstream);

	CanPsConfig();
	MountFS_ab(SD_LOGICAL_DRIVE);
	gpio_1pps_init();

	u16 dac_data[4];
	dac_data[0] = (1<<10)-1;
	dac_data[1] = (1<<11)-1;
	dac_data[2] = (1<<12)-1;
	//dac_data[3] = (1<<12)-1;
	//WriteToMCP4728(dac_data);
	//xil_printf("dac_data written\n\r");
	print("Testing axi_time_register...\n\r");
	//AXI_TIME_REG_SelfTest();

	print("\n\rAURA-C started\n\r");
	xil_printf("sizeof(Z_DATA_TYPE_SON_D1_V0)=%d\n\r", sizeof(Z_DATA_TYPE_SON_D1_V0));
	u32 channel[4]; channel[3]=CHANNEL_INT; SetChannel(&channel);
	if(START_UMMEDIATELLY)
		SmStart();
	InitAndStopWatchDog();
	AXI_TIME_REG_EnableIntIncrement();
	//while(1);
	while(1)
	{
#ifdef USE_UART_COMMANDS
		if(XUartPs_IsReceiveData(XPAR_PS7_UART_0_BASEADDR/*STDOUT_BASEADDRESS*/))
		{
			c_uart[0] = XUartPs_RecvByte(XPAR_PS7_UART_0_BASEADDR/*STDOUT_BASEADDRESS*/);
			print(c_uart);
			ProcessUartCommands(c_uart[0]);
			//my_print("*");
		}
#endif
		ProcessingMonitor();
		if(!IsCanEmpty(CAN_BUS_AURA_INTERFACE_0)) {
			print("CAN_BUS_AURA_INTERFACE_0\n\r");
			RecvFrame(CAN_BUS_AURA_INTERFACE_0);
		}
		if(!IsCanEmpty(CAN_BUS_AURA_INTERFACE_1)) {
			print("CAN_BUS_AURA_INTERFACE_1\n\r");
			RecvFrame(CAN_BUS_AURA_INTERFACE_1);
		}
	}

	//xil_printf("sizeof(sonet_frame)=%d \r\n", sizeof(sonet_frame));


	xil_printf("Writing to AD5245 %d\r\n", r_val);
	Status = WriteToTheDigitalR(0x00001, r_val);
	Status = WriteToTheDigitalR(0x10001, r_val);
	Status = WriteToTheDigitalR(0x10000, r_val);
}




