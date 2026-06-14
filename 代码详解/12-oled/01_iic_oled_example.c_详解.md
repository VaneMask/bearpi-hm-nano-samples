# iic_oled_example.c 详解

## 文件作用（模块职责）

OLED 示例应用的主入口文件。负责 I2C 总线初始化和 OLED 显示任务的创建。

## 在工程中的位置/作用链路

```
系统启动 → APP_FEATURE_INIT(OLEDI2CExampleEntry) → osThreadNew → OLEDI2CTask
  → I2C1 GPIO 初始化 → IoTI2cInit → oled_init()
```

---

## 函数级分析

### 1. `OLEDI2CTask(void)` [static]

**函数作用**: OLED 显示任务的主函数。初始化 I2C 总线和 OLED，然后进入空闲循环。

**输入参数**: 无

**输出/返回值**: void，永不返回

**内部实现逻辑**:
1. **GPIO 初始化**: `IoTGpioInit(0)` → `IoTGpioSetFunc(0, 6)` 将 GPIO0 复用为 I2C1_SDA
   `IoTGpioInit(1)` → `IoTGpioSetFunc(1, 6)` 将 GPIO1 复用为 I2C1_SCL
2. **I2C 初始化**: `IoTI2cInit(1, 400000)` 初始化 I2C1，400kHz
   `IoTI2cSetBaudrate(1, 400000)` 设置波特率
3. **OLED 初始化**: 调用 `oled_init()`（发送初始化命令序列 + 显示 "2023030103011" + "BearPi"）
4. **空闲循环**: `while(1) { usleep(1000000) }` 每秒睡眠一次，保持任务不退出

**调用关系**:
- 被调用者: `OLEDI2CExampleEntry` → `osThreadNew`
- 调用者:
  - `IoTGpioInit` / `IoTGpioSetFunc` / `IoTI2cInit` / `IoTI2cSetBaudrate`（Hi3861 SDK）
  - `oled_init` (iic_oled.c)

---

### 2. `OLEDI2CExampleEntry(void)` [static]

**函数作用**: 系统入口函数，创建 OLED 显示任务线程。

**内部实现逻辑**:
1. 构造 `osThreadAttr_t` 线程属性：
   - `name = "OLEDI2CTask"`
   - `stack_size = 8192`（`I2C_TASK_STACK_SIZE = 1024 * 8`）
   - `priority = 25`（`I2C_TASK_PRIO`）
2. 调用 `osThreadNew(OLEDI2CTask, NULL, &attr)` 创建线程
3. 失败则打印错误信息

**系统注册**: 通过 `APP_FEATURE_INIT(OLEDI2CExampleEntry)` 宏注册到 HarmonyOS 启动流程

---

## 底层逻辑说明

- **I2C 复用**: Hi3861 的 GPIO0 和 GPIO1 默认功能是普通 GPIO，通过 `IotGpioSetFunc` 设置为功能号 6 即可复用为 I2C1 的 SDA 和 SCL
- **I2C 波特率**: 400kHz 是 I2C Fast Mode 的标准速率。SSD1306 最高支持 400kHz
- **任务设计**: 本示例仅在 `oled_init()` 中显示静态文本后即进入 idle 循环，无动态刷新

## 使用方式

```c
// 系统启动后自动执行，无需手动调用
// 如需显示动态内容，在 while(1) 循环中调用 OLED 显示函数：
while(1) {
    OLED_Clear();
    OLED_ShowString(0, 0, "Hello", 16);
    sleep(2);
    OLED_ShowString(0, 2, "World", 16);
    sleep(2);
}
```
