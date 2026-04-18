///**
// * @project   AURA-1 / AURA-2 / SONET
// * @brief     [Main program]
// *
// * @author    aabcompass
// */
//#include "hican.h"
//#include "xbasic_types.h"
//#include "canbus.h"
//
//
//int SendCommandHican(u32 is_answer, u32 is_confirm_required, u32 is_data_present, u32 info_id, u8* data, u16 len)
//{
//	u32 header = (HICAN_HEAD_CMD<<BIT_HICAN_HEAD_IS_DATA) |
//		(HICAN_SONET_ADDR << BIT_HICAN_SENDER_ADDR) |
//		(HICAN_RSSA_ADDR << BIT_HICAN_RECEIVER_ADDR) |
//		(is_answer << BIT_HICAN_IS_ANSWER) |
//		(is_confirm_required << BIT_HICAN_CONFIRM_REQUIRED) |
//		(is_data_present << BIT_HICAN_DATA_PRESENT) |
//		(info_id << BIT_HICAN_FRAME_INFO_ID);
//	return SendFrame(header, data, len);
//}
//
//int SendConfirmationCommandHican(u32 info_id, u32 returned_value)
//{
//	u8 data[] = {returned_value};
//	return SendCommandHican(HICAN_HEAD_IS_ANSWER, HICAN_HEAD_CONFIRM_NOT_REQUIRED, HICAN_HEAD_DATA_PRESENT, info_id, data, 1);
//}
//
//
//int SendDataHican(u32 data_seq, u32 info_id, u8* data, u16 len)
//{
//	u32 header = (HICAN_HEAD_DATA<<BIT_HICAN_HEAD_IS_DATA) |
//		(HICAN_SONET_ADDR << BIT_HICAN_SENDER_ADDR) |
//		(HICAN_RSSA_ADDR << BIT_HICAN_RECEIVER_ADDR) |
//		(HICAN_HEAD_NOT_ANSWER << BIT_HICAN_IS_ANSWER) |
//		(HICAN_HEAD_CONFIRM_NOT_REQUIRED << BIT_HICAN_CONFIRM_REQUIRED) |
//		(data_seq << BIT_HICAN_DATA_SEQ) |
//		(info_id << BIT_HICAN_FRAME_INFO_ID);
//	return SendFrame(header, data, len);
//}
//
//int SendArrayHican(u32 data_id, u8* data, u16 len)
//{
//	int i;
//	for(i = 0; i<len; i+=HICAN_FRAME_MAX_LEN) {
//		if(i == 0) {
//			return SendDataHican(HICAN_DATA_SEQ_START, data_id, data, len<8 ? len : HICAN_FRAME_MAX_LEN);
//		}
//		else if(len - i <= 8) {
//			return SendDataHican(HICAN_DATA_SEQ_END, data_id, data+i, (len-i)<8 ? len : HICAN_FRAME_MAX_LEN);
//		}
//		else {
//			return SendDataHican(HICAN_DATA_SEQ_CONT, data_id, data+i, HICAN_FRAME_MAX_LEN);
//		}
//	}
//	return 0;
//}
//
