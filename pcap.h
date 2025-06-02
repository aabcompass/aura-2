#ifndef PCAP_LOADER_H
#define PCAP_LOADER_H

#include "xparameters.h"
#include "xdevcfg.h"
#include "xdevcfg_hw.h" // Убедитесь, что это включено для всех масок
#include "xil_types.h"
#include "xil_io.h"
#include "xil_printf.h"

// Макросы для таймаутов
#define PCAP_TRANSFER_TIMEOUT_US    1000000 // 1 секунда для DMA
#define PCAP_CFG_RDY_TIMEOUT_US     5000000 // 5 секунд для готовности конфигурации

// ОБНОВЛЕННОЕ ОПРЕДЕЛЕНИЕ МАСКИ ДЛЯ ОЧИСТКИ СТАТУСОВ
// Используем биты из XDCFG_INT_STS_OFFSET (Interrupt Status Register)
// и XDCFG_STATUS_OFFSET (Status Register).
// Важно: XDcfg_SetStatusRegister очищает биты в XDCFG_STATUS_OFFSET.
// XDcfg_IntrClear очищает биты в XDCFG_INT_STS_OFFSET.
// Мы должны различать, что очищать.
// Для простоты, создадим маску для очищаемых битов статуса, которые НЕ ИЗ РЕГИСТРА ПРЕРЫВАНИЙ.
// ** Исправлено согласно вашему xdevcfg_hw.h **
#define XDCFG_STATUS_CLEARABLE_MASK ( \
    XDCFG_STATUS_DMA_CMD_Q_F_MASK | \
    XDCFG_STATUS_DMA_CMD_Q_E_MASK | \
    XDCFG_STATUS_DMA_DONE_CNT_MASK | \
    XDCFG_STATUS_ILLEGAL_APB_ACCESS_MASK \
)

// Объявления функций
int PcapConfig_Prepare(void); // No DcfgPtr argument, as it's global inside .c file
int PcapConfig_TransferSingleChunk(const u8 *ChunkData, u32 ChunkBytes); // No DcfgPtr argument
int PcapConfig_Finalize(void); // No DcfgPtr argument
int IsPlConfigured(XDcfg *DcfgPtr); // DcfgPtr здесь нужен, если это внешняя функция проверки.
                                    // Если она тоже будет использовать глобальную DcfgInstance, то аргумент не нужен
// Добавим DcfgPtr в IsPlConfigured, чтобы она была более гибкой
// int IsPlConfigured(void); // Если вы тоже хотите, чтобы она использовала глобальный экземпляр

#endif // PCAP_LOADER_H
