# nfc_app.c 详解

## 文件作用（模块职责）

NFC 应用层核心实现。负责从 NT3H 标签的用户数据区读取 JSON 格式的配置信息（WiFi 配网、设备注册）和灯光控制命令，进行 JSON 解析并返回结果。

## 在工程中的位置/作用链路

```
nfc_get_devived_data() → NT3H1101_Read_Userpages(15, ...) → 解析 JSON → 填充全局变量 product/ssid/pwd/deviceid/devicepwd
nfc_get_light_cmd()   → NT3H1101_Read_Userpages(15, ...) → 解析 JSON → return 1(开)/0(关)/-1(无效)
```

---

## 全局变量

```c
char product[50], wifissid[50], wifipwd[50], deviceid[50], devicepwd[50];
```

**作用**: 存储从 NFC 标签读取的配网和设备注册信息（NFC 一键配网功能）。

---

## 函数级分析

### 1. `nfc_str_equal(const char *left, const char *right)` [static]

**函数作用**: 忽略大小写的字符串比较。

**输入参数**:
- `left`, `right`: 两个待比较的字符串

**输出/返回值**: `int` — 1=相等(忽略大小写), 0=不等或任意为NULL

**内部实现逻辑**:
1. 检查两个指针是否非 NULL
2. 逐字符比较：将大写字母(A-Z)转为小写(a-z)（`l = l - 'A' + 'a'`）
3. 任一字符不匹配返回 0
4. 若同时到达 '\0'，返回 1

---

### 2. `parse_light_cmd(cJSON *json)` [static]

**函数作用**: 从 JSON 对象中解析灯光控制命令，支持多种 key 名和多种 value 格式。

**输入参数**:
- `json`: 已解析的 cJSON 根对象

**输出/返回值**: `int` — 1=开灯, 0=关灯, -1=无效命令

**内部实现逻辑**:
1. 依次查找 JSON key: `"cmd"` → `"nfc_cmd"` → `"Light"` → `"light"`
2. 若找到有效 key 且值为字符串，调用 `nfc_str_equal` 匹配：
   - 开灯匹配: `"ON"` / `"light_on"` / `"open_light"` → 返回 1
   - 关灯匹配: `"OFF"` / `"light_off"` / `"close_light"` → 返回 0
3. 都不匹配则返回 -1

**设计考量**: 支持多种 key 名和 value 格式，提高了 NFC 标签编程的兼容性（用户用不同 app 写入时不会因字段名差异而失败）。

---

### 3. `nfc_get_devived_data(void)`

**函数作用**: 从 NFC 标签读取 WiFi 配网和设备注册用的 JSON 配置。

**输入参数**: 无

**输出/返回值**: `uint8_t` — 0=成功, -1=JSON 解析失败

**内部实现逻辑**:
1. 申请 `memary_buf[16*15]` = 240 字节缓冲区
2. 调用 `NT3H1101_Read_Userpages(15, memary_buf)` 读取前 15 页用户数据（240 字节）
3. 从 `memary_buf[4]` 读取 `payload_len`（NDEF Record payload 长度）
4. `json_len = payload_len - 3`（减去 Text Record 的 3 字节头部：Status + Language[2]）
5. 从 `memary_buf[9]` 开始拷贝 `json_len` 字节到 `jsonbuf`（前 9 字节为 NDEF Header + Record Header）
6. `sprintf(jsonbuf_string, "%s", jsonbuf)` 转为 C 字符串
7. `cJSON_Parse(jsonbuf_string)` 解析 JSON
8. 依次提取 5 个字段: `product`, `device_id`, `secret`, `ssid`, `pwd` → 拷贝到对应全局数组
9. `cJSON_Delete(json)` + `free(json)` 释放内存

**数据布局（NDEF Text Record 中的 JSON）**:
```
memary_buf:
[0]=NDEF_START_BYTE(0x03)
[1]=总记录长度
[2]=NDEF Record Header
[3]=typeLength (1)
[4]=payloadLength ← JSON 总长度 + 3
[5]=typeCode ('T')
[6]=Text Status (0x02)
[7]='e' (language code)
[8]='n' (language code)
[9..] = JSON 数据 ← cJSON 从这里开始解析
```

**JSON 格式示例**:
```json
{
    "product": "smart_agriculture",
    "device_id": "xxx_hzlhzl",
    "secret": "HZLhzl520",
    "ssid": "i11",
    "pwd": "qqqqqqqq"
}
```

**调用关系**:
- 调用者: `NT3H1101_Read_Userpages` → `cJSON_Parse` / `cJSON_GetObjectItem` / `cJSON_GetStringValue` / `cJSON_Delete`
- 注意: 代码中 `free(json)` 是多余的（cJSON_Delete 已释放），且 `cJSON_GetErrorPtr()` 可能在 `json==NULL` 时崩溃

---

### 4. `nfc_get_light_cmd(void)`

**函数作用**: 轮询 NFC 标签获取灯光控制命令（每秒被 `nfc_light_task_entry` 调用一次）。内置去重逻辑：同一命令值不重复返回。

**输入参数**: 无

**输出/返回值**: `int` — 1=开灯, 0=关灯, -1=无效命令或未变化

**内部实现逻辑**:
1. 静态变量 `last_cmd = -1` 记录上次返回的命令值
2. 调用 `NT3H1101_Read_Userpages(15, memary_buf)` 读取数据
3. 验证 `payload_len`：若 `<= 3` 或 `> 240` 则 reset last_cmd 返回 -1
4. 从 `memary_buf[9]` 开始提取 `json_len` 字节
5. `cJSON_Parse` 解析 JSON
6. 调用 `parse_light_cmd(json)` 解析命令
7. **去重逻辑**: 若 `cmd == last_cmd` 返回 -1（相同命令不重复触发）
8. 更新 `last_cmd = cmd` 并返回

**调用关系**:
- 被调用者: `nfc_light_task_entry` (iot_cloud_sample.c) → 每秒调用一次
- 调用者: `NT3H1101_Read_Userpages` + `cJSON_Parse` + `parse_light_cmd`

---

## 底层逻辑说明

### NFC 数据写入/读取模型
```
外部设备（手机/读卡器）通过 RF 写入 NDEF Text Record
    ↓ (NT3H 芯片内部 EEPROM 存储)
Hi3861 通过 I2C 读取用户数据区
    ↓ NT3H1101_Read_Userpages (批量读15页 = 240字节)
解析 NDEF Record 结构 → 提取 JSON payload
    ↓ cJSON 解析
应用层获得 key-value 配置/命令
```

### 去重机制
`nfc_get_light_cmd` 使用静态变量 `last_cmd` 记录上次成功读取的命令值。若 NFC 标签上命令未变化（手机没有写入新命令），连续两次读到的 cmd 相同，第二次及后续返回 -1，避免重复触发开关灯。
