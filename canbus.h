/**
 * @project   AURA-1 / AURA-2 / SONET
 * @brief     [Main program]
 *
 * @author    aabcompass
 */
#ifndef CANBUS_H
#define CANBUS_H

#define BIT_UNICAN_HEAD_IS_DATA 	28
#define BIT_UNICAN_HEAD_SENDER		14
#define BIT_UNICAN_HEAD_RECEIVER	0

#define UNICAN_HEAD_IS_CMD			0
#define UNICAN_HEAD_IS_DATA			1

#define CMD_ID_TEST					0x0001

#define CMD_ID_D1					0x1233
#define CMD_ID_D3					0x1234

int RecvFrame(int if_id);
int CanPsConfig();
int SendFrame(u32 ID_29bit, u8* data, u32 len, int if_id);
void ProcessCANframe(u8* RxFrame);
u32 IsCanEmpty(int if_id);

#define CAN_BUS_AURA_INTERFACE_0	XPAR_XCANPS_0_DEVICE_ID
#define CAN_BUS_AURA_INTERFACE_1	XPAR_XCANPS_1_DEVICE_ID

#endif
