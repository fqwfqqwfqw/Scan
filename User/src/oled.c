#include "oled.h"
#include "spi.h"
#include "font.h"
#include "delay.h"
struct ScreenArgument screenArgument;
u8 m_xOffset = 0, m_yOffset = 0;
#ifndef USE_HARDWARE_SPI
void  SPI_WriteData(u8 Data)
{
	unsigned char i=0;
	for(i=8;i>0;i--)
	{
		if(Data&0x80)	
		OLED_SDA_HIGH; //输出数据
		else OLED_SDA_LOW;
		OLED_SCL_LOW;
		OLED_SCL_HIGH;
		Data<<=1;
	}
}
void oledWriteCommand(u8 command)
{
		OLED_CS_DISABLE ;	
    OLED_RS_LOW;
    SPI_WriteData(command);
		OLED_CS_ENABLE;
}
void oledWriteData(u8 data)
{
		OLED_CS_DISABLE ;
    OLED_RS_HIGH;
    SPI_WriteData(data);
		OLED_CS_ENABLE;
}
void oledWriteData16Bit(u16 data)
{
		OLED_CS_DISABLE ;
    OLED_RS_HIGH;
    SPI_WriteData((data >> 8) & 0xff);
    SPI_WriteData(data & 0xff);
		OLED_CS_ENABLE;
}
#else
/******************************
 * 函数名:oledWriteCommand
 * 函数参数:command 显示屏命令
 * 函数返回值:无
 * 函数功能:写显示屏的命令
******************************/
void oledWriteCommand(u8 command)
{
	OLED_CS_DISABLE ;
  	OLED_RS_LOW;
	spiReadWirteByte(command);
	OLED_CS_ENABLE;
}

/******************************
 * 函数名:oledWriteData
 * 函数参数:data显示屏的数据
 * 函数返回值:无
 * 函数功能:写显示屏的数据
******************************/
void oledWriteData(u8 data)
{
		OLED_CS_DISABLE ;
  OLED_RS_HIGH;
	spiReadWirteByte(data);
		OLED_CS_ENABLE;
}

/******************************
 * 函数名:oledWriteData16Bit
 * 函数参数:data显示屏的数据
 * 函数返回值:无
 * 函数功能:写显示屏的16位数据
******************************/
void oledWriteData16Bit(u16 data)
{
		OLED_CS_DISABLE ;
    OLED_RS_HIGH;
    spiReadWirteByte((data >> 8) & 0xff);
    spiReadWirteByte(data & 0xff);
		OLED_CS_ENABLE;
}
#endif
/******************************
 * 函数名:setDisplayArea
 * 函数参数: xStart 开始点的横坐标
 * 			yStart 开始点的纵坐标
 * 			xEnd 结束点的横坐标
 * 			yEnd 结束点的纵坐标
 * 函数返回值:无
 * 函数功能:设置显示屏显示的区域
******************************/
void setDisplayArea(u8 xStart, u8 yStart, u8 xEnd, u8 yEnd)
{
	u8 buf[11] = {0x2a, 0x00, 0x00, 0x00, 0x00, 0x2b, 0x00, 0x00, 0x00, 0x00, 0x2c};
	u8 i = 0;
	buf[2] = xStart + m_xOffset;
	buf[4] = xEnd + m_xOffset;
	buf[7] = yStart + m_yOffset;
	buf[9] = yEnd + m_yOffset;
	for(i = 0; i < 11; i++)
	{
		if(i == 0 || i == 5 || i == 10)
			oledWriteCommand(buf[i]);
		else
			oledWriteData(buf[i]);
	}
}

/******************************
 * 函数名:oledReset
 * 函数参数: 无
 * 函数返回值:无
 * 函数功能:复位显示屏
******************************/
void oledReset(void)
{
    OLED_RESET_LOW;
    delayMs(200);
    OLED_RESET_HIGH;
    delayMs(200);
}

/******************************
 * 函数名:oledClear
 * 函数参数: backColor 显示的颜色
 * 函数返回值:无
 * 函数功能:全屏清屏为某一颜色
******************************/
void oledClear(u16 backColor)
{
    u8 i = 0, j = 0;
    setDisplayArea(0, 0, screenArgument.width - 1, screenArgument.high - 1);
    for (i = 0; i < screenArgument.high; i++)
        for (j = 0; j < screenArgument.width; j++)
            oledWriteData16Bit(backColor);
}

/******************************
 * 函数名:oledDrawChar168
 * 函数参数: 
 * 	x是横坐标
 * 	y是纵坐标
 * 	str要显示的字符
 * 函数返回值:无
 * 函数功能:显示一个高16宽8大小的字符
******************************/
void oledDrawChar168(u8 x, u8 y, u8 str)
{
    u16 i = 0, j = 0, offset = (str - ' ') << 4;
    u8 temp = 0;
    if(x > screenArgument.width - 8)return;
    if (y > screenArgument.high - 16)return;
    setDisplayArea(x, y, x + 7, y + 15);
	if(str >= 'a')
		offset = (str - 'a' + 28) << 4;
	else if(str >= 'A')
		offset = (str - 'A' + 2) << 4;
//	else if(str >= 'r')
//		offset = (str - 'r' + 15) << 4;
//	else if(str >= 'p')
//		offset = (str - 'p' + 14) << 4;
//	else if(str >= 'm')
//		offset = (str - 'm' + 12) << 4;
//	else if(str >= 'i')
//		offset = (str - 'i' + 11) << 4;
//	else if(str >= 'd')
//		offset = (str - 'd' + 7) << 4;
//	else if(str >= 'a')
//		offset = (str - 'a' + 6) << 4;
//	else if(str >= 'T')
//		offset = (str - 'T' + 4) << 4;
//	else if(str >= 'O')
//		offset = (str - 'O' + 3) << 4;
//	else if(str >= 'B')
//		offset = (str - 'B' + 2) << 4;
	for(i = 0; i < 16; i++)
    {
        temp = char168[offset + i];
        for(j = 0; j < 8; j++)
        {
            if ((temp & 0x01) == 0x01) {
                oledWriteData16Bit(screenArgument.fontColor);
            }
            else {
                oledWriteData16Bit(screenArgument.backColor);
            }
            temp >>= 1;
        }
    }
}
void oledDrawChinese1616(u8 x, u8 y, u8 *str)
{
  u16 i = 0, j = 0;
  u16 temp = 0;
	u8 *stringTemp;
  if(x > screenArgument.width - 16)return;
  if (y > screenArgument.high - 16)return;
	for(i = 0; i < chinese16Length; i++)
	{
		if(chinese16[i].Index[0] == str[0] && chinese16[i].Index[1] == str[1])
		{
			stringTemp = (u8 *)chinese16[i].Msk;
			break;
		}
	}
	if(stringTemp)
	{
		setDisplayArea(x, y, x + 15, y + 15);
		for(i = 0; i < 32; i++)
		{
				temp = *(stringTemp + i);
				for(j = 0; j < 8; j++)
				{
						if ((temp & 0x01) == 0x01) {
								oledWriteData16Bit(screenArgument.fontColor);
						}
						else {
								oledWriteData16Bit(screenArgument.backColor);
						}
						temp >>= 1;
				}
		}
	}
}

/******************************
 * 函数名:oledDrawString
 * 函数参数: 
 * 	str要显示的字符数组
 * 函数返回值:无
 * 函数功能:显示一串字符
******************************/
void oledDrawString(u8 *str)
{
	u8 x0 = screenArgument.xCoordinate, y0 = screenArgument.yCoordinate;
	u8 temp = 0;
	while(*str)
	{
		if(*str < 0xa0)
		{
			switch(screenArgument.fontSize)
			{
				case FONT_SIZE_1616:oledDrawChar168(x0, y0, *str);break;
				default:break;
			}
			temp = screenArgument.width - screenArgument.xOffset;
			str++;
		}
		else
		{
			oledDrawChinese1616(x0, y0, str);
			temp = screenArgument.width - screenArgument.xOffset*2;
			str+=2;
			x0 += screenArgument.xOffset;
		}
		x0 += screenArgument.xOffset;
		if(x0 > temp)
		{
			x0 = 0;
			y0 += screenArgument.yOffset;
			if(y0 > screenArgument.high - screenArgument.yOffset)
				y0 = 0;
		}
	}
}

/******************************
 * 函数名:oledGpioInit
 * 函数参数: 无
 * 函数返回值:无
 * 函数功能:初始化显示屏的io口管脚
******************************/
void oledGpioInit(void)
{
	GPIO_InitType GPIO_InitStructure;
	RCC_EnableAPB2PeriphClk(RCC_APB2_PERIPH_GPIOA | RCC_APB2_PERIPH_GPIOB | RCC_APB2_PERIPH_GPIOD, ENABLE);
	#ifndef USE_HARDWARE_SPI
		GPIO_InitStructure.Pin            = GPIO_PIN_7 | GPIO_PIN_5 | GPIO_PIN_4 | GPIO_PIN_3 | GPIO_PIN_6;
	#else
		GPIO_InitStructure.Pin            = GPIO_PIN_3 | GPIO_PIN_6;
	#endif
	GPIO_InitStructure.GPIO_Current = GPIO_DC_4mA;
	GPIO_InitStructure.GPIO_Pull    = GPIO_Pull_Up;
	GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_Out_PP;
	GPIO_InitPeripheral(GPIOA, &GPIO_InitStructure);
	GPIO_InitStructure.Pin        = GPIO_PIN_3;
	GPIO_InitStructure.GPIO_Pull  = GPIO_Pull_Up;
	GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_Input;
	GPIO_InitPeripheral(GPIOB, &GPIO_InitStructure);
	
	GPIO_InitStructure.Pin        = GPIO_PIN_14;
	GPIO_InitStructure.GPIO_Pull  = GPIO_Pull_Up;
	GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_Out_PP;
	GPIO_InitPeripheral(GPIOD, &GPIO_InitStructure);
	GPIO_SetBits(GPIOD, GPIO_PIN_14);
	// GPIO_ResetBits(GPIOD, GPIO_PIN_14);
}

/******************************
 * 函数名:Dis_Direction_Set
 * 函数参数:  Div是显示屏显示的方向
 * 函数返回值:无
 * 函数功能: 设置显示屏的显示方向
******************************/
void Dis_Direction_Set(u8 Div)
{
	Div%=4;
	oledWriteCommand(0x36); //MX, MY, RGB mode
	switch(Div)
	{
		case 0://0度
			oledWriteData(0xA8);
			m_xOffset = 1; m_yOffset = 0x1A;
		screenArgument.width = 160;
		screenArgument.high = 80;
			break;
		case 1://90度
			oledWriteData(0xC8);
			m_xOffset = 0x1A; m_yOffset = 1;
		screenArgument.width = 80;
		screenArgument.high = 160;
			break;
		case 2://180度
			oledWriteData(0x68);
			m_xOffset = 1; m_yOffset = 0x1A;
		screenArgument.width = 160;
		screenArgument.high = 80;
			break;
		case 3://270度
			oledWriteData(0x08);
			m_xOffset = 0x1A; m_yOffset = 1;
		screenArgument.width = 80;
		screenArgument.high = 160;
			break;
	}
}

extern u32 direction;
/******************************
 * 函数名: oledInit
 * 函数参数:  无
 * 函数返回值:无
 * 函数功能: 初始化显示屏
******************************/
void oledInit(void)
{
	u8 buf[73] = {0x21,0x21,0xB1,0x05,0x3A,0x3A,0xB2,0x05,0x3A,0x3A,0xB3,0x05,0x3A,0x3A,0x05,0x3A,0x3A,
    0xB4,0x03,0xC0,0x62,0x02,0x04,0xc1,0xC0,0xC2,0x0D,0x00,0xC3,0x8D,0x6A,0xC4,0x8D,0xEE,0xC5,0x0E,0xE0,
		0x10,0x0E,0x02,0x03,0x0E,0x07,0x02,0x07,0x0A,0x12,0x27,0x37,0x00,0x0D,0x0E,0x10,0xE1,0x10,0x0E,
	0x03,0x03,0x0F,0x06,0x02,0x08,0x0A,0x13,0x26,0x36,0x00,0x0D,0x0E,0x10,0x3A,0x05,0x29};
	u16 i = 0;
    oledReset();//Reset before LCD Init.
    oledWriteCommand(0x11);//Sleep exit
    delayMs (200);
	for(i = 0; i < 73; i++)
	{
		if(i < 3 || i == 6 || i == 10 || i == 17 || i == 19 || i == 23 
			|| i == 25 || i == 28 || i == 31 || i == 34 || i == 36 || i == 53 || i == 70 || i == 72)
			oledWriteCommand(buf[i]);
		else
			oledWriteData(buf[i]);
		if(i == 35)
			Dis_Direction_Set(((direction + 1) % 2) * 2);
	}
	delayMs(100);
	oledClear(BLACK);
	OLED_BACKLIGHT_DISABLE;
}

/******************************
 * 函数名: displayDecimalism
 * 函数参数: 
 * 	decimalism 是十进制数
 * 	unit 是单位
 * 函数返回值:无
 * 函数功能:显示一个十进制数
******************************/
void displayDecimalism(u32 decimalism)
{
	u8 decimalismBuffer[15] = {0}, j = 0, i = 0, k = 0, z = 0;
	z = decimalism & 0xff;
	k = (decimalism >> 8) & 0xff;
	j = (decimalism >> 16)  & 0xff;
	i = (decimalism >> 24)  & 0xff;
	if(((i >> 4) & 0x0f) > 9)
		decimalismBuffer[0] = ((i >> 4) & 0x0f) - 10 + 'A';
	else
		decimalismBuffer[0] = ((i >> 4) & 0x0f) + '0';
	if(((i) & 0x0f) > 9)
		decimalismBuffer[1] = ((i) & 0x0f) - 10 + 'A';
	else
		decimalismBuffer[1] = ((i) & 0x0f) + '0';
	
	if(((j >> 4) & 0x0f) > 9)
		decimalismBuffer[2] = ((j >> 4) & 0x0f) - 10 + 'A';
	else
		decimalismBuffer[2] = ((j >> 4) & 0x0f) + '0';
	if(((j) & 0x0f) > 9)
		decimalismBuffer[3] = ((j) & 0x0f) - 10 + 'A';
	else
		decimalismBuffer[3] = ((j) & 0x0f) + '0';
	
	if(((k >> 4) & 0x0f) > 9)
		decimalismBuffer[4] = ((k >> 4) & 0x0f) - 10 + 'A';
	else
		decimalismBuffer[4] = ((k >> 4) & 0x0f) + '0';
	if(((k) & 0x0f) > 9)
		decimalismBuffer[5] = ((k) & 0x0f) - 10 + 'A';
	else
		decimalismBuffer[5] = ((k) & 0x0f) + '0';
	
	if(((z >> 4) & 0x0f) > 9)
		decimalismBuffer[6] = ((z >> 4) & 0x0f) - 10 + 'A';
	else
		decimalismBuffer[6] = ((z >> 4) & 0x0f) + '0';
	if(((z) & 0x0f) > 9)
		decimalismBuffer[7] = ((z) & 0x0f) - 10 + 'A';
	else
		decimalismBuffer[7] = ((z) & 0x0f) + '0';
	oledDrawString(decimalismBuffer);
}


