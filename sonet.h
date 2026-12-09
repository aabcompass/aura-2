/**
 * @project   AURA-1 / AURA-2 / SONET
 * @brief     [Main program]
 *
 * @author    aabcompass
 */
#ifndef SONET_H
#define SONET_H

#include "xbasic_types.h"


#define VER_INFO "a20302"

#define USE_UART_COMMANDS	1
#define USE_EMMC_TEST		0
#define START_UMMEDIATELLY	0

#define PROTOCOL_UNICAN
//#define PROTOCOL_HICAN
//#define USED_CAN_PROTOCOL PROTOCOL_HICAN

#define CANBUS_BCK_ADDR   		0x0001
#define CANBUS_SONET_ADDR 		0x002F
#define CANBUS_SONET_BROADCAST	0x0000
#define CANBUS_SONET_ADDR_MASK 	0x3FFF


#define HICAN_RSSA_ADDR		0x21
#define HICAN_SONET_ADDR	0x23


#define N_OF_COL_FS						6
#define N_OF_ROWS_FS					6
#define N_OF_PIX_FS   					(N_OF_COL_FS*N_OF_ROWS_FS)

#define N_OF_PIX_SPECTRUM				4
#define N_OF_PIX_LIMB					6

#define N_OF_PIX_TOTAL					(N_OF_PIX_FS + N_OF_PIX_SPECTRUM + N_OF_PIX_LIMB)

#define N_OF_FRAMES_D1_V0 				25
#define N_OF_FRAMES_D3_V0 				80

#define FLASH_UPDATE_ARRAY_SIZE_BYTES	2048

#define N_OF_TEMP_SENSORS				8

#define CHANNEL_RAW		0
#define CHANNEL_INT		1

#define N_DEFAULT_INTEGRATION			65536
#define N_DEFAULT_INTEGRATION_2FRAMES	1

typedef struct
{
	u16 w_0xABCD; //common for all arrays
	u16 data_id; //identifies specific file
} FileHeader;

typedef struct
{
	u16 w_0xFFFE; //common for all arrays
	u16 data_id; //identifies specific array
	u16 array_size; // number of bytes in sci data
	u16 packet_counter; //for data searching
} SonetHeader;

typedef struct
{
	u16 pixels_fs[N_OF_PIX_FS];
	u16 pixels_limb[N_OF_PIX_LIMB];
	u16 pixels_spectrum[N_OF_PIX_SPECTRUM];
} Sonet_sensors_AURA_1;

typedef struct
{
	u32 pixels_fs[N_OF_PIX_FS];
	u32 pixels_limb[N_OF_PIX_LIMB];
	u32 pixels_spectrum[N_OF_PIX_SPECTRUM];
} Sonet_sensors_AURA_1_int;


typedef struct
{
	u32 n_gtu; /*Number of GTUs from the last PPS*/
	u32 unix_time; /*Number of seconds from power-on. This time can be adjusted to a battery time*/
} TimeStamp_dual;

// Структура параметров, получаемых с борта
typedef struct
{
	u32 latitude;
	u32 longitude;
	u32 altitude;
	u32 unix_timestamp;
} Geospatial;

typedef struct
{
	u8 temp_sensor[N_OF_TEMP_SENSORS];
} Temp_sensors;

typedef struct
{
	// Unix timestamp
	TimeStamp_dual ts;
	// Flags
	u8 trig_type;
	u8 hv1;
	u8 hv2;
	u8 hv3;
	Temp_sensors temp_sensors;
	Sonet_sensors_AURA_1 frames[N_OF_FRAMES_D1_V0];
} DATA_TYPE_SON_D1_V0;

typedef struct
{
	// Unix timestamp
	TimeStamp_dual ts;
	// Flags
	u8 trig_type;
	u8 hv1;
	u8 hv2;
	u8 hv3;
	Temp_sensors temp_sensors;
	u32 k_integration;
	Sonet_sensors_AURA_1_int frames[N_OF_FRAMES_D3_V0];
} DATA_TYPE_SON_D3_V0;

typedef struct
{
	// Unix timestamp
	TimeStamp_dual ts;
	// Flags
	uint32_t trig_type;
	Geospatial geospatial;
	u16 hv1_ph;
	u16 hv2_sp;
	u16 hv3_limb;
	u16 status_word;
	Temp_sensors temp_sensors;
	Sonet_sensors_AURA_1_int frames[N_OF_FRAMES_D3_V0];
} DATA_TYPE_SON_D3_V1;

typedef struct
{
	SonetHeader sh;
	DATA_TYPE_SON_D1_V0 payload;
}
Z_DATA_TYPE_SON_D1_V0;

typedef struct
{
	FileHeader fh;
	DATA_TYPE_SON_D3_V0 payload;
}
Z_DATA_TYPE_SON_D3_V0;

typedef struct
{
	FileHeader fh;
	DATA_TYPE_SON_D3_V1 payload;
}
Z_DATA_TYPE_SON_D3_V1;

// Listings structures
#define ID_DIR_LISTING 0x1237
#pragma pack(push, 1)
typedef struct
{
	u32 file_numerical_name;     //CAN message 2
	u32 file_size;               //CAN message 2
	u16 is_last_record;          //CAN message 3 (0 - not last, 1 - last)
	u16 reserved_pad;            //CAN message 3
}
Listing_record;

typedef struct
{
	SonetHeader sonet_header;    //CAN message 1
	Listing_record listing_record;
	u16 crc;                     //CAN message 3
}
Z_Listing_record;


#define FILE_FRAGMENT_SIZE	(sizeof(u32)*N_OF_PIX_TOTAL*4)

#define ID_FILE_FRAGMENT 0x1236
typedef struct
{
	u32 file_numerical_name;   //CAN message 2
	u32 file_offset;
	u16 fragment_size;         //CAN message 3
	u16 is_last_record;          //CAN message 3 (0 - not last, 1 - last)
	u8 data[FILE_FRAGMENT_SIZE];
}
File_fragment;

typedef struct
{
	SonetHeader sonet_header;  //CAN message 1
	File_fragment file_fragment;
	u16 crc;
}
Z_File_fragment;


#pragma pack(pop)

// Структура данных телеметрии
//typedef struct
//{
//	SonetHeader sonet_header;   //CAN message 0 //стандартный заголовок
//	u16 counter;                //CAN message 1 // Счетчик отправленных пакетов телеметрии
//	u16 voltage_code;                           //Код напряжения питания ядра Xilinx
//	Temp_sensors temp_sensors;  //CAN message 2 // Значения с 4х датчиков температуры
//	Geospatial geospatial;      //CAN message 3-4 // latitude longitude altitude  unix_timestamp
//}
//Telemetry_packet;

//


#define CMD_GET_VER				0x01
#define CMD_GET_BITSTREAM_VER	0x02
#define CMD_RUN_ONCE			0x07
#define CMD_MONITORING_ON		0x08
#define CMD_MONITORING_OFF		0x09
#define CMD_SAVE_TO_CATALOG		0x0B

#define CMD_GET_PPS_CNT			0x10
#define CMD_SET_PPS_INTERNAL	0x11

#define CMD_SET_TIME_BCD		0x18 //not implemented
#define CMD_SET_TIME_BIN		0x19

#define CMD_BREAKDOWN_MODE		0x20
#define CMD_BREAKDOWN_VOLT		0x21

#define CMD_SET_INTEGRATION		0x30 /*0x0030 0x0000 <integration 32bit */
#define CMD_SET_INTEGRATION2	0x31 /*0x0031 0x0000 <integration 32bit */
#define CMD_SET_CHANNEL			0x34 /*0x0034 0x0000  <channel  32bit>  */
#define CMD_SET_SYNC_THR		0x35 /*0x0035 0x0000  <channel  32bit>  */
#define CMD_SET_PHASE			0x36 /*0x0036 0x0000  <channel  32bit>  */

#define CMD_PELTIER_CTRL		0x40 /*0x4000  0x0000  0x0000  0x0001 */

#define CMD_SET_LATITUDE		0x50
#define CMD_SET_LONGITUDE		0x51
#define CMD_SET_ALTITUDE		0x52
#define CMD_SET_GEO_TIME		0x53

#define CMD_GET_EMMC_FREE_SPACE	0x60
#define CMD_SET_CURRENT_DIR		0x61
#define CMD_GET_LISTING			0x62
#define CMD_SET_CURRENT_FILE	0x63
#define CMD_GET_FILE_FRAGMENT	0x64
#define CMD_RM_FILE				0x65
#define CMD_RM_ALL_SCI			0x66
#define CMD_CREATE_TEST_FILE    0x67


#define CMD_CH_DIR				0x80
//#define CMD_STOP_UPL_BOOT_BIN	0x30

#define CMD_BOOT_INIT_STRUCT	0xD1
#define CMD_BOOT_SET_BOOT_ADDR	0xD2
#define CMD_BOOT_SET_ELF_ADDR	0xD3


#define RCPT_DIRECT_FLASH_UPDATE 0xE0 /*0x00E0 0x0001(success) 0x0802 <counter>*/
#define CMD_FORMAT_QSPI_FLASH_0	0xF0 /*Erase 64 kB: 00F0 0x0000 <start> <size> divided by 256*/
#define CMD_FORMAT_QSPI_FLASH_1	0xF1 /*Erase 4 kB: 00F1 0x0000 <start> <size> divided by 256*/
#define CMD_QSPI_GLOBAL_OFFSET	0xF2 /*set global offset 00F2 0x0000 <offset> 0x0000 divided by 65536*/


//#define CMD_SET_UNIXTIME		0xF6
//#define CMD_GET_UNIXTIME		0xF7

//#define CANBUS_DATA_ID			0x00F0
#define CANBUS_DATA_DIRECT_FLASH_UPDATE		0x00F0 /*0xFFFE 0x00F0 0x0802 <counter>*/
#define CANBUS_

#define DATA_BASE_VALUE				0x8000
#define DATA_D_OFFSET			0 /* 4bit: 1..15: 1-D1, 3-D3, ...*/
#define DATA_FS_SIZE_OFFSET		4 /* 2bit: 1..2: 1-8x8, 2 - 6x6*/
#define DATA_TYPE_OFFSET		12 /*3bit: 1..7: 1-SCI, 2-TELEMETRY */
//0x9011 - D1
//0x9013 - D3
//0xA003 - thermometers


#endif
