/**
 * @project   AURA-1 / AURA-2 / SONET
 * @brief     [Main program]
 *
 * @author    aabcompass
 */
#ifndef UNICAN_H
#define UNICAN_H

#include "xbasic_types.h"

void ProcessUNICANFrame(u8* RxFrame, int if_id);
int SendFrameUnicanLong(u16 id, u8* data, u16 len);

#endif
