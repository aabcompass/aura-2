/**
 * @project   AURA-1 / AURA-2 / SONET
 * @brief     [Main program]
 *
 * @author    aabcompass
 */
#include "sonet.h"

#ifdef USE_UART_COMMANDS

#include "axi_aura_data_provider.h"
#include "xbasic_types.h"

#include "canbus.h"
#include "xqspips_flash_polled_example.h"
#include "fsbl.h"
#include "ff.h"
#include "axi_time_register.h"
#include "sd_sci_data.h"

#define BIG_ARRAY_SIZE	(8192/16)
extern DATA_TYPE_SON_D1_V0 sonet_frame_raw;
extern DATA_TYPE_SON_D3_V0 sonet_frame_int;
u8 big_array[BIG_ARRAY_SIZE];

BYTE work[FF_MAX_SS];

u16 current_phase = 8;

char c_last = 0;

/* Number of flash pages to be written.*/
#define PAGE_SIZE		256
#define PAGE_COUNT		16
#define MAX_DATA		(PAGE_COUNT * PAGE_SIZE)

int IsLast_c() // return 1 if 'c' was pressed
{
	int ans;
	ans = (c_last=='c');
	c_last = 0;
	return ans;
}



void ProcessUartCommands(char c)
{
	volatile uint32_t *flash_address = (uint32_t *)0xFC000000;
	uint32_t data;// = *flash_address;  // Чтение первого слова
	u32 file_size, chunk;
	int i,j;
	static u32 param = 0;
	s16 T;


	static int gen_mode = 0;
	u8* p;
	if(c == 'G')
	{
		print("Gathering...\n\r");
		AuraDataProviderSetNFrames(N_OF_FRAMES_D1_V0);
		AuraDataProviderStart();
	}
	else if(c == 'g')
	{
		while(1)
		{
			for(i=0;i<10000000;i++);
			IIC_GPO_write(param++);
		}
	}
	else if(c == 'R')
	{
		print("Readout from FIFO...\n\r");
		ReceiveSpecifiedAmount((u32*)&sonet_frame_int.frames[0].pixels_fs[0], CHANNEL_INT, N_OF_FRAMES_D3_V0);
	}
	else if(c == 'P')
	{
		//print_fs(&sonet_frame_raw.frames[0].pixels_fs[0]);
		AuraDataProviderEnPerlier(3);
	}
	else if(c == 'p')
	{
		//print_fs(&sonet_frame_raw.frames[0].pixels_fs[0]);
		AuraDataProviderEnPerlier(0);
	}
	else if(c == '*')
	{
		print("XPAR_AXI_AURA_DATA_PROVID_0_BASEADDR:\n\r");
		for(i=0;i<32;i++)
		{
			if(i%4 == 0) print("\n\r");
			xil_printf("%08X ", *(u32*)(XPAR_AURA_PROVIDER_0_BASEADDR+4*i));
		}
	}
	else if(c == 'o')
	{
		xil_printf("GetOccupancy() = %d/%d\n\r", GetOccupancy(CHANNEL_RAW), GetOccupancy(CHANNEL_INT));
	}
	else if(c == 'm')
	{
		FATFS fs;
		FRESULT fr;
		FIL fil;
		UINT bw;
		fr = f_mount(&fs, SD_LOGICAL_DRIVE, 1);
		if (fr != FR_OK) {
			xil_printf("Error: failed with error code %d\n", fr);
			// ... handle error ...
		} else {
			xil_printf("Successfully mounted the drive\n");
		}
	}
	else if(c == 'M')
	{
		FATFS fs;
		FRESULT fr;
		FIL fil;
		UINT bw;


		fr = f_mkfs(SD_LOGICAL_DRIVE, FS_FAT32, work, sizeof(work));
		if (fr != FR_OK) {
			xil_printf("Error: failed with error code %d\n", fr);
			// ... handle error ...
		} else {
			xil_printf("Successfully formatted the drive\n");
		}
	}
//	else if(c == 'f')
//	{
//		FRESULT fr;
//		FIL fil;
//		UINT bw;
//		/* Create a file as new */
//		fr = f_open(&fil, "1:/hello.txt", FA_CREATE_ALWAYS | FA_WRITE);
//		if (fr != FR_OK) {
//			xil_printf("Error: failed with error code %d\n", fr);
//			// ... handle error ...
//		} else {
//			xil_printf("Successfully opened 0:\n");
//		}
//
//	    /* Write a message */
//	    f_write(&fil, "Hello, World!\r\n", 15, &bw);
//		if (fr != FR_OK) {
//			xil_printf("Error: failed with error code %d\n", fr);
//			// ... handle error ...
//		} else {
//			xil_printf("Successfully written 0:\n");
//		}
//
//	    /* Close the file */
//	    f_close(&fil);
//
//	    /* Unregister work area */
//	    f_unmount("1:");
//	}
	else if(c == 'E')
	{
	    // 1:/ - это ваш eMMC или SD диск, который вы уже используете
	    //Run_eMMC_SpeedTest("1:/");
	}
	else if(c == 'I')
	{
		// Не забудьте смонтировать диск перед проверкой, если он еще не смонтирован!
		//Print_eMMC_Space("1:/");
		SDlibTest();
		SDcreatePatternFile(200, 1234567890, 1000, 1);
	}
	else if(c == 'F')
	{
		FRESULT fr;
		FIL fil;
		char read_buffer[51];
		UINT bytesRead;
		fr = f_open(&fil, "1:/hello.txt", FA_READ);
		if (fr != FR_OK) {
			xil_printf("ERROR: Failed to open file for reading. Code: %d\n\r", fr);
			// Код 4 (FR_NO_FILE) означает, что файл не найден.
		}
		fr = f_read(&fil, read_buffer, sizeof(read_buffer) - 1, &bytesRead);

		if (fr != FR_OK) {
			xil_printf("\nERROR: A read error occurred. Code: %d\n\r", fr);
			f_close(&fil); // Пытаемся закрыть файл даже при ошибке
		}
		read_buffer[bytesRead] = '\0';
		xil_printf("%s", read_buffer);
		fr = f_close(&fil);
		if (fr != FR_OK) {
			xil_printf("ERROR: Failed to close file after reading. Code: %d\n\r", fr);
		}
	}
//	else if(c == 'H')
//	{
//		//for(i=0;i<sizeof(big_array);i++) {
//		//	big_array[i]=i;
//		//}
//		//SendFrameUnicanLong(CMD_ID_TEST_ARRAY, &sonet_frame.payload.frames[0].pixels_fs[0], sizeof(DATA_TYPE_SON_L1_V0));
//		SendFrameUnicanLong(CMD_ID_TEST_ARRAY, &sonet_frame_raw, sizeof(DATA_TYPE_SON_D1_V0));
//		print("Frame UNICAN array sent\n\r");
//	}
	else if(c == 's')
	{
		xil_printf("GetSMStatus()=%d\n\r", GetSMStatus());
		xil_printf("GetGpio1PPS()=%d\n\r", GetGpio1PPS());
		//xil_printf("sizeof(Z_DATA_TYPE_SON_D1_V1)=%d\n\r", sizeof(Z_DATA_TYPE_SON_D1_V1));
		xil_printf("sizeof(Z_DATA_TYPE_SON_D3_V1)=%d\n\r", sizeof(Z_DATA_TYPE_SON_D3_V1));
		xil_printf("UNIXTIME: %d\n\r", AXI_TIME_REG_GetTimeSec());
		xil_printf("UNIXTIME us: %d\n\r", AXI_TIME_REG_GetTimeUsec());
		//PcapDumpRegisters();
		//f_getcwd(buff, len)
	}
	else if(c == 'a')
	{
		AuraDataProviderSetNFrames(N_OF_FRAMES_D3_V0*N_DEFAULT_INTEGRATION);
		AuraDataProviderStart();
		xil_printf("occupancy=%d\n\r", GetOccupancy(CHANNEL_INT));
	}
	else if(c == 'S')
	{
		Set_n_of_frames_gather(1);
		SmStart();
	}
	else if(c == 'Q')
	{
		SmStop();
	}
	else if(c == '1')
	{
		RunOnce();
	}
	else if(c == 'T')
	{
		gen_mode++;
		AuraDataProviderSetGenMode(gen_mode%3);
		xil_printf("mode=%d\n\r", gen_mode%3);
	}
//	else if(c == 'q')
//	{
//		file_size = get_file_size("BOOT.bin");
//		xil_printf("file_size=%d\n\r", file_size);
//		for(i=0;i<file_size;i+=BIG_ARRAY_SIZE) {
//			chunk = BIG_ARRAY_SIZE;//(file_size-i > BIG_ARRAY_SIZE) ? BIG_ARRAY_SIZE :  (file_size-i);
//			read_file_ab("BOOT.bin", i, chunk, big_array);
//			FlashWrite_ab(i, big_array, chunk);
//		}
//		//qspi_test();
//	}
	else if(c == 'B')
	{
		BootDisplayStructNR();
	}
	else if(c == 'b')
	{
		BootDisplayStruct();

	}
	else if(c == 'i')
	{
		//file_size = get_file_size("BOOT.bin");
		//for(i=0;i<file_size;i+=BIG_ARRAY_SIZE) {
		//chunk = BIG_ARRAY_SIZE;//(file_size-i > BIG_ARRAY_SIZE) ? BIG_ARRAY_SIZE :  (file_size-i);
		//read_BOOT_bin(i, chunk, big_array);
		i=0;
		chunk = BIG_ARRAY_SIZE;
		//file_size=4;
		//for(i=0;i<file_size;i+=BIG_ARRAY_SIZE) {
			FlashRead_ab(i, (char*)big_array, chunk);
			for(j=0;j<chunk;j++)
			{
				if(j%4 == 0) print(" ");
				if(j%32 == 0) print("\n\r");
				xil_printf("%02x", big_array[j]);
			}
		//}
	}
	else if(c == 'c')
	{
		//QspiEnterLinearMode();
		c_last = c;
	}
//	else if(c == 'e')
//	{
//		FlashErase_ab(0, NUM_SECTORS * SECTOR_SIZE, 0);
//	}
	else if(c == 't')
	{
		for(i=0;i<127;i++)
		{
			//xil_printf("addr=0x%02x: \n\r", i);
			T=ReadFromTempSensor(i);
		}

		//ReadFromTempSensor(0x49);
		//ReadFromTempSensor(0x50);
		//ReadFromTempSensor(0x51);
	}
	else if(c == 'r')
	{
		static u8 b = 0;
		b+=10;
		WriteToTheDigitalR(0x00001, b);
		WriteToTheDigitalR(0x10001, b);
		WriteToTheDigitalR(0x10000, b);
	}
	else if(c == 'd')
	{
		u16 dac_data[4];
		param+=100;
		xil_printf("offset=%d", param);
		dac_data[0] = param;
		dac_data[1] = param;
		dac_data[2] = param;
		dac_data[3] = param;
		WriteToMCP4728(dac_data);
		xil_printf("dac_data written\n\r");
	}
	else if(c == 'D')
	{
		PrintSonetFrames(CHANNEL_INT, N_OF_ROWS_FS);
	}
	else if(c == '+')
	{
		current_phase++;
		AuraDataProviderSetCAPSWPhase(current_phase);
		//AuraDataProviderSetSyncThr(current_phase | ((current_phase+30)<<16));
		xil_printf("current_phase=0x%02x\n\r");
	}
	else if(c == '-')
	{
		current_phase--;
		AuraDataProviderSetCAPSWPhase(current_phase);
		//AuraDataProviderSetSyncThr(current_phase | ((current_phase+30)<<16));
		xil_printf("current_phase=0x%02x\n\r");
	}
	else if(c == 'L')
	{
		SDprintFileSystemContents();
	}
}

#endif /*USE_UART_COMMANDS*/
