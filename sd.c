/**
 * @project   AURA-1 / AURA-2 / SONET
 * @brief     [Main program]
 *
 * @author    aabcompass
 */
/******************************************************************************
* Copyright (c) 2012 - 2020 Xilinx, Inc.  All rights reserved.
* SPDX-License-Identifier: MIT
******************************************************************************/

/*****************************************************************************/
/**
*
* @file sd.c
*
* Contains code for the SD card FLASH functionality.
*
* <pre>
* MODIFICATION HISTORY:
*
* Ver	Who	Date		Changes
* ----- ---- -------- -------------------------------------------------------
* 1.00a jz	04/28/11 Initial release
* 7.00a kc  10/18/13 Integrated SD/MMC driver
* 12.00a ssc 12/11/14 Fix for CR# 839182
*
* </pre>
*
* @note
*
******************************************************************************/

/***************************** Include Files *********************************/
#include "xparameters.h"


#if defined(XPAR_PS7_SD_0_S_AXI_BASEADDR) || defined(XPAR_XSDPS_0_BASEADDR)

#ifndef XPAR_PS7_SD_0_S_AXI_BASEADDR
#define XPAR_PS7_SD_0_S_AXI_BASEADDR XPAR_XSDPS_0_BASEADDR
#endif

#include "xstatus.h"

#include "ff.h"
#include "sd.h"



static FIL fil;		/* File object */
static FATFS fatfs;
static char buffer[32];
static char *boot_file = buffer;



/******************************************************************************/
/**
*
* This function copies a memory region to another memory region
*
* @param 	s1 is starting address for destination
* @param 	s2 is starting address for the source
* @param 	n is the number of bytes to copy
*
* @return	Starting address for destination
*
****************************************************************************/
void *(memcpy_rom)(void * s1, const void * s2, u32 n)
{
	char *dst = (char *)s1;
	const char *src = (char *)s2;

	/*
	 * Loop and copy
	 */
	while (n-- != 0)
		*dst++ = *src++;
	return s1;
}
/******************************************************************************/
/**
*
* This function copies a string to another, the source string must be null-
* terminated.
*
* @param 	Dest is starting address for the destination string
* @param 	Src is starting address for the source string
*
* @return	Starting address for the destination string
*
****************************************************************************/
char *strcpy_rom(char *Dest, const char *Src)
{
	unsigned i;
	for (i=0; Src[i] != '\0'; ++i)
		Dest[i] = Src[i];
	Dest[i] = '\0';
	return Dest;
}





int get_file_size(char* filename) {
	//FATFS fs;

	FRESULT res;
	UINT bytes_read;
	char buffer[100];

//	// Монтирование диска (если еще не сделано)
//	res = f_mount(&fatfs, "0:/", 1); // "0:/" — номер логического диска
//	if (res != FR_OK) {
//		xil_printf("Mount failed\n\r");
//		return;
//	}

	// Открытие файла BOOT.bin
	res = f_open(&fil, filename, FA_READ);
	if (res != FR_OK) {
		xil_printf("File open failed\n\r");
		return;
	}

	// Получение размера файла
	DWORD file_size = f_size(&fil);
	xil_printf("Size of %s: %lu bytes\n\r", filename, (unsigned long)file_size);

	// Закрытие файла
	f_close(&fil);

	return file_size;
}


void read_file_ab(char* filename, u32 offset, u32 size, char* dest_addr)
{
	FRESULT rc;	 /* Result code */
	UINT br;

	FRESULT res;
	//UINT bytes_read;
	//char buffer[100];

//	// Монтирование диска (если еще не сделано)
//	res = f_mount(&fatfs, "0:/", 1); // "0:/" — номер логического диска
//	if (res != FR_OK) {
//		xil_printf("Mount failed\n\r");
//		return;
//	}

	// Открытие файла BOOT.bin
	res = f_open(&fil, filename, FA_READ);
	if (res != FR_OK) {
		xil_printf("File open failed\n\r");
		return;
	}

	rc = f_lseek(&fil, offset);
	if (rc) {
		xil_printf("SD: Unable to seek to %d\n", offset);
		return;
	}

	rc = f_read(&fil, (void*)dest_addr, size, &br);
	//xil_printf("Read %d", br);
	print(".");

	f_close(&fil);
}


void MountFS_ab(char* device_str)
{
	FRESULT res;
	//UINT bytes_read;
	//char buffer[100];
	print("MountFS_ab():\n\r");
	// Монтирование диска (если еще не сделано)
	res = f_mount(&fatfs, device_str/*"0:/"*/, 1); // "0:/" — номер логического диска
	if (res != FR_OK) {
		xil_printf("Mount failed\n\r");
		return;
	}

	xil_printf("BOOT.bin size = %d\n\r", get_file_size("BOOT.bin"));
	xil_printf("b000.bin size = %d\n\r", get_file_size("b000.bin"));
}

#endif


