# nfc.c 详解

## 文件作用（模块职责）

NFC 写入封装层。提供 `storeUrihttp` 和 `storeText` 两个顶层函数，桥接 NDEF 数据准备和底层 NT3H 写入。

## 在工程中的位置/作用链路

```
应用层
  ↓ storeText / storeUrihttp (本文件)
  ↓ prepareText / prepareUrihttp (rtdText.c / rtdUri.c) → 填充 NDEFDataStr
  ↓ NT3HwriteRecord (ndef.c) → 组装 NDEF Record + 分页写入 NT3H
```

---

## 函数级分析

### 1. `storeUrihttp(RecordPosEnu position, uint8_t *http)`

**函数作用**: 在 NFC 标签的指定位置写入一条 URI 记录（HTTP 前缀）。

**输入参数**:
- `position`: 记录在 NDEF 消息中的位置（首/中/末）
- `http`: URI 地址字符串（不含 http://www. 前缀，该前缀由 RTD URI 类型自动添加）

**输出/返回值**: `bool` — true=写入成功, false=写入失败

**内部实现逻辑**:
1. 声明 `NDEFDataStr data`
2. 调用 `prepareUrihttp(&data, position, http)` 填充 data 结构体（设置 rtdType=RTD_URI、位置、payload 指针和长度、specificRtdData 指向 URI 类型信息）
3. 调用 `NT3HwriteRecord(&data)` 执行实际写入
4. 返回写入结果

**调用关系**:
- 被调用者: 应用层（写卡操作）
- 调用者: `prepareUrihttp` (rtdUri.c) → `NT3HwriteRecord` (ndef.c)

---

### 2. `storeText(RecordPosEnu position, uint8_t *text)`

**函数作用**: 在 NFC 标签的指定位置写入一条 Text 记录（英文）。

**输入参数**:
- `position`: 记录位置
- `text`: 文本内容字符串

**内部实现逻辑**: 与 `storeUrihttp` 对称，调用 `prepareText` 然后 `NT3HwriteRecord`。

**调用关系**: 同上，使用 `prepareText` (rtdText.c)
