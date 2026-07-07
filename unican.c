/**
 * @project   AURA-1 / AURA-2 / SONET
 * @brief     [Main program]
 *
 * @author    aabcompass
 */
#include "xbasic_types.h"
#include "canbus.h"
#include "sonet.h"
#include "string.h"

enum Long_message_type { NONE, FLASH_UPDATE};
enum Long_message_type long_message_type = NONE;
int long_message_cnt = 0;

u16 chunk_counter, prev_chunk_counter;
/*
X-Modem CRC16 x^16+x^12+x^5+1
*/

static int current_if_id = 0;


static const uint16_t CRC16UNICAN[256] =
{
	0x0000, 0x1021, 0x2042, 0x3063, 0x4084, 0x50a5, 0x60c6, 0x70e7,
	0x8108, 0x9129, 0xa14a, 0xb16b, 0xc18c, 0xd1ad, 0xe1ce, 0xf1ef,
	0x1231, 0x0210, 0x3273, 0x2252, 0x52b5, 0x4294, 0x72f7, 0x62d6,
	0x9339, 0x8318, 0xb37b, 0xa35a, 0xd3bd, 0xc39c, 0xf3ff, 0xe3de,
	0x2462, 0x3443, 0x0420, 0x1401, 0x64e6, 0x74c7, 0x44a4, 0x5485,
	0xa56a, 0xb54b, 0x8528, 0x9509, 0xe5ee, 0xf5cf, 0xc5ac, 0xd58d,
	0x3653, 0x2672, 0x1611, 0x0630, 0x76d7, 0x66f6, 0x5695, 0x46b4,
	0xb75b, 0xa77a, 0x9719, 0x8738, 0xf7df, 0xe7fe, 0xd79d, 0xc7bc,
	0x48c4, 0x58e5, 0x6886, 0x78a7, 0x0840, 0x1861, 0x2802, 0x3823,
	0xc9cc, 0xd9ed, 0xe98e, 0xf9af, 0x8948, 0x9969, 0xa90a, 0xb92b,
	0x5af5, 0x4ad4, 0x7ab7, 0x6a96, 0x1a71, 0x0a50, 0x3a33, 0x2a12,
	0xdbfd, 0xcbdc, 0xfbbf, 0xeb9e, 0x9b79, 0x8b58, 0xbb3b, 0xab1a,
	0x6ca6, 0x7c87, 0x4ce4, 0x5cc5, 0x2c22, 0x3c03, 0x0c60, 0x1c41,
	0xedae, 0xfd8f, 0xcdec, 0xddcd, 0xad2a, 0xbd0b, 0x8d68, 0x9d49,
	0x7e97, 0x6eb6, 0x5ed5, 0x4ef4, 0x3e13, 0x2e32, 0x1e51, 0x0e70,
	0xff9f, 0xefbe, 0xdfdd, 0xcffc, 0xbf1b, 0xaf3a, 0x9f59, 0x8f78,
	0x9188, 0x81a9, 0xb1ca, 0xa1eb, 0xd10c, 0xc12d, 0xf14e, 0xe16f,
	0x1080, 0x00a1, 0x30c2, 0x20e3, 0x5004, 0x4025, 0x7046, 0x6067,
	0x83b9, 0x9398, 0xa3fb, 0xb3da, 0xc33d, 0xd31c, 0xe37f, 0xf35e,
	0x02b1, 0x1290, 0x22f3, 0x32d2, 0x4235, 0x5214, 0x6277, 0x7256,
	0xb5ea, 0xa5cb, 0x95a8, 0x8589, 0xf56e, 0xe54f, 0xd52c, 0xc50d,
	0x34e2, 0x24c3, 0x14a0, 0x0481, 0x7466, 0x6447, 0x5424, 0x4405,
	0xa7db, 0xb7fa, 0x8799, 0x97b8, 0xe75f, 0xf77e, 0xc71d, 0xd73c,
	0x26d3, 0x36f2, 0x0691, 0x16b0, 0x6657, 0x7676, 0x4615, 0x5634,
	0xd94c, 0xc96d, 0xf90e, 0xe92f, 0x99c8, 0x89e9, 0xb98a, 0xa9ab,
	0x5844, 0x4865, 0x7806, 0x6827, 0x18c0, 0x08e1, 0x3882, 0x28a3,
	0xcb7d, 0xdb5c, 0xeb3f, 0xfb1e, 0x8bf9, 0x9bd8, 0xabbb, 0xbb9a,
	0x4a75, 0x5a54, 0x6a37, 0x7a16, 0x0af1, 0x1ad0, 0x2ab3, 0x3a92,
	0xfd2e, 0xed0f, 0xdd6c, 0xcd4d, 0xbdaa, 0xad8b, 0x9de8, 0x8dc9,
	0x7c26, 0x6c07, 0x5c64, 0x4c45, 0x3ca2, 0x2c83, 0x1ce0, 0x0cc1,
	0xef1f, 0xff3e, 0xcf5d, 0xdf7c, 0xaf9b, 0xbfba, 0x8fd9, 0x9ff8,
	0x6e17, 0x7e36, 0x4e55, 0x5e74, 0x2e93, 0x3eb2, 0x0ed1, 0x1ef0,
};


uint16_t unican_crc16(uint8_t *buf, uint16_t len)
{
	uint16_t i;
	uint16_t retval;
	retval = 0;
	//CORCONbits.PSV = 1;
	for (i = 0; i < len; i++)
	{
		retval = (retval<<8) ^ CRC16UNICAN[((retval>>8) ^ *buf++)&0x00FF];
	}
	return retval;
}

int SendFrameUnican(u32 is_data, u8* data, u16 len)
{
	u32 header = (is_data<<BIT_UNICAN_HEAD_IS_DATA) | (CANBUS_SONET_ADDR << BIT_UNICAN_HEAD_SENDER) | CANBUS_BCK_ADDR;
	return SendFrame(header, data, len, current_if_id);
}

int SendFrameUnicanShort(u16 id, u8* data, u16 len)
{
	u8 data_unican[8];
	memcpy(data_unican, &id, 2);
	memcpy(&data_unican[2], data, len);
	return SendFrameUnican(UNICAN_HEAD_IS_CMD, data_unican, len+2);
}


int SendFrameUnicanLong(u16 id, u8* data, u16 len)
{
    u16 crc;
    u32 i;
    u8 data_unican[8];
    u8 header_unican[8] = {0xFE, 0xFF, 0, 0, 0, 0, 0, 0};
    static u16 global_packet_counter = 0;

    u16 len_p_2 = len + 2; // Общий размер: полезная нагрузка + 2 байта CRC

    // 1. Формируем и отправляем заголовок
    memcpy(&header_unican[2], &id, 2);
    memcpy(&header_unican[4], &len_p_2, 2);
    memcpy(&header_unican[6], &global_packet_counter, 2);
    global_packet_counter++; // Инкремент сквозного счетчика

    SendFrameUnican(UNICAN_HEAD_IS_DATA, header_unican, 8);

    // 2. Отправляем полные 8-байтные кадры
    u16 full_frames = len / 8;
    for (i = 0; i < full_frames; i++) {
        SendFrameUnican(UNICAN_HEAD_IS_DATA, data + (i * 8), 8);
    }

    // 3. Формируем последний кадр (хвост данных + CRC)
    u16 remainder = len % 8;
    crc = unican_crc16(data, len);

    memset(data_unican, 0, 8); // Очищаем буфер от мусора
    if (remainder > 0) {
        // Копируем остаток данных (для нас это всегда 4 байта)
        memcpy(data_unican, data + (full_frames * 8), remainder);
    }

    // Проверка безопасности: влезет ли CRC в текущий 8-байтный кадр
    // (Поскольку мы выровняли структуры, remainder у нас = 4. Значит 4 <= 6)
    if (remainder <= 6) {
        memcpy(&data_unican[remainder], &crc, 2);
        return SendFrameUnican(UNICAN_HEAD_IS_DATA, data_unican, remainder + 2);
    } else {
        // Исключительная ситуация (например remainder == 7), когда
        // 1 байт CRC попадает в этот кадр, а 1 байт уходит в следующий.
        // Функция корректно обработает даже кривые структуры!
        u8* crc_ptr = (u8*)&crc;
        data_unican[7] = crc_ptr[0];
        SendFrameUnican(UNICAN_HEAD_IS_DATA, data_unican, 8);

        memset(data_unican, 0, 8);
        data_unican[0] = crc_ptr[1];
        return SendFrameUnican(UNICAN_HEAD_IS_DATA, data_unican, 1);
    }
}

void ProcessUNICANFrame(u8* RxFrame, int if_id) //if_id - which interface has provided this data
{
	u16 rcpt_data[3] = {0, 0, 0};
	u32 i;
	u16 crc,crc_rcv;
	u32 id_reg;
	id_reg = *(u32*)RxFrame;
	current_if_id = if_id;
	//xil_printf("id_reg=0x%08x\n\r", id_reg);
	if(long_message_type == NONE)
	{
		if((((id_reg>>1) & CANBUS_SONET_ADDR_MASK) == CANBUS_SONET_ADDR) ||
				(((id_reg>>1) & CANBUS_SONET_ADDR_MASK) == CANBUS_SONET_BROADCAST))
		{
			xil_printf("RcvCmd: %02x\n\r", RxFrame[8]);
			if(RxFrame[8] == 0xFE)
			{
				switch(RxFrame[10])
				{
					case CANBUS_DATA_DIRECT_FLASH_UPDATE:
						memcpy(&chunk_counter, &RxFrame[14], 2);
						long_message_type = FLASH_UPDATE;
						long_message_cnt = 0;
						break;
				}
			}
			else
			{
				switch(RxFrame[8])
				{
					case CMD_GET_VER: SendVersion2CAN(); break; //0x0100000000000000
					case CMD_GET_BITSTREAM_VER: SendBitStreamVersion2CAN(); break; //0x0200000000000000
					case CMD_RUN_ONCE: RunOnce(); break;
					case CMD_MONITORING_ON:  SmStart(); break; //0x0800000000000000
					case CMD_MONITORING_OFF:  SmStop(); break; //0x0900000000000000
					//case CMD_ACQUIRE: RunOnce();  break; //0x0200000000000000
					case CMD_SET_TIME_BIN: decode_can_time((u32*)RxFrame);break; // 0x19-00-MSL-MSH-TL-T1-T2-TH
					case CMD_BREAKDOWN_VOLT: WriteToMCP4728_ab((u16*)RxFrame); break; //0x2100AA0ABB0BCC0C
					case CMD_SET_INTEGRATION: SetIntegration((u32*)RxFrame); break;
					case CMD_SET_INTEGRATION2: SetIntegration_2frames((u32*)RxFrame); break;
					case CMD_SET_CHANNEL: SetChannel((u32*)RxFrame); break; //0x3400000001000000
					case CMD_SET_SYNC_THR: AuraDataProviderSetSyncThrP((u32*)RxFrame); break;
					case CMD_SET_PHASE: AuraDataProviderSetCAPSWPhaseP((u32*)RxFrame); break;
					case CMD_PELTIER_CTRL: EnPerlier((u32*)RxFrame); break;

					case CMD_SET_LATITUDE: SetLatitude((u32*)RxFrame); break; // 0x50
					case CMD_SET_LONGITUDE: SetLongitude((u32*)RxFrame); break; // 0x51
					case CMD_SET_ALTITUDE: SetAltitude((u32*)RxFrame); break; // 0x52
					case CMD_SET_GEO_TIME: SetGeoTime((u32*)RxFrame); break; // 0x53

					case CMD_GET_EMMC_FREE_SPACE: GetEmmcFreeSpace(); break; // 0x60
					case CMD_SET_CURRENT_DIR:     SetCurrentDir((u32*)RxFrame); break; // 0x61
					case CMD_GET_LISTING:         GetListing((u32*)RxFrame); break; // 0x62
					case CMD_SET_CURRENT_FILE:    SetCurrentFile((u32*)RxFrame); break; // 0x63
					case CMD_GET_FILE_FRAGMENT:   GetFileFragment((u32*)RxFrame); break; // 0x64
					case CMD_RM_FILE:             RemoveFile((u32*)RxFrame); break; // 0x65
					case CMD_RM_ALL_SCI:          RemoveAllSciData(); break; // 0x66
					case CMD_CREATE_TEST_FILE:    CreateTestFile((u32*)RxFrame); break; // 0x67

					case CMD_BOOT_INIT_STRUCT: BootInitializeStruct(); break; //0xD100000000000000
					case CMD_BOOT_SET_BOOT_ADDR: BootSetBootBinAddr((u32*)RxFrame); break; //0xD200000000008000
					case CMD_BOOT_SET_ELF_ADDR: BootSetElfAddr((u32*)RxFrame); break; //0xD300000000005400
					case CMD_FORMAT_QSPI_FLASH_0: FlashErase_ab_cmd(RxFrame, 0); break; //0xF000000000540004 Erase 4 sectors from  0x540000
					case CMD_FORMAT_QSPI_FLASH_1: FlashErase_ab_cmd(RxFrame, 1); break; //0xF100000000001740
					case CMD_QSPI_GLOBAL_OFFSET: Flash_set_global_offset(RxFrame); break; //0xF200000000005000
				}
				//case CMD_CH_DIR: f_chdir((char*)(RxFrame+10)); break;
			}
		}
	}
	else if(long_message_type == FLASH_UPDATE)
	{
		//for(i=0;i<8;i++)
		//	xil_printf("%02x ", RxFrame[8+i]);
		//print("\n\r");
		//xil_printf("long_message_cnt=%d\n\r", long_message_cnt);
		if(long_message_cnt == FLASH_UPDATE_ARRAY_SIZE_BYTES/8) {
			crc=calc_unican_crc16_2048b();
			xil_printf("chunk_counter=%d crc=0x%04x, crc_rcv=0x%04x", chunk_counter, crc, crc_rcv);
			if((chunk_counter - prev_chunk_counter) > 1)
			{
				print("Zeros\n\r");
				for(i=prev_chunk_counter+1;i<chunk_counter;i++) {
					FlashWrite_fw_zeros(FLASH_UPDATE_ARRAY_SIZE_BYTES*i, FLASH_UPDATE_ARRAY_SIZE_BYTES);
					print(".");
				}
			}
			FlashWrite_fw(FLASH_UPDATE_ARRAY_SIZE_BYTES*chunk_counter, FLASH_UPDATE_ARRAY_SIZE_BYTES);
			memcpy(&crc_rcv, &RxFrame[8],2);
			long_message_type = NONE;
			rcpt_data[0] = !(crc==crc_rcv); rcpt_data[1] = 0x802; rcpt_data[2] = chunk_counter;
			SendFrameUnicanShort(RCPT_DIRECT_FLASH_UPDATE, rcpt_data, 6);
			prev_chunk_counter = chunk_counter;
		}
		else {
			memcpy2flash_update(&RxFrame[8], long_message_cnt*8, 8);
		}
		long_message_cnt++;
	}
}

