# iic_oled.h 详解

## 文件作用（模块职责）

SSD1306 OLED 驱动的头文件。定义了屏幕参数的宏常量（分辨率、页数、亮度）和对外接口。

## 在工程中的位置/作用链路

```
应用层 (iic_oled_example.c) → #include "iic_oled.h"
驱动实现 (iic_oled.c) → #include "iic_oled.h"
```

---

## 宏定义

| 宏 | 值 | 含义 |
|----|-----|------|
| `SIZE` | 16 | 默认字号（8×16 点阵） |
| `XLevelL` | 0x02 | 列地址低半字节设置命令（未使用） |
| `XLevelH` | 0x10 | 列地址高半字节设置命令 |
| `Max_Column` | 128 | 屏幕最大列数 |
| `Max_Row` | 64 | 屏幕最大行数（像素） |
| `Brightness` | 0xFF | 默认亮度（0x00~0xFF，SSD1306 对比度） |
| `X_WIDTH` | 128 | 水平像素数 |
| `Y_WIDTH` | 64 | 垂直像素数 |

---

## 函数声明

| 函数 | 作用 |
|------|------|
| `oled_init(void)` | 初始化 OLED（发送命令序列 + 显示默认文本） |
| `OLED_Set_Pos(unsigned char x, unsigned char y)` | 设置光标位置（x=列, y=页） |
| `OLED_Display_On(void)` | 开启 OLED 显示 |
| `OLED_Display_Off(void)` | 关闭 OLED 显示 |
| `OLED_Clear(void)` | 清屏（全部填充 0x00 = 全黑） |
| `OLED_On(void)` | 全屏点亮（全部填充 0x01 = 全白/蓝） |
| `OLED_ShowString(uint8_t x, uint8_t y, uint8_t *chr, uint8_t Char_Size)` | 在指定位置显示字符串 |
| `OLED_ShowChar(uint8_t x, uint8_t y, uint8_t chr, uint8_t Char_Size)` | 在指定位置显示单个字符 |

## 坐标系统说明

- **X 轴 (列)**: 0~127（共128列），水平方向
- **Y 轴 (页)**: 0~7（共8页），每页8行像素（8×8=64行），垂直方向
- **字库**: 6×8 点阵占 6列×1页，8×16 点阵占 8列×2页
