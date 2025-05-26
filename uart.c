#include "axi_aura_data_provider.h"
#include "xbasic_types.h"
#include "sonet.h"
#include "canbus.h"
#include "xqspips_flash_polled_example.h"
#include "fsbl.h"

#define BIG_ARRAY_SIZE	(8192/16)
DATA_TYPE_SON_L1_V0 sonet_frame;
u8 big_array[BIG_ARRAY_SIZE];

/* Number of flash pages to be written.*/
#define PAGE_SIZE		256
#define PAGE_COUNT		16
#define MAX_DATA		(PAGE_COUNT * PAGE_SIZE)

void FillFrame()
{
	int i,j;
	//sonet_frame.sh.w_0xFFFE = 0xFFFE;
	//sonet_frame.sh.data_id = CANBUS_DATA_ID;
	//sonet_frame.sh.array_size = sizeof(DATA_TYPE_SON_L1_V0);
	//sonet_frame.sh.magic_word = 0xAA55;
	sonet_frame.hv1 = 1;
	sonet_frame.hv2 = 2;
	sonet_frame.hv3 = 3;
	sonet_frame.trig_type = 7;
	sonet_frame.ts.unix_time = 1741071797;
	sonet_frame.ts.n_gtu = 123456;
}

void ProcessUartCommands(char c)
{
	volatile uint32_t *flash_address = (uint32_t *)0xFC000000;
	uint32_t data;// = *flash_address;  // Чтение первого слова

	int i,j;
	static u32 param = 0;
	s16 T;
	u32 file_size, chunk;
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
		print("Redout from FIFO...\n\r");
		Receive((u32*)&sonet_frame.frames[0].pixels_fs[0]);
	}
	else if(c == 'p')
	{
		print_fs(&sonet_frame.frames[0].pixels_fs[0]);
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
		xil_printf("GetOccupancy() = %d", GetOccupancy());
	}
	else if(c == 'f')
	{
		u8 d[] = {1, 2, 3, 4, 5, 6, 7, 8};
		SendFrame(0x1234567, d, 8);
		print("Frame sent\n\r");
	}
	else if(c == 'F')
	{
		u8 d[] = {1, 2, 3, 4, 5, 6, 7, 8};
		SendFrameUnican(UNICAN_HEAD_IS_CMD, d, 8);
		print("Frame UNICAN sent\n\r");
	}
	else if(c == 'h')
	{
		u8 d[] = {1, 2, 3, 4, 5, 6};
		SendFrameUnicanShort(CMD_ID_TEST, d, 6);
		print("Frame UNICAN short sent\n\r");
	}
	else if(c == 'H')
	{
		//for(i=0;i<sizeof(big_array);i++) {
		//	big_array[i]=i;
		//}
		//SendFrameUnicanLong(CMD_ID_TEST_ARRAY, &sonet_frame.payload.frames[0].pixels_fs[0], sizeof(DATA_TYPE_SON_L1_V0));
		SendFrameUnicanLong(CMD_ID_TEST_ARRAY, &sonet_frame, sizeof(DATA_TYPE_SON_L1_V0));
		print("Frame UNICAN array sent\n\r");
	}
	else if(c == 's')
	{
		xil_printf("GetSMStatus()=%d\n\r", GetSMStatus());
		PcapDumpRegisters();
	}
	else if(c == 'S')
	{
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
	else if(c == 'q')
	{
		file_size = get_file_size("BOOT.bin");
		xil_printf("file_size=%d\n\r", file_size);
		for(i=0;i<file_size;i+=BIG_ARRAY_SIZE) {
			chunk = BIG_ARRAY_SIZE;//(file_size-i > BIG_ARRAY_SIZE) ? BIG_ARRAY_SIZE :  (file_size-i);
			read_file_ab("BOOT.bin", i, chunk, big_array);
			FlashWrite_ab(i, big_array, chunk);
		}
		//qspi_test();
	}
	else if(c == 'b')
	{
		InitPcap();
		PcapDataTransfer_prepare();
		PcapDumpRegisters();
		while(1);
		file_size = get_file_size("b000.bin");
		xil_printf("file_size=%d\n\r", file_size);
		for(i=0;i<file_size;i+=BIG_ARRAY_SIZE) {
			chunk = BIG_ARRAY_SIZE;//(file_size-i > BIG_ARRAY_SIZE) ? BIG_ARRAY_SIZE :  (file_size-i);
			read_file_ab("b000.bin", i, chunk, big_array);
			PcapTransfer(big_array, chunk/4);
		}
		PcapDataTransfer_finish();
		ps7_post_config();

		SlcrUnlock();
	}
	else if(c == 'i')
	{
		file_size = get_file_size("BOOT.bin");
		//for(i=0;i<file_size;i+=BIG_ARRAY_SIZE) {
		chunk = BIG_ARRAY_SIZE;//(file_size-i > BIG_ARRAY_SIZE) ? BIG_ARRAY_SIZE :  (file_size-i);
		//read_BOOT_bin(i, chunk, big_array);
		i=0;
		//for(i=0;i<file_size;i+=BIG_ARRAY_SIZE) {
			FlashRead_ab(i, (char*)big_array, chunk);
			for(j=0;j<chunk;j++)
			{
				//if(j%4 == 0) print(" ");
				if(j%32 == 0) print("\n\r");
				xil_printf("%02x", big_array[j]);
			}
		//}
	}
	else if(c == 'I')
	{
		xil_printf("Try!!!");
		Try();
//		volatile uint32_t *flash_address = (uint32_t *)0xFC000000;
//		uint32_t data = *flash_address;  // Чтение первого слова
//		if (data == 0xFFFFFFFF) {
//		    printf("Flash memory is not accessible or empty.\n");
//		}
//
//		//for(i=0;i<file_size;i+=BIG_ARRAY_SIZE) {
//		chunk = BIG_ARRAY_SIZE;//(file_size-i > BIG_ARRAY_SIZE) ? BIG_ARRAY_SIZE :  (file_size-i);
//		//read_BOOT_bin(i, chunk, big_array);
//		//for(i=0;i<file_size;i+=BIG_ARRAY_SIZE) {
//		//FlashRead_ab(i, (char*)big_array, chunk);
//		p=0xFC000000;
//		for(j=0;j<chunk;j++)
//		{
//			//if(j%4 == 0) print(" ");
//			if(j%32 == 0) print("\n\r");
//			xil_printf("%02x", p[j]);
//		}
		//}
	}
	else if(c == 'c')
	{
		QspiEnterLinearMode();
	}
	else if(c == 'e')
	{
		FlashErase_ab(0, NUM_SECTORS * SECTOR_SIZE);
	}
	else if(c == 't')
	{
		for(i=0;i<127;i++)
		{
			T=ReadFromTempSensor(i);
			xil_printf("addr=0x%02x, T=%d", i, T);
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
}
