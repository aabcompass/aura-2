/**
 * @project   AURA-1 / AURA-2 / SONET
 * @brief     eMMC Read/Write Speed Test Module
 */
#ifndef EMMC_TEST_H
#define EMMC_TEST_H

#include "xil_types.h"

// Размер блока 10 КБ
#define EMMC_TEST_BLOCK_SIZE    10240

// Количество блоков для теста (1000 блоков * 10 КБ = ~10 МБ)
#define EMMC_TEST_NUM_BLOCKS    1000

/**
 * @brief Запускает тест скорости записи и чтения eMMC.
 * @param logical_drive Строка с логическим диском, например "0:/" или "1:/".
 */
void Run_eMMC_SpeedTest(const char* logical_drive);

#endif /* EMMC_TEST_H */
