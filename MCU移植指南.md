# Bootloader MCU移植完整指南

## 📋 **当前工程配置（N32L40x）**

### **硬件参数**：
- **MCU型号**：N32L40x系列
- **内核**：ARM Cortex-M4
- **Flash大小**：128KB (0x08000000 - 0x0801FFFF)
- **RAM大小**：32KB (0x20000000 - 0x20007FFF)
- **USB**：全速USB (12Mbps)
- **工作频率**：48MHz (USB需要)

### **当前布局**：
```
Flash布局：
0x08000000 ├─────────────┐
           │ Bootloader  │ 22KB (0x5800)
0x08005800 ├─────────────┤
           │ APP区域     │ 102KB (0x19800)
0x0801F800 ├─────────────┤
           │ 配置区      │ 2KB
0x08020000 └─────────────┘

RAM布局：
0x20000000 ├─────────────┐
           │ 变量/堆栈   │ 32KB
0x20008000 └─────────────┘
```

---

## 🔧 **换MCU需要修改的地方**

### **1. 链接脚本（必改）** ⭐⭐⭐⭐⭐

**文件**：`firmware/CMSIS/device/n32l40x_flash.ld`

```ld
/* 第34行：栈顶地址 */
_estack = 0x20008000;    /* ← 改为新MCU的RAM结束地址 */

/* 第43-44行：Flash和RAM大小 */
MEMORY
{
  FLASH (rx) : ORIGIN = 0x8000000, LENGTH = 128K  /* ← 改为新MCU的Flash大小 */
  RAM (xrw)  : ORIGIN = 0x20000000, LENGTH = 32K  /* ← 改为新MCU的RAM大小 */
}
```

**示例**：
```ld
// STM32F103C8 (64KB Flash, 20KB RAM)
_estack = 0x20005000;
MEMORY {
  FLASH (rx) : ORIGIN = 0x8000000, LENGTH = 64K
  RAM (xrw)  : ORIGIN = 0x20000000, LENGTH = 20K
}

// STM32F407 (1MB Flash, 128KB RAM)
_estack = 0x20020000;
MEMORY {
  FLASH (rx) : ORIGIN = 0x8000000, LENGTH = 1024K
  RAM (xrw)  : ORIGIN = 0x20000000, LENGTH = 128K
}
```

---

### **2. Flash地址和大小配置（必改）** ⭐⭐⭐⭐⭐

**文件**：`USB/inc/FAT16.h`

```c
// 第18-22行
#define FLASH_START_ADDR    0x08005800       // ← APP起始地址
#define FLASH_SIZE          (100*1024*1024)  // ← 虚拟U盘大小（不用改）
#define FLASH_PAGE_SIZE     (0x800)          // ← 改为新MCU的Page大小
#define FLASH_WAIT_TIMEOUT  100000
#define FLASH_SAVE_ADDR     0x0801F800       // ← 配置区地址
```

**不同MCU的Flash Page大小**：
```c
// N32L40x
#define FLASH_PAGE_SIZE  (0x800)   // 2KB

// STM32F103 (小容量/中容量)
#define FLASH_PAGE_SIZE  (0x400)   // 1KB

// STM32F103 (大容量)
#define FLASH_PAGE_SIZE  (0x800)   // 2KB

// STM32F4系列
#define FLASH_SECTOR_SIZE varies   // 不同Sector大小不同，需要特殊处理
```

**FLASH_SAVE_ADDR计算**：
```
配置区地址 = Flash结束地址 - 2KB
例如：
- 128KB Flash: 0x0801F800 (当前)
- 64KB Flash:  0x0800F800
- 256KB Flash: 0x0803F800
```

---

### **3. 启动文件（必改）** ⭐⭐⭐⭐⭐

**文件**：`firmware/CMSIS/device/startup/startup_n32l40x.s`

需要替换为新MCU的启动文件，包含：
- 栈顶地址
- 中断向量表
- Reset_Handler
- 中断服务函数定义

**获取方式**：
- 从新MCU的SDK/固件库中复制
- 或使用CubeMX/Keil自动生成

---

### **4. 设备头文件和系统文件（必改）** ⭐⭐⭐⭐⭐

**文件**：
- `firmware/CMSIS/device/n32l40x.h` → 替换为新MCU的头文件
- `firmware/CMSIS/device/system_n32l40x.c/h` → 替换为新MCU的系统文件

这些文件定义了：
- 外设寄存器地址
- 中断编号
- 系统时钟配置
- 芯片特定宏定义

---

### **5. 外设驱动库（必改）** ⭐⭐⭐⭐

**目录**：`firmware/n32l40x_std_periph_driver/`

需要替换为新MCU的标准外设库，包括：
- GPIO
- Flash操作
- RCC（时钟）
- EXTI（外部中断）
- 其他使用到的外设

**常用驱动**：
```
当前使用的驱动（从项目可见）：
✓ GPIO  (n32l40x_gpio.c)
✓ Flash (n32l40x_flash.c)
✓ RCC   (n32l40x_rcc.c)
✓ EXTI  (n32l40x_exti.c)
✓ SPI   (n32l40x_spi.c)
```

---

### **6. USB驱动（必改，如果USB不同）** ⭐⭐⭐⭐⭐

**目录**：`firmware/n32l40x_usbfs_driver/`

**USB类型差异**：

| MCU系列 | USB类型 | 驱动特性 |
|---------|---------|---------|
| N32L40x | USB FS (全速) | 当前使用的驱动 |
| STM32F103 | USB FS | 需要替换STM32 USB库 |
| STM32F4 | USB OTG FS/HS | 驱动架构完全不同 |
| STM32F0 | USB FS | USB Device库 |

**如果换USB不兼容的MCU，需要重写：**
```
USB/src/
  - hw_config.c      // 硬件配置
  - usb_desc.c       // USB描述符
  - usb_prop.c       // USB属性
  - usb_endp.c       // 端点处理
  - 其他USB相关文件
```

---

### **7. 时钟配置（必改）** ⭐⭐⭐⭐

**文件**：`User/src/main.c` (SystemClockConfig函数)

```c
// 当前配置（N32L40x 48MHz）
void SystemClockConfig(void)
{
    // 使用HSI48M
    // 配置USB时钟
    // ...
}
```

**新MCU需要配置**：
1. 选择时钟源（HSI/HSE/PLL）
2. 配置PLL倍频
3. 配置USB时钟（必须48MHz）
4. 配置总线时钟（AHB/APB1/APB2）

**示例（STM32F103）**：
```c
// 需要72MHz系统时钟，48MHz USB时钟
RCC_Config_HSE_PLL_72MHz();
RCC_Config_USB_48MHz();
```

---

### **8. Flash操作函数（必改）** ⭐⭐⭐⭐

**文件**：`User/src/iap.c` 中的Flash操作函数

```c
// 当前使用N32L40x的Flash API
FLASH_ProgramWord(address, data);
FLASH_EraseOnePage(pageAddress);
```

**不同MCU的Flash API差异**：

| MCU | 擦除单位 | 编程单位 | API示例 |
|-----|---------|---------|---------|
| N32L40x | Page (2KB) | Word (4B) | `FLASH_EraseOnePage` |
| STM32F1 | Page (1-2KB) | HalfWord (2B) | `FLASH_ErasePage` |
| STM32F4 | Sector (不定) | Word (4B) | `FLASH_EraseSector` |

---

### **9. GPIO引脚配置（可能需要改）** ⭐⭐⭐

**文件**：`User/src/main.c` (gpioInit函数)

```c
void gpioInit(void)
{
    GPIO_InitType GPIO_InitStructure;
    
    // PC15：输入（按键检测）
    // PB8：输出（控制引脚）
    // PC13：输入（检测引脚）
    // ...
}
```

**如果换MCU后引脚不同**：
- 检查新MCU的引脚功能
- 修改引脚配置代码
- 更新GPIO时钟使能

---

### **10. Jump_To_App函数（可能需要改）** ⭐⭐⭐

**文件**：`User/src/iap.c`

```c
void Jump_To_App(uint32_t address)
{
    // 栈指针验证（RAM地址范围）
    if (((*(__IO uint32_t*)address) & 0x2FFE0000 ) == 0x20000000)
                                    // ↑↑↑↑↑↑↑↑
                                    // 这个掩码需要根据新MCU的RAM大小调整
    {
        // 跳转逻辑...
    }
}
```

**不同RAM大小的掩码**：
```c
// 32KB RAM (0x20000000-0x20007FFF)
& 0x2FFE0000 == 0x20000000  // 当前

// 20KB RAM (0x20000000-0x20004FFF)
& 0x2FFF8000 == 0x20000000

// 128KB RAM (0x20000000-0x2001FFFF)
& 0x2FFE0000 == 0x20000000  // 相同
```

---

### **11. 配置文件（必改）** ⭐⭐⭐⭐

**文件**：`firmware/CMSIS/device/n32l40x_conf.h`

需要替换为新MCU的配置文件，定义：
- 使能哪些外设驱动
- 编译选项
- 芯片特定配置

---

### **12. USB描述符（可能需要改）** ⭐⭐

**文件**：`USB/src/usb_desc.c`

```c
// USB设备描述符
const uint8_t USB_DeviceDescriptor[USB_DEVICE_DESC_SIZE] = {
    0x12,   // bLength
    0x01,   // bDescriptorType
    0x00, 0x02,  // bcdUSB = 2.00
    0x00,   // bDeviceClass: Mass Storage
    // ...
    0x01, 0x02,  // idVendor (可以改)
    0x01, 0x00,  // idProduct (可以改)
    // ...
};
```

**如果需要自定义**：
- VID/PID
- 制造商字符串
- 产品字符串

---

## 📝 **移植步骤清单**

### **第一阶段：基础配置**
- [ ] 1. 获取新MCU的固件库/HAL库
- [ ] 2. 替换启动文件 (.s)
- [ ] 3. 替换设备头文件 (.h)
- [ ] 4. 替换系统文件 (system_xxx.c/h)
- [ ] 5. 修改链接脚本 (.ld)
- [ ] 6. 替换标准外设驱动库

### **第二阶段：地址配置**
- [ ] 7. 修改Flash/RAM大小和地址
- [ ] 8. 计算并修改FLASH_START_ADDR
- [ ] 9. 计算并修改FLASH_SAVE_ADDR
- [ ] 10. 修改FLASH_PAGE_SIZE
- [ ] 11. 修改栈顶地址 (_estack)

### **第三阶段：USB配置**
- [ ] 12. 检查USB类型是否兼容
- [ ] 13. 替换或适配USB驱动
- [ ] 14. 配置USB时钟（48MHz）
- [ ] 15. 测试USB枚举

### **第四阶段：功能适配**
- [ ] 16. 修改Flash操作函数（擦除/编程）
- [ ] 17. 修改GPIO配置
- [ ] 18. 修改时钟配置
- [ ] 19. 修改Jump_To_App验证逻辑
- [ ] 20. 更新配置文件

### **第五阶段：测试验证**
- [ ] 21. 编译通过
- [ ] 22. USB识别成功
- [ ] 23. 文件读写正常
- [ ] 24. 烧录功能正常
- [ ] 25. 跳转APP成功

---

## 🎯 **典型MCU移植对比**

### **移植到STM32F103C8 (64KB/20KB)**

```diff
链接脚本：
- FLASH: LENGTH = 128K
+ FLASH: LENGTH = 64K
- RAM: LENGTH = 32K
+ RAM: LENGTH = 20K
- _estack = 0x20008000
+ _estack = 0x20005000

FAT16.h：
- #define FLASH_PAGE_SIZE  (0x800)   // 2KB
+ #define FLASH_PAGE_SIZE  (0x400)   // 1KB
- #define FLASH_SAVE_ADDR  0x0801F800
+ #define FLASH_SAVE_ADDR  0x0800F800

APP起始地址重新计算：
- Bootloader: 22KB不变
- APP区域: 64KB - 22KB - 2KB = 40KB
- 可以保持0x08005800不变
```

### **移植到STM32F407 (1MB/128KB)**

```diff
链接脚本：
- FLASH: LENGTH = 128K
+ FLASH: LENGTH = 1024K
- RAM: LENGTH = 32K
+ RAM: LENGTH = 128K
- _estack = 0x20008000
+ _estack = 0x20020000

Flash操作：
- FLASH_EraseOnePage (Page擦除)
+ FLASH_EraseSector (Sector擦除，需要特殊处理)

USB驱动：
- USB FS Device
+ USB OTG FS (驱动完全不同)
```

---

## ⚠️ **注意事项**

### **1. USB时钟必须精确48MHz**
USB全速设备要求48MHz ±0.25%的时钟精度，否则无法识别。

### **2. Flash操作必须正确**
不同MCU的Flash擦除/编程方式差异很大，必须严格按照新MCU的规范。

### **3. 中断向量表偏移**
APP必须设置正确的VTOR偏移，否则跳转后会出错。

### **4. 栈指针范围验证**
Jump_To_App中的栈指针验证逻辑需要根据新MCU的RAM大小调整。

### **5. Bootloader大小**
当前Bootloader约22KB，如果新MCU Flash较小，可能需要优化。

---

## 🛠️ **推荐工具**

1. **STM32CubeMX** - 自动生成启动代码和配置
2. **Keil MDK** - 查看MCU的Memory Map
3. **J-Flash** - 查看Flash布局
4. **十六进制编辑器** - 检查BIN文件格式

---

## 📚 **参考资料需求**

移植前准备的文档：
1. 新MCU的Reference Manual（参考手册）
2. 新MCU的Datasheet（数据手册）
3. 新MCU的固件库/HAL库用户手册
4. USB设备开发指南（如果USB不同）

---

希望这份指南能帮助您顺利移植到新MCU！如果有具体问题，随时问我。🚀

