/**
 * @project   AURA-1 / AURA-2 / SONET
 * @brief     [Main program]
 *
 * @author    aabcompass
 */
#include "xbasic_types.h"
#include "sonet.h"
#include "canbus.h"
#include "axi_aura_data_provider.h"
#include "../../fsbl_no_ddr/src/flash_map.h"

#include "xintegrator.h"
#include "xintegrator_hw.h"

#include "xintegrator_2frames.h"
#include "xintegrator_2frames_hw.h"

#include "axi_time_register.h"

DATA_TYPE_SON_D1_V0 sonet_frame_raw;
DATA_TYPE_SON_D3_V0 sonet_frame_int;

u8 flash_update[FLASH_UPDATE_ARRAY_SIZE_BYTES];

u32 flash_address_fw_write_offset = 0;

u32 integration = N_DEFAULT_INTEGRATION;
u32 integration_2frames = N_DEFAULT_INTEGRATION_2FRAMES;


u32 current_channel = CHANNEL_RAW; //0 - raw, 1 - int

XIntegrator integrator;
XIntegrator_2frames integrator_2frames;

typedef enum  {IM_IDLE,
	IM_LIVE_START,
	IM_LIVE_CONT1,
	IM_LIVE_CONT2,
	IM_LIVE_CONT3,
	IM_LIVE_CONT4,
	IM_LIVE_CONT5,
	IM_LIVE_END} monitoring_state_type;

	monitoring_state_type monitoring_state = IM_IDLE;

typedef enum  {GATH_IDLE,
	GATH_START,
	GATH_CONT1,
	GATH_CONT2,
	GATH_CONT3,
	GATH_CONT4,
	GATH_CONT5,
	GATH_END} gathering_state_type;

	gathering_state_type gathering_state = GATH_IDLE;

u32 stop_flag = 0;
u32 sm_counter = 0;

void SendVersion2CAN()
{
	char ver_info[] = VER_INFO;
	xil_printf("Version sent\n\r");
	SendFrameUnicanShort(CMD_GET_VER, ver_info, sizeof(ver_info)-1);
}

void SendBitStreamVersion2CAN()
{
	u32 bitver = AuraDataProviderGetBitStreamVer();
	SendFrameUnicanShort(CMD_GET_BITSTREAM_VER, &bitver, 4);
}

void SetChannel(u32* p) //CHANNEL_RAW or CHANNEL_INT
{
	current_channel = p[3];
	AuraDataProviderEnOutputPorts(1<<current_channel);
	xil_printf("Channel set to %d\n\r", current_channel);
}

void SmStart()
{
	print("SM started\n\r");
	monitoring_state = IM_LIVE_START;
}


void SmStop()
{
	print("SM stopped\n\r");
	stop_flag = 1;
}

u32 GetSMStatus()
{
	return monitoring_state;
}

u32 RunOnce()
{
	print("SM started\n\r");
	monitoring_state = IM_LIVE_START;
	stop_flag = 1;
}

void ProcessingMonitor()
{
	int i,j;
	switch(monitoring_state)
	{
		case IM_IDLE:
			break;
		case IM_LIVE_START:
			print("Gathering...\n\r");
			if(current_channel == CHANNEL_RAW)
				AuraDataProviderSetNFrames(N_OF_FRAMES_D1_V0*integration_2frames);
			else if(current_channel == CHANNEL_INT)
				AuraDataProviderSetNFrames(N_OF_FRAMES_D3_V0*integration);
			monitoring_state = IM_LIVE_CONT1;
			break;
		case IM_LIVE_CONT1:
			print("s");
			AuraDataProviderStart();
			monitoring_state = IM_LIVE_CONT2;
			break;
		case IM_LIVE_CONT2:
			if(AuraDataProviderIsReady()) {
				print(".");
				monitoring_state = IM_LIVE_CONT3;
			}
			break;
		case IM_LIVE_CONT3:
			//if(IsLast_c()) {
				print("Readout from FIFO...\n\r");
				if(current_channel == CHANNEL_RAW)
					Receive((u32*)&sonet_frame_raw.frames[0].pixels_fs[0], CHANNEL_RAW);
				else if(current_channel == CHANNEL_INT)
					Receive((u32*)&sonet_frame_int.frames[0].pixels_fs[0], CHANNEL_INT);
				monitoring_state = IM_LIVE_CONT4;
			//}
			break;
		case IM_LIVE_CONT4:
   			//if(IsLast_c())
   			//{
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
   					SendFrameUnicanLong(CMD_ID_D1, &sonet_frame_raw, sizeof(DATA_TYPE_SON_D1_V0));
   				else if(current_channel == CHANNEL_INT)
   					SendFrameUnicanLong(CMD_ID_D3, &sonet_frame_int, sizeof(DATA_TYPE_SON_D3_V0));
   				print("Frame UNICAN array sent\n\r");
   				monitoring_state = IM_LIVE_CONT5;
   			//}
			break;
		case IM_LIVE_CONT5:
			if(sm_counter++ == 300000) {
				monitoring_state = IM_LIVE_START;
				sm_counter = 0;
			}
			if(sm_counter%30000 == 0) {
				print("%");
			}
			if(stop_flag == 1) {
				stop_flag = 0;
				sm_counter = 0;
				monitoring_state = IM_IDLE;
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

void SetIntegration_2frames(u32* p)
{
	integration_2frames = p[3];
	XIntegrator_2frames_Set_N_ADDS(&integrator_2frames, integration_2frames);
	xil_printf("Integration_2frames set to %d\n\r", integration_2frames);
}

void WriteToMCP4728_ab(u16* p)
{
	u16 * dac_data;
	dac_data = &p[5];
	//dac_data[0] = (1<<12)-1;
	//dac_data[1] = (1<<11)-1;
	//dac_data[2] = (1<<10)-1;
	//dac_data[3] = (1<<12)-1;
	WriteToMCP4728(dac_data);
}

void EnPerlier(u32* p)
{
	AuraDataProviderEnPerlier(p[3]);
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

void InitIntegrator_2frames();
void InitIntegrator_2frames()
{
	int status;
	status = XIntegrator_2frames_Initialize(&integrator_2frames, XPAR_INTEGRATOR_2FRAMES_0_DEVICE_ID);
	XIntegrator_2frames_Set_N_ADDS(&integrator_2frames, N_DEFAULT_INTEGRATION_2FRAMES);
	XIntegrator_2frames_EnableAutoRestart(&integrator_2frames);
	XIntegrator_2frames_Start(&integrator_2frames);
}

void FillFrame()
{
	int i,j;
	//sonet_frame.sh.w_0xFFFE = 0xFFFE;
	//sonet_frame.sh.data_id = CANBUS_DATA_ID;
	//sonet_frame.sh.array_size = sizeof(DATA_TYPE_SON_L1_V0);
	//sonet_frame.sh.magic_word = 0xAA55;
	sonet_frame_raw.hv1 = 1;
	sonet_frame_raw.hv2 = 2;
	sonet_frame_raw.hv3 = 3;
	sonet_frame_raw.trig_type = 7;
	sonet_frame_raw.ts.unix_time = 1741071797;
	sonet_frame_raw.ts.n_gtu = 123456;
}

void decode_can_time(u32 *can_data)
{
	print("Time acceepted\n\r");
	AXI_TIME_REG_SetTimeSec(can_data[3]);
}

void ProcessingGathering()
{
/*	int i,j;
	switch(gathering_state)
	{
		case GATH_IDLE:
			break;
		case GATH_START:
			print("Setting n_frames...\n\r");
			AuraDataProviderSetNFrames(n_of_frames_gathering*integration);
			gathering_state = GATH_CONT1;
			break;
		case IM_LIVE_CONT1:
			print("s");
			AuraDataProviderStart();
			gathering_state = IM_LIVE_CONT2;
			break;
		case IM_LIVE_CONT2:
			if(AuraDataProviderIsReady()) {
				print(".");
				gathering_state = IM_LIVE_CONT3;
			}
			break;
		case IM_LIVE_CONT3:
			//if(IsLast_c()) {
				print("Readout from FIFO...\n\r");

				Receive((u32*)&sonet_frame_int.frames[0].pixels_fs[0], CHANNEL_INT);
				gathering_state = IM_LIVE_CONT4;
			//}
			break;
		case IM_LIVE_CONT4:
   			//if(IsLast_c())
   			//{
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
   					SendFrameUnicanLong(CMD_ID_D1, &sonet_frame_raw, sizeof(DATA_TYPE_SON_D1_V0));
   				else if(current_channel == CHANNEL_INT)
   					SendFrameUnicanLong(CMD_ID_D3, &sonet_frame_int, sizeof(DATA_TYPE_SON_D3_V0));
   				print("Frame UNICAN array sent\n\r");
   				gathering_state = IM_LIVE_CONT5;
   			//}
			break;
		case IM_LIVE_CONT5:
			if(sm_counter++ == 300000) {
				gathering_state = IM_LIVE_START;
				sm_counter = 0;
			}
			if(sm_counter%30000 == 0) {
				print("%");
			}
			if(stop_flag == 1) {
				stop_flag = 0;
				sm_counter = 0;
				gathering_state = IM_IDLE;
			}
			break;
	}
*/
}
