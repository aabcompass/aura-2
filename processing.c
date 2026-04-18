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
#include "sd_sci_data.h"

DATA_TYPE_SON_D1_V0 sonet_frame_raw;
DATA_TYPE_SON_D3_V0 sonet_frame_int;

u8 flash_update[FLASH_UPDATE_ARRAY_SIZE_BYTES];

u32 flash_address_fw_write_offset = 0;

u32 integration = N_DEFAULT_INTEGRATION;
u32 integration_2frames = N_DEFAULT_INTEGRATION_2FRAMES;


u32 current_channel = CHANNEL_RAW; //0 - raw, 1 - int

XIntegrator integrator;
XIntegrator_2frames integrator_2frames;

static uint16_t global_packet_counter = 0;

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

/* Состояние для чтения файлов по CAN */
static uint32_t g_current_read_dir = 0;
static uint32_t g_current_read_file = 0;
static FIL* g_current_read_desc = NULL;

void SetCurrentDir(u32* RxFrame)
{
    // Значение параметра лежит во вторых 4 байтах данных (RxFrame[3])
    g_current_read_dir = RxFrame[3];
    xil_printf("Current read dir set to: %lu\n\r", g_current_read_dir);
}

// Команда 0x0063: Задать текущий файл
void SetCurrentFile(u32* RxFrame)
{
    // RxFrame[2] содержит время UNIX (младшие байты), RxFrame[3] - расширение (мс)
    // В зависимости от того, как вы склеиваете имя, здесь может быть адаптация.
    // Если по протоколу RxFrame[3] - это UNIX_TIME:
    uint32_t unix_time = RxFrame[3];

    g_current_read_file = unix_time;

    // Если был открыт предыдущий файл - закрываем его
    if (g_current_read_desc != NULL) {
        SDstopRecording(g_current_read_desc);
        g_current_read_desc = NULL;
    }

    // Открываем новый файл для чтения
    int res = SDstartReading(g_current_read_dir, g_current_read_file, NULL, 0, &g_current_read_desc);
    if (res == SD_OK) {
        xil_printf("File %lu opened successfully.\n\r", g_current_read_file);
    } else {
        xil_printf("Failed to open file %lu (Error: %d).\n\r", g_current_read_file, res);
    }
}

void GetFileFragment(u32* RxFrame)
{
	// Смещение находится во вторых 4 байтах полезной нагрузки (RxFrame[3])
	u32 offset = RxFrame[3];
	uint32_t bytes_read = 0;
	File_fragment fragment;

	// Очищаем структуру нулями
	memset(&fragment, 0, sizeof(File_fragment));

	// Заполняем заголовок SonetHeader
	fragment.sonet_header.w_0xFFFE = 0xFFFE;
	fragment.sonet_header.data_id = ID_FILE_FRAGMENT; // 0x1236
	// array_size = полный размер структуры минус размер самого заголовка SonetHeader
	fragment.sonet_header.array_size = sizeof(File_fragment) - sizeof(SonetHeader);
	fragment.sonet_header.packet_counter = global_packet_counter++;

	// Заполняем метаданные фрагмента
	fragment.file_numerical_name = g_current_read_file;
	fragment.file_offset = offset;

	// Читаем данные, если файл открыт
	if (g_current_read_desc != NULL) {
		int res = SDcontinueReading(g_current_read_desc,
									(char*)fragment.data,
									FILE_FRAGMENT_SIZE, // Всегда запрашиваем 736 байт
									offset,
									&bytes_read);       // Получаем реально прочитанное количество

		if (res == SD_OK) {
			fragment.fragment_size = bytes_read;
		} else {
			fragment.fragment_size = 0; // Ошибка чтения
			xil_printf("Read error at offset %lu\n\r", offset);
		}
	} else {
		fragment.fragment_size = 0; // Файл не открыт
		xil_printf("Error: File is not opened for reading!\n\r");
	}

	// Отправляем фрагмент по UniCAN
	// Функция SendFrameUnicanLong автоматически посчитает CRC и допишет в конец структуры.
	// Поэтому передаваемый размер (len) = размер структуры МИНУС 2 байта поля crc.
	SendFrameUnicanLong(ID_FILE_FRAGMENT, (u8*)&fragment, sizeof(File_fragment) - 2);

	// xil_printf("Sent fragment: offset=%lu, size=%lu\n\r", offset, bytes_read);
}

// Команда 0x0060: Получить свободное место на eMMC
void GetEmmcFreeSpace(void)
{
    uint32_t mb_free = 0;
    if (SDgetFreeSpace(&mb_free) == SD_OK) {
        // Отправляем ответ по CAN коротким сообщением (4 байта полезной нагрузки = uint32_t)
        SendFrameUnicanShort(CMD_GET_EMMC_FREE_SPACE, (u8*)&mb_free, 4);
        xil_printf("EMMC Free space: %lu MB\n\r", mb_free);
    } else {
        xil_printf("ERROR: Failed to get free space\n\r");
    }
}

// Команда 0x0065: Удалить файл
void RemoveFile(u32* RxFrame)
{
    // Как и в команде 0x63, ожидаем, что имя файла (unix_time) передается в RxFrame[3]
    uint32_t filename = RxFrame[3];

    // Защита: если файл, который мы хотим удалить, сейчас читается - принудительно закрываем его
    if (g_current_read_desc != NULL && g_current_read_file == filename) {
        SDstopRecording(g_current_read_desc);
        g_current_read_desc = NULL;
    }

    int res = SDremove(g_current_read_dir, filename);
    if (res == SD_OK) {
        xil_printf("File %lu deleted successfully from dir %lu.\n\r", filename, g_current_read_dir);
    } else {
        xil_printf("Failed to delete file %lu (Error: %d).\n\r", filename, res);
    }
}

// Команда 0x0066: Удалить все научные данные
void RemoveAllSciData(void)
{
    // Защита: закрываем текущий открытый файл
    if (g_current_read_desc != NULL) {
        SDstopRecording(g_current_read_desc);
        g_current_read_desc = NULL;
    }

    int res = SDremoveAllDirs();
    if (res == SD_OK) {
        xil_printf("All SCI data directories removed successfully.\n\r");
    } else {
        xil_printf("Failed to remove all SCI data (Error: %d).\n\r", res);
    }
}

// Команда 0x0062: Выдача листинга каталога
void GetListing(u32* RxFrame)
{
    // Имя директории (или 0 для корня) передается во вторых 4 байтах
    uint32_t dir_name = RxFrame[3];
    uint32_t list_size = 0;
    FIL* desc = NULL;
    int res;

    xil_printf("Generating listing for dir: %lu... \n\r", dir_name);

    // 1. Генерируем актуальный файл листинга на SD
    if (dir_name == 0) {
        res = SDgenerateListingRoot();
    } else {
        res = SDgenerateListing4dir(dir_name);
    }

    if (res != SD_OK) {
        xil_printf("ERROR: Failed to generate listing (Code: %d)\n\r", res);
        return;
    }

    // 2. Открываем сгенерированный файл для чтения
    res = SDopenListing(dir_name, &list_size, &desc);
    if (res != SD_OK) {
        xil_printf("ERROR: Failed to open listing file (Code: %d)\n\r", res);
        return;
    }

    // 3. Читаем записи порциями и отправляем в CAN
    SD_ListingItem_t item;
    uint32_t pos = 0;
    uint32_t bytes_read = 0;
    Listing_record record;

    while (pos < list_size) {
        res = SDcontinueReading(desc, (char*)&item, sizeof(SD_ListingItem_t), pos, &bytes_read);

        if (res == SD_OK && bytes_read == sizeof(SD_ListingItem_t)) {
            // Очищаем и заполняем структуру ответа
            memset(&record, 0, sizeof(Listing_record));
            record.sonet_header.w_0xFFFE = 0xFFFE;
            record.sonet_header.data_id = ID_DIR_LISTING;
            // Размер полезной нагрузки (без учета самого заголовка SonetHeader)
            record.sonet_header.array_size = sizeof(Listing_record) - sizeof(SonetHeader);
            record.sonet_header.packet_counter = global_packet_counter++;

            // Перекладываем данные
            record.file_numerical_name = item.name_val;
            record.file_size = item.size_val;
            record.is_last_record = 0; // Явно указываем, что это не конец списка

            // Отправляем пакет. Размер = общий размер структуры МИНУС 2 байта CRC
            SendFrameUnicanLong(ID_DIR_LISTING, (u8*)&record, sizeof(Listing_record) - 2);

            pos += sizeof(SD_ListingItem_t);
        } else {
            break; // Выход при ошибке чтения
        }
    }

    // 4. Закрываем файл листинга (освобождаем дескриптор)
    SDstopRecording(desc);

    // 5. Отправляем маркер конца листинга (EOF)
    memset(&record, 0, sizeof(Listing_record));
    record.sonet_header.w_0xFFFE = 0xFFFE;
    record.sonet_header.data_id = ID_DIR_LISTING;
    record.sonet_header.array_size = sizeof(Listing_record) - sizeof(SonetHeader);
    record.sonet_header.packet_counter = global_packet_counter++;

    record.file_numerical_name = 0;
    record.file_size = 0;
    record.is_last_record = 1; // Устанавливаем маркер окончания!

    SendFrameUnicanLong(ID_DIR_LISTING, (u8*)&record, sizeof(Listing_record) - 2);

    xil_printf("Listing sent successfully.\n\r");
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
