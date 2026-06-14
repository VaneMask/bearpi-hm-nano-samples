# button_app.c 详解

## 文件作用（模块职责）

按键处理模块。负责 GPIO11(F1) 和 GPIO12(F2) 的硬件初始化、中断注册、以及按键事件处理线程 — F1 翻转补光灯状态，F2 翻转电机状态。

## 在工程中的位置/作用链路

```
GPIO11/12 按键按下 → 中断回调 F1_Pressed/F2_Pressed → osEventFlagsSet → 
button_task_entry 线程唤醒 → 翻转 g_app_cb.led/motor → Light_StatusSet/Motor_StatusSet
```

说明：本文件是 **独立的线程**，`main_entry` 中未创建此线程（由 `extern int button_task_entry(void)` 声明在 `iot_cloud_sample.c` 中，但实际调用需要外部入口或 APP_FEATURE_INIT 宏注册）。

---

## 函数级分析

### 1. `F1_Pressed(char *arg)`

**函数作用**: F1 按键的 GPIO 中断回调函数，设置标志位并发送事件信号。

**输入参数**:
- `arg`: 中断回调参数，本函数未使用（`(void)arg`）

**输出/返回值**: void

**内部实现逻辑**:
1. 丢弃 `arg` 参数
2. 将静态枚举变量 `F1_flag` 设为 `button_on`
3. 调用 `osEventFlagsSet(evt_id, 0x00000001U)` 唤醒等待该事件的线程

**调用关系**:
- 被调用者: `IoTGpioRegisterIsrFunc` 注册的中断服务程序（GPIO11 下降沿触发）
- 调用者: `osEventFlagsSet`（CMSIS-RTOS API）

---

### 2. `F2_Pressed(char *arg)`

**函数作用**: F2 按键的 GPIO 中断回调函数，功能与 F1 完全对称。

**输入参数**:
- `arg`: 未使用

**输出/返回值**: void

**内部实现逻辑**: 同 `F1_Pressed`，但操作的是 `F2_flag`

**调用关系**:
- 被调用者: `IoTGpioRegisterIsrFunc` 注册的中断服务程序（GPIO12 下降沿触发）

---

### 3. `button_init(void)`

**函数作用**: 初始化 F1/F2 两个按键的 GPIO。

**输入参数**: 无

**输出/返回值**: void

**内部实现逻辑**:
1. GPIO11: 设置功能为普通 GPIO → 方向输入 → 上拉 → 注册下降沿中断回调 `F1_Pressed`
2. GPIO12: 设置功能为普通 GPIO → 方向输入 → 上拉 → 注册下降沿中断回调 `F2_Pressed`

**调用关系**:
- 被调用者: `button_task_entry()`
- 调用者:
  - `IoTGpioSetFunc` / `IoTGpioSetDir` / `IoTGpioSetPull` / `IoTGpioRegisterIsrFunc`（GPIO 硬件抽象层 API）

---

### 4. `button_task_entry(void)`

**函数作用**: 按键处理主线程入口。初始化按键硬件后，阻塞等待按键事件并执行对应的控制逻辑。

**输入参数**: 无

**输出/返回值**: int，永远不返回（`while(1)`）

**内部实现逻辑**:
1. 调用 `button_init()` 初始化按键 GPIO
2. 调用 `osEventFlagsNew(NULL)` 创建事件标志对象
3. 进入无限循环：
   a. `osEventFlagsWait(...)` 阻塞等待按键事件
   b. 若 `F1_flag == button_on`：延时 20ms 消抖 → 再次确认 → 翻转 `g_app_cb.led` → 调用 `Light_StatusSet(ON/OFF)`
   c. 若 `F2_flag == button_on`：延时 20ms 消抖 → 再次确认 → 翻转 `g_app_cb.motor` → 调用 `Motor_StatusSet(ON/OFF)`

**调用关系**:
- 被调用者: 作为线程入口被 `osThreadNew` 调用
- 调用者:
  - `button_init()`（本文件）
  - `osEventFlagsWait` / `osEventFlagsNew` / `osDelay`（CMSIS-RTOS）
  - `Light_StatusSet` / `Motor_StatusSet`（E53_IA1.c）
  - `g_app_cb`（全局变量，共享于 `iot_cloud_sample.c`）

---

## 底层逻辑说明

- **GPIO 外设**: GPIO11 和 GPIO12，配置为输入上拉，下降沿触发外部中断
- **中断 → 线程同步**: 使用 CMSIS-RTOS EventFlags 做 ISR-to-thread 同步。ISR 中调用 `osEventFlagsSet` 是 CMSIS-RTOS2 允许的 ISR-safe API
- **消抖**: 软件延时 20ms 做简单的二次确认消抖

## 使用方式

`button_task_entry` 作为独立线程运行。在 HarmonyOS 框架中，可由 `APP_FEATURE_INIT` 注册启动，或由 `main_entry` 中 `osThreadNew` 显式创建。
