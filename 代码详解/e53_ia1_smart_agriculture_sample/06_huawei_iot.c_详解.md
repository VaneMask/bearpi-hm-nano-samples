# huawei_iot.c 详解

## 文件作用（模块职责）

华为云 IoT 协议栈初始化。是一个极简的封装层，按顺序调用华为 IoT SDK 的三层初始化函数。

## 在工程中的位置/作用链路

```
iot_cloud_task_entry → huawei_iot_init() → dtls_al_init() → mqtt_al_init() → oc_mqtt_init()
                                              ↓               ↓               ↓
                                         安全传输层     MQTT 消息层    OC设备接入层
```

---

## 函数级分析

### 1. `huawei_iot_init(void)`

**函数作用**: 按依赖顺序初始化华为云 IoT 协议栈。

**输入参数**: 无

**输出/返回值**: void

**内部实现逻辑**:
1. `dtls_al_init()` — 初始化 DTLS 抽象层（Datagram Transport Layer Security）。虽然本工程连接时配置了 `security.type = EN_DTLS_AL_SECURITY_TYPE_NONE`（不使用加密），但 SDK 仍然需要初始化此层
2. `mqtt_al_init()` — 初始化 MQTT 抽象层（Message Queue Telemetry Transport）。管理 MQTT 连接、订阅、发布的基础能力
3. `oc_mqtt_init()` — 初始化 OceanConnect MQTT 层。华为 IoT 平台专有 Profile 和编解码

**调用关系**:
- 被调用者: `iot_cloud_task_entry` (iot_cloud_sample.c)
- 调用者:
  - `dtls_al_init()` — 来自 `dtls_al.h`（华为 IoT SDK）
  - `mqtt_al_init()` — 来自 `mqtt_al.h`（华为 IoT SDK）
  - `oc_mqtt_init()` — 来自 `oc_mqtt_al.h`（华为 IoT SDK）

---

## 底层逻辑说明

华为 IoT 平台接入协议栈的分层架构：

| 层次 | 头文件 | 职责 |
|------|--------|------|
| DTLS 抽象层 | `dtls_al.h` | TLS/DTLS 安全握手与加密传输（本项目跳过加密） |
| MQTT 抽象层 | `mqtt_al.h` | MQTT CONNECT/PUBLISH/SUBSCRIBE 协议实现 |
| OC MQTT 层 | `oc_mqtt_al.h` | 华为 OceanConnect 设备接入 Profile（设备注册、属性上报、命令下发） |

初始化必须严格按此顺序：DTLS → MQTT → OC。

## 使用方式

```c
// 在 MQTT 连接之前调用，仅需一次
huawei_iot_init();
// 之后才能调用 oc_mqtt_profile_connect(...)
```
