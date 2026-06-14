# rtdText.h 详解

## 文件作用（模块职责）

NFC Forum Text RTD 类型的结构体定义和函数声明。定义了 Text Record 的 Status/Language 头、用户数据体结构，以及 prepareText 和 addRtdText 两个函数。

## 在工程中的位置/作用链路

```
storeText (nfc.c) → prepareText (本文件) → 填充 NDEFDataStr
ndef.c → addRecord/firstRecord → composeRtdText → addRtdText (本文件) → 生成3字节头
```

---

## 宏定义

### Status Byte 位定义
| 宏 | 值 | 含义 |
|----|-----|------|
| `BIT_STATUS` / `MASK_STATUS` | `1<<7` / `0x80` | bit7: 0=UTF-8, 1=UTF-16 |
| `BIT_RFU` / `MASK_RFU` | `1<<6` / `0x40` | bit6: 保留 |
| `MASK_IANA` | `0x3F` | bit5~0: IANA 语言码长度（若不为0） |

---

## 结构体定义

### 1. `RtdTextUserPayload` — 用户文本数据

```c
typedef struct {
    char *body;            // 文本指针
    uint8_t bodyLength;   // 文本长度
} RtdTextUserPayload;
```

### 2. `RtdTextTypeStr` — Text RTD 完整数据

```c
typedef struct {
    uint8_t status;                     // Status 字节 (0x02 = UTF-8, IANA=0)
    uint8_t language[2];                // 语言代码 (如 "en")
    RtdTextUserPayload rtdPayload;      // 用户文本数据
} RtdTextTypeStr;
```

---

## 函数声明

### 1. `uint8_t addRtdText(RtdTextTypeStr *typeStr)`

**作用**: 设置 Text RTD 的默认 Status 和语言（UTF-8, 英文）。返回 RTD 头部占用的字节数（固定3）。

**参数**: `typeStr` — 输出参数，Status 设为 0x02，Language 设为 "en"

**返回值**: 固定返回 3

### 2. `void prepareText(NDEFDataStr *data, RecordPosEnu position, uint8_t *text)`

**作用**: 填充 NDEFDataStr 结构体，准备一条 Text 记录的数据。

**参数**:
- `data`: 输出参数，填充 ndefPosition / rtdType / rtdPayload / rtdPayloadlength
- `position`: 记录位置（首/中/末）
- `text`: 文本内容字符串

**内部逻辑**: 设置 `rtdType = RTD_TEXT('T')`，`rtdPayload = text`，`rtdPayloadlength = strlen(text)`
