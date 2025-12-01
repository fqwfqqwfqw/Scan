#ifndef _DELAY_H_
#define _DELAY_H_
#include <n32l40x.h>

void delayInit(void);

void delayUs(u32 nus);
void delayMs(u16 nms);
#endif
