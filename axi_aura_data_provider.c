#include "xparameters.h"
#include "axi_aura_data_provider.h"
#include "sonet.h"



void AuraDataProviderInit()
{
	print("AuraDataProviderInit\n\r");
	AuraDataProviderSetGTULenInCLK(99);
	AuraDataProviderSetSyncInCLK(49); //not needed
	AuraDataProviderSetNFrames(1);
	AuraDataProviderSetCAPSWPhase(7);
	AuraDataProviderSetGenMode(0);
	AuraDataProviderSetSyncThr(0x003F0021);
	//AuraDataProviderSetContMode(1);
}

void print_fs(u16* data)
{
	int row, col, i=0, frame;
	for(frame=0; frame<N_OF_FRAMES_D1_V0; frame++) {
		print("------------------------------------------\r\n");
		for(row = 0; row < N_OF_ROWS_FS; row++) {
			for(col = 0; col < N_OF_COL_FS; col++) {
				xil_printf("%04x\t", *(data+(i++)));
			}
			print("\r\n");
		}
		print("\r\n");

		for(col = 0; col < N_OF_PIX_LIMB; col++) {
			xil_printf("%04x\t", *(data+(i++)));
		}
		print("\r\n");

		for(col = 0; col < N_OF_PIX_SPECTRUM; col++) {
			xil_printf("%04x\t", *(data+(i++)));
		}
		print("\r\n");
	}
}

void AuraDataProviderSetSyncThrP(u32* p)
{
	u32 thr = p[3];
	AuraDataProviderSetSyncThr(thr);
	xil_printf("thr(0x%08x) set to 0x%04x and 0x%04x\n\r", thr, thr>>16, (thr & 0x0000FFFF));
}

void AuraDataProviderSetCAPSWPhaseP(u32* p)
{
	u32 phase = p[3];
	AuraDataProviderSetCAPSWPhase(phase);
	xil_printf("phase=%d\n\r", phase);
}

void AuraDataProviderStartPeltierWithTimer(u32 time_seconds)
{
	Xil_Out32((XPAR_AURA_PROVIDER_0_BASEADDR) + (u32)(REGW_PELTIER_CTRL<<2), (time_seconds<<BITS_PELTIER_SET_TIMER) | (1<<BIT_PELTIER_CTRL_START));
	Xil_Out32((XPAR_AURA_PROVIDER_0_BASEADDR) + (u32)(REGW_PELTIER_CTRL<<2), (time_seconds<<BITS_PELTIER_SET_TIMER));
}

u32 AuraDataProviderGetPeltierWithTimer()
{
	return Xil_In32(XPAR_AURA_PROVIDER_0_BASEADDR + (u32)(REGR_GET_PELTIER_TIMER<<2));
}





