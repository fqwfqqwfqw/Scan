# USB大容量存储设备Bootloader移植指南
## 适用场景：官方USB库已识别为Mass Storage但无盘符

---

## 📋 **前提条件**

### **移植前确认**：
- ✅ 新MCU的官方USB库能在设备管理器中识别为"大容量存储设备"
- ✅ USB枚举成功，VID/PID正常
- ❌ 但在"此电脑"中看不到盘符
- ❌ 拖拽文件无响应或报错

**原因分析**：
- USB底层驱动 ✅ 正常
- SCSI命令处理 ✅ 基本正常  
- FAT文件系统 ❌ 缺失或不完整
- 读写扇区逻辑 ❌ 需要实现

---

## 🎯 **移植核心要素**

### **要素1：新MCU基础信息** ⭐⭐⭐⭐⭐

必须收集的参数：

| 参数 | 说明 | 示例 | 如何获取 |
|------|------|------|----------|
| **MCU型号** | 完整型号 | STM32F103C8T6 | 芯片丝印 |
| **内核** | Cortex-M系列 | Cortex-M3 | 数据手册 |
| **Flash大小** | 总容量 | 64KB | 数据手册 |
| **Flash起始地址** | 通常固定 | 0x08000000 | Reference Manual |
| **Flash Page大小** | 擦除单位 | 1KB / 2KB | Reference Manual |
| **RAM大小** | 总容量 | 20KB | 数据手册 |
| **RAM起始地址** | 通常固定 | 0x20000000 | Reference Manual |
| **USB类型** | FS/HS/OTG | USB FS | 数据手册 |

**获取方式**：
```
1. 数据手册 (Datasheet)
2. 参考手册 (Reference Manual)  
3. 固件库文档
4. CubeMX查看
```

---

### **要素2：官方USB示例代码结构** ⭐⭐⭐⭐⭐

需要找到以下文件和函数：

#### **2.1 USB初始化文件**

```
位置示例：
  STM32: USB_Device/App/usbd_storage.c
  或: Middlewares/ST/STM32_USB_Device_Library/

查找关键字：
  - USBD_STORAGE_
  - MSC_
  - SCSI_
```

**需要记录**：
- [x] USB初始化函数名：`_________________`
- [x] 配置文件路径：`_________________`
- [x] 描述符文件路径：`_________________`

#### **2.2 SCSI命令处理文件**

```
通常文件名：
  - usb_scsi.c / usbd_msc_scsi.c
  - usb_bot.c / usbd_msc_bot.c
  - mass_mal.c / usbd_storage.c
```

**需要找到以下函数**：

| 函数类型 | 功能 | 典型函数名 | 位置 |
|---------|------|-----------|------|
| **读取扇区** | 读取LBA | `SCSI_Read10()` / `STORAGE_Read_FS()` | _____________ |
| **写入扇区** | 写入LBA | `SCSI_Write10()` / `STORAGE_Write_FS()` | _____________ |
| **获取容量** | 报告容量 | `SCSI_ReadCapacity10()` / `STORAGE_GetCapacity_FS()` | _____________ |
| **获取状态** | 设备状态 | `SCSI_TestUnitReady()` / `STORAGE_IsReady_FS()` | _____________ |

**需要记录**：
```c
// 示例：记录实际函数签名

// 读取函数
函数名：_______________________
参数：
  - LBA地址：类型_____ 名称_____
  - 缓冲区：类型_____ 名称_____
  - 长度：类型_____ 名称_____
返回值：_______________________

// 写入函数
函数名：_______________________
参数：同上
返回值：_______________________

// 容量查询
函数名：_______________________
参数：_______________________
返回值：_______________________
```

#### **2.3 USB缓冲区配置**

```
查找：
  - USB_MAX_DATA_LENGTH
  - MSC_MEDIA_PACKET
  - 缓冲区定义：uint8_t buffer[xxx]
```

**需要记录**：
- [x] 缓冲区大小：`_________` 字节
- [x] 每次传输的扇区数：`_________`
- [x] 扇区大小：通常512字节 ✅

---

### **要素3：当前工程文件清单** ⭐⭐⭐⭐⭐

需要移植的核心文件：

#### **3.1 FAT16文件系统（必须）**

```
文件：USB/src/FAT16.c
大小：约2000行
作用：模拟FAT16文件系统

关键函数：
  ✓ FATReadLBA()  - 读取虚拟扇区
  ✓ FATWriteLBA() - 写入虚拟扇区
  ✓ FAT_DataSectorWriteRequest() - 处理固件写入
  ✓ FATSetStatusFileName() - 设置状态文件

依赖：
  #include "n32l40x.h"        ← 需要改为新MCU头文件
  #include "n32l40x_flash.h"  ← 需要改为新MCU Flash库
  #include "iap.h"
  #include "hex.h"
```

**修改点**：
```c
// 第18-22行：Flash配置
#define FLASH_START_ADDR    0x08005800     ← 根据新MCU计算
#define FLASH_PAGE_SIZE     (0x800)        ← 改为新MCU的Page大小
#define FLASH_SAVE_ADDR     0x0801F800     ← 根据新MCU计算

// 第XXX行：Flash操作API
FLASH_Unlock();                            ← 改为新MCU API
FLASH_Lock();                              ← 改为新MCU API
```

#### **3.2 固件处理（必须）**

```
文件：USB/src/hex.c, USB/inc/hex.h
大小：约500行
作用：处理HEX和BIN格式固件

关键函数：
  ✓ hexDataProcess() - 解析HEX数据
  ✓ binDataProcess() - 解析BIN数据

依赖：
  #include "iap.h"
  #include "FAT16.h"
```

**修改点**：
- 通常不需要修改，直接复制

#### **3.3 IAP跳转（必须）**

```
文件：User/src/iap.c, User/inc/iap.h
大小：约300行
作用：Flash操作和APP跳转

关键函数：
  ✓ Jump_To_App()          - 跳转到APP
  ✓ readFlashOneData()     - 读取Flash字
  ✓ readFlashManyData()    - 读取Flash多字
  ✓ writeFlashData()       - 写入Flash
  ✓ writeFlashNotCheck()   - Flash编程

依赖：
  #include "n32l40x_flash.h"  ← 需要改为新MCU Flash库
```

**修改点**：
```c
// Flash操作API全部替换
当前：
  FLASH_Unlock()
  FLASH_Lock()
  FLASH_EraseOnePage(address)
  FLASH_ProgramWord(address, data)

改为新MCU：
  HAL_FLASH_Unlock()        // 或其他API
  HAL_FLASH_Lock()
  HAL_FLASH_Erase(...)
  HAL_FLASH_Program(...)
```

#### **3.4 主程序逻辑（可选）**

```
文件：User/src/main.c
作用：初始化、按键检测、跳转控制

需要提取的部分：
  ✓ PC15按键检测逻辑
  ✓ 超时跳转逻辑
  ✓ 固件烧录完成处理
  ✓ PB8控制逻辑（如果需要）
```

---

### **要素4：Flash布局规划** ⭐⭐⭐⭐⭐

#### **4.1 计算Bootloader大小**

```
当前工程Bootloader大小：约22KB

方法1：查看编译输出
  Program Size: Code=XXXX RO-data=XXXX RW-data=XXXX ZI-data=XXXX

方法2：查看.map文件
  Total RO Size (Code + RO Data)    XXXXX
  Total RW Size (RW Data + ZI Data) XXXXX
  Total ROM Size (Code + RO + RW)   XXXXX  ← 这个值

建议：预留25-30KB作为Bootloader区域
```

#### **4.2 计算地址分配**

```
公式：
  Bootloader大小 = 向上对齐到Page边界（建议）
  APP起始地址 = Flash起始地址 + Bootloader大小
  配置区地址 = Flash结束地址 - 2KB（或1个Page）
  APP结束地址 = 配置区地址 - 1

示例1：64KB Flash，1KB Page，Bootloader 24KB
  0x08000000 ┬─────────────┐
             │ Bootloader  │ 24KB (0x6000)
  0x08006000 ├─────────────┤ ← APP_ADDR
             │ APP区域     │ 38KB (0x9800)
  0x0800F800 ├─────────────┤ ← FLASH_SAVE_ADDR
             │ 配置区      │ 2KB (0x800)
  0x08010000 └─────────────┘

示例2：128KB Flash，2KB Page，Bootloader 22KB
  0x08000000 ┬─────────────┐
             │ Bootloader  │ 22KB (0x5800)
  0x08005800 ├─────────────┤ ← APP_ADDR（当前）
             │ APP区域     │ 104KB (0x1A000)
  0x0801F800 ├─────────────┤ ← FLASH_SAVE_ADDR
             │ 配置区      │ 2KB (0x800)
  0x08020000 └─────────────┘
```

**填写实际规划**：

```
新MCU Flash大小：___________ KB
Flash Page大小：___________ KB
Bootloader预留：___________ KB (对齐后：___________ KB)

计算结果：
  FLASH起始地址：   0x08000000 (固定)
  APP起始地址：     0x_________ = 0x08000000 + ___________
  配置区地址：      0x_________ = Flash结束 - ___________
  APP可用大小：     ___________ KB
```

---

### **要素5：接口适配代码** ⭐⭐⭐⭐⭐

#### **5.1 USB读取扇区适配**

**原理**：
```
USB协议 (512B扇区) ←→ FAT16文件系统 (2048B扇区)

转换关系：
  1个FAT16扇区 = 4个USB扇区
  FAT16_LBA = USB_LBA / 4
  偏移量 = (USB_LBA % 4) * 512
```

**代码模板**：

```c
/* ============================================
   在新MCU的USB读取回调函数中添加
   文件位置：usbd_storage.c 或类似文件
   ============================================ */

#include "FAT16.h"  // 包含FAT16头文件

// 函数名根据实际情况修改
int8_t STORAGE_Read_FS(uint8_t lun, uint8_t *buf, uint32_t blk_addr, uint16_t blk_len)
{
    /* 参数说明：
       lun:      逻辑单元号（通常为0）
       buf:      数据缓冲区
       blk_addr: USB扇区号（512B单位）
       blk_len:  读取的USB扇区数量
    */
    
    uint32_t fat_lba;      // FAT16扇区号（2048B单位）
    uint32_t offset;       // 在FAT16扇区中的偏移
    uint8_t fat_buf[2048]; // FAT16扇区缓冲区
    uint16_t i;
    
    // 逐个USB扇区处理
    for(i = 0; i < blk_len; i++)
    {
        // 计算当前USB扇区对应的FAT16扇区
        fat_lba = (blk_addr + i) / 4;
        
        // 计算在FAT16扇区中的偏移（0, 512, 1024, 1536）
        offset = ((blk_addr + i) % 4) * 512;
        
        // 调用FAT16读取函数（读取1个2048B扇区）
        FATReadLBA(fat_lba, fat_buf, 1);
        
        // 复制对应的512字节到USB缓冲区
        memcpy(buf + i * 512, fat_buf + offset, 512);
    }
    
    return 0;  // 返回成功
}
```

#### **5.2 USB写入扇区适配**

**代码模板**：

```c
/* ============================================
   在新MCU的USB写入回调函数中添加
   ============================================ */

int8_t STORAGE_Write_FS(uint8_t lun, uint8_t *buf, uint32_t blk_addr, uint16_t blk_len)
{
    /* 参数说明：
       lun:      逻辑单元号（通常为0）
       buf:      写入的数据
       blk_addr: USB扇区号（512B单位）
       blk_len:  写入的USB扇区数量
    */
    
    uint32_t fat_lba;
    uint32_t offset;
    uint8_t fat_buf[2048];
    uint16_t i;
    
    // 逐个USB扇区处理
    for(i = 0; i < blk_len; i++)
    {
        fat_lba = (blk_addr + i) / 4;
        offset = ((blk_addr + i) % 4) * 512;
        
        // 读取完整的FAT16扇区（读-改-写）
        FATReadLBA(fat_lba, fat_buf, 1);
        
        // 修改对应的512字节
        memcpy(fat_buf + offset, buf + i * 512, 512);
        
        // 写回完整的FAT16扇区
        FATWriteLBA(fat_lba, fat_buf, 1);
    }
    
    return 0;
}
```

#### **5.3 容量查询适配**

**代码模板**：

```c
/* ============================================
   在新MCU的USB容量查询函数中修改
   ============================================ */

int8_t STORAGE_GetCapacity_FS(uint8_t lun, uint32_t *block_num, uint16_t *block_size)
{
    /* 返回虚拟U盘的容量信息 */
    
    // 扇区大小固定为512字节
    *block_size = 512;
    
    // 总扇区数（FAT16虚拟大小 / 512）
    // FLASH_SIZE定义在FAT16.h中，默认100MB
    *block_num = (FLASH_SIZE / 512) - 1;
    
    // 或使用FAT16的扇区定义计算
    // *block_num = (FATDataSec0 * 4) + ((100*1024*1024) / 512) - 1;
    
    return 0;
}
```

#### **5.4 状态查询适配**

**代码模板**：

```c
/* ============================================
   设备就绪状态查询
   ============================================ */

int8_t STORAGE_IsReady_FS(uint8_t lun)
{
    // 总是返回就绪
    return 0;  // 0表示就绪，-1表示未就绪
}
```

---

### **要素6：Flash操作API映射表** ⭐⭐⭐⭐⭐

需要建立当前API到新MCU API的映射关系：

#### **6.1 N32L40x → STM32 HAL库映射**

| 功能 | N32L40x (当前) | STM32 HAL | STM32 LL |
|------|---------------|-----------|----------|
| **解锁** | `FLASH_Unlock()` | `HAL_FLASH_Unlock()` | `LL_FLASH_Unlock()` |
| **锁定** | `FLASH_Lock()` | `HAL_FLASH_Lock()` | `LL_FLASH_Lock()` |
| **擦除页** | `FLASH_EraseOnePage(addr)` | `HAL_FLASHEx_Erase(...)` | - |
| **编程字** | `FLASH_ProgramWord(addr, data)` | `HAL_FLASH_Program(WORD, addr, data)` | - |
| **编程半字** | `FLASH_ProgramHalfWord(addr, data)` | `HAL_FLASH_Program(HALFWORD, addr, data)` | - |

#### **6.2 实际替换示例**

**当前代码**：
```c
// User/src/iap.c

FLASH_Unlock();

if (FLASH_COMPL != FLASH_ProgramWord(address, data))
{
    return -1;
}

FLASH_Lock();
```

**STM32 HAL替换**：
```c
HAL_FLASH_Unlock();

if (HAL_OK != HAL_FLASH_Program(FLASH_TYPEPROGRAM_WORD, address, data))
{
    return -1;
}

HAL_FLASH_Lock();
```

#### **6.3 擦除函数特殊处理**

**当前代码**：
```c
FLASH_EraseOnePage(pageAddress);
```

**STM32 HAL替换**：
```c
// 方法1：使用HAL库
FLASH_EraseInitTypeDef EraseInit;
uint32_t PageError;

EraseInit.TypeErase   = FLASH_TYPEERASE_PAGES;
EraseInit.PageAddress = pageAddress;
EraseInit.NbPages     = 1;

if (HAL_FLASHEx_Erase(&EraseInit, &PageError) != HAL_OK)
{
    return -1;
}

// 方法2：STM32F4使用Sector擦除（不同！）
FLASH_EraseInitTypeDef EraseInit;
uint32_t SectorError;

EraseInit.TypeErase   = FLASH_TYPEERASE_SECTORS;
EraseInit.Sector      = GetSector(pageAddress);  // 需要转换
EraseInit.NbSectors   = 1;
EraseInit.VoltageRange = FLASH_VOLTAGE_RANGE_3;

if (HAL_FLASHEx_Erase(&EraseInit, &SectorError) != HAL_OK)
{
    return -1;
}
```

**记录新MCU的API**：

```c
// 填写实际使用的API

解锁：
函数名：_______________________
参数：_________________________
返回值：_______________________

编程：
函数名：_______________________
参数：_________________________
返回值：_______________________

擦除：
函数名：_______________________
参数：_________________________
返回值：_______________________
```

---

### **要素7：编译配置** ⭐⭐⭐⭐

#### **7.1 头文件包含路径**

需要添加到新工程的Include Paths：

```
USB/inc/          ← FAT16.h, hex.h等
User/inc/         ← iap.h, main.h等
firmware/CMSIS/core/
firmware/CMSIS/device/
firmware/xxx_std_periph_driver/inc/
```

#### **7.2 源文件添加**

需要添加到新工程的源文件：

```
必须添加：
  ✓ USB/src/FAT16.c
  ✓ USB/src/hex.c
  ✓ User/src/iap.c
  ✓ User/src/main.c (或提取相关逻辑)

可选添加：
  ○ User/src/delay.c
  ○ User/src/oled.c (如果有OLED)
  ○ User/src/spi.c (如果需要)
```

#### **7.3 宏定义**

可能需要添加的宏定义：

```c
// 在项目设置中添加或在代码中定义

#define USE_STDPERIPH_DRIVER   // 使用标准外设库
#define USE_FULL_ASSERT        // 使用完整断言（可选）
#define APP_ADDR  0x08005800   // APP起始地址（根据实际修改）
```

---

### **要素8：链接脚本配置** ⭐⭐⭐⭐⭐

#### **8.1 Bootloader链接脚本**

**文件**：`xxx.ld` 或 `xxx.sct`

**必须修改**：

```ld
/* GCC链接脚本 (.ld) */

/* 栈顶地址 */
_estack = 0x_________;  /* 改为：RAM起始地址 + RAM大小 */

MEMORY
{
  /* Flash配置 */
  FLASH (rx) : ORIGIN = 0x08000000, LENGTH = _____K  /* 改为新MCU的Flash大小 */
  
  /* RAM配置 */
  RAM (xrw)  : ORIGIN = 0x20000000, LENGTH = _____K  /* 改为新MCU的RAM大小 */
}
```

```
/* Keil分散加载文件 (.sct) */

LR_IROM1 0x08000000 0x________  ; 加载区域，改为Flash大小（十六进制）
{
  ER_IROM1 0x08000000 0x________  ; 执行区域
  {
   *.o (RESET, +First)
   *(InRoot$$Sections)
   .ANY (+RO)
  }
  
  RW_IRAM1 0x20000000 0x________  ; RAM区域，改为RAM大小（十六进制）
  {
   .ANY (+RW +ZI)
  }
}
```

#### **8.2 APP链接脚本（提供给APP工程）**

**必须告知APP开发者**：

```ld
/* APP必须从Bootloader之后开始 */

_estack = 0x_________;  /* 同Bootloader */

MEMORY
{
  /* APP的Flash起始地址 = Bootloader结束地址 */
  FLASH (rx) : ORIGIN = 0x_________, LENGTH = _____K
  
  RAM (xrw)  : ORIGIN = 0x20000000, LENGTH = _____K
}
```

**APP必须设置VTOR**：

```c
// APP的main函数开头
int main(void)
{
    // 设置中断向量表偏移
    SCB->VTOR = 0x_________;  // APP的Flash起始地址
    
    // 或使用库函数
    NVIC_SetVectorTable(NVIC_VectTab_FLASH, 0x_________);
    
    // 其他初始化...
}
```

---

### **要素9：测试验证清单** ⭐⭐⭐⭐⭐

#### **9.1 阶段1：USB识别测试**

- [ ] 插入USB，设备管理器识别为"USB大容量存储设备"
- [ ] 在"此电脑"中出现新的磁盘盘符
- [ ] 盘符名称显示为"BOOTLOADER"（可在FAT16.c中修改）
- [ ] 双击盘符能打开

#### **9.2 阶段2：FAT文件系统测试**

- [ ] 能看到虚拟文件（如README.TXT）
- [ ] 能读取README.TXT内容
- [ ] 内容显示正确（在FAT16.c中定义的）
- [ ] 能看到STATUS.TXT（状态文件）

#### **9.3 阶段3：固件写入测试**

- [ ] 能拖拽BIN文件到U盘
- [ ] 拖拽过程不报错
- [ ] 复制进度正常显示
- [ ] 复制完成后文件消失（正常现象）
- [ ] STATUS.TXT内容更新

#### **9.4 阶段4：Flash写入验证**

- [ ] 使用调试器或编程器读取Flash
- [ ] APP区域的数据与BIN文件一致
- [ ] 配置区的jumpFlag被正确设置
- [ ] 数据没有写错位置

#### **9.5 阶段5：APP跳转测试**

- [ ] 拔掉USB
- [ ] 复位设备（不按按键）
- [ ] 成功跳转到APP
- [ ] APP正常运行

---

### **要素10：常见问题排查** ⭐⭐⭐⭐

#### **问题1：能识别但无盘符**

**可能原因**：
- FAT16.c未正确编译
- FATReadLBA未被USB调用
- 扇区大小不匹配
- 容量查询返回0

**排查方法**：
```c
// 在STORAGE_Read_FS中添加断点或LED指示
int8_t STORAGE_Read_FS(...)
{
    GPIO_SetBits(LED_PORT, LED_PIN);  // 调试用
    
    // 原有代码...
}
```

#### **问题2：能看到盘符但打不开**

**可能原因**：
- FAT16文件系统数据错误
- 扇区0（引导扇区）数据不对
- FATReadLBA返回的数据格式错误

**排查方法**：
- 查看FAT16.c中的FAT_BPB结构
- 检查FATReadLBA的返回数据

#### **问题3：能打开但拖拽文件报错**

**可能原因**：
- FATWriteLBA未正确实现
- Flash写入失败
- 地址计算错误

**排查方法**：
```c
// 在STORAGE_Write_FS中添加日志
int8_t STORAGE_Write_FS(uint8_t lun, uint8_t *buf, 
                        uint32_t blk_addr, uint16_t blk_len)
{
    // 记录写入的扇区号
    printf("Write LBA: %lu, Len: %u\r\n", blk_addr, blk_len);
    
    // 原有代码...
}
```

#### **问题4：烧录成功但不跳转**

**可能原因**：
- APP链接脚本起始地址不对
- APP未设置VTOR
- Jump_To_App验证逻辑太严格
- BIN文件格式不对

**排查方法**：
- 查看APP的MAP文件
- 检查APP的main函数是否设置VTOR
- 在Jump_To_App中打断点
- 用十六进制编辑器查看BIN前8字节

---

## 📝 **移植步骤总结**

### **准备阶段**
1. [ ] 收集新MCU的所有参数（要素1）
2. [ ] 分析官方USB代码结构（要素2）
3. [ ] 准备当前工程文件（要素3）
4. [ ] 规划Flash布局（要素4）

### **代码移植**
5. [ ] 编写USB接口适配代码（要素5）
6. [ ] 替换Flash操作API（要素6）
7. [ ] 配置编译选项（要素7）
8. [ ] 修改链接脚本（要素8）

### **测试验证**
9. [ ] 逐步测试验证（要素9）
10. [ ] 问题排查和修复（要素10）

---

## 🎯 **关键成功要素排序**

1. **USB接口适配** ⭐⭐⭐⭐⭐ （最关键）
2. **Flash地址规划** ⭐⭐⭐⭐⭐ （必须正确）
3. **Flash操作API** ⭐⭐⭐⭐⭐ （必须工作）
4. **FAT16代码移植** ⭐⭐⭐⭐⭐ （核心功能）
5. **链接脚本配置** ⭐⭐⭐⭐ （基础配置）
6. **头文件替换** ⭐⭐⭐⭐ （编译依赖）
7. **测试验证** ⭐⭐⭐⭐ （确保功能）

---

## 💡 **建议**

1. **先在现有平台测试**：确保理解了FAT16和USB的工作流程
2. **逐步移植**：先让USB识别出盘符，再实现写入
3. **保留调试接口**：串口打印、LED指示等
4. **版本控制**：每个阶段提交一次代码
5. **文档记录**：记录每个修改点和问题

---

## 📚 **附录：参考资料**

### **必读文档**
- 新MCU的Reference Manual（Flash操作章节）
- 新MCU的USB库用户手册
- FAT16文件系统规范
- USB Mass Storage Class规范

### **工具推荐**
- USBlyzer / Bus Hound：USB协议分析
- 十六进制编辑器：查看BIN文件和Flash内容
- J-Link / ST-Link：Flash读写验证
- 串口工具：调试输出

---

**祝移植成功！** 🚀

如果遇到具体问题，建议：
1. 检查本文档对应的要素
2. 使用调试工具定位问题
3. 查看官方示例代码
4. 参考FAT16.c的注释

