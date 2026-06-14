# huawei_iot.h 详解

## 文件作用（模块职责）

华为云 IoT 平台接入模块的头文件。定义了应用消息类型枚举、命令/上报/状态结构体、全局上下文结构体，以及协议栈初始化函数声明。

## 在工程中的位置/作用链路

```
iot_cloud_sample.c → huawei_iot.h (类型定义) → 组装 MQTT 消息
                   → huawei_iot_init()       → DTLS + MQTT + OC 初始化
```

---

## 类型定义

### 1. `en_msg_type_t` 枚举

```c
typedef enum {
    en_msg_cmd = 0,      // 云端下发的命令消息
    en_msg_report,       // 本地待上报的传感器数据消息
    en_msg_conn,         // 连接事件（预留,未使用）
    en_msg_disconn,      // 断开事件（预留,未使用）
} en_msg_type_t;
```

**作用**: 标记应用内部消息队列中消息的类型，消费端据此分发处理。

---

### 2. `cmd_t` 结构体

```c
typedef struct {
    char *request_id;    // MQTT 请求 ID（用于应答匹配）
    char *payload;       // JSON 格式的命令 payload
} cmd_t;
```

---

### 3. `report_t` 结构体

```c
typedef struct {
    int lum;             // 光照强度（取整）
    int temp;            // 温度（取整）
    int hum;             // 湿度（取整）
} report_t;
```

---

### 4. `app_msg_t` 结构体（消息队列元素）

```c
typedef struct {
    en_msg_type_t msg_type;
    union {
        cmd_t cmd;
        report_t report;
    } msg;
} app_msg_t;
```

**设计要点**: 使用 union 节省内存，同一消息只能是命令或上报数据之一。

---

### 5. `app_cb_t` 结构体（全局应用上下文）

```c
typedef struct {
    queue_t *app_msg;     // 消息队列句柄（CMSIS-RTOS）
    int connected;        // 华为云连接状态: 1=已连接, 0=未连接
    int led;              // 补光灯当前状态: 1=开, 0=关
    int motor;            // 电机当前状态: 1=开, 0=关
} app_cb_t;
```

**设计要点**: `g_app_cb` 是全局单例，多个线程（传感器/按键/云端）共享读写。

---

## 函数声明

### `void huawei_iot_init(void)`

**作用**: 初始化华为 IoT 协议栈的三层：DTLS（安全传输）→ MQTT（消息传输）→ OC（设备接入 Profile）。
