# wifi_connect.c 详解

## 文件作用（模块职责）

WiFi STA 模式连接完整实现。负责 WiFi 事件注册、AP 扫描、连接指定热点、以及 DHCP 获取 IP 地址。

## 在工程中的位置/作用链路

```
iot_cloud_task_entry → WifiConnect(ssid, psk)
  → WiFiInit() → EnableWifi() → Scan() → WaitSacnResult() →
  GetScanInfoList() → 匹配 SSID → ConnectTo() → WaitConnectResult() →
  dhcp_start() → 等待 DHCP 绑定 → 打印 IP
```

---

## 全局变量

| 变量 | 类型 | 作用 |
|------|------|------|
| `g_staScanSuccess` | `static int` | 扫描成功标志（回调中置1） |
| `g_ConnectSuccess` | `static int` | 连接成功标志（回调中置1） |
| `ssid_count` | `static int` | 扫描到的热点数量 |
| `g_wifiEventHandler` | `WifiEvent` | WiFi 事件处理函数集合 |

---

## 函数级分析

### 1. `WifiConnect(const char *ssid, const char *psk)`

**函数作用**: WiFi 连接主函数。完整执行 初始化→扫描→连接→DHCP 全流程。

**输入参数**:
- `ssid`: 目标 WiFi 热点名称
- `psk`: 密码

**输出/返回值**: `int` — 0=成功, -1=失败

**内部实现逻辑**:
1. `osDelay(200)` 延时 200ms
2. **初始化**: 调用 `WiFiInit()` 注册事件回调
3. **使能 WiFi**: `EnableWifi()` + `IsWifiActive()` 检查
4. **分配内存**: `malloc(WIFI_SCAN_HOTSPOT_LIMIT * sizeof(WifiScanInfo))`
5. **扫描循环**: 对扫描结果做 `do{ Scan() → WaitSacnResult() → GetScanInfoList() } while(g_staScanSuccess != 1)`，保证至少扫描成功一次
6. **打印扫描列表**: 遍历打印所有扫描到的 SSID 和 RSSI
7. **匹配连接**: 遍历扫描结果 → `strcmp` 匹配目标 SSID → `AddDeviceConfig` + `ConnectTo` + `WaitConnectResult`
8. **DHCP 启动**: 通过 `netifapi_netif_find("wlan0")` 找到网络接口 → `dhcp_start`
9. **等待 DHCP**: 轮询 `dhcp_is_bound` → 成功后打印 IP 信息
10. 返回 0

**调用关系**:
- 被调用者: `iot_cloud_task_entry` (iot_cloud_sample.c)
- 调用者: 本文件中所有 static 函数 + `EnableWifi`/`IsWifiActive`/`Scan`/`GetScanInfoList`/`AddDeviceConfig`/`ConnectTo`（wifi_device.h）+ LwIP DHCP API

---

### 2. `WiFiInit(void)` [static]

**函数作用**: 注册 WiFi 事件回调函数集。

**内部实现逻辑**:
1. 填充 `g_wifiEventHandler` 结构体的 5 个回调指针
2. 调用 `RegisterWifiEvent(&g_wifiEventHandler)` 注册

**回调映射**:
| 回调字段 | 函数 | 触发条件 |
|----------|------|----------|
| `OnWifiScanStateChanged` | `OnWifiScanStateChangedHandler` | 扫描完成 |
| `OnWifiConnectionChanged` | `OnWifiConnectionChangedHandler` | 连接状态变化 |
| `OnHotspotStaJoin` | `OnHotspotStaJoinHandler` | STA 加入 AP（AP模式） |
| `OnHotspotStaLeave` | `OnHotspotStaLeaveHandler` | STA 离开 AP（AP模式） |
| `OnHotspotStateChanged` | `OnHotspotStateChangedHandler` | 热点状态变化（AP模式） |

---

### 3. `OnWifiScanStateChangedHandler(int state, int size)` [static]

**函数作用**: WiFi 扫描完成的回调。记录扫描到的热点数量并置成功标志。

**输入参数**:
- `state`: 扫描状态码
- `size`: 扫描到的热点数量

**内部实现逻辑**: 若 `size > 0`，更新 `ssid_count = size`，`g_staScanSuccess = 1`

---

### 4. `OnWifiConnectionChangedHandler(int state, WifiLinkedInfo *info)` [static]

**函数作用**: WiFi 连接状态变化的回调。

**内部实现逻辑**: 若 `state == WIFI_STATE_AVALIABLE`，置 `g_ConnectSuccess = 1`；否则置 0

---

### 5. `OnHotspotStaJoinHandler` / `OnHotspotStaLeaveHandler` / `OnHotspotStateChangedHandler` [static]

**函数作用**: AP 模式相关的回调，本工程使用 STA 模式，这些回调仅做日志打印（占位）。

---

### 6. `WaitSacnResult(void)` [static]

**函数作用**: 轮询等待 WiFi 扫描完成，超时 15 秒。

**内部实现逻辑**: `for(scanTimeout=15; scanTimeout>0; scanTimeout--)` → `sleep(1)` → 检查 `g_staScanSuccess` → 超时打印日志

---

### 7. `WaitConnectResult(void)` [static]

**函数作用**: 轮询等待 WiFi 连接完成，超时 15 秒。

**返回值**: 1=连接成功, 0=超时失败

---

## 底层逻辑说明

- **WiFi 硬件**: Hi3861 内置 2.4GHz WiFi 收发器，通过 `wifi_device.h` SDK 操作
- **驱动架构**: `RegisterWifiEvent` 注册回调 → SDK 内部状态机 → 回调通知应用层
- **LwIP 集成**: 连接成功后通过 LwIP 协议栈启动 DHCP（`dhcp_start`），获取 IP/子网掩码/网关/DNS
- **安全模式**: `WIFI_SEC_TYPE_PSK`（WPA/WPA2 个人模式）
- **连接流程状态机**:
  ```
  WiFiInit → EnableWifi → Scan → [回调:OnWifiScanStateChanged]
  → GetScanInfoList → AddDeviceConfig → ConnectTo
  → [回调:OnWifiConnectionChanged] → dhcp_start → dhcp_is_bound
  ```

## 使用方式

```c
// 阻塞式连接，返回时已获取 IP
int ret = WifiConnect("MyWiFi", "password123");
if (ret == 0) {
    printf("WiFi Connected and IP obtained\n");
} else {
    printf("WiFi connection failed\n");
}
```
