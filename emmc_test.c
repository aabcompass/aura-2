/**
 * @project   AURA-1 / AURA-2 / SONET
 * @brief     eMMC Read/Write Speed Test Module
 */
#include "emmc_test.h"
#include "xil_printf.h"
#include "ff.h"
#include "xtime_l.h"
#include "sonet.h"

#if USE_EMMC_TEST==1

// Выделяем буфер в секции bss (чтобы не переполнить стек)
static u8 rw_buffer[EMMC_TEST_BLOCK_SIZE];

void Run_eMMC_SpeedTest(const char* logical_drive)
{
    FATFS fs;
    FIL fil;
    FRESULT fr;
    UINT bw, br;
    XTime t_start, t_end;
    double time_s;
    double speed_mbps;
    u32 i;

    char filename[32];
    // Формируем путь к тестовому файлу
    strcpy(filename, logical_drive);
    strcat(filename, "speedtst.bin");

    xil_printf("\r\n--- eMMC Speed Test Started ---\r\n");
    xil_printf("Logical Drive: %s\r\n", logical_drive);
    xil_printf("Block size: %d bytes (10 KB)\r\n", EMMC_TEST_BLOCK_SIZE);
    xil_printf("Total test size: %d bytes (~%d MB)\r\n",
               EMMC_TEST_BLOCK_SIZE * EMMC_TEST_NUM_BLOCKS,
               (EMMC_TEST_BLOCK_SIZE * EMMC_TEST_NUM_BLOCKS) / (1024 * 1024));

    // 1. Монтируем файловую систему
    fr = f_mount(&fs, logical_drive, 1);
    if (fr != FR_OK) {
        xil_printf("ERROR: f_mount failed with code %d\r\n", fr);
        return;
    }

    // Заполняем буфер тестовыми данными (например, 0xAA)
    memset(rw_buffer, 0xAA, EMMC_TEST_BLOCK_SIZE);

    // ==========================================
    // ТЕСТ ЗАПИСИ (WRITE)
    // ==========================================
    fr = f_open(&fil, filename, FA_CREATE_ALWAYS | FA_WRITE);
    if (fr != FR_OK) {
        xil_printf("ERROR: Failed to open file for writing. Code: %d\r\n", fr);
        f_mount(NULL, logical_drive, 0);
        return;
    }

    xil_printf("Testing WRITE speed... ");

    // Запускаем таймер
    XTime_GetTime(&t_start);

    for (i = 0; i < EMMC_TEST_NUM_BLOCKS; i++) {
        fr = f_write(&fil, rw_buffer, EMMC_TEST_BLOCK_SIZE, &bw);
        if (fr != FR_OK || bw != EMMC_TEST_BLOCK_SIZE) {
            xil_printf("\r\nERROR: Write failed at block %d. Code: %d\r\n", i, fr);
            break;
        }
    }

    // Останавливаем таймер
    XTime_GetTime(&t_end);
    f_close(&fil);

    if (fr == FR_OK) {
        // Вычисляем время и скорость (1 МБ = 1048576 байт)
        time_s = 1.0 * (t_end - t_start) / COUNTS_PER_SECOND;
        speed_mbps = ((double)(EMMC_TEST_BLOCK_SIZE * EMMC_TEST_NUM_BLOCKS) / 1048576.0) / time_s;

        // В xil_printf нет нативной поддержки %f, поэтому выводим целую и дробную часть
        u32 speed_int = (u32)speed_mbps;
        u32 speed_frac = (u32)((speed_mbps - speed_int) * 100);
        u32 time_int = (u32)time_s;
        u32 time_frac = (u32)((time_s - time_int) * 1000);

        xil_printf("Done.\r\n");
        xil_printf("Time: %d.%03d s, Speed: %d.%02d MB/s\r\n", time_int, time_frac, speed_int, speed_frac);
    }

    // ==========================================
    // ТЕСТ ЧТЕНИЯ (READ)
    // ==========================================
    fr = f_open(&fil, filename, FA_READ);
    if (fr != FR_OK) {
        xil_printf("ERROR: Failed to open file for reading. Code: %d\r\n", fr);
        f_mount(NULL, logical_drive, 0);
        return;
    }

    xil_printf("Testing READ speed... ");

    // Очищаем буфер, чтобы избежать кеширования в памяти (чисто для достоверности)
    memset(rw_buffer, 0x00, EMMC_TEST_BLOCK_SIZE);

    // Запускаем таймер
    XTime_GetTime(&t_start);

    for (i = 0; i < EMMC_TEST_NUM_BLOCKS; i++) {
        fr = f_read(&fil, rw_buffer, EMMC_TEST_BLOCK_SIZE, &br);
        if (fr != FR_OK || br != EMMC_TEST_BLOCK_SIZE) {
            xil_printf("\r\nERROR: Read failed at block %d. Code: %d\r\n", i, fr);
            break;
        }
    }

    // Останавливаем таймер
    XTime_GetTime(&t_end);
    f_close(&fil);

    if (fr == FR_OK) {
        // Вычисляем время и скорость
        time_s = 1.0 * (t_end - t_start) / COUNTS_PER_SECOND;
        speed_mbps = ((double)(EMMC_TEST_BLOCK_SIZE * EMMC_TEST_NUM_BLOCKS) / 1048576.0) / time_s;

        u32 speed_int = (u32)speed_mbps;
        u32 speed_frac = (u32)((speed_mbps - speed_int) * 100);
        u32 time_int = (u32)time_s;
        u32 time_frac = (u32)((time_s - time_int) * 1000);

        xil_printf("Done.\r\n");
        xil_printf("Time: %d.%03d s, Speed: %d.%02d MB/s\r\n", time_int, time_frac, speed_int, speed_frac);
    }

    // Удаляем тестовый файл и отмонтируем диск
    f_unlink(filename);
    f_mount(NULL, logical_drive, 0);
    xil_printf("--- eMMC Speed Test Finished ---\r\n\r\n");
}
#include "ff.h"
#include "xil_printf.h"

/**
 * @brief Выводит информацию об общем и свободном месте на диске
 * @param logical_drive Логический диск (например, "1:/")
 */
void Print_eMMC_Space(const char* logical_drive)
{
    FATFS *fs;
    DWORD fre_clust, fre_sect, tot_sect;
    FRESULT res;

    // Получаем информацию о томе и количестве свободных кластеров
    res = f_getfree(logical_drive, &fre_clust, &fs);
    if (res != FR_OK) {
        xil_printf("ERROR: f_getfree failed with code %d\r\n", res);
        return;
    }

    // Вычисляем общее количество секторов и свободных секторов
    // В FAT32 полезные данные начинаются с кластера 2, поэтому вычитаем 2
    tot_sect = (fs->n_fatent - 2) * fs->csize;
    fre_sect = fre_clust * fs->csize;

    // Предполагаем, что размер сектора = 512 байт (стандарт для eMMC/SD).
    // Чтобы перевести секторы в Мегабайты, делим на 2048 (т.к. 2048 * 512 = 1 048 576 байт = 1 МБ)
    u32 tot_mb = tot_sect / 2048;
    u32 fre_mb = fre_sect / 2048;
    u32 used_mb = tot_mb - fre_mb;

    // Если размер диска в гигабайтах, можно выводить дробные значения ГБ
    xil_printf("\r\n--- eMMC Storage Info (%s) ---\r\n", logical_drive);
    xil_printf("Total space: %lu MB\r\n", tot_mb);
    xil_printf("Used space:  %lu MB\r\n", used_mb);
    xil_printf("Free space:  %lu MB\r\n", fre_mb);
    xil_printf("------------------------------\r\n\r\n");
}

#endif /*USE_EMMC_TEST*/
