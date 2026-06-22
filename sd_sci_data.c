/**
 * @project   AURA-1 / AURA-2 / SONET
 * @brief     Scientific Data SD Card Interface Implementation
 */

#include "sd_sci_data.h"
#include <string.h>

/* --- Static Memory & State --- */
static FIL g_file_pool[MAX_OPEN_FILES];
static uint8_t g_file_pool_used[MAX_OPEN_FILES] = {0};

static uint64_t g_free_space_bytes = 0;
static uint8_t g_space_initialized = 0;

static uint32_t g_current_dir = 0xFFFFFFFF;
static uint32_t g_files_in_dir = 0;


/* --- Internal String & Path Helpers (No sprintf) --- */

/* Reverses a string in place */
static void str_reverse(char* str, int len) {
    int i = 0, j = len - 1;
    while (i < j) {
        char temp = str[i];
        str[i] = str[j];
        str[j] = temp;
        i++; j--;
    }
}

/* Converts uint32 to string with zero padding (e.g., 8 zeros) */
static int u32_to_str_pad(uint32_t val, char* buf, int pad_len) {
    int i = 0;
    if (val == 0) {
        buf[i++] = '0';
    } else {
        while (val > 0) {
            buf[i++] = (val % 10) + '0';
            val /= 10;
        }
    }
    while (i < pad_len) {
        buf[i++] = '0';
    }
    str_reverse(buf, i);
    buf[i] = '\0';
    return i;
}

/* Builds directory path: "1:/00000001" */
static void BuildDirPath(uint32_t dir_name, char* path) {
    int i = 0;
    path[i++] = '1'; path[i++] = ':'; path[i++] = '/';
    u32_to_str_pad(dir_name, &path[i], 8); /* 8 digits for directory */
}

/* Builds file path: "1:/00000001/1234567.890" */
static void BuildFilePath(uint32_t dir_name, uint32_t filename, char* path) {
    BuildDirPath(dir_name, path);
    int i = 0;
    while (path[i] != '\0') i++;
    path[i++] = '/';

    uint32_t name_part = filename / 1000;
    uint32_t ext_part = filename % 1000;

    i += u32_to_str_pad(name_part, &path[i], 7);
    path[i++] = '.';
    i += u32_to_str_pad(ext_part, &path[i], 3);
    path[i] = '\0';
}

/* Parses string "1234567.890" back to uint32_t */
static uint32_t ParseFilenameToU32(const char* fname) {
    uint32_t val = 0;
    for (int i = 0; fname[i] != '\0'; i++) {
        if (fname[i] >= '0' && fname[i] <= '9') {
            val = val * 10 + (fname[i] - '0');
        }
    }
    return val;
}

/* --- Internal Logic Helpers --- */

static FIL* AllocateDescriptor(void) {
    for (int i = 0; i < MAX_OPEN_FILES; i++) {
        if (!g_file_pool_used[i]) {
            g_file_pool_used[i] = 1;
            return &g_file_pool[i];
        }
    }
    return NULL;
}

static void FreeDescriptor(FIL* descriptor) {
    if (!descriptor) return;
    for (int i = 0; i < MAX_OPEN_FILES; i++) {
        if (&g_file_pool[i] == descriptor) {
            g_file_pool_used[i] = 0;
            break;
        }
    }
}

static int CheckFreeSpace(uint32_t required_bytes) {
    if (!g_space_initialized) {
        FATFS *fs;
        DWORD fre_clust;
        if (f_getfree(SD_LOGICAL_DRIVE, &fre_clust, &fs) != FR_OK) return SD_ERR_FILE_SYS;
        g_free_space_bytes = (uint64_t)fre_clust * fs->csize * 512ULL;
        g_space_initialized = 1;
    }
    if (g_free_space_bytes < required_bytes) return SD_ERR_NO_SPACE;
    return SD_OK;
}

static void UpdateFileCount(uint32_t dir_name, const char* dir_path) {
    DIR dir;
    FILINFO fno;
    uint32_t count = 0;

    if (f_opendir(&dir, dir_path) == FR_OK) {
        while (f_readdir(&dir, &fno) == FR_OK && fno.fname[0] != 0) {
            if (!(fno.fattrib & AM_DIR)) count++;
        }
        f_closedir(&dir);
    }
    g_current_dir = dir_name;
    g_files_in_dir = count;
}


/* --- Public API Implementation --- */

int SDstartRecording(uint32_t dir_name, uint32_t filename, char* data, uint32_t num_bytes, FIL** descriptor) {
	FRESULT ret;

	if (!descriptor) return SD_ERR_INVALID_PARAM;
    *descriptor = NULL;

    int space_stat = CheckFreeSpace(num_bytes);
    if (space_stat != SD_OK)
    {
    	xil_printf("space_stat=%d\n\r");
    	return space_stat;
    }

    char dir_path[20];
    BuildDirPath(dir_name, dir_path);

    /* Create dir if not exists */
    if (f_stat(dir_path, NULL) == FR_NO_FILE) {
    	ret = f_mkdir(dir_path);
    	if(ret)
    	{
        	xil_printf("f_mkdir returns %d\n\r", ret);
    		return SD_ERR_FILE_SYS;
        }
    }

    if (g_current_dir != dir_name) {
        UpdateFileCount(dir_name, dir_path);
    }
    if (g_files_in_dir >= MAX_FILES_PER_DIR) return SD_ERR_DIR_FULL;

    FIL* file = AllocateDescriptor();
    if (!file) return SD_ERR_NO_DESC;

    char file_path[32];
    BuildFilePath(dir_name, filename, file_path);

    ret = f_open(file, file_path, FA_CREATE_ALWAYS | FA_WRITE);
    if (ret != FR_OK) {
        xil_printf("fopen returns %d\n\r", ret);
    	FreeDescriptor(file);
        return SD_ERR_FILE_SYS;
    }

    UINT bw;
    if (f_write(file, data, num_bytes, &bw) != FR_OK || bw != num_bytes) {
        f_close(file);
        FreeDescriptor(file);
        return SD_ERR_IO;
    }

    g_free_space_bytes -= num_bytes;
    g_files_in_dir++;
    *descriptor = file;
    return SD_OK;
}

int SDcontinueRecording(FIL* descriptor, char* data, uint32_t num_bytes) {
    if (!descriptor) return SD_ERR_INVALID_PARAM;
    int space_stat = CheckFreeSpace(num_bytes);
    if (space_stat != SD_OK) return space_stat;

    UINT bw;
    if (f_write(descriptor, data, num_bytes, &bw) != FR_OK || bw != num_bytes) {
        return SD_ERR_IO;
    }
    g_free_space_bytes -= num_bytes;
    return SD_OK;
}

int SDstopRecording(FIL* descriptor) {
    if (!descriptor) return SD_ERR_INVALID_PARAM;
    f_close(descriptor);
    FreeDescriptor(descriptor);
    return SD_OK;
}

int SDstartReading(uint32_t dir_name, uint32_t filename, char* data, uint32_t num_bytes, FIL** descriptor) {
    if (!descriptor) return SD_ERR_INVALID_PARAM;
    *descriptor = NULL;

    FIL* file = AllocateDescriptor();
    if (!file) return SD_ERR_NO_DESC;

    char file_path[32];
    BuildFilePath(dir_name, filename, file_path);

    if (f_open(file, file_path, FA_READ) != FR_OK) {
        FreeDescriptor(file);
        return SD_ERR_NOT_FOUND;
    }

    UINT br;
    if (f_read(file, data, num_bytes, &br) != FR_OK || br != num_bytes) {
        f_close(file);
        FreeDescriptor(file);
        return SD_ERR_IO;
    }

    *descriptor = file;
    return SD_OK;
}

int SDcontinueReading(FIL* descriptor, char* data, uint32_t num_bytes, uint32_t pos, uint32_t* bytes_read)
{
    if (!descriptor) return SD_ERR_INVALID_PARAM;
    if (bytes_read) *bytes_read = 0;

    if (f_lseek(descriptor, pos) != FR_OK) return SD_ERR_FILE_SYS;

    UINT br;
    if (f_read(descriptor, data, num_bytes, &br) != FR_OK) {
        return SD_ERR_IO;
    }

    if (bytes_read) *bytes_read = br; // Передаем реальное количество прочитанных байт
    return SD_OK;
}

int SDremove(uint32_t dir_name, uint32_t filename) {
    char file_path[32];
    BuildFilePath(dir_name, filename, file_path);

    FILINFO fno;
    if (f_stat(file_path, &fno) == FR_OK) {
        g_free_space_bytes += fno.fsize; /* Recover space cache */
    } else {
        return SD_ERR_NOT_FOUND;
    }

    if (f_unlink(file_path) != FR_OK) return SD_ERR_FILE_SYS;

    if (g_current_dir == dir_name && g_files_in_dir > 0) {
        g_files_in_dir--;
    }
    return SD_OK;
}

int SDgenerateListing4dir(uint32_t dir_name) {
    DIR dir;
    FILINFO fno;
    char dir_path[20];
    char list_path[32];

    BuildDirPath(dir_name, dir_path);
    if (f_opendir(&dir, dir_path) != FR_OK) return SD_ERR_NOT_FOUND;

    /* list_path = "1:/00000001/LISTING.BIN" */
    int i = 0;
    while(dir_path[i] != '\0') { list_path[i] = dir_path[i]; i++; }
    const char* suffix = "/LISTING.BIN";
    for(int j=0; suffix[j] != '\0'; j++) { list_path[i++] = suffix[j]; }
    list_path[i] = '\0';

    FIL list_file;
    if (f_open(&list_file, list_path, FA_CREATE_ALWAYS | FA_WRITE) != FR_OK) {
        f_closedir(&dir);
        return SD_ERR_FILE_SYS;
    }

    SD_ListingItem_t item;
    UINT bw;
    while (f_readdir(&dir, &fno) == FR_OK && fno.fname[0] != 0) {
        if (!(fno.fattrib & AM_DIR)) {
            /* Skip LISTING.BIN itself */
            if (fno.fname[0] == 'L') continue;

            item.name_val = ParseFilenameToU32(fno.fname);
            item.size_val = fno.fsize;
            f_write(&list_file, &item, sizeof(item), &bw);
        }
    }
    f_close(&list_file);
    f_closedir(&dir);
    return SD_OK;
}

int SDgenerateListingRoot(void) {
    DIR dir;
    FILINFO fno;

    if (f_opendir(&dir, SD_LOGICAL_DRIVE) != FR_OK) return SD_ERR_NOT_FOUND;

    FIL list_file;
    if (f_open(&list_file, "1:/LISTING.BIN", FA_CREATE_ALWAYS | FA_WRITE) != FR_OK) {
        f_closedir(&dir);
        return SD_ERR_FILE_SYS;
    }

    SD_ListingItem_t item;
    UINT bw;
    while (f_readdir(&dir, &fno) == FR_OK && fno.fname[0] != 0) {
        if (fno.fattrib & AM_DIR) {
            item.name_val = ParseFilenameToU32(fno.fname);
            item.size_val = 0; /* Directories don't have file size */
            f_write(&list_file, &item, sizeof(item), &bw);
        }
    }
    f_close(&list_file);
    f_closedir(&dir);
    return SD_OK;
}

int SDopenListing(uint32_t dir_name, uint32_t* size, FIL** descriptor) {
    if (!descriptor || !size) return SD_ERR_INVALID_PARAM;
    *descriptor = NULL;

    char list_path[32];
    if (dir_name == 0) {
        list_path[0]='1'; list_path[1]=':'; list_path[2]='/';
        list_path[3]='L'; list_path[4]='I'; list_path[5]='S';
        list_path[6]='T'; list_path[7]='I'; list_path[8]='N';
        list_path[9]='G'; list_path[10]='.'; list_path[11]='B';
        list_path[12]='I'; list_path[13]='N'; list_path[14]='\0';
    } else {
        BuildDirPath(dir_name, list_path);
        int i = 0;
        while(list_path[i] != '\0') i++;
        const char* suffix = "/LISTING.BIN";
        for(int j=0; suffix[j] != '\0'; j++) { list_path[i++] = suffix[j]; }
        list_path[i] = '\0';
    }

    FILINFO fno;
    if (f_stat(list_path, &fno) != FR_OK) return SD_ERR_NOT_FOUND;
    *size = fno.fsize;

    FIL* file = AllocateDescriptor();
    if (!file) return SD_ERR_NO_DESC;

    if (f_open(file, list_path, FA_READ) != FR_OK) {
        FreeDescriptor(file);
        return SD_ERR_FILE_SYS;
    }

    *descriptor = file;
    return SD_OK;
}

int SDremoveAllDirs(void) {
    DIR root_dir, sub_dir;
    FILINFO root_fno, sub_fno;
    char path_buf[64];

    if (f_opendir(&root_dir, SD_LOGICAL_DRIVE) != FR_OK) return SD_ERR_NOT_FOUND;

    while (f_readdir(&root_dir, &root_fno) == FR_OK && root_fno.fname[0] != 0) {
        if (root_fno.fattrib & AM_DIR) {
            /* Open Sub-directory */
            int i = 0;
            path_buf[i++]='1'; path_buf[i++]=':'; path_buf[i++]='/';
            for(int j=0; root_fno.fname[j]!='\0'; j++) path_buf[i++] = root_fno.fname[j];
            path_buf[i] = '\0';

            if (f_opendir(&sub_dir, path_buf) == FR_OK) {
                while (f_readdir(&sub_dir, &sub_fno) == FR_OK && sub_fno.fname[0] != 0) {
                    if (!(sub_fno.fattrib & AM_DIR)) {
                        /* Delete file inside */
                        char file_path[64];
                        int k = 0;
                        while(path_buf[k] != '\0') { file_path[k] = path_buf[k]; k++; }
                        file_path[k++] = '/';
                        for(int j=0; sub_fno.fname[j]!='\0'; j++) file_path[k++] = sub_fno.fname[j];
                        file_path[k] = '\0';
                        f_unlink(file_path);
                    }
                }
                f_closedir(&sub_dir);
            }
            /* Delete empty directory */
            f_unlink(path_buf);
        }
    }
    f_closedir(&root_dir);

    /* Reset counters */
    g_current_dir = 0xFFFFFFFF;
    g_files_in_dir = 0;
    g_space_initialized = 0; /* Force recalculation next time */

    return SD_OK;
}

int SDgetFreeSpace(uint32_t* mb_free) {
    if (!mb_free) return SD_ERR_INVALID_PARAM;

    // Передаем 0, так как нам не нужно резервировать место, а нужно только
    // инициализировать кэш g_free_space_bytes, если это еще не сделано.
    int space_stat = CheckFreeSpace(0);
    if (space_stat != SD_OK) return space_stat;

    // Переводим байты в Мегабайты
    *mb_free = (uint32_t)(g_free_space_bytes / (1024 * 1024));
    return SD_OK;
}


void SDlibTest(void) {
    int res;
    FIL* desc = NULL;

    /* Буферы для записи порциями */
    char write_chunk1[] = "[CHUNK_1: START] ";
    char write_chunk2[] = "[CHUNK_2: MIDDLE] ";
    char write_chunk3[] = "[CHUNK_3: END]";

    /* Буфер для чтения (с запасом) */
    char read_buf[64];
    uint32_t list_size = 0;

    xil_printf("\r\n========================================\r\n");
    xil_printf("      STARTING SD_SCI_DATA TEST\r\n");
    xil_printf("========================================\r\n");

    /* ------------------------------------------------------------------
     * 1. ЗАПИСЬ ДАННЫХ
     * ------------------------------------------------------------------ */
    xil_printf("\r\n--- 1. Testing WRITE operations ---\r\n");

    /* Директория 100, Файл 1741000.001 (запись в 3 порции) */
    xil_printf("Writing Dir: 100, File: 1741000001 in 3 chunks... ");
    res = SDstartRecording(100, 1741000001, write_chunk1, 17, &desc);
    if (res == SD_OK) {
        SDcontinueRecording(desc, write_chunk2, 18);
        SDcontinueRecording(desc, write_chunk3, 14);
        SDstopRecording(desc);
        xil_printf("OK\r\n");
    } else {
        xil_printf("FAILED (Error: %d)\r\n", res);
    }

    /* Директория 100, Файл 1741000.002 (запись в 1 порцию) */
    xil_printf("Writing Dir: 100, File: 1741000002... ");
    res = SDstartRecording(100, 1741000002, "FILE_2_DATA", 11, &desc);
    if (res == SD_OK) {
        SDstopRecording(desc);
        xil_printf("OK\r\n");
    } else {
        xil_printf("FAILED (Error: %d)\r\n", res);
    }

    /* Директория 200, Файл 1742000.001 (создание новой директории) */
    xil_printf("Writing Dir: 200, File: 1742000001 (New Dir)... ");
    res = SDstartRecording(200, 1742000001, "DIR_2_DATA", 10, &desc);
    if (res == SD_OK) {
        SDstopRecording(desc);
        xil_printf("OK\r\n");
    } else {
        xil_printf("FAILED (Error: %d)\r\n", res);
    }

    /* ------------------------------------------------------------------
     * 2. ЧТЕНИЕ ДАННЫХ ПОРЦИЯМИ
     * ------------------------------------------------------------------ */
    xil_printf("\r\n--- 2. Testing READ operations ---\r\n");

    xil_printf("Reading Dir: 100, File: 1741000001 in 3 chunks...\r\n");

    /* Читаем первую порцию (17 байт) с нулевой позиции */
    for(int i=0; i<64; i++) read_buf[i] = 0; // Очистка буфера
    res = SDstartReading(100, 1741000001, read_buf, 17, &desc);
    if (res == SD_OK) {
        xil_printf("   Chunk 1: %s\r\n", read_buf);

        /* Читаем вторую порцию (18 байт) со смещением 17 */
        for(int i=0; i<64; i++) read_buf[i] = 0;
        res = SDcontinueReading(desc, read_buf, 18, 17, NULL);
        if (res == SD_OK) xil_printf("   Chunk 2: %s\r\n", read_buf);
        else xil_printf("   Chunk 2 FAILED (Error: %d)\r\n", res);

        /* Читаем третью порцию (14 байт) со смещением 17+18 = 35 */
        for(int i=0; i<64; i++) read_buf[i] = 0;
        res = SDcontinueReading(desc, read_buf, 14, 35, NULL);
        if (res == SD_OK) xil_printf("   Chunk 3: %s\r\n", read_buf);
        else xil_printf("   Chunk 3 FAILED (Error: %d)\r\n", res);

        /* Используем SDstopRecording для закрытия файла чтения (освобождает дескриптор) */
        SDstopRecording(desc);
    } else {
        xil_printf("   Read FAILED (Error: %d)\r\n", res);
    }

    /* ------------------------------------------------------------------
     * 3. ЛИСТИНГИ ДИРЕКТОРИЙ И КОРНЯ
     * ------------------------------------------------------------------ */
    xil_printf("\r\n--- 3. Testing LISTING operations ---\r\n");

    /* Листинг директории 100 */
    xil_printf("Generating listing for Dir 100... ");
    res = SDgenerateListing4dir(100);
    if (res == SD_OK) xil_printf("OK\r\n");
    else xil_printf("FAILED (Error: %d)\r\n", res);

    res = SDopenListing(100, &list_size, &desc);
    if (res == SD_OK) {
        xil_printf("   Opened listing, size: %lu bytes\r\n", list_size);

        SD_ListingItem_t item;
        uint32_t pos = 0;
        while (pos < list_size) {
            if (SDcontinueReading(desc, (char*)&item, sizeof(SD_ListingItem_t), pos, NULL) == SD_OK) {
                xil_printf("   -> File: %lu, Size: %lu bytes\r\n", item.name_val, item.size_val);
            }
            pos += sizeof(SD_ListingItem_t);
        }
        SDstopRecording(desc);
    }

    /* Листинг корневой директории */
    xil_printf("\r\nGenerating Root listing... ");
    res = SDgenerateListingRoot();
    if (res == SD_OK) xil_printf("OK\r\n");
    else xil_printf("FAILED (Error: %d)\r\n", res);

    res = SDopenListing(0, &list_size, &desc);
    if (res == SD_OK) {
        xil_printf("   Opened root listing, size: %lu bytes\r\n", list_size);

        SD_ListingItem_t item;
        uint32_t pos = 0;
        while (pos < list_size) {
            if (SDcontinueReading(desc, (char*)&item, sizeof(SD_ListingItem_t), pos, NULL) == SD_OK) {
                xil_printf("   -> Directory: %lu\r\n", item.name_val);
            }
            pos += sizeof(SD_ListingItem_t);
        }
        SDstopRecording(desc);
    }

    xil_printf("\r\n========================================\r\n");
    xil_printf("         TEST FINISHED\r\n");
    xil_printf("========================================\r\n\r\n");
}

int SDcreatePatternFile(uint32_t dir_name, uint32_t filename, uint32_t total_bytes, uint32_t increment) {
    char dir_path[20];
    char file_path[32];
    FIL file;
    FRESULT res;
    UINT bw;

    uint32_t current_val = 0;
    uint32_t bytes_written = 0;

    /* * Используем крошечный локальный буфер на 128 байт (32 слова),
     * чтобы практически не расходовать ни стек, ни кучу.
     */
    #define CHUNK_WORDS 32
    uint32_t buffer[CHUNK_WORDS];

    /* 1. Проверяем и создаем директорию, если ее нет */
    BuildDirPath(dir_name, dir_path);
    if (f_stat(dir_path, NULL) == FR_NO_FILE) {
        if (f_mkdir(dir_path) != FR_OK) return SD_ERR_FILE_SYS;
    }

    /* 2. Открываем файл (минуя наш пул дескрипторов, так как файл нужен только здесь и сейчас) */
    BuildFilePath(dir_name, filename, file_path);
    res = f_open(&file, file_path, FA_CREATE_ALWAYS | FA_WRITE);
    if (res != FR_OK) return SD_ERR_FILE_SYS;

    /* 3. Цикл генерации и записи паттерна */
    while (bytes_written < total_bytes) {
        uint32_t bytes_left = total_bytes - bytes_written;

        /* Вычисляем, сколько байт запишем в этой итерации (не больше размера буфера) */
        uint32_t bytes_to_write = (bytes_left >= (CHUNK_WORDS * 4)) ? (CHUNK_WORDS * 4) : bytes_left;

        /* Вычисляем, сколько целых 32-битных слов нужно сгенерировать.
           Даже если bytes_to_write не кратно 4 (остаток), мы генерируем полное слово,
           а f_write просто обрежет последний байт(ы) по границе total_bytes. */
        uint32_t words_to_generate = (bytes_to_write + 3) / 4;

        /* Заполняем буфер паттерном на лету */
        for (uint32_t i = 0; i < words_to_generate; i++) {
            buffer[i] = current_val;
            current_val += increment;
        }

        /* Сбрасываем порцию на SD-карту */
        res = f_write(&file, buffer, bytes_to_write, &bw);
        if (res != FR_OK || bw != bytes_to_write) {
            f_close(&file);
            return SD_ERR_IO;
        }

        bytes_written += bytes_to_write;
    }

    /* 4. Закрываем файл и обновляем глобальную статистику места */
    f_close(&file);

    if (g_space_initialized) {
        g_free_space_bytes -= total_bytes;
    }

    /* Обновляем счетчик файлов директории, если мы в ней */
    if (g_current_dir == dir_name) {
        g_files_in_dir++;
    }

    return SD_OK;
}

#include "xil_printf.h"

/**
 * @brief Выводит в консоль UART содержимое SD-карты (корень + 1 уровень вложенности)
 */
void SDprintFileSystemContents(void) {
    DIR root_dir, sub_dir;
    FILINFO fno, sub_fno;
    FRESULT res;
    char path_buf[64];

    xil_printf("\r\n=== File System Contents (%s) ===\r\n", SD_LOGICAL_DRIVE);

    // 1. Открываем корневой каталог
    res = f_opendir(&root_dir, SD_LOGICAL_DRIVE);
    if (res != FR_OK) {
        xil_printf("ERROR: Failed to open root directory (Code: %d)\r\n", res);
        return;
    }

    // 2. Читаем корень
    while (f_readdir(&root_dir, &fno) == FR_OK && fno.fname[0] != 0) {
        if (fno.fattrib & AM_DIR) {
            // Это директория. Выводим её имя
            xil_printf("[DIR]  /%s\r\n", fno.fname);

            // Собираем путь к этой директории вручную (без sprintf): "1:/DIR_NAME"
            int i = 0;
            path_buf[i++] = '1'; path_buf[i++] = ':'; path_buf[i++] = '/';
            for (int j = 0; fno.fname[j] != '\0'; j++) {
                path_buf[i++] = fno.fname[j];
            }
            path_buf[i] = '\0';

            // Открываем поддиректорию
            if (f_opendir(&sub_dir, path_buf) == FR_OK) {
                // Читаем файлы внутри поддиректории
                while (f_readdir(&sub_dir, &sub_fno) == FR_OK && sub_fno.fname[0] != 0) {
                    if (!(sub_fno.fattrib & AM_DIR)) {
                        xil_printf("  |-- %s \t(%lu bytes)\r\n", sub_fno.fname, sub_fno.fsize);
                    }
                }
                f_closedir(&sub_dir);
            } else {
                xil_printf("  |-- [ERROR: Cannot read dir]\r\n");
            }
        } else {
            // Это файл в корневом каталоге
            xil_printf("[FILE] /%s \t(%lu bytes)\r\n", fno.fname, fno.fsize);
        }
    }

    f_closedir(&root_dir);
    xil_printf("======================================\r\n\r\n");
}
