# iic_oled.c 详解

## 文件作用（模块职责）

SSD1306 OLED 显示屏的 I2C 驱动实现。封装了 I2C 命令/数据发送、坐标设置、清屏、字符/字符串显示、初始化等所有底层操作。

## 在工程中的位置/作用链路

```
OLEDI2CTask → oled_init() → OLED_Clear() → OLED_ShowString()
                ↓                ↓              ↓
           oled_write_cmd   oled_write_cmd  OLED_ShowChar → OLED_Set_Pos → oled_write_cmd / oled_write_data
                ↓                              ↓
           IoTI2cWrite(1, 0x78, ...)        oled_write_data → IoTI2cWrite(1, 0x78, ...)
```

---

## 宏常量

```c
#define OLED_ADDR  0x78    // SSD1306 I2C 7位地址
```

---

## 初始化命令序列

```c
uint8_t init_cmd_array[] = {
    0xAE,  // Display OFF
    0x00,  // Set Low Column = 0
    0x10,  // Set High Column = 0
    0x40,  // Set Display Start Line = 0
    0xB0,  // Set Page Address = 0 (page 0)
    0x81,  // Set Contrast Control
    0xFF,  // Contrast = 255 (MAX)
    0xA1,  // Segment Re-map (左右镜像)
    0xA6,  // Normal Display (非反白)
    0xA8,  // Set Multiplex Ratio
    0x3F,  // MUX = 64 (64行)
    0xC8,  // COM Output Scan Direction (上下镜像)
    0xD3,  // Set Display Offset
    0x00,  // Offset = 0
    0xD5,  // Set Display Clock Divide
    0x80,  // Default clock
    0xD8,  // Set Charge Pump
    0x05,  // Charge Pump ON
    0xD9,  // Set Pre-charge Period
    0xF1,  // Pre-charge = 0xF1
    0xDA,  // Set COM Pins Hardware Config
    0x12,  // Alternative COM pin config
    0xDB,  // Set VCOMH Deselect Level
    0x30,  // ~0.83 × VCC
    0x8D,  // Enable Charge Pump Regulator
    0x14,  // Charge Pump ON
    0xAF   // Display ON
};
// 共 27 条命令
```

---

## 函数级分析

### 1. `oled_write_data(uint8_t oled_dat)` [static]

**函数作用**: 向 OLED 发送一字节图像数据（GDDRAM 写入）。

**输入参数**:
- `oled_dat`: 要写入的图形数据（1字节=8个像素点，1=亮, 0=暗）

**内部实现逻辑**:
1. 构造 `send_data[2] = {0x40, oled_dat}`
   - **`0x40`** = Co=0(后续字节为数据), D/C#=1(数据模式)。这是 SSD1306 I2C 协议的控制字节：先发送 0x40，再发送图像数据字节
2. 调用 `IoTI2cWrite(1, OLED_ADDR, send_data, 2)` 通过 I2C1 发送
3. 打印成功/失败日志

---

### 2. `oled_write_cmd(uint8_t oled_command)` [static]

**函数作用**: 向 OLED 发送一字节控制命令。

**输入参数**:
- `oled_command`: SSD1306 命令字（如 0xAE=Display OFF, 0xAF=Display ON）

**内部实现逻辑**:
1. 构造 `send_data[2] = {0x00, oled_command}`
   - **`0x00`** = Co=0, D/C#=0(命令模式)。后面的字节被解释为 SSD1306 控制命令
2. 调用 `IoTI2cWrite(1, OLED_ADDR, send_data, 2)` 发送
3. 打印成功/失败日志

---

### 3. `OLED_Set_Pos(unsigned char x, unsigned char y)`

**函数作用**: 设置 OLED 光标位置（下次写数据将从该位置开始绘制）。

**输入参数**:
- `x`: 列地址（0~127）
- `y`: 页地址（0~7），每页 8 行像素

**内部实现逻辑**:
1. `oled_write_cmd(0xB0 + y)` — 设置页地址（Page 0~7）
2. `oled_write_cmd(((x & 0xF0) >> 4) | 0x10)` — 设置列地址高4位
   - 例 x=0x64(100) → 取高4位0x06 → `0x06 | 0x10 = 0x16` → Set Higher Column Start Address = 0x16
3. `oled_write_cmd(x & 0x0F)` — 设置列地址低4位
   - 例 x=0x64 → 取低4位0x04 → Set Lower Column Start Address = 0x04

**SSD1306 列地址设置**: 列地址被拆分为高4位 + 低4位两字节发送（芯片硬件设计限制）。

---

### 4. `OLED_Display_On(void)`

**函数作用**: 开启 OLED 显示（使能内部 DC-DC 升压 + 打开显示）。

**内部实现逻辑**:
1. `oled_write_cmd(0x8D)` — 选择 Charge Pump 设置寄存器
2. `oled_write_cmd(0x14)` — 使能 Charge Pump（DC-DC 升压电路，为 OLED 面板提供高压）
3. `oled_write_cmd(0xAF)` — Display ON

---

### 5. `OLED_Display_Off(void)`

**函数作用**: 关闭 OLED 显示（降低功耗）。

**内部实现逻辑**:
1. `oled_write_cmd(0x8D)` → `oled_write_cmd(0x10)` — 关闭 Charge Pump
2. `oled_write_cmd(0xAE)` — Display OFF

---

### 6. `OLED_Clear(void)`

**函数作用**: 清屏 — 将整个 128×64 显示区域全部写入 0x00（全黑/灭）。

**内部实现逻辑**:
1. 外层循环 `i = 0~7`（8页）
2. 每页：设置页地址 → 设置列地址为 0 → 内层循环写入 128 个 `0x00`
3. 总计写入 `8 × 128 = 1024` 字节数据 = 整个 GDDRAM

---

### 7. `OLED_On(void)`

**函数作用**: 全屏点亮 — 将整个显示区域全部写入 0x01（全亮）。

**内部实现逻辑**: 与 `OLED_Clear` 完全相同，只是将数据从 `0x00` 换为 `0x01`

---

### 8. `OLED_ShowChar(uint8_t x, uint8_t y, uint8_t chr, uint8_t Char_Size)`

**函数作用**: 在指定坐标 (x, y) 显示一个 ASCII 字符。

**输入参数**:
- `x`: 列坐标（0~127）
- `y`: 页坐标（0~7）
- `chr`: ASCII 字符（如 'A'）
- `Char_Size`: 字号，16 = 8×16 点阵，其他 = 6×8 点阵

**内部实现逻辑**:
1. 计算字库偏移 `c = chr - ' '`（空格字符偏移为0）
2. 越界保护: `if(x > Max_Column-1) { x=0; y+=2 }`
3. 若 `Char_Size == 16`（8×16 点阵）：
   a. 设置光标到 `(x, y)` — 绘制上半部分（8行）
   b. 循环 8 次写入 `F8X16[c*16 + i]` — 从字库取第1~8字节
   c. 设置光标到 `(x, y+1)` — 绘制下半部分（8行）
   d. 循环 8 次写入 `F8X16[c*16 + i + 8]` — 从字库取第9~16字节
4. 否则（6×8 点阵）：
   a. 设置光标到 `(x, y)`
   b. 循环 6 次写入 `F6x8[c*6 + i]` — 从 6×8 字库取6字节

**字库索引**: `F8X16` 每个字符占 16 字节，`F6x8` 每个字符占 6 字节，逐列扫描方式存储

---

### 9. `OLED_ShowString(uint8_t x, uint8_t y, uint8_t *chr, uint8_t Char_Size)`

**函数作用**: 在指定位置显示一个以 '\0' 结尾的字符串。

**输入参数**:
- `x`, `y`: 起始坐标
- `chr`: 字符串指针
- `Char_Size`: 字号

**内部实现逻辑**:
1. 遍历字符串直到 '\0'
2. 对每个字符调用 `OLED_ShowChar(x, y, chr[j], Char_Size)`
3. x 坐标 +8（每个字符宽 8 像素，6×8 字库实际也是 8 像素宽的格子）
4. 若 `x > 120`（超出 128 列），换行：`x=0, y+=2`（8×16 字号每行占2页）
5. 继续下一个字符

---

### 10. `oled_init(void)`

**函数作用**: OLED 初始化主函数。发送初始化命令序列，清屏，显示默认标识文字。

**内部实现逻辑**:
1. `for(i=0; i<27; i++)` — 逐条发送 27 条初始化命令
2. `OLED_Clear()` — 清屏
3. `OLED_ShowString(24, 0, "2023030103011", 16)` — 在 列24 页0 显示学号
4. `OLED_ShowString(40, 2, "BearPi", 16)` — 在 列40 页2 显示 "BearPi"

---

## 底层逻辑说明

### I2C 通信协议
- **从机地址**: 0x78（SSD1306 默认，部分模块为 0x7A）
- **控制字节（Control Byte）**:
  - `0x00` = 下一个字节是 **命令**（Co=0, D/C#=0）
  - `0x40` = 下一个字节是 **数据**（Co=0, D/C#=1）
- **写入流程**: 每次 I2C Write 发送 [控制字节] + [1字节 数据/命令]，共计2字节

### SSD1306 GDDRAM 模型
```
GDDRAM: 128列 × 64行 = 128 × 8页 × 8行/页
  列0 ~ 列127 (水平方向)
  页0 ~ 页7   (垂直方向，每页8像素)

每个数据字节控制一页中的8个垂直像素:
  bit0 → 最顶行像素
  bit1
  ...
  bit7 → 最底行像素
```

### 数据流
```
应用层字符串 "BearPi"
  → OLED_ShowString → 逐字符 OLED_ShowChar
  → 查表 (oled_font.h) F8X16[c*16+i]
  → oled_write_data(字库数据)
  → IoTI2cWrite(1, 0x78, {0x40, data}, 2)
  → I2C1 SDA/SCL → SSD1306 GDDRAM
```

## 使用方式

```c
// 1. 初始化（一次性）
oled_init();

// 2. 清屏并显示
OLED_Clear();
OLED_ShowString(0, 0, "Hello World", 16);

// 3. 指定位置显示
OLED_Set_Pos(10, 3);    // 设置光标到 列10 页3
OLED_ShowChar(10, 3, 'A', 16);

// 4. 动态刷新示例
while(1) {
    OLED_Clear();
    OLED_ShowString(0, 2, "Temp:25.0C", 16);
    sleep(2);
}
```
