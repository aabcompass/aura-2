/**
 * @project   AURA-1 / AURA-2 / SONET
 * @brief     [Main program]
 *
 *Vivado/Vitis  2023.1
Zynq7000 xc7z020
Сгенерируй ядро для AXI4lite.
Язык VHDL.
Название ядра axi_time_register.`
Ядро содержит два регистра.
1. Регистр секундного времени.
1.1. Значение регистра можно читать/записывать через AXI4lite
1.2. Значение регистра можно инкрементировать на единицу через AXI4lite
1.3. Значение регистра можно инкрементировать на единицу по фронту с внешнего порта.
1.3.1. Должна быть возможность включения(1)/отключения(0) функции "инкрементировать на единицу по фронту с внешнего порта".  Включение/отключение реализуется через AXI4lite.
1.4. В ядре должен быть внутренний генератор секундных импульсов.
1.5. Значение регистра можно инкрементировать на единицу по фронту с внутреннего генератора секундных импульсов.
1.5.1. Должна быть возможность включения(1)/отключения(0) функции "инкрементировать на единицу по фронту с внутреннего генератора секундных импульсов".  Включение/отключение реализуется через AXI4lite.
2. Регистр микросекундного времени.
2.1. В ядре должен быть внутренний генератор микросекундных импульсов.
2.2. Регистр инкрементируется от внутреннего генератора микросекундных импульсов.
2.3. Регистр сбрасывается при инкременте регистра секундного времени.
3. Timestamp
3.1. Ядро имеет внешний порт stamp.
3.2. Ядро копирует значения Регистра секундного времени и Регистра микросекундного времени в два другие регистра. Эти регистры содержат timestamps.
3.2. Значения регистров timestamp можно вычитать через AXI4lite.
4. В ядре должен быть счетчик фронтов с внешнего порта, по которым происходит инкремент секундного регистра.
4.1. Значение счетчика можно вычитать через AXI4lite.
5. В ядре должен быть счетчик фронтов с внешнего порта, по которым происходит копирование в timestamp.
5.1. Значение счетчика можно вычитать через AXI4lite.
 *
 *
 *
 * @author    aabcompass
 */
#ifndef AXI_TIME_REGISTER_H_
#define AXI_TIME_REGISTER_H_

/***************************** Include Files *******************************/

#include "xil_io.h"
#include "xstatus.h"
#include "xparameters.h" // Включаем для доступа к адресам железа

/************************** Constant Definitions ***************************/

/**
 * @file axi_time_register.h
 * @brief Driver for the AXI Time Register IP core.
 *
 * This version of the driver is hard-coded to a single IP instance
 * using the base address defined in xparameters.h.
 */

/**
 * @brief Base address of the AXI_TIME_REGISTER IP core.
 *
 * @note Убедитесь, что это имя (`XPAR_AXI_TIME_REGISTER_0_S_AXI_BASEADDR`)
 *       соответствует тому, что сгенерировано в вашем файле xparameters.h.
 */
#define AXI_TIME_REG_BASEADDR XPAR_AXI_TIME_REGISTER_0_BASEADDR

/**************************** Register Offsets *****************************/

#define AXI_TIME_REG_TIME_SEC_OFFSET         0x00
#define AXI_TIME_REG_INC_SEC_CMD_OFFSET      0x04
#define AXI_TIME_REG_CONTROL_OFFSET          0x08
#define AXI_TIME_REG_TIME_USEC_OFFSET        0x0C
#define AXI_TIME_REG_TIMESTAMP_SEC_OFFSET    0x10
#define AXI_TIME_REG_TIMESTAMP_USEC_OFFSET   0x14
#define AXI_TIME_REG_EXT_SEC_INC_CNT_OFFSET  0x18
#define AXI_TIME_REG_STAMP_CNT_OFFSET        0x1C

/************************* Control Register Masks **************************/

#define AXI_TIME_REG_CONTROL_EN_EXT_INC_MASK  0x00000001  // Bit 0: Enable external increment
#define AXI_TIME_REG_CONTROL_EN_INT_INC_MASK  0x00000002  // Bit 1: Enable internal 1Hz increment

/************************** Low-Level API Macros ***************************/

/**
 * @brief Writes a value to a register in the axi_time_register core.
 * @param RegOffset is the register offset.
 * @param Data is the value to write.
 */
#define AXI_TIME_REG_WriteReg(RegOffset, Data) \
    Xil_Out32(AXI_TIME_REG_BASEADDR + (RegOffset), (u32)(Data))

/**
 * @brief Reads a value from a register in the axi_time_register core.
 * @param RegOffset is the register offset.
 * @return The read value.
 */
#define AXI_TIME_REG_ReadReg(RegOffset) \
    Xil_In32(AXI_TIME_REG_BASEADDR + (RegOffset))

/************************** High-Level API Macros **************************/

// --- Seconds Register (TIME_SEC) ---
#define AXI_TIME_REG_SetTimeSec(seconds) \
    AXI_TIME_REG_WriteReg(AXI_TIME_REG_TIME_SEC_OFFSET, seconds)

#define AXI_TIME_REG_GetTimeSec() \
    AXI_TIME_REG_ReadReg(AXI_TIME_REG_TIME_SEC_OFFSET)

// --- Increment Command (INC_SEC_CMD) ---
#define AXI_TIME_REG_CmdIncrementSec() \
    AXI_TIME_REG_WriteReg(AXI_TIME_REG_INC_SEC_CMD_OFFSET, 1) // Data value doesn't matter

// --- Control Register (CONTROL) ---
#define AXI_TIME_REG_SetControl(control_value) \
    AXI_TIME_REG_WriteReg(AXI_TIME_REG_CONTROL_OFFSET, control_value)

#define AXI_TIME_REG_GetControl() \
    AXI_TIME_REG_ReadReg(AXI_TIME_REG_CONTROL_OFFSET)

// --- Helper macros for Control Register bits ---
#define AXI_TIME_REG_EnableExtIncrement() \
    AXI_TIME_REG_SetControl(AXI_TIME_REG_GetControl() | AXI_TIME_REG_CONTROL_EN_EXT_INC_MASK)

#define AXI_TIME_REG_DisableExtIncrement() \
    AXI_TIME_REG_SetControl(AXI_TIME_REG_GetControl() & ~AXI_TIME_REG_CONTROL_EN_EXT_INC_MASK)

#define AXI_TIME_REG_EnableIntIncrement() \
    AXI_TIME_REG_SetControl(AXI_TIME_REG_GetControl() | AXI_TIME_REG_CONTROL_EN_INT_INC_MASK)

#define AXI_TIME_REG_DisableIntIncrement() \
    AXI_TIME_REG_SetControl(AXI_TIME_REG_GetControl() & ~AXI_TIME_REG_CONTROL_EN_INT_INC_MASK)


// --- Read-Only Registers ---
#define AXI_TIME_REG_GetTimeUsec() \
    AXI_TIME_REG_ReadReg(AXI_TIME_REG_TIME_USEC_OFFSET)

#define AXI_TIME_REG_GetTimestampSec() \
    AXI_TIME_REG_ReadReg(AXI_TIME_REG_TIMESTAMP_SEC_OFFSET)

#define AXI_TIME_REG_GetTimestampUsec() \
    AXI_TIME_REG_ReadReg(AXI_TIME_REG_TIMESTAMP_USEC_OFFSET)

#define AXI_TIME_REG_GetExtIncCount() \
    AXI_TIME_REG_ReadReg(AXI_TIME_REG_EXT_SEC_INC_CNT_OFFSET)

#define AXI_TIME_REG_GetStampCount() \
    AXI_TIME_REG_ReadReg(AXI_TIME_REG_STAMP_CNT_OFFSET)


/************************** Function Prototypes ****************************/

/**
 * @brief Runs a self-test on the driver/device.
 * @return XST_SUCCESS if the test passes, otherwise XST_FAILURE.
 */
int AXI_TIME_REG_SelfTest(void);


#endif /* AXI_TIME_REGISTER_H_ */
