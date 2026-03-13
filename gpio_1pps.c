/**
 * @project   AURA-1 / AURA-2 / SONET
 * @brief     [Main program]
 *
 * @author    aabcompass
 */
#include <stdio.h>
//#include "platform.h"
#include "xil_printf.h"
#include "xgpiops.h"
#include "xscugic.h" // Драйвер для контроллера прерываний (GIC)
#include "xil_exception.h"
#include "xstatus.h"

// Определения констант
#define GPIO_DEVICE_ID      XPAR_XGPIOPS_0_DEVICE_ID
#define INTC_DEVICE_ID      XPAR_SCUGIC_SINGLE_DEVICE_ID
#define GPIO_INTERRUPT_ID   XPAR_XGPIOPS_0_INTR // ID прерывания GPIO в GIC

#define GPIO_PIN            22 // Наш пин MIO22

// Глобальные переменные
static XGpioPs Gpio;
static XScuGic Intc;
volatile static int InterruptCount = 0; // Счетчик срабатываний прерывания

// Прототипы функций
static void GpioIntrHandler(void *CallBackRef, int Bank, u32 Status);
static int SetupInterruptSystem(XScuGic *IntcInstancePtr, XGpioPs *GpioInstancePtr, u16 GpioIntrId);





int gpio_1pps_init()
{
    int Status;
    XGpioPs_Config *ConfigPtr;

    //init_platform();

    //xil_printf("--- GPIO PS Interrupt Example (MIO%d) ---\n\r", GPIO_PIN);

    // --- 1. Инициализация GPIO ---
    ConfigPtr = XGpioPs_LookupConfig(GPIO_DEVICE_ID);
    Status = XGpioPs_CfgInitialize(&Gpio, ConfigPtr, ConfigPtr->BaseAddr);
    if (Status != XST_SUCCESS) {
        xil_printf("GPIO CfgInitialize failed\n\r");
        return XST_FAILURE;
    }

    // --- 2. Настройка пина GPIO ---
    // Устанавливаем пин на вход
    XGpioPs_SetDirectionPin(&Gpio, GPIO_PIN, 0);
    // Устанавливаем тип прерывания. Например, по спадающему фронту (нажатие кнопки, подтянутой к VCC)
    // Другие варианты: XGPIOPS_IRQ_TYPE_EDGE_RISING, XGPIOPS_IRQ_TYPE_LEVEL_HIGH и т.д.
    XGpioPs_SetIntrTypePin(&Gpio, GPIO_PIN, XGPIOPS_IRQ_TYPE_EDGE_FALLING);

    // --- 3. Настройка системы прерываний ---
    Status = SetupInterruptSystem(&Intc, &Gpio, GPIO_INTERRUPT_ID);
    if (Status != XST_SUCCESS) {
        xil_printf("SetupInterruptSystem failed\n\r");
        return XST_FAILURE;
    }

    // --- 4. Включение прерывания на конкретном пине ---
    XGpioPs_IntrEnablePin(&Gpio, GPIO_PIN);

    //xil_printf("System is ready. Waiting for an interrupt on MIO%d...\n\r", GPIO_PIN);

    // --- 5. Основной цикл ---
    // Процессор может заниматься другими делами. Мы просто выводим счетчик.
    //while(1) {
        // Просто ждем, ничего не делая.
        // В реальном приложении здесь может быть полезная работа.
    //}

    //cleanup_platform();
    return 0;
}

/**
 * @brief Обработчик прерывания от GPIO (Interrupt Service Routine - ISR)
 *
 * Эта функция будет вызвана аппаратно, когда произойдет прерывание.
 * Она должна быть максимально быстрой!
 */
static void GpioIntrHandler(void *CallBackRef, int Bank, u32 Status)
{
    XGpioPs *GpioInstancePtr = (XGpioPs *)CallBackRef;

    // Увеличиваем счетчик, чтобы видеть в main, что прерывание произошло
    InterruptCount++;
    xil_printf("Interrupt! Count: %d\n\r", InterruptCount);

    // **ВАЖНО**: Очищаем флаг прерывания на пине.
    // Если этого не сделать, прерывание будет срабатывать бесконечно.
    XGpioPs_IntrClearPin(GpioInstancePtr, GPIO_PIN);
}

/**
 * @brief Настраивает всю систему прерываний: GIC и подключение обработчика.
 */
static int SetupInterruptSystem(XScuGic *IntcInstancePtr, XGpioPs *GpioInstancePtr, u16 GpioIntrId)
{
    int Status;
    XScuGic_Config *IntcConfig;

    // --- Инициализация контроллера прерываний (GIC) ---
    IntcConfig = XScuGic_LookupConfig(INTC_DEVICE_ID);
    if (NULL == IntcConfig) {
        return XST_FAILURE;
    }
    Status = XScuGic_CfgInitialize(IntcInstancePtr, IntcConfig, IntcConfig->CpuBaseAddress);
    if (Status != XST_SUCCESS) {
        return XST_FAILURE;
    }

    // --- Настройка и подключение обработчика исключений к процессору ---
    Xil_ExceptionRegisterHandler(XIL_EXCEPTION_ID_INT,
                               (Xil_ExceptionHandler)XScuGic_InterruptHandler,
                               IntcInstancePtr);

    // --- Подключение нашего конкретного обработчика для GPIO ---
    // Сообщаем GIC, какую функцию вызывать (GpioIntrHandler), когда придет прерывание с ID=GpioIntrId
    Status = XScuGic_Connect(IntcInstancePtr, GpioIntrId,
                           (Xil_ExceptionHandler)GpioIntrHandler,
                           (void *)GpioInstancePtr);
    if (Status != XST_SUCCESS) {
        return XST_FAILURE;
    }

    // --- Включение прерывания в GIC ---
    XScuGic_Enable(IntcInstancePtr, GpioIntrId);

    // --- Включение исключений в процессоре ---
    Xil_ExceptionEnable();

    return XST_SUCCESS;
}

/**
 * @brief Функция поллинга (опроса) состояния пина
 * Просто читает текущее значение и выводит его.
 */
u32 PollGpioPin(XGpioPs *GpioInstancePtr, int Pin)
{
    u32 PinValue;

    // Читаем текущее состояние пина
    PinValue = XGpioPs_ReadPin(GpioInstancePtr, Pin);

    // Выводим информацию в консоль
    // Добавляем счетчик прерываний для полноты картины
    //xil_printf("[Polling Check] MIO%d state: %lu | Interrupts so far: %d\n\r",
    //           Pin, PinValue, InterruptCount);
    return PinValue;
}

int GetGpio1PPS()
{
	return PollGpioPin(&Gpio, GPIO_PIN);
}
