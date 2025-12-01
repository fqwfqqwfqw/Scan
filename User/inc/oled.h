#ifndef _OLED_H_
#define _OLED_H_
#include <n32l40x.h>
#define OLED_RS_HIGH 					GPIO_SetBits(GPIOA, GPIO_PIN_6)
#define OLED_RESET_HIGH 				GPIO_SetBits(GPIOA, GPIO_PIN_3)
#define OLED_BACKLIGHT_ENABLE   		GPIO_ResetBits(GPIOD, GPIO_PIN_15)
#define OLED_RS_LOW 					GPIO_ResetBits(GPIOA, GPIO_PIN_6)
#define OLED_RESET_LOW 					GPIO_ResetBits(GPIOA, GPIO_PIN_3)
#define OLED_BACKLIGHT_DISABLE 			GPIO_SetBits(GPIOD, GPIO_PIN_14)
#define OLED_CS_ENABLE   				GPIO_SetBits(GPIOA, GPIO_PIN_4)
#define OLED_CS_DISABLE 				GPIO_ResetBits(GPIOA, GPIO_PIN_4)

// #define USE_HARDWARE_SPI
#ifndef USE_HARDWARE_SPI
	#define OLED_SDA_HIGH 					GPIO_SetBits(GPIOA, GPIO_PIN_7)
	#define OLED_SCL_HIGH 					GPIO_SetBits(GPIOA, GPIO_PIN_5)
	#define OLED_SDA_LOW 					GPIO_ResetBits(GPIOA, GPIO_PIN_7)
	#define OLED_SCL_LOW 					GPIO_ResetBits(GPIOA, GPIO_PIN_5)
#endif
#define RED  					0xf800 //红色
#define DEEP_RED 			0x8000 //深红
#define GREEN					0x07e0 //绿色
#define BLUE 					0x001f //蓝色
#define WHITE					0xffff //白色
#define BLACK					0x0000 //黑色
#define YELLOW  			0xFFE0 //黄色
#define GRAY0   			0xEF7D //25%灰色
#define GRAY1   			0x8410 //50%灰色
#define GRAY2   			0x4208 //80%灰色
#define PINK					0xF81F //粉红色
#define CYAN					0x0410 //青色
#define SKYBLUE				0xB7BF //天蓝色

#define BROWN					0x9980 //褐色
#define BEEP_BROWN		0x6186 //深褐色
#define SHALLOW_BROWN	0x8040 //浅褐色

enum FontSize{
	FONT_SIZE_1212 = 1,
	FONT_SIZE_1616,
	FONT_SIZE_2424,
	FONT_SIZE_3232,
	FONT_SIZE_4848,
};
enum ProgressBarArgument
{
	ISTIME = 0,
	ISDATA,
	ISPROGRESS
};
//extern enum FontSize fontSize;
struct ScreenArgument
{
	u8 xOffset;
	u8 yOffset;
	u8 xCoordinate;
	u8 yCoordinate;
	u16 fontColor;
	u16 backColor;
	u16 width;
	u16 high;
	enum FontSize fontSize;
};
extern struct ScreenArgument screenArgument;
void oledDrawRectangle(u16 x0, u16 y0, u16 x1, u16 y1, u16 rectangleColor, u8 leadAngle);
void oledDrawLine(u16 x0, u16 y0, u16 x1, u16 y1, u16 lineColor);
void oledDrawPoint(u16 x,u16 y, u16 pointColor);
void oledDrawImage(u8 x0, u8 y0, u8 x1, u8 y1, const u8 *image, u16 imageColor, u16 backColor, u16 len);
void oledInit(void);
void displayDecimalism(u32 decimalism);
u16 RBG_Convert_BGR(u16 colorValue);
u32 RGB_Gradation(u8 R0, u8 G0, u8 B0,u8 R1, u8 G1, u8 B1, u8 currentFrequency, u8 totalFrequency);
u16 RGB_Convert_16BIT(u8 R, u8 G, u8 B);
void oledClear(u16 backColor);
void oledGpioInit(void);
void oledDrawString(u8 *str);
void oledFillColor(u16 x0, u16 y0, u16 x1, u16 y1, u16 fallColor);
void oledRollDrawChar4824(u8 x, u8 y, u8 str);
void oledDrawChar4824(u8 x, u8 y, u8 str);
void oledDownRollDrawChar(u8 x, u8 y, u8 oldRollDigit, u8 newRollDigit);
void oledUpRollDrawChar(u8 x, u8 y, u8 oldRollDigit, u8 newRollDigit);


void displayMenuNoneWorkInterface(void);
void displayMenuNoneSleepInterface(void);



void displaysScrollingNumbers(u16 x, u16 y, u16 digit);

void displayProgressBar(u8 xStart, u8 yStarrt, u8 barLen, u8 progress, u8 totality, u16 fontColor, u16 frontColor, u16 backEndColor);
void displayRoundedProgressBar(u8 xStart, u8 yStarrt, u8 barLen, u32 progress, u32 totality, u16 fontColor, u16 frontColor, u16 backEndColor, u8 isTime, u8 *str);

void oledDrawSolidCircle(u16 x0, u16 y0, u8 r, u16 solidCircleColor);
void displayChannelNumber(u8 channel);




void displayFillFont(const u8 *str, u16 x, u16 y, u8 index, u16 fontColor, u16 backColor);
void displayFillFont_number(const u8 *str, u16 x, u16 y, u8 index, u16 value, u8 *unitStr, u8 numberIndex, u8 needNumber, u16 fontColor, u16 backColor);
void inwardsArrow(u8 arrowTimes);
void rightwardArrow(u16 arrowTimes);
void displayStandbyInterface(void);
void displayErrorInterface(void);
void Dis_Direction_Set(u8 Div);
void displayFillFont_rollNumber(const u8 *str, u16 x, u16 y, u8 index, u16 value0, u16 value1, u16 value2, u8 numberIndex, u16 fontColor, u16 backColor);
#endif

