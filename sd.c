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

/************************** Constant Definitions *****************************/

/**************************** Type Definitions *******************************/

/***************** Macros (Inline Functions) Definitions *********************/

/************************** Function Prototypes ******************************/

/************************** Variable Definitions *****************************/

//extern u32 FlashReadBaseAddress;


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


/******************************************************************************/
/******************************************************************************/
/**
*
* This function initializes the controller for the SD FLASH interface.
*
* @param	filename of the file that is to be used
*
* @return
*		- XST_SUCCESS if the controller initializes correctly
*		- XST_FAILURE if the controller fails to initializes correctly
*
* @note		None.
*
****************************************************************************/
//u32 InitSD(const char *filename)
//{
//
//	FRESULT rc;
//	TCHAR *path = "0:/"; /* Logical drive number is 0 */
//
//	/* Register volume work area, initialize device */
//	rc = f_mount(&fatfs, path, 0);
//	xil_printf("SD: rc= %.8x\n\r", rc);
//
//	if (rc != FR_OK) {
//		return XST_FAILURE;
//	}
//
//	strcpy_rom(buffer, filename);
//	boot_file = (char *)buffer;
////	FlashReadBaseAddress = XPAR_PS7_SD_0_S_AXI_BASEADDR;
//
////	rc = f_open(&fil, boot_file, FA_READ);
////	if (rc) {
////		xil_printf("SD: Unable to open file %s: %d\n", boot_file, rc);
////		return XST_FAILURE;
////	}
//
//	return XST_SUCCESS;
//}

///******************************************************************************/
///**
//*
//* This function provides the SD FLASH interface for the Simplified header
//* functionality.
//*
//* @param	SourceAddress is address in FLASH data space
//* @param	DestinationAddress is address in OCM data space
//* @param	LengthBytes is the number of bytes to move
//*
//* @return
//*		- XST_SUCCESS if the write completes correctly
//*		- XST_FAILURE if the write fails to completes correctly
//*
//* @note		None.
//*
//****************************************************************************/
//u32 SDAccess( u32 SourceAddress, u32 DestinationAddress, u32 LengthBytes)
//{
//
//	FRESULT rc;	 /* Result code */
//	UINT br, n_portions,i;
//	const int sz_portion = 10000;
//	u8 tmp_array[sz_portion];
//
//	rc = f_lseek(&fil, SourceAddress);
//	if (rc) {
//		fsbl_printf(DEBUG_INFO,"SD: Unable to seek to %lx\n", SourceAddress);
//		return XST_FAILURE;
//	}
//
//	rc = f_read(&fil, (void*)DestinationAddress, LengthBytes, &br);
////	n_portions = LengthBytes/sz_portion + 1;
////	for(i=0; i<n_portions; i++)
////	{
////		if(i<n_portions-1)
////		{
////			rc=f_read(&fil, (void*)tmp_array, sz_portion, &br);
////			memcpy_ab(DestinationAddress+i*sz_portion, tmp_array, sz_portion);
////		}
////		else
////		{
////			rc=f_read(&fil, (void*)tmp_array, LengthBytes%sz_portion, &br);
////			memcpy_ab(DestinationAddress+i*sz_portion, tmp_array, LengthBytes%sz_portion);
////		}
////	}
//
//	if (rc) {
//		fsbl_printf(DEBUG_GENERAL,"*** ERROR: f_read returned %d\r\n", rc);
//	}
//
//	return XST_SUCCESS;
//
//} /* End of SDAccess */


/******************************************************************************/
/**
*
* This function closes the file object
*
* @param	None
*
* @return	None.
*
* @note		None.
*
****************************************************************************/
//void ReleaseSD(void) {
//
//	f_close(&fil);
//	return;
//}



//void BOOTbinOpen()
//{
//	FRESULT res;
//	UINT bytes_read;
//	char buffer[100];
//
//	// Монтирование диска (если еще не сделано)
//	res = f_mount(&fatfs, "0:/", 1); // "0:/" — номер логического диска
//	if (res != FR_OK) {
//		xil_printf("Mount failed\n\r");
//		return;
//	}
//
//	// Открытие файла BOOT.bin
//	res = f_open(&fil, "BOOT.bin", FA_READ);
//	if (res != FR_OK) {
//		xil_printf("File open failed\n\r");
//		return;
//	}
//
//}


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


void MountFS_ab()
{
	FRESULT res;
	//UINT bytes_read;
	//char buffer[100];

	// Монтирование диска (если еще не сделано)
	res = f_mount(&fatfs, "0:/", 1); // "0:/" — номер логического диска
	if (res != FR_OK) {
		xil_printf("Mount failed\n\r");
		return;
	}

	xil_printf("BOOT.bin size = %d\n\r", get_file_size("BOOT.bin"));
	xil_printf("b000.bin size = %d\n\r", get_file_size("b000.bin"));

}

#endif


