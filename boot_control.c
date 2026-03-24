/**
 * @project   AURA-1 / AURA-2 / SONET
 * @brief     [Main program]
 *
 * @author    aabcompass
 */
#include "../../fsbl_no_ddr/src/flash_map.h"
#include "xqspips_flash_polled_example.h"
#include "sonet.h"

Boot_struct boot_struct;

void BootWriteStruct()
{
	boot_struct.n_modifications++;
	FlashErase_ab(ADDR_FLASH_BOOT_STRUCT, SECTOR_SIZE, 0);
	FlashWrite_ab(ADDR_FLASH_BOOT_STRUCT, (char*)&boot_struct, sizeof(boot_struct));
}

void BootReadStruct()
{
	FlashRead_ab(ADDR_FLASH_BOOT_STRUCT, (char*)&boot_struct, sizeof(boot_struct));
}

void BootInitializeStruct()
{
	memset(&boot_struct, 0, sizeof(Boot_struct));
	boot_struct.magic_word_0x11223344 = 0x11223344;
	BootWriteStruct();
	SendFrameUnicanShort(CMD_BOOT_INIT_STRUCT, 0, 0);
}

void BootMarkElfStarted(uint32_t is_bitstream_loaded)
{
	BootReadStruct();
	boot_struct.bitstream_loaded = is_bitstream_loaded;
	if(is_bitstream_loaded)
		boot_struct.bitstream_n_boots++;
	boot_struct.main_prog_n_boots++;
	//boot_struct.fsbl_started++;
	//boot_struct.ssbl_started++;
	//boot_struct.elf_started = 1;
	BootWriteStruct();
}

void BootDisplayStruct()
{
	int i;
	BootReadStruct();
	for(i=0;i<sizeof(Boot_struct);i+=4)
	{
		xil_printf("%d\t0x%08x\n\r", i/4, *(uint32_t*)((void*)&boot_struct+i));
	}
}

void BootDisplayStructNR()
{
	int i;
	//BootReadStruct();
	for(i=0;i<sizeof(Boot_struct);i+=4)
	{
		xil_printf("%d\t0x%08x\n\r", i/4, *(uint32_t*)((void*)&boot_struct+i));
	}
}

void BootSetBootBinAddr(u32* RxFrame)
{
	u32 addr = RxFrame[3];
	//xil_printf("RxFrame[3]=0x%08x\n\r", RxFrame[3]);
	BootReadStruct();
	boot_struct.boot_bin_ptr = addr;
	BootWriteStruct();
	SendFrameUnicanShort(CMD_BOOT_SET_BOOT_ADDR, 0, 0);
}

void BootSetElfAddr(u32* RxFrame)
{
	u32 addr = RxFrame[3];
	BootReadStruct();
	boot_struct.elf_bin_ptr = addr;
	BootWriteStruct();
	SendFrameUnicanShort(CMD_BOOT_SET_ELF_ADDR, 0, 0);
}
