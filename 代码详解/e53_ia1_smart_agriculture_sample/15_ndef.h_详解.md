# ndef.h 详解

## 文件作用（模块职责）

NDEF（NFC Data Exchange Format）层的头文件。声明唯一的顶层入口函数 `NT3HwriteRecord`，将一条 NDEF Data 结构体描述的记录写入 NT3H 芯片。

## 在工程中的位置/作用链路

```
storeText / storeUrihttp (nfc.c)
  → NT3HwriteRecord (ndef.c) ← 本文件声明
    → firstRecord / addRecord (根据位置选择)
    → writeUserPayload (分页写入)
    → NT3HReadUserData / NT3HWriteUserData (NT3H.c)
```

---

## 函数声明

### `bool NT3HwriteRecord(const NDEFDataStr *data)`

**作用**: 将一条 NDEF 记录写入 NT3H 标签的用户数据区。自动处理首条记录创建、后续记录追加、跨页写入和 NDEF_END_BYTE 放置。

**参数**:
- `data`: 指向 `NDEFDataStr` 的指针，包含记录位置、RTD 类型、payload 指针和长度、RTD 特定数据

**返回值**: `bool` — true=写入成功, false=失败（错误码记录在全局 `errNo`）

---

## 依赖关系

本模块是 NFC 写入的 **中间层**，向上对接 `nfc.c` 的 `storeText/storeUrihttp`，向下依赖：
- `NT3H.h` — 底层页读写
- `nfcForum.h` — NDEF 帧格式（NDEFHeaderStr, NDEFRecordStr, NDEF_START_BYTE, NDEF_END_BYTE 等）
- `rtdTypes.h` — RTD 类型联合体
