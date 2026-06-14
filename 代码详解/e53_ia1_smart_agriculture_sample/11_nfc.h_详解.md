# nfc.h 详解

## 文件作用（模块职责）

NFC 层头文件。对上层（应用）提供两个简化的写入接口：写入 URI 记录和写入 Text 记录。屏蔽了 NDEF 组装和 NT3H 底层页操作的细节。

## 在工程中的位置/作用链路

```
应用层 → storeText() / storeUrihttp()
         → NDEF 记录组装 (ndef.c)
         → NT3H 页写入 (NT3H.c)
         → I2C → NT3H 芯片
```

---

## 函数声明

### 1. `bool storeUrihttp(RecordPosEnu position, uint8_t *http)`

**作用**: 在 NFC 标签中写入一条 URI 记录（自动添加 http://www. 前缀）。

**参数**:
- `position`: 记录位置（`NDEFFirstPos` / `NDEFMiddlePos` / `NDEFLastPos`）
- `http`: URI 内容字符串（不含前缀，如 "bearpi.com"）

**返回值**: `bool` — true=写入成功, false=失败

---

### 2. `bool storeText(RecordPosEnu position, uint8_t *text)`

**作用**: 在 NFC 标签中写入一条 Text 记录（英文）。

**参数**:
- `position`: 记录位置
- `text`: 文本内容字符串（如 "Hello BearPi"）

**返回值**: `bool` — true=写入成功, false=失败

---

## 设计说明

这两个函数是 **NDEF 写入的顶层门面**。调用流程：
```
storeText/ storeUrihttp
  → prepareText / prepareUrihttp (填充 NDEFDataStr)
  → NT3HwriteRecord (ndef.c) (组装 NDEF Record → 分页写入)
```
