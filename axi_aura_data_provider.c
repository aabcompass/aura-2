#include "xparameters.h"
#include "axi_aura_data_provider.h"
#include "sonet.h"



void AuraDataProviderInit()
{
	AuraDataProviderSetGTULenInCLK(100);
	AuraDataProviderSetNFrames(1);
	AuraDataProviderSetCAPSWPhase(80);
	AuraDataProviderSetGenMode(0);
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

