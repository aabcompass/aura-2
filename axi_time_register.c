/**
 * @project   AURA-1 / AURA-2 / SONET
 * @brief     [Main program]
 *
 * @author    aabcompass
 */
#include "axi_time_register.h"
#include "xil_printf.h"

/**
 * @brief Runs a self-test on the axi_time_register device.
 *
 * This test writes a value to the writable registers, reads it back, and
 * verifies the data. It also exercises the increment command.
 *
 * @return
 *    - XST_SUCCESS if the test has completed successfully.
 *    - XST_FAILURE if the test has failed.
 */
int AXI_TIME_REG_SelfTest(void)
{
    u32 reg_value;
    const u32 test_value_sec = 12345678;

    xil_printf("--- Running Selftest for axi_time_register at 0x%08X ---\r\n", AXI_TIME_REG_BASEADDR);

    // 1. Disable all automatic increments to ensure a stable state for the test
    xil_printf("1. Disabling all increments...\r\n");
    AXI_TIME_REG_SetControl(0);
    reg_value = AXI_TIME_REG_GetControl();
    if (reg_value != 0)
    {
        xil_printf("   ERROR: Control register readback failed. Expected 0, got %d\r\n", reg_value);
        return XST_FAILURE;
    }

    // 2. Test TIME_SEC register write and read
    xil_printf("2. Testing TIME_SEC register...\r\n");
    AXI_TIME_REG_SetTimeSec(test_value_sec);
    reg_value = AXI_TIME_REG_GetTimeSec();
    if (reg_value != test_value_sec)
    {
        xil_printf("   ERROR: TIME_SEC register R/W failed. Wrote %d, read %d\r\n", test_value_sec, reg_value);
        return XST_FAILURE;
    }
    xil_printf("   Success. TIME_SEC = %d\r\n", reg_value);

    // 3. Test INC_SEC_CMD command
    xil_printf("3. Testing INC_SEC_CMD...\r\n");
    AXI_TIME_REG_CmdIncrementSec();
    reg_value = AXI_TIME_REG_GetTimeSec();
    if (reg_value != (test_value_sec + 1))
    {
        xil_printf("   ERROR: INC_SEC_CMD failed. Expected %d, got %d\r\n", (test_value_sec + 1), reg_value);
        return XST_FAILURE;
    }
    xil_printf("   Success. TIME_SEC incremented to %d\r\n", reg_value);

    // 4. Test Control register bits
    xil_printf("4. Testing CONTROL register bits...\r\n");
    AXI_TIME_REG_EnableExtIncrement();
    reg_value = AXI_TIME_REG_GetControl();
    if ((reg_value & AXI_TIME_REG_CONTROL_EN_EXT_INC_MASK) == 0)
    {
         xil_printf("   ERROR: Failed to set EN_EXT_INC bit.\r\n");
         return XST_FAILURE;
    }
    AXI_TIME_REG_EnableIntIncrement();
    reg_value = AXI_TIME_REG_GetControl();
    if ((reg_value & AXI_TIME_REG_CONTROL_EN_INT_INC_MASK) == 0)
    {
         xil_printf("   ERROR: Failed to set EN_INT_INC bit.\r\n");
         return XST_FAILURE;
    }
    AXI_TIME_REG_DisableExtIncrement();
    reg_value = AXI_TIME_REG_GetControl();
    if ((reg_value & AXI_TIME_REG_CONTROL_EN_EXT_INC_MASK) != 0)
    {
         xil_printf("   ERROR: Failed to clear EN_EXT_INC bit.\r\n");
         return XST_FAILURE;
    }
    AXI_TIME_REG_DisableIntIncrement();
    reg_value = AXI_TIME_REG_GetControl();
    if ((reg_value & AXI_TIME_REG_CONTROL_EN_INT_INC_MASK) != 0)
    {
         xil_printf("   ERROR: Failed to clear EN_INT_INC bit.\r\n");
         return XST_FAILURE;
    }
    xil_printf("   Success. Control bits can be set and cleared.\r\n");


    xil_printf("--- Selftest PASSED ---\r\n");
    return XST_SUCCESS;
}
