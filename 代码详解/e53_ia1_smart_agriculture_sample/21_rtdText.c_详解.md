# rtdText.c 详解

## 文件作用（模块职责）

Text RTD 类型的具体实现。提供默认 Text RTD 头设置和 NDEFDataStr 填充。

## 函数级分析

### 1. `addRtdText(RtdTextTypeStr *typeStr)`

**函数作用**: 设置 Text RTD 的默认参数：UTF-8 编码 + 英文。

**输入参数**:
- `typeStr`: 输出参数，指向 `RtdTextTypeStr`

**输出/返回值**: `uint8_t` — 固定返回 3（RTD 头部固定 3 字节）

**内部实现逻辑**:
1. `typeStr->status = 0x02` — bit7=0(UTF-8), bit6=0(保留), bit5~0=0x02(IANA 语言码长为2)
2. `typeStr->language[0] = 'e'` — 语言码 "en"
3. `typeStr->language[1] = 'n'`
4. 返回 3

**调用关系**:
- 被调用者: `composeRtdText` (nfcForum.c)

---

### 2. `prepareText(NDEFDataStr *data, RecordPosEnu position, uint8_t *text)`

**函数作用**: 填充一条 Text 记录的 NDEFDataStr 结构体。

**输入参数**:
- `data`: 输出参数，指向 `NDEFDataStr`
- `position`: 记录在 NDEF 消息中的位置
- `text`: 文本内容字符串

**内部实现逻辑**:
1. `data->ndefPosition = position`
2. `data->rtdType = RTD_TEXT('T')`
3. `data->rtdPayload = text`
4. `data->rtdPayloadlength = strlen((const char *)text)`

**调用关系**:
- 被调用者: `storeText` (nfc.c)

---

## 注意

- `specificRtdData` 字段在此函数中 **未被设置**（Text 类型不需要额外的 RTD 特定数据 — URI 需要 URI type identifier 作为 specificRtdData）
- 语言固定为英文 "en"，如需支持中文需要修改为 `language = "zh"` 并将 Status 编码改为 UTF-8（Status 需保持 0x02）
