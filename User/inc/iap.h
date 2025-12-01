#ifndef _IAP_H_
#define _IAP_H_
#include "n32l40x.h"

#define FLASH_BASE_ADDRESS		0x08000000

void Jump_To_App(uint32_t address);

u32 readFlashOneData(u32 readDataAddress);
void readFlashManyData(u32 readDataStartAddress, u32 *readBuffer, u16 readLength);
int writeFlashData(u32 writeDataStartAddress, u32 *writeBuffer, u16 writeLength);
#endif
