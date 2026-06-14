# iot_cloud_sample.c 详解

## 文件作用（模块职责）

这是整个智慧农业应用的 **核心调度文件**。它负责：
1. 作为系统主入口（`main_entry` → `APP_FEATURE_INIT`）
2. 创建3个线程：传感器采集、NFC灯光控制、云端通信
3. 实现云端数据上报（上行 MQTT property report）
4. 实现云端命令下发处理（下行 MQTT command）
5. 实现本地传感器自动控制逻辑

## 在工程中的位置/作用链路

```
系统启动 → APP_FEATURE_INIT(main_entry)
  → osThreadNew(sensor_task_entry)    // 传感器采集 + 本地控制 + 数据入队
  → osThreadNew(nfc_light_task_entry) // NFC 灯光命令 + 倒计时
  → osThreadNew(iot_cloud_task_entry) // 连接WiFi/华为云 → 消息队列消费
```

---

## 函数级分析

### 1. `deal_report_msg(report_t *report)`

**函数作用**: 将传感器数据 + 灯/电机状态打包为华为云 MQTT 属性上报消息并发送。

**输入参数**:
- `report`: 指向 `report_t` 结构体的指针，包含 `lum`(光照整数)、`temp`(温度整数)、`hum`(湿度整数)

**输出/返回值**: void

**内部实现逻辑**:
1. 检查 `g_app_cb.connected != 1`，若未连接则直接返回
2. 构造 `oc_mqtt_profile_service_t` 链表（`temperature` → `humidity` → `luminance` → `led` → `motor`）
3. `service_id` 设为 "Agriculture"
4. 温度/湿度/光照以 `EN_OC_MQTT_PROFILE_VALUE_INT` 类型上报
5. 灯/电机状态以 `EN_OC_MQTT_PROFILE_VALUE_STRING` 类型上报（"ON"/"OFF"）
6. 调用 `oc_mqtt_profile_propertyreport(NULL, &service)` 发送

**调用关系**:
- 被调用者: `iot_cloud_task_entry` 主循环中，当从队列取出 `en_msg_report` 类型消息时调用
- 调用者: `oc_mqtt_profile_propertyreport`（华为 IoT SDK API）

---

### 2. `msg_rcv_callback(oc_mqtt_profile_msgrcv_t *msg)`

**函数作用**: 华为云 IoT 平台下行消息的 MQTT 回调函数。将收到的命令封装为 `app_msg_t` 并推入消息队列。

**输入参数**:
- `msg`: MQTT 接收消息结构体，包含 `request_id`、`msg`（payload）、`msg_len`、`type` 等

**输出/返回值**: int，0=成功，非0=失败

**内部实现逻辑**:
1. 校验 `msg`、`request_id` 不为空，且消息类型为 `EN_OC_MQTT_PROFILE_MSG_TYPE_DOWN_COMMANDS`
2. 动态分配内存：`sizeof(app_msg_t) + strlen(request_id) + 1 + msg_len + 1`
3. 在分配的内存中构建 `app_msg_t` 结构：`msg_type = en_msg_cmd`，拷贝 `request_id` 和 `payload`
4. 调用 `queue_push(g_app_cb.app_msg, app_msg, 10)` 将消息推入队列
5. 若 push 失败则 `free(app_msg)`

**调用关系**:
- 被调用者: 华为 IoT SDK 的 MQTT 协议栈（作为 `connect_para.rcvfunc` 回调注册）
- 调用者: `queue_push`（CMSIS-RTOS 消息队列 API）

---

### 3. `deal_cmd_msg(cmd_t *cmd)`

**函数作用**: 解析来自云端的 JSON 命令并执行对应的硬件控制。

**输入参数**:
- `cmd`: 命令结构体，包含 `request_id`（用于应答匹配）和 `payload`（JSON 字符串）

**输出/返回值**: void

**内部实现逻辑**:
1. 调用 `cJSON_Parse(cmd->payload)` 解析 JSON
2. 提取 `command_name` 字段：
   - 若为 `"Agriculture_Control_light"`：
     a. 提取 `paras.Light` 值
     b. 若值为 `"ON"`：设置 `g_app_cb.led = 1`，调用 `Light_StatusSet(ON)`
     c. 若值为 `"OFF"`：设置 `g_app_cb.led = 0`，调用 `Light_StatusSet(OFF)`
     d. 设 `cmdret = 0`（成功）
   - 若为 `"Agriculture_Control_Motor"`：
     a. 提取 `paras.Motor` 值（注意: 这里代码写的是 `"Paras"` 而非 `"paras"`，是个潜在 bug）
     b. ON/OFF 控制电机的逻辑
3. 调用 `oc_mqtt_profile_cmdresp(NULL, &cmdresp)` 回传命令执行结果
4. `cJSON_Delete(obj_root)` 释放 JSON 对象

**调用关系**:
- 被调用者: `iot_cloud_task_entry` 主循环，当消息类型为 `en_msg_cmd` 时调用
- 调用者:
  - `cJSON_Parse` / `cJSON_GetObjectItem` / `cJSON_GetStringValue` / `cJSON_Delete`（cJSON 库）
  - `Light_StatusSet` / `Motor_StatusSet`（E53_IA1.c）
  - `oc_mqtt_profile_cmdresp`（华为 IoT SDK）

---

### 4. `sensor_task_entry(void)`

**函数作用**: 传感器采集线程入口。每3秒采集一次温湿度和光照，执行本地自动控制逻辑，并将数据推入云端上报队列。

**输入参数**: 无

**输出/返回值**: int，永不返回

**内部实现逻辑**:
1. 调用 `E53_IA1_Init()` 初始化传感器外设
2. 进入无限循环：
   a. 调用 `E53_IA1_Read_Data(&data)` 读取传感器数据
   b. 打印传感器数值
   c. **自动补光灯控制**（仅在 NFC 倒计时结束时生效）：
      - `data.Lux < 20` → 开灯 → `g_app_cb.led = 1`
      - `data.Lux >= 20` → 关灯 → `g_app_cb.led = 0`
   d. **自动通风控制**（不受 NFC 灯光逻辑影响）：
      - `data.Humidity > 70` 或 `data.Temperature > 35` → 开电机 → `g_app_cb.motor = 1`
      - 否则关电机 → `g_app_cb.motor = 0`
   e. 动态分配 `app_msg_t`，填充 `msg_type = en_msg_report` 和传感器整数值
   f. `queue_push` 将数据推入云端消息队列
   g. `sleep(3)` 休眠3秒

**调用关系**:
- 被调用者: `main_entry` 中 `osThreadNew` 创建
- 调用者: `E53_IA1_Init` / `E53_IA1_Read_Data`（E53_IA1.c）、`Light_StatusSet` / `Motor_StatusSet`、`queue_push`、`g_nfc_light_countdown`（全局变量）

---

### 5. `iot_cloud_task_entry(void)`

**函数作用**: 云端通信线程。负责 WiFi 连接 → 华为云 IoT 连接 → 消息队列消费。

**输入参数**: 无

**输出/返回值**: int，0=成功，-1=失败，正常情况不返回

**内部实现逻辑**:
1. 使用硬编码的 `CONFIG_WIFI_SSID` / `CONFIG_WIFI_PWD` 连接 WiFi
2. 调用 `huawei_iot_init()` 初始化 DTLS/MQTT/OC 协议栈
3. 创建消息队列 `queue_create("queue_rcvmsg", 10, 1)`（10槽位，消息大小1指针）
4. 填充 `oc_mqtt_profile_connect_t` 连接参数（设备ID、密钥、服务器IP/端口、生命周期60s、回调 `msg_rcv_callback`、安全类型 NONE）
5. 调用 `oc_mqtt_profile_connect` 连接平台 → 成功设 `g_app_cb.connected = 1`
6. 进入无限循环：`queue_pop` 阻塞等待 → 按消息类型分发 `deal_cmd_msg` / `deal_report_msg` → `free(app_msg)`

**调用关系**:
- 被调用者: `main_entry` 中 `osThreadNew` 创建
- 调用者: `WifiConnect`、`huawei_iot_init`、`queue_create`/`queue_pop`/`queue_push`、`oc_mqtt_profile_connect`、`deal_cmd_msg`、`deal_report_msg`

---

### 6. `nfc_light_task_entry(void)`

**函数作用**: NFC 灯光控制独立线程。每1秒轮询 NFC 标签中的灯光命令并执行倒计时自动关灯。

**输入参数**: 无

**输出/返回值**: int，永不返回

**内部实现逻辑**:
1. 无限循环（每秒一次）：
   a. 调用 `nfc_get_light_cmd()` 从 NFC 标签获取灯光控制命令
   b. 若 `cmd == 1`（开灯）：设置 `g_nfc_light_countdown = 10`，立即开灯
   c. 若 `cmd == 0`（关灯）：清零倒计时，立即关灯
   d. 倒计时处理：若 `g_nfc_light_countdown > 0`，自减；若减到0则自动关灯
   e. `sleep(1)`

**调用关系**:
- 被调用者: `main_entry` 中 `osThreadNew` 创建
- 调用者: `nfc_get_light_cmd`（nfc_app.c）、`Light_StatusSet`、全局变量 `g_nfc_light_countdown`

---

### 7. `main_entry(void)`

**函数作用**: 程序总入口。打印启动信息并创建三个工作线程。

**输入参数**: 无

**输出/返回值**: void

**内部实现逻辑**:
1. 打印启动横幅 "E53 IA1 Smart Agriculture"
2. 初始化 `g_nfc_light_countdown = 0`
3. 创建 `sensor_task` 线程（栈 4096，优先级 25）
4. 创建 `nfc_light_task` 线程（栈 4096，优先级 26）
5. 创建 `cloud_task` 线程（栈 20480，优先级 24）
6. 通过 `APP_FEATURE_INIT(main_entry)` 注册到 HarmonyOS 系统启动流程

**调用关系**:
- 被调用者: HarmonyOS 系统初始化框架（`ohos_init.h` → `APP_FEATURE_INIT` 宏）
- 调用者: `osThreadNew` × 3（CMSIS-RTOS2 Thread Management）

---

## 底层逻辑说明

- **WiFi**: 通过 `wifi_device.h` SDK 的 STA 模式连接外部 AP
- **MQTT**: 通过华为 IoT SDK（`oc_mqtt_al.h`、`oc_mqtt_profile.h`）与平台通信
  - 属性上报: 5个 KV 对（温度/湿度/光照/灯状态/电机状态）
  - 命令下发: JSON 解析 `command_name` → `paras.xxx` 控制特定设备
  - 安全: `EN_DTLS_AL_SECURITY_TYPE_NONE`（未启用 DTLS 加密）
- **线程同步**: 使用 `queue_t`（CMSIS-RTOS 消息队列）实现传感器线程 → 云端线程的数据传递，容量 10，队列元素为指针
- **NFC 与传感器灯光控制互斥**: `g_nfc_light_countdown` 全局变量，传感器线程检测到倒计时 > 0 时跳过自动灯光控制

## 使用方式

```c
// main_entry 由 APP_FEATURE_INIT 宏自动注册，无需手动调用 main()

// 修改 WiFi 和 IoT 平台参数（硬编码宏定义）：
#define CONFIG_WIFI_SSID          "your_wifi_ssid"
#define CONFIG_WIFI_PWD           "your_wifi_password"
#define CONFIG_APP_SERVERIP       "your_iot_platform_ip"
#define CONFIG_APP_SERVERPORT     "1883"
#define CONFIG_APP_DEVICEID       "your_device_id"
#define CONFIG_APP_DEVICEPWD      "your_device_password"
```
