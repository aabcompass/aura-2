#include "xbasic_types.h"
#include "sonet.h"
#include "canbus.h"
#include "axi_aura_data_provider.h"
#include "../../fsbl_no_ddr/src/flash_map.h"

#include "xintegrator.h"
#include "xintegrator_hw.h"


extern DATA_TYPE_SON_D1_V0 sonet_frame_raw;
extern DATA_TYPE_SON_D3_V0 sonet_frame_int;

u8 flash_update[FLASH_UPDATE_ARRAY_SIZE_BYTES];

u32 flash_address_fw_write_offset = 0;

u32 integration = N_DEFAULT_INTEGRATION;

u32 current_channel = CHANNEL_RAW; //0 - raw, 1 - int

XIntegrator integrator;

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

void SetChannel(u32* p) //CHANNEL_RAW or CHANNEL_INT
{
	current_channel = p[3];
	AuraDataProviderEnOutputPorts(1<<current_channel);
	xil_printf("Channel set to %d\n\r", current_channel);
}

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
	int i,j;
	switch(instrument_mode)
	{
		case IM_IDLE:
			break;
		case IM_LIVE_START:
			print("Gathering...\n\r");
			if(current_channel == CHANNEL_RAW)
				AuraDataProviderSetNFrames(N_OF_FRAMES_D1_V0);
			else if(current_channel == CHANNEL_INT)
				AuraDataProviderSetNFrames(N_OF_FRAMES_D3_V0*integration);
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
			if(current_channel == CHANNEL_RAW)
				Receive((u32*)&sonet_frame_raw.frames[0].pixels_fs[0], CHANNEL_RAW);
			else if(current_channel == CHANNEL_INT)
				Receive((u32*)&sonet_frame_int.frames[0].pixels_fs[0], CHANNEL_INT);
			instrument_mode = IM_LIVE_CONT4;
			break;
		case IM_LIVE_CONT4:
   			print("Filling the packet with art. data\n\r");
//			for(i=0;i<N_OF_FRAMES_D3_V0;i++) {
//				for(j=0;j<N_OF_PIX_FS;j++) {
//					sonet_frame_int.frames[i].pixels_fs[j] = j;
//				}
//				for(j=0;j<N_OF_PIX_SPECTRUM;j++) {
//					sonet_frame_int.frames[i].pixels_spectrum[j] = j;
//				}
//				for(j=0;j<N_OF_PIX_LIMB;j++) {
//					sonet_frame_int.frames[i].pixels_limb[j] = j;
//				}
//			}
			if(current_channel == CHANNEL_RAW)
				SendFrameUnicanLong(CMD_ID_TEST_ARRAY, &sonet_frame_raw, sizeof(DATA_TYPE_SON_D1_V0));
			else if(current_channel == CHANNEL_INT)
				SendFrameUnicanLong(CMD_ID_TEST_ARRAY, &sonet_frame_int, sizeof(DATA_TYPE_SON_D3_V0));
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

void SetIntegration(u32* p)
{
	integration = p[3];
	XIntegrator_Set_N_ADDS(&integrator, integration);
	xil_printf("Integration set to %d\n\r", integration);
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
	xil_printf("FlashWrite_fw: flash_address_fw_write_offset=0x%08x\n\r", flash_address_fw_write_offset);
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

void Flash_set_global_offset(u32* p)
{
	flash_address_fw_write_offset = ((u32)p[3]);
	xil_printf("flash_address_fw_write_offset=0x%08x\n\r", flash_address_fw_write_offset);
}

void InitIntegrator();
void InitIntegrator()
{
	int status;
	status = XIntegrator_Initialize(&integrator, XPAR_INTEGRATOR_0_DEVICE_ID);
	XIntegrator_Set_N_ADDS(&integrator, N_DEFAULT_INTEGRATION);
	XIntegrator_Set_K_TLAST(&integrator, 1);
	XIntegrator_EnableAutoRestart(&integrator);
	XIntegrator_Start(&integrator);
}

