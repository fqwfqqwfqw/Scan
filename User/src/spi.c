#include "spi.h"

void spiInit(void)
{
	GPIO_InitType GPIO_InitStructure;
	SPI_InitType SPI_InitStructure;
	
	RCC_ConfigPclk2(RCC_HCLK_DIV2);
	RCC_EnableAPB2PeriphClk(RCC_APB2_PERIPH_GPIOA | RCC_APB2_PERIPH_AFIO , ENABLE);
	RCC_EnableAPB2PeriphClk(RCC_APB2_PERIPH_SPI1, ENABLE);	
	
	GPIO_InitStruct(&GPIO_InitStructure);
    GPIO_InitStructure.Pin        = GPIO_PIN_5 | GPIO_PIN_7 | GPIO_PIN_4;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_AF_PP;
    GPIO_InitStructure.GPIO_Alternate = GPIO_AF0_SPI1;
    GPIO_InitPeripheral(GPIOA, &GPIO_InitStructure);
    
//    GPIO_InitStructure.Pin       = GPIO_PIN_6;
//    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Input;
//    GPIO_InitPeripheral(GPIOA, &GPIO_InitStructure);
//	GPIO_InitStructure.Pin            = GPIO_PIN_4;
//  GPIO_InitStructure.GPIO_Current = GPIO_DC_4mA;
//  GPIO_InitStructure.GPIO_Pull    = GPIO_Pull_Up;
//  GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_Out_PP;
//  GPIO_InitPeripheral(GPIOA, &GPIO_InitStructure);

    /* SPI_MASTER configuration --------------------------------------------------*/
    SPI_InitStructure.DataDirection = SPI_DIR_DOUBLELINE_FULLDUPLEX;
    SPI_InitStructure.SpiMode       = SPI_MODE_MASTER;
    SPI_InitStructure.DataLen       = SPI_DATA_SIZE_8BITS;
    SPI_InitStructure.CLKPOL        = SPI_CLKPOL_LOW;
    SPI_InitStructure.CLKPHA        = SPI_CLKPHA_FIRST_EDGE;
    SPI_InitStructure.NSS           = SPI_NSS_SOFT;
    SPI_InitStructure.BaudRatePres  = SPI_BR_PRESCALER_8;
    SPI_InitStructure.FirstBit      = SPI_FB_MSB;
    SPI_InitStructure.CRCPoly       = 7;
    SPI_Init(SPI1, &SPI_InitStructure);
		SPI_SetNssLevel(SPI1, SPI_NSS_HIGH);
		SPI_Enable(SPI1, ENABLE);
		
}

u8 spiReadWirteByte(u8 data)
{
	u8 timeOut = 0, temp = 0;
	while (SPI_I2S_GetStatus(SPI1, SPI_I2S_TE_FLAG) == RESET)
	{
		timeOut++;
		if(timeOut > 200)
			return 0;
	}
	SPI_I2S_TransmitData(SPI1, data);
	timeOut = 0;
	while (SPI_I2S_GetStatus(SPI2, SPI_I2S_RNE_FLAG) == RESET)
	{
		timeOut++;
		if(timeOut > 3)
			return 0;
	}
	temp = SPI_I2S_ReceiveData(SPI1);
	return temp;
}


