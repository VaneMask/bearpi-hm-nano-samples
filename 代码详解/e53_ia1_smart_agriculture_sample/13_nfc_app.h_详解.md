# nfc_app.h 详解

## 文件作用（模块职责）

NFC 应用层头文件。声明两个应用级函数：从 NFC 标签读取 WiFi 配网和设备注册信息、从 NFC 标签读取灯光控制命令。

## 在工程中的位置/作用链路

```
nfc_light_task_entry (iot_cloud_sample.c) → nfc_get_light_cmd() → 返回 1/0/-1
(原 NFC 配网线程)                          → nfc_get_devived_data() → 填充全局变量
```

## 函数声明

### 1. `uint8_t nfc_get_devived_data(void)`

**作用**: 从 NFC 标签读取 JSON 格式的 WiFi 配网和设备注册信息（ssid/pwd/device_id/secret），填充到全局变量 `wifissid[50]` / `wifipwd[50]` / `deviceid[50]` / `devicepwd[50]`。

**返回值**: 0=成功, -1=JSON解析失败

---

### 2. `int nfc_get_light_cmd(void)`

**作用**: 每秒轮询 NFC 标签，检测是否有新的灯光控制命令。支持去重（同一命令不重复返回）。

**返回值**: 1=开灯, 0=关灯, -1=无效/无新命令
