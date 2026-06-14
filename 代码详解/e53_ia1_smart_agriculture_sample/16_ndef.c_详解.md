# ndef.c 详解

## 文件作用（模块职责）

NDEF 记录组装与写入的核心实现。负责将一条 `NDEFDataStr` 描述的逻辑记录转换为符合 NFC Forum NDEF 规范的二进制格式，并通过 NT3H 驱动写入芯片（自动处理跨页分页）。

## 在工程中的位置/作用链路

```
NT3HwriteRecord(data)
  → addFunct[data->ndefPosition]:
       NDEFFirstPos → firstRecord()  (新建 NDEF 消息)
       NDEFMiddlePos / NDEFLastPos → addRecord()  (追加记录)
  → writeUserPayload()  (payload 分页写入 + NDEF_END_BYTE)
```

---

## 局部函数表

```c
// 函数指针表: 根据 RTD 类型选择 compose 函数
static composeRtdPtr composeRtd[] = {composeRtdText, composeRtdUri};
// RTD_TEXT → composeRtdText (nfcForum.c)
// RTD_URI  → composeRtdUri  (nfcForum.c)

// 函数指针表: 根据记录位置选择写入策略
static addFunct_T addFunct[] = {firstRecord, addRecord, addRecord};
// NDEFFirstPos  → firstRecord
// NDEFMiddlePos → addRecord
// NDEFLastPos   → addRecord
```

---

## 函数级分析

### 1. `firstRecord(UncompletePageStr *page, const NDEFDataStr *data, RecordPosEnu rtdPosition)`

**函数作用**: 在空标签上创建第一条 NDEF 记录（创建 NDEF Header + 第一个 Record Header + RTD 头+pPayload）。

**输入参数**:
- `page`: 输出参数，记录写入后当前页和已用字节数
- `data`: NDEF 数据描述
- `rtdPosition`: 必须是 `NDEFFirstPos`

**输出/返回值**: `int16_t` — 有效载荷指针位置（从页起始偏移），-1 = RTD 类型不支持

**内部实现逻辑**:
1. 根据 `data->rtdType` 选择 compose 函数索引（RTD_TEXT=0, RTD_URI=1）
2. 清零 `record` 和 `nfcPageBuffer`
3. 设置 `header.startByte = NDEF_START_BYTE(0x03)`
4. 调用 `composeNDEFMBME(true, true, &record)` — 该记录既是首条也是末条（MB=1, ME=1）
5. 调用 `composeRtd[typeFunct](data, &record, &nfcPageBuffer[sizeof(NDEFHeaderStr)])` 在 Header 之后组装 RTD record 字节
6. 设置 `header.payloadLength`
7. 将 header 拷贝到 `nfcPageBuffer` 开头
8. 返回 `sizeof(NDEFHeaderStr) + recordLength`（数据 payload 的起始偏移）

**数据布局（nfcPageBuffer 输出）**:
```
[0]    = NDEF_START_BYTE (0x03)
[1]    = payloadLength (NDEF 消息总长)
[2..N] = NDEFRecordStr header + typeLength + payloadLength + typeCode + RTD specific data
```

---

### 2. `addRecord(UncompletePageStr *pageToUse, const NDEFDataStr *data, RecordPosEnu rtdPosition)`

**函数作用**: 在已有 NDEF 消息后追加一条新记录。负责更新第一条记录的 Header（修改 MB/ME 位和总长度），并在末尾页追加新记录。

**输入参数**:
- `pageToUse`: 输入/输出参数，指示当前末尾页和已用字节数
- `data`: 新记录的数据描述
- `rtdPosition`: `NDEFMiddlePos` 或 `NDEFLastPos`

**内部实现逻辑**:
1. 读取当前 NDEF 头：`NT3HReadHeaderNfc(&newRecordPtr, &mbMe)`
2. 获取第一条记录的 header，修改 MB/ME：
   - MB 保持为 1（首条）
   - ME 设为 0（不再是末条），`composeNDEFMBME(true, false, &record)`
3. 组装新记录：调用 `composeRtd[typeFunct]` 生成新 record 的二进制数据到 `tmpBuffer`
4. 根据 `rtdPosition` 设置新记录的 MB/ME：
   - Middle: `composeNDEFMBME(false, false, &record)` (MB=0, ME=0)
   - Last: `composeNDEFMBME(false, true, &record)` (MB=0, ME=1)
5. 更新总 payloadLength: `header.payloadLength += data->rtdPayloadlength + recordLength`
6. 写回头部: `NT3HWriteHeaderNfc((newRecordPtr+header.payloadLength), mbMe)`
7. **跨页处理**: 读取 `pageToUse->page` 页 → 若当前页剩余空间足够，直接追加到 `nfcPageBuffer`
   → 若空间不足，先填满当前页并 `NT3HWriteUserData` 写入，再递增 page，余下数据存 `nfcPageBuffer`
8. 返回 `pageToUse->usedBytes`

---

### 3. `writeUserPayload(int16_t payloadPtr, const NDEFDataStr *data, UncompletePageStr *addPage)` [static]

**函数作用**: 将用户 payload（文本或 URI 字符串）写入 NFC 标签，处理跨页分割和 NDEF_END_BYTE 放置。

**输入参数**:
- `payloadPtr`: payload 在当前页中的起始偏移
- `data`: NDEF 数据描述（含 rtdPayload 指针和长度）
- `addPage`: 输入/输出，当前写入页和已用字节数

**内部实现逻辑**:
1. 计算当前页还能写入多少字节 `copyByte = min(NFC_PAGE_SIZE - payloadPtr, rtdPayloadlength)`
2. 将 `copyByte` 字节从 `data->rtdPayload` 拷贝到 `nfcPageBuffer[payloadPtr]`
3. 若一页内可写完：在末尾加 `NDEF_END_BYTE(0xFE)`，设置 `endRecord = true`
4. `NT3HWriteUserData(addPage->page, nfcPageBuffer)` 写入当前页
5. 若未写完：循环处理剩余数据页
   - 若仅剩 NDEF_END_BYTE：新页[0]=0xFE，写入并结束
   - 若剩余数据 < 页大小：拷贝剩余数据并在末尾加 0xFE
   - 否则：拷贝满一页（NFC_PAGE_SIZE 字节），递增 `addedPayload`
   - 每页调用 `NT3HWriteUserData` 写入
6. 失败则设置 `errNo = NT3HERROR_WRITE_NDEF_TEXT`

---

### 4. `NT3HwriteRecord(const NDEFDataStr *data)` [全局]

**函数作用**: NDEF 记录写入的 **顶层入口函数**。根据记录位置分发到 firstRecord 或 addRecord，然后调用 writeUserPayload 完成写入。

**输入参数**:
- `data`: 完整的 NDEF 数据描述

**内部实现逻辑**:
1. 若不是首条记录，先读 NDEF 头计算 `addPage.page`（最后一个已用页的页号）和 `addPage.usedBytes`（该页已用字节数减去 NDEF_END_BYTE 占的那1字节）
2. 调用 `addFunct[data->ndefPosition](&addPage, data, data->ndefPosition)` 执行记录写入
3. 若返回 -1（RTD 类型不支持），设置错误返回 false
4. 调用 `writeUserPayload(payloadPtr, data, &addPage)` 写入用户 payload
5. 返回写入结果

**调用关系**:
- 被调用者: `storeText` / `storeUrihttp` (nfc.c)
- 调用者: `firstRecord` / `addRecord` / `writeUserPayload`（本文件）、`NT3HReadHeaderNfc` / `NT3HReadUserData` / `NT3HWriteUserData` / `NT3HWriteHeaderNfc`（NT3H.c）、`composeNDEFMBME` / `composeRtdText` / `composeRtdUri`（nfcForum.c）

---

## 底层逻辑说明

### NDEF 消息写入的数据布局演变

**空标签状态**（NT3HEraseAllTag 后）:
```
Page 0x01: [0x03] [0x03] [0xD0] [0x00] [0x00] [0xFE] [...zero...]
           START   len=3  ERASED   PL=0   PL=0    END
```

**写入第一条 Text Record "hello" 后**:
```
Page 0x01: [0x03] [0x08] [0xD1] [0x01] [0x08] ['T'] [0x02] ['e'] ['n'] ['h'] ['e'] ['l'] ['l'] ['o'] [0xFE] [0x00]
           START  PL=8   MB+ME+ TNF=WRD  TL=1  PL=8  TEXT   sta   en   h    e    l    l    o    END
```

### 跨页写入逻辑
- NT3H 每页 16 字节，写操作以页为单位
- 当一条记录超出当前页剩余空间时，先填满当前页写入，再开新页继续写
- NDEF_END_BYTE 始终放在所有记录数据之后（有足够空间时放末尾；空间刚够单独一页时放新页首字节）
