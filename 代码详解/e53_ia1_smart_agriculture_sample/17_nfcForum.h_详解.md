# nfcForum.h 详解

## 文件作用（模块职责）

NFC Forum 标准 NDEF 帧格式定义。定义了 NDEF 消息头和记录头的结构体、标志位掩码（MB/ME/CF/SR/IL/TNF）、起始/结束字节常量，以及 NDEF Record 组装函数声明。

## 在工程中的位置/作用链路

```
ndef.c → composeNDEFMBME() / composeRtdText() / composeRtdUri() ← 本文件声明
           ↓ 使用
       NDEFHeaderStr / NDEFRecordStr / BIT_MB / BIT_ME / NDEF_START_BYTE / NDEF_END_BYTE
```

---

## 宏定义

### NDEF 消息定界符
| 宏 | 值 | 含义 |
|----|-----|------|
| `NDEF_START_BYTE` | `0x03` | NDEF 消息开始标记（TNF=0x00, MB=1 实际上就是 0x03） |
| `NDEF_END_BYTE` | `0xFE` | NDEF 消息结束标记（TNF=0x06） |
| `NTAG_ERASED` | `0xD0` | NTAG 擦除后 Header 的默认值 |

### NDEF Record Header 标志位（1字节）
| 宏 | 值 (bit) | 含义 |
|----|----------|------|
| `BIT_MB` / `MASK_MB` | `1<<7` / `0x80` | Message Begin — 该记录是 NDEF 消息的第一条 |
| `BIT_ME` / `MASK_ME` | `1<<6` / `0x40` | Message End — 该记录是 NDEF 消息的最后一条 |
| `BIT_CF` / `MASK_CF` | `1<<5` / `0x20` | Chunk Flag — 记录被分块（本项目不使用） |
| `BIT_SR` / `MASK_SR` | `1<<4` / `0x10` | Short Record — 使用短记录格式（payloadLength 仅1字节） |
| `BIT_IL` / `MASK_IL` | `1<<3` / `0x08` | ID Length — 记录有 ID 字段（本项目不使用） |
| `BIT_TNF` / `MASK_TNF` | `1<<0` / `0x07` | Type Name Format — 低3位表示 RTD 类型类别 |

---

## 结构体定义

### 1. `NDEFHeaderStr` — NDEF 消息头（2字节）

```c
typedef struct {
    uint8_t startByte;      // 应始终为 0x03 (NDEF_START_BYTE)
    uint8_t payloadLength;  // NDEF 消息中所有记录的总 payload 长度（不含 NDEF_END_BYTE）
} NDEFHeaderStr;
```

### 2. `NDEFRecordStr` — NDEF 记录头 + 类型信息

```c
typedef struct {
    uint8_t header;           // 标志位字节 (MB|ME|CF|SR|IL|TNF)
    uint8_t typeLength;       // 类型长度（Text/URI 均为 1）
    uint8_t payloadLength;   // 该记录的 payload 长度
    RTDTypeStr type;          // 联合体，包含 typeCode 和 typePayload
} NDEFRecordStr;
```

---

## 函数声明

| 函数 | 作用 |
|------|------|
| `composeRtdText(const NDEFDataStr *, NDEFRecordStr *, uint8_t *I2CMsg)` | 将 Text RTD 数据序列化到 I2C 发送缓冲区 |
| `composeRtdUri(const NDEFDataStr *, NDEFRecordStr *, uint8_t *I2CMsg)` | 将 URI RTD 数据序列化到 I2C 发送缓冲区 |
| `composeNDEFMBME(bool isFirst, bool isLast, NDEFRecordStr *)` | 设置记录 Header 的 MB/ME 标志位 |
