/**
 * @project   AURA-1 / AURA-2 / SONET
 * @brief     [Main program]
 *
 * @author    aabcompass
 */
#include "xiic_l.h"
#include "xparameters.h"

#define PERIPH_ADDR  0x43C00000

#define IIC_B_OFFSET 0x00010000

#define MCP4728_ADDR	0x60

unsigned WriteToMCP4728(u16* vals_12bit)
{
	u32 ret,i;
	u8 data[8];
	for(i=0;i<4;i++)
	{
		data[2*i+0] = ((vals_12bit[i]>>8)&0x0F);
		data[2*i+1] = (vals_12bit[i]&0xFF);
	}
	ret = XIic_Send(XPAR_AXI_IIC_B_BASEADDR, MCP4728_ADDR, data, 8, XIIC_STOP);
	xil_printf("ret=%d", ret);
	return ret;
}

unsigned WriteToTheDigitalR(u32 ic_num, u8 r_val)
{
//DA13 XPAR_AXI_IIC_A_BASEADDR 0x2D  num=0x00001
//DA12 XPAR_AXI_IIC_B_BASEADDR 0x2D  num=0x10001
//DA8  XPAR_AXI_IIC_B_BASEADDR 0x2C  num=0x10000
	u32 ret;
	u8 data[2];
	data[0] = 0;
	data[1] = r_val;
	ret = XIic_Send(XPAR_AXI_IIC_A_BASEADDR + (ic_num & IIC_B_OFFSET), 0x2C + (ic_num & 1), data, 2, XIIC_STOP);
	xil_printf("ic_num=%d, ret=%d", ic_num, ret);
	return ret;
}

u16 ReadFromTempSensor(u8 addr)
{
	u8 data[2];
	s8 d0;
	u32 N;
	s16 code, T;
	//print("0x51: ");
	data[0] = 0x51;
	N=XIic_Send(XPAR_AXI_IIC_B_BASEADDR, addr, data, 1, XIIC_STOP);
	//xil_printf("Sent %d bytes\n\r", N);
	if(N==0) return 0;
	data[0] = 0xAA;

	usleep(100000);  // Подождать 100 мс

	//print("0xAA: ");
	XIic_Send(XPAR_AXI_IIC_B_BASEADDR, addr, data, 1, XIIC_REPEATED_START);
	xil_printf("Addr 0x%02x: Sent %d bytes, " , addr, N);
	N=XIic_Recv(XPAR_AXI_IIC_B_BASEADDR, addr, data, 2, XIIC_STOP);
	xil_printf("Received %d bytes: %02x %02x,  ", N, data[0], data[1]);
	d0 = data[0];
	code = d0*256+data[1];
	T=code/326;
	xil_printf("T=%d\n\r", T);
	return T;
}

//int DS1631_ReadTemperature(XIicPs *IicInstance, u8 I2C_Addr, float *temperature) {
//    u8 RecvData[2];
//    int Status;
//
//    // Запуск преобразования температуры
//    u8 StartConvertCmd = 0x51;
//    Status = XIicPs_MasterSendPolled(IicInstance, &StartConvertCmd, 1, I2C_Addr);
//    if (Status != XST_SUCCESS) {
//        return XST_FAILURE;
//    }
//
//    // Ожидание завершения преобразования
//    usleep(100000);  // Подождать 100 мс
//
//    // Чтение температуры
//    u8 ReadTempCmd = 0xAA;
//    Status = XIicPs_MasterSendPolled(IicInstance, &ReadTempCmd, 1, I2C_Addr);
//    if (Status != XST_SUCCESS) {
//        return XST_FAILURE;
//    }
//
//    Status = XIicPs_MasterRecvPolled(IicInstance, RecvData, 2, I2C_Addr);
//    if (Status != XST_SUCCESS) {
//        return XST_FAILURE;
//    }
//
//    // Преобразование данных в температуру
//    int16_t tempRaw = (RecvData[0] << 8) | RecvData[1];
//    *temperature = (float)tempRaw / 256.0;
//
//    return XST_SUCCESS;
//}

void IIC_GPO_write(u32 param)
{
	xil_printf("param=%d\n\r", param);
	*(u32*)(XPAR_AXI_IIC_A_BASEADDR + XIIC_GPO_REG_OFFSET) = param;
}

