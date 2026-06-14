# nfcForum.c 详解

## 文件作用（模块职责）

NFC Forum NDEF 记录组装实现。负责构建 NDEF Record 的二进制帧格式（Header + typeLength + payloadLength + typeCode + RTD payload），以及设置 MB/ME 标志位。

## 在工程中的位置/作用链路

```
ndef.c → firstRecord / addRecord
  → composeRtdText / composeRtdUri (本文件)
  → composeNDEFMBME (本文件)
  → rtdHeader (本文件, static)
```

---

## 函数级分析

### 1. `rtdHeader(uint8_t type, NDEFRecordStr *ndefRecord, uint8_t *I2CMsg)` [static]

**函数作用**: 构建 NDEF Record 的前4字节帧头（Header + typeLength + payloadLength + typeCode）。

**输入参数**:
- `type`: RTD 类型字符（'T'=Text, 'U'=URI）
- `ndefRecord`: 记录结构体（输入/输出）
- `I2CMsg`: 输出缓冲区指针

**内部实现逻辑**:
1. `ndefRecord->header |= 1` — 设置 TNF 低3位为 0x01（NFC Forum Well-Known Type）
2. `ndefRecord->header |= BIT_SR` — 设置 SR=1（Short Record，payloadLength 仅1字节）
3. `I2CMsg[0] = ndefRecord->header` — 第1字节：标志位
4. `ndefRecord->typeLength = 1` — 类型长度固定为1
5. `I2CMsg[1] = ndefRecord->typeLength` — 第2字节：类型长度 = 1
6. `ndefRecord->type.typeCode = type` — 设置类型码
7. `I2CMsg[3] = ndefRecord->type.typeCode` — 第4字节：类型码（'T' 或 'U'）
   - 注意 `I2CMsg[2]` 留给调用者填充 payloadLength

**帧布局（I2CMsg 前4字节）**:
```
[0] = Record Header (MB|ME|CF|SR=1|IL=0|TNF=0x01)
[1] = typeLength = 1
[2] = payloadLength ← 由调用者填充
[3] = typeCode = 'T' 或 'U'
```

---

### 2. `composeRtdText(const NDEFDataStr *ndef, NDEFRecordStr *ndefRecord, uint8_t *I2CMsg)`

**函数作用**: 组装一条 Text RTD 记录的二进制数据。

**输入参数**:
- `ndef`: NDEF 数据源（含 payload 指针和长度）
- `ndefRecord`: 输出参数，记录结构体
- `I2CMsg`: 输出缓冲区

**输出/返回值**: `uint8_t` — 帧头占用的字节数（固定返回 3 + 3 + 1 = 7）

**内部实现逻辑**:
1. 调用 `rtdHeader(RTD_TEXT, ndefRecord, I2CMsg)` 填前4字节帧头
2. 调用 `addRtdText(&ndefRecord->type.typePayload.text)` 设置 Text 的 Status=0x02, Language="en"（返回3）
3. 将 Text 类型特定的 3 字节拷贝到 `I2CMsg[4..6]`：
   - `[4]` = Status (0x02 = UTF-8, IANA 0x00)
   - `[5]` = 'e'
   - `[6]` = 'n'
4. 设置 `ndefRecord->payloadLength = ndef->rtdPayloadlength + 3`
5. `I2CMsg[2] = ndefRecord->payloadLength` — 回填 payloadLength
6. 返回 7（帧头4字节 + Text RTD 头3字节）

**Text NDEF Record 完整帧布局**:
```
[0] = Header (D1 = MB=1,ME=1,SR=1,TNF=0x01)
[1] = 0x01 (typeLength)
[2] = payloadLength
[3] = 'T' (typeCode)
[4] = 0x02 (Status: UTF-8, IANA code=0x00)
[5] = 'e'
[6] = 'n'
[7..N] = user text payload
```

---

### 3. `composeRtdUri(const NDEFDataStr *ndef, NDEFRecordStr *ndefRecord, uint8_t *I2CMsg)`

**函数作用**: 组装一条 URI RTD 记录的二进制数据。

**内部实现逻辑**: 与 `composeRtdText` 类似，差异在于：
1. 使用 `RTD_URI('U')` 作为类型码
2. URI RTD 头仅 1 字节（URI Type Identifier，如 `0x01`=http://www.）
3. `payloadLength = ndef->rtdPayloadlength + 1`（多1字节为 URI type 前缀）
4. 返回 5（帧头4字节 + URI RTD 头1字节）

**URI NDEF Record 完整帧布局**:
```
[0] = Header
[1] = 0x01 (typeLength)
[2] = payloadLength
[3] = 'U' (typeCode)
[4] = URI Type ID (e.g. 0x01 = http://www.)
[5..N] = URI payload (不含前缀，如 "bearpi.com")
```

---

### 4. `composeNDEFMBME(bool isFirstRecord, bool isLastRecord, NDEFRecordStr *ndefRecord)`

**函数作用**: 根据记录在消息中的位置，设置/清除 Header 的 MB 和 ME 标志位。

**输入参数**:
- `isFirstRecord`: true → 置 MB=1（该记录是 NDEF 消息首条）
- `isLastRecord`: true → 置 ME=1（该记录是 NDEF 消息末条）
- `ndefRecord`: 输入/输出，修改其 header 字段

**内部实现逻辑**:
1. 若 `isFirstRecord`：`header |= BIT_MB(0x80)`
   否则：`header &= ~MASK_MB(0x80)`（清除 MB 位）
2. 若 `isLastRecord`：`header |= BIT_ME(0x40)`
   否则：`header &= ~MASK_ME(0x40)`（清除 ME 位）

**MB/ME 组合含义**:
| MB | ME | 含义 |
|----|-----|------|
| 1 | 1 | 唯一记录（首条即末条） |
| 1 | 0 | 首条记录（后面还有） |
| 0 | 0 | 中间记录 |
| 0 | 1 | 末条记录 |

---

## 底层逻辑说明

本文件严格遵循 **NFC Forum NDEF Specification**。每条 NDEF Record 的二进制格式为：

```
Bit 7   6   5   4   3   2   1   0
[MB] [ME] [CF] [SR] [IL] [TNF  ]
 ↓    ↓         ↓          ↓
首条 末条    短记录    类型名格式

SR=1 时：payloadLength 占 1 字节 (0~255)
IL=0 时：无 ID Length 和 ID 字段
TNF=0x01：NFC Forum Well-Known Type（Text/URI/Smart Poster 等）
```

Text RTD 在 payload 前额外附加3字节（Status + Language Code），URI RTD 附加1字节（URI Identifier Code）。这些额外字节也算在 payloadLength 内。
