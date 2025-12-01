/*****************************************************************************
 * Copyright (c) 2022, Nations Technologies Inc.
 *
 * All rights reserved.
 * ****************************************************************************
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions are met:
 *
 * - Redistributions of source code must retain the above copyright notice,
 * this list of conditions and the disclaimer below.
 *
 * Nations' name may not be used to endorse or promote products derived from
 * this software without specific prior written permission.
 *
 * DISCLAIMER: THIS SOFTWARE IS PROVIDED BY NATIONS "AS IS" AND ANY EXPRESS OR
 * IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES OF
 * MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NON-INFRINGEMENT ARE
 * DISCLAIMED. IN NO EVENT SHALL NATIONS BE LIABLE FOR ANY DIRECT, INDIRECT,
 * INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT
 * LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA,
 * OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF
 * LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING
 * NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE,
 * EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 * ****************************************************************************/

/**
 * @file main.c
 * @author Nations
 * @version V1.2.1
 *
 * @copyright Copyright (c) 2022, Nations Technologies Inc. All rights reserved.
 */
#include "n32l40x.h"
#include "hw_config.h"
#include "usb_pwr.h"
#include "usb_init.h"
#include "iap.h"
#include "oled.h"
#include "spi.h"
#include "delay.h"
#include "main.h"
#include "FAT16.h"
/**
 * @brief  Main program.
 */

void gpioInit(void)
{
	GPIO_InitType GPIO_InitStructure;
	// 使能GPIOA、GPIOB、GPIOC、GPIOD时钟
	RCC_EnableAPB2PeriphClk(RCC_APB2_PERIPH_GPIOD | RCC_APB2_PERIPH_GPIOB | RCC_APB2_PERIPH_GPIOA | RCC_APB2_PERIPH_GPIOC, ENABLE);
	GPIO_InitStructure.Pin            = GPIO_PIN_15;
    GPIO_InitStructure.GPIO_Current = GPIO_DC_4mA;
    GPIO_InitStructure.GPIO_Pull    = GPIO_Pull_Up;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_Out_PP;
    GPIO_InitPeripheral(GPIOD, &GPIO_InitStructure);
	GPIO_SetBits(GPIOD, GPIO_PIN_15);
	
//	GPIO_InitStructure.Pin            = GPIO_PIN_8;
//    GPIO_InitStructure.GPIO_Current = GPIO_DC_4mA;
//    GPIO_InitStructure.GPIO_Pull    = GPIO_Pull_Up;
//    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_Out_PP;
//    GPIO_InitPeripheral(GPIOA, &GPIO_InitStructure);
//	GPIO_ResetBits(GPIOA, GPIO_PIN_8);
	
	/* 配置PB6、PB7为输出 */
	GPIO_InitStructure.Pin            = GPIO_PIN_6 | GPIO_PIN_7;
    GPIO_InitStructure.GPIO_Current = GPIO_DC_4mA;
    GPIO_InitStructure.GPIO_Pull    = GPIO_Pull_Up;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_Out_PP;
    GPIO_InitPeripheral(GPIOB, &GPIO_InitStructure);
	GPIO_ResetBits(GPIOB, GPIO_PIN_6 | GPIO_PIN_7);
	
	/* 配置PB8为输出 */
	GPIO_InitStructure.Pin            = GPIO_PIN_8;
    GPIO_InitStructure.GPIO_Pull    = GPIO_Pull_Up;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_Out_PP;
    GPIO_InitPeripheral(GPIOB, &GPIO_InitStructure);
	GPIO_ResetBits(GPIOB, GPIO_PIN_8);
	/* 配置PC13、PC15为输入（带上拉） */
	GPIO_InitStructure.Pin            = GPIO_PIN_13 | GPIO_PIN_15;
    GPIO_InitStructure.GPIO_Pull    = GPIO_Pull_Up;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_Input;
    GPIO_InitPeripheral(GPIOC, &GPIO_InitStructure);
	
	// LED_ENABLE;
}
void USB_XtallessIni(uint32_t RCC_UCDR300MSource)
{
    uint32_t time;

    /* Check the parameters */
    assert_param(IS_RCC_UCDR300M_SRC(RCC_UCDR300MSource));

    RCC->APB1PCLKEN |= RCC_APB1PCLKEN_AFECEN;
    /* Clear UCDR300MSEL bits */
    RCC->CFG3 &= RCC_UCDR300MSource_MASK; //RCC_UCDR300M_SRC_MASK;
    /* Set UCDR300MSEL bits */
    RCC->CFG3 |= RCC_UCDR300MSource;
    /* Select the USB Crystal Mode */
    RCC->CFG3 |= RCC_USBXTALESS_LESSMODE;

    /* Enable LDO for OSC UCDR */	
    _EnOsc300Ldo();
    time = 0x4000;
    while(time--);
    /* Enable iBias for OSC UCDR */	
    _EnOsc300Ibias();
    time = 0x4000;
    while(time--);
    /* Enable Core for OSC UCDR */	
    _EnOsc300Core();
    time = 0x4000;
    while(time--);

    /* Enable UDCR */
    RCC->CFG3 |= RCC_UCDR_ENABLE;
    time = 0x4000;
    while(time--);

    return;
}
u32 count = 0, skipCount = 0;

void System_Reset(void) {
	__disable_irq(); //�ر������ж�
	NVIC_SystemReset(); //����������λ
}
#define APP_ADDR            FLASH_START_ADDR
#define GetFlashValue(addr) (*((volatile uint32_t*)(addr)))
typedef void (*Fun_t)(void);
uint32_t BL_Init(void)
{
    uint32_t value = 0;
    Fun_t pFun;

    if((0xFFFFFFFF == GetFlashValue(APP_ADDR)) && (0xFFFFFFFF == GetFlashValue(APP_ADDR + 4)))
    {
        return SYS_EVENT_ERR_NOAPP;
    }

    // Check Stack Pointer
    value = GetFlashValue(APP_ADDR);

    if(value < 0x20000000)
    {
        return SYS_EVENT_ERR_APP;
    }

    // Check Reset Handler
    value = GetFlashValue(APP_ADDR + 4);

    if(0 == (value & 0x01))
    {
        return SYS_EVENT_ERR_APP;
    }

//	__disable_irq();    //�ر������ж�
    // Run App
    pFun = (Fun_t)value;
    (void)(pFun)();

    // Never Return
    return SYS_EVENT_ERR_IDLE;
}
void EventDispatch(void)
{
    switch(system_info)
    {
        case SYS_EVENT_ERR_IDLE:
        {
            // Do Nothing
        }
        break;

        case SYS_EVENT_ERR_READY:
        {
            system_info = SYS_EVENT_ERR_IDLE;
            FATSetStatusFileName("READY");
        }
        break;

        case SYS_EVENT_ERR_SUCCESS:
        {
            system_info = SYS_EVENT_RUN_APP;
            FATSetStatusFileName("SUCCESS");
            /* 确保PC端有足够时间检测状态变化 */
            delayMs(50);
        }
        break;

        case SYS_EVENT_ERR_UNKOWN:
        {
            system_info = 0;
            FATSetStatusFileName("UNKOWN");
        }
        break;

        case SYS_EVENT_ERR_LARGE:
        {
            system_info = 0;
            FATSetStatusFileName("LARGE");
        }
        break;

        case SYS_EVENT_ERR_FLASH:
        {
            system_info = 0;
            FATSetStatusFileName("FLASH");
        }
        break;

        case SYS_EVENT_ERR_APP:
        {
            system_info = 0;
            FATSetStatusFileName("ERRAPP");
        }
        break;

        case SYS_EVENT_ERR_NOAPP:
        {
            system_info = 0;
            FATSetStatusFileName("NOAPP");
        }
        break;

        case SYS_EVENT_RUN_APP:
        {
            system_info = 0;
            FATSetStatusFileName("APPRUN");

            system_info = BL_Init();
        }
        break;

        default:
        {
            system_info = SYS_EVENT_ERR_READY;
            FATSetStatusFileName("READY");
        }
        break;
    }
}	
volatile uint8_t j=2;
volatile uint32_t system_info   = 0;
volatile uint32_t system_status = SYS_STATUS_USB_OFF | SYS_STATUS_UPDATE_OFF;
u32 direction = 0;
extern u8 dataFlag;
/**
 * @brief  主函数 - Bootloader入口
 * @note   功能：通过USB模拟U盘实现固件升级
 *         1. 初始化硬件外设（SPI、OLED、USB等）
 *         2. 等待用户拖拽BIN固件文件到虚拟U盘
 *         3. 将接收的固件写入Flash
 *         4. 验证固件完整性后跳转到应用程序
 */
int main(void)
{
	/* ========== 变量定义 ========== */
	u32 numbner[100] = {0};              // Flash配置参数缓存数组
	u32 jumpFlag = 0x12345678;           // 跳转标志：已完成固件升级
	u32 updateFla = 0x87456321;          // 更新标志：正在升级中
	u32 firmwareTrue = 0x004E4942;       // 固件有效性标志（"BIN"的ASCII码）
	u32 buf[512] = {0xffffffff};         // 固件数据缓冲区（512字 = 2KB）
	u32 i = 0, saveLength = 100, timeoutCount = 0;
	u8 oldDataFlag = 100;                // 数据接收状态旧值，用于检测变化
	
	/* ========== 基础外设初始化 ========== */
//	spiInit();                           // 初始化SPI接口（用于Flash通信）
//	oledGpioInit();                      // 初始化OLED的GPIO引脚
	
	/* ========== 读取Flash中的配置参数 ========== */
	readFlashManyData(FLASH_SAVE_ADDR, numbner, saveLength);  // 从Flash读取100个字的配置数据
    direction = numbner[14];             // 读取方向参数（用途：可能是屏幕方向）
	
	/* ========== 系统时钟和USB时钟配置 ========== */
    Set_System();                        // 配置系统时钟（PLL = HSI * 6 = 48MHz）
#if (XTALLESS == 1)
    USB_XtallessIni(RCC_UCDR300M_SRC_OSC300M);  // 无晶振模式：初始化USB时钟恢复电路
#endif
    FLASH_ClockInit();                   // 初始化Flash时钟和等待周期
    
	/* ========== GPIO和延时初始化 ========== */
	gpioInit();                          // 初始化GPIO（PD15、PA8、PB6/7等控制引脚）
	delayInit();                         // 初始化延时函数（基于SysTick）
	/* 可选：检测按键强制跳转到应用程序 */
	i=GPIO_ReadInputDataBit(GPIOC, GPIO_PIN_15);
	while(i==1)
	{
		__disable_irq();            // 关闭全局中断
		GPIO_ResetBits(GPIOB, GPIO_PIN_8);			
		Jump_To_App(APP_ADDR);      // 跳转到应用程序
	}
//	GPIO_SetBits(GPIOB, GPIO_PIN_8);

	/* ========== USB配置和初始化 ========== */
    if(USB_Config(SYSCLK_VALUE_48MHz) == SUCCESS)  // 配置USB时钟为48MHz
    {
        USB_Init();                      // 初始化USB外设和端点
		
		/* 等待USB枚举完成（最多等待500ms） */
       while (bDeviceState != CONFIGURED)
       {
		   if(GPIO_ReadInputDataBit(GPIOC, GPIO_PIN_13)==0)
			   GPIO_ResetBits(GPIOB, GPIO_PIN_8);

		   timeoutCount++;
		   if(timeoutCount > 500)        // 超时500ms
		   {
			   break;                    // 退出等待（允许进入Bootloader流程）
		   }
		   delayMs(1);                   // 每次等待1ms
       }
    }
	
	/* ========== 显示初始提示信息 ========== */
	{
		/* 根据语言配置显示不同的提示信息 */
		if(numbner[13] == 0 || numbner[13] == 0xFFFFFFFF)  // 中文模式
		{
			screenArgument.xCoordinate = 16;
			screenArgument.yCoordinate = 32;
			oledDrawString((u8*)"��ѹ̼��ϵ�U��!");  // "拖拽烙铁固件到U盘!"
		}
		else                             // 英文模式
		{
			screenArgument.xCoordinate = 0;
			screenArgument.yCoordinate = 16;
			oledDrawString((u8*)"Please drag the firmware file to the USB flash disk!");
		}
	}
    OLED_BACKLIGHT_ENABLE;               // 打开OLED背光
	
	/* ========== 主循环：处理固件升级 ========== */
    while (1)
    {
		
		/* ===== 监测固件接收状态变化 ===== */
		if(oldDataFlag != dataFlag)      // dataFlag在USB接收数据时被设置
		{

			if(dataFlag)                 // 开始接收固件数据
			{
				oledClear(BLACK);        // 清屏
				/* 显示"正在更新固件"提示 */
				if(numbner[13] == 0 || numbner[13] == 0xFFFFFFFF)  // 中文
				{
					screenArgument.xCoordinate = 28;
					screenArgument.yCoordinate = 32;
					oledDrawString((u8*)"���ڸ��¹̼�!");  // "正在更新固件!"
				}
				else                     // 英文
				{
					screenArgument.xCoordinate = 8;
					screenArgument.yCoordinate = 32;
					oledDrawString((u8*)"Updating firmware!");
				}
			}
			oldDataFlag = dataFlag;      // 更新状态
		}
		
		/* ===== 超时跳转检测（60秒无操作自动跳转应用） ===== */
		if(skipCount == 6000)            // 6000 * 10ms = 60秒
		{
			/* 检查是否是首次上电（首次上电不跳转） */
			if(numbner[18] == updateFla || numbner[18] == jumpFlag)  // "第一次上电不执行超时跳转"
			{
				numbner[18] = jumpFlag;  // 标记为已跳转
				writeFlashData(FLASH_SAVE_ADDR, numbner, saveLength);  // 保存标志到Flash
				delayMs(100);
				System_Reset();          // 系统复位后自动跳转到应用程序
			}
		}
		
		/* ===== 固件写入完成后的处理 ===== */
        if(count)                        // count由USB中断设置，表示有数据写入
		{
			skipCount = 0;               // 重置超时计数器
			count++;
			
			/* 等待所有数据写入完成（延时500ms） */
			if(count > 50)               // 50 * 10ms = 500ms  "接收到的数据都读写到FLASH之后在APP程序中进行读出APP程序进行"
			{
				/* 检查是否有固件头部标志（可选） */
				if(readFlashOneData(APP_ADDR) == firmwareTrue)  // 0x004E4942 = "BIN"
				{
					/* ===== 固件重定位：从临时区复制到应用区 ===== */
					numbner[99] = readFlashOneData(APP_ADDR + 4);  // 读取固件大小
					
					/* 按2KB块复制固件（从APP_ADDR+16复制到APP_ADDR） */
					for(i = 0; i < numbner[99]; i += 2048)
					{
						// 读取临时存储区的数据（512字 = 2KB）
						readFlashManyData(APP_ADDR + 16 + i, buf, 512);
						// 写入到应用程序起始地址
						writeFlashData(APP_ADDR + i, buf, 512);
					}
					
					/* ===== 烧录完成（无论是否有头部标志），拉低PB8引脚 ===== */
					numbner[18] = jumpFlag;      // 标记固件升级完成
					writeFlashData(FLASH_SAVE_ADDR, numbner, saveLength);
					delayMs(100);
					
					
					// 不跳转，继续在主循环中运行
					count = 0;               // 重置计数器
				}
			}
		}
//		if(GPIO_ReadInputDataBit(GPIOC, GPIO_PIN_13)==0)
//			GPIO_ResetBits(GPIOB, GPIO_PIN_8);

		skipCount++;                     // 超时计数器递增
		delayMs(10);                     // 主循环延时10ms
		EventDispatch();                 // 事件调度：处理系统状态和错误提示
    }
}

#ifdef USE_FULL_ASSERT
/**
 * @brief  Reports the name of the source file and the source line number
 *         where the assert_param error has occurred.
 * @param   expr: If expr is false, it calls assert_failed function which reports
 *         the name of the source file and the source line number of the call
 *         that failed. If expr is true, it returns no value.
 * @param  file: pointer to the source file name.
 * @param  line: assert_param error line source number.
 */
void assert_failed(const uint8_t* expr, const uint8_t* file, uint32_t line)
{
    /* User can add his own implementation to report the file name and line number,
       ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */

    /* Infinite loop */
    while (1)
    {
    }
}
#endif
