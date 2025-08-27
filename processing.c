#include "xbasic_types.h"
#include "sonet.h"
#include "canbus.h"
#include "axi_aura_data_provider.h"
#include "../../fsbl_no_ddr/src/flash_map.h"

extern DATA_TYPE_SON_D1_V0 sonet_frame;

u8 flash_update[FLASH_UPDATE_ARRAY_SIZE_BYTES];

u32 flash_address_fw_write_offset = 0;

typedef enum  {IM_IDLE,
	IM_LIVE_START,
	IM_LIVE_CONT1,
	IM_LIVE_CONT2,
	IM_LIVE_CONT3,
	IM_LIVE_CONT4,
	IM_LIVE_CONT5,
	IM_LIVE_END} instrument_mode_type;

instrument_mode_type instrument_mode = IM_IDLE;
u32 stop_flag = 0;
u32 sm_counter = 0;

void SmStart()
{
	print("SM started\n\r");
	instrument_mode = IM_LIVE_START;
}

void SmStop()
{
	print("SM stopped\n\r");
	stop_flag = 1;
}

u32 GetSMStatus()
{
	return instrument_mode;
}

u32 RunOnce()
{
	print("SM started\n\r");
	instrument_mode = IM_LIVE_START;
	stop_flag = 1;
}

void Processing()
{
	switch(instrument_mode)
	{
		case IM_IDLE:
			break;
		case IM_LIVE_START:
			print("Gathering...\n\r");
			AuraDataProviderSetNFrames(N_OF_FRAMES_D1_V0);
			instrument_mode = IM_LIVE_CONT1;
			break;
		case IM_LIVE_CONT1:
			print("s");
			AuraDataProviderStart();
			instrument_mode = IM_LIVE_CONT2;
			break;
		case IM_LIVE_CONT2:
			if(AuraDataProviderIsReady()) {
				print(".");
				instrument_mode = IM_LIVE_CONT3;
			}
			break;
		case IM_LIVE_CONT3:
			print("Readout from FIFO...\n\r");
			Receive((u32*)&sonet_frame.frames[0].pixels_fs[0]);
			instrument_mode = IM_LIVE_CONT4;
			break;
		case IM_LIVE_CONT4:
			SendFrameUnicanLong(CMD_ID_TEST_ARRAY, &sonet_frame, sizeof(DATA_TYPE_SON_D1_V0));
			print("Frame UNICAN array sent\n\r");
			instrument_mode = IM_LIVE_CONT5;
			break;
		case IM_LIVE_CONT5:
			if(sm_counter++ == 300000) {
				instrument_mode = IM_LIVE_START;
				sm_counter = 0;
			}
			if(sm_counter%30000 == 0) {
				print("%");
			}
			if(stop_flag == 1) {
				stop_flag = 0;
				sm_counter = 0;
				instrument_mode = IM_IDLE;
			}
			break;
	}
}

void memcpy2flash_update(u8* data, int offset, int size)
{
	memcpy(flash_update+offset, data, size);
}

u16 calc_unican_crc16_2048b()
{
	return unican_crc16(flash_update, 2048);
}


void FlashWrite_fw(u32 address, u32 byteCount)
{
	FlashWrite_ab(flash_address_fw_write_offset + address, flash_update, byteCount);
}


void FlashWrite_fw_zeros(u32 address, u32 byteCount)
{
	memset(flash_update, 0, 2048);
	FlashWrite_ab(address, flash_update, byteCount);
}

void FlashErase_ab_cmd(u16* p, int type)
{
	FlashErase_ab(((u32)p[6])<<8 /*Address*/, ((u32)p[7])<<8 /*ByteCount*/, type);
}

void Flash_set_global_offset(u16* p)
{
	flash_address_fw_write_offset = ((u32)p[7])<<8;
	xil_printf("flash_address_fw_write_offset=0x%08x\n\r", flash_address_fw_write_offset);
}
