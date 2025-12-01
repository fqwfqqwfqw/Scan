#include "iap.h"

typedef  void (*pFunction)(void);
pFunction Jump_To_Application;
pFunction Jump_To_Application;
uint32_t JumpAddress;

void Jump_To_App(uint32_t address)
{
    /* Test if user code is programmed starting from address 0x8003000 */
    if (((*(__IO uint32_t*)address) & 0x2FFE0000 ) == 0x20000000)
    {
        /* Jump to user application */
        JumpAddress = *(__IO uint32_t*) (address + 4);
        Jump_To_Application = (pFunction) JumpAddress;
        /* Initialize user application's Stack Pointer */
        __set_MSP(*(__IO uint32_t*) address);
        Jump_To_Application();
    }
}


u32 readFlashOneData(u32 readDataAddress)
{
	return *(u32*)readDataAddress;
}

void readFlashManyData(u32 readDataStartAddress, u32 *readBuffer, u16 readLength)
{
	u16 i = 0;
	for(i = 0; i < readLength; i++){
		readBuffer[i] = readFlashOneData(readDataStartAddress + 4 * i);
	}
}

int writeFlashNotCheck(u32 writeDataStartAddress, u32 *writeBuffer, u16 writeLength)
{
	u16 i = 0;
	for(i = 0; i < writeLength; i++){
		if (FLASH_COMPL != FLASH_ProgramWord(writeDataStartAddress + i * 4, writeBuffer[i]))
			return -1;
	}
	return 0;
}
int writeFlashData(u32 writeDataStartAddress, u32 *writeBuffer, u16 writeLength)
{
	u32 writeAddress = writeDataStartAddress;
	u32 pageAddress = 0;
	u32 offsetAddress = 0;//ȥ��flash��ʼ��ַ��ĵ�ַ
	u16 pageOffsetAddress = 0;
	u16 pageRemain = 0, i = 0;
	//�жϷǷ���ַ
	if(writeAddress < FLASH_BASE_ADDRESS || writeAddress >= FLASH_BASE_ADDRESS + 64 * FLASH_PAGE_SIZE)
		return -1;
	offsetAddress = writeAddress - FLASH_BASE_ADDRESS;
	pageAddress = offsetAddress / FLASH_PAGE_SIZE;
	pageOffsetAddress = (offsetAddress % FLASH_PAGE_SIZE) / 4;
	pageRemain = FLASH_PAGE_SIZE / 4 - pageOffsetAddress;
	if(writeLength <= pageRemain) pageRemain = writeLength;
	FLASH_Unlock();
	while(1)
	{
			FLASH_EraseOnePage(FLASH_BASE_ADDRESS + pageAddress * FLASH_PAGE_SIZE);
			if(-1 == writeFlashNotCheck(writeAddress, writeBuffer, pageRemain))
				return -1;
		if(writeLength == pageRemain) return 0;
		else{
			pageAddress++;
			pageOffsetAddress = 0;
			writeAddress += (pageRemain * 4);
			writeBuffer += pageRemain;
			writeLength -= pageRemain;
		}
		if(writeLength <= FLASH_PAGE_SIZE / 4)pageRemain = writeLength;
		else pageRemain = FLASH_PAGE_SIZE / 4;
	}
	FLASH_Lock();
}


