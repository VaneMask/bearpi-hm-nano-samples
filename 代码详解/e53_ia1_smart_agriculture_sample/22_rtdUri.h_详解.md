# rtdUri.h 详解

## 文件作用（模块职责）

NFC Forum URI RTD 类型的结构体定义和函数声明。定义了 URI 类型枚举（http://www. / https:// / mailto: 等等）、URI RTD 数据结构体，以及 prepareUrihttp 和 addRtdUriRecord 函数声明。

## 在工程中的位置/作用链路

```
storeUrihttp (nfc.c) → prepareUrihttp (本文件) → 填充 NDEFDataStr
ndef.c → addRecord/firstRecord → composeRtdUri → addRtdUriRecord (本文件) → 设置 URI type
```

---

## 类型定义

### 1. `UriTypeE` 枚举

```c
typedef enum {
    freeForm,       // 0x00 无前缀，完整 URI
    httpWWW,        // 0x01 http://www.
    httpsWWW,       // 0x02 https://www.
    http,           // 0x03 http://
    https,          // 0x04 https://
    tel,            // 0x05 tel:
    mailto,         // 0x06 mailto:
    ftpAnonymous,   // 0x07 ftp://anonymous:anonymous@
    ftpFtp,         // 0x08 ftp://ftp.
    ftps,           // 0x09 ftps://
    sftp,           // 0x0A sftp://
    smb,            // 0x0B smb://
    nfs,            // 0x0C nfs://
    ftp,            // 0x0D ftp://
    dav,            // 0x0E dav://
    news,           // 0x0F news:
    telnet,         // 0x10 telnet://
    imap,           // 0x11 imap:
    rtps,           // 0x12 rtsp://
    urn,            // 0x13 urn:
    // ... (0x14~0x23 更多协议，注释中列出)
} UriTypeE;
```

**作用**: NFC Forum 标准定义的 URI Identifier Code，一个字节表示 URL 前缀协议。例如 `httpWWW(0x01)` 表示前缀 `http://www.`，用户数据 "bearpi.com" 会组装成 "http://www.bearpi.com"。这种编码方式为 NFC 标签节省存储空间。

---

### 2. `RtdUriUserPayload` — URI 用户数据

```c
typedef struct {
    char *body;
    uint8_t bodyLength;
    void *extraData;
} RtdUriUserPayload;
```

### 3. `RTDUriTypeStr` — URI RTD 完整数据

```c
typedef struct {
    UriTypeE type;                    // URI 类型标识符 (UriTypeE 枚举值)
    RtdUriUserPayload userPayload;   // 用户数据
} RTDUriTypeStr;
```

---

## 函数声明

### 1. `uint8_t addRtdUriRecord(const NDEFDataStr *ndef, RTDUriTypeStr *typeStr)`

**作用**: 从 NDEFDataStr 的 `specificRtdData` 提取 URI 类型，填充到 `typeStr->type`。返回 RTD 头部占用的字节数（固定1）。

### 2. `void prepareUrihttp(NDEFDataStr *data, RecordPosEnu position, uint8_t *text)`

**作用**: 填充一条 URI 记录的 NDEFDataStr（rdtType='U', specificRtdData 指向全局 uri 变量，类型为 httpWWW）。
