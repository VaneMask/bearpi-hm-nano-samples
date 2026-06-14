# rtdUri.c 详解

## 文件作用（模块职责）

URI RTD 类型的具体实现。提供 URI 类型标识符设置和 NDEFDataStr 填充。

## 全局变量

```c
RTDUriTypeStr uri;  // 文件级全局变量，存储 URI 类型信息
```

**注意**: 此变量为文件级全局，每次调用 `prepareUrihttp` 都会修改它，因此不是线程安全的。

---

## 函数级分析

### 1. `addRtdUriRecord(const NDEFDataStr *ndef, RTDUriTypeStr *uriType)`

**函数作用**: 从 NDEFDataStr 的 `specificRtdData` 中提取 URI 类型标识符，设置到 `uriType->type`。

**输入参数**:
- `ndef`: NDEF 数据描述（其 `specificRtdData` 必须指向一个 `RTDUriTypeStr`）
- `uriType`: 输出参数，type 被设置为对应 URI 类型

**输出/返回值**: `uint8_t` — 固定返回 1（URI RTD 头部仅1字节 = URI Type Identifier）

**内部实现逻辑**:
1. `uriType->type = ((RTDUriTypeStr*) ndef->specificRtdData)->type` — 强制转型 specificRtdData 为 RTDUriTypeStr 指针，取 type 值（如 `httpWWW = 0x01`）
2. 返回 1

**调用关系**:
- 被调用者: `composeRtdUri` (nfcForum.c)

---

### 2. `prepareUrihttp(NDEFDataStr *data, RecordPosEnu position, uint8_t *text)`

**函数作用**: 填充一条 HTTP URI 记录的 NDEFDataStr。

**输入参数**:
- `data`: 输出参数，NDEFDataStr 指针
- `position`: 记录位置
- `text`: URI 内容（不含前缀，如 "bearpi.com"）

**内部实现逻辑**:
1. `data->ndefPosition = position`
2. `data->rtdType = RTD_URI('U')`
3. `data->rtdPayload = text`
4. `data->rtdPayloadlength = strlen((const char *)text)`
5. 设置文件全局变量 `uri.type = httpWWW`（0x01，前缀 http://www.）
6. `data->specificRtdData = &uri` — 指向文件全局 uri 变量

**调用关系**:
- 被调用者: `storeUrihttp` (nfc.c)

**最终效果**: 写入 "bearpi.com" → 手机 NFC 读取后将打开 "http://www.bearpi.com"

**注意**: `specificRtdData` 指向的是一个 **static 全局变量** `uri`。在多线程环境中存在数据竞争风险（不过 NFC 写入通常在单线程中使用）。
