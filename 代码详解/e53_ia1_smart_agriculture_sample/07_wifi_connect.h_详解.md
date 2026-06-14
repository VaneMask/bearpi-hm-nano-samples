# wifi_connect.h 详解

## 文件作用（模块职责）

WiFi 连接模块头文件，仅声明一个对外接口。

## 在工程中的位置/作用链路

```
iot_cloud_task_entry → WifiConnect(ssid, psk) → 连接指定 AP → DHCP 获取 IP
```

---

## 函数声明

### `int WifiConnect(const char *ssid, const char *psk)`

**作用**: 连接到指定的 2.4GHz WiFi 热点（STA 模式），并通过 DHCP 获取 IP 地址。

**参数**:
- `ssid`: WiFi 热点名称（字符串）
- `psk`: WiFi 热点密码（字符串，WPA/WPA2 PSK）

**返回值**: `int` — 0=成功, -1=失败（WiFi 初始化失败/未激活/内存不足/连接失败）

**注意**: 此函数是 **阻塞式** 的，内部会轮询等待扫描结果、等待连接成功、等待 DHCP 绑定完成，整个流程可能耗时数秒至数十秒。
