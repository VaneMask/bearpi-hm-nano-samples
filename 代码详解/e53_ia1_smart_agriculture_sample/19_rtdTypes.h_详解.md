# rtdTypes.h 详解

## 文件作用（模块职责）

RTD（Record Type Definition）类型联合体定义。用 C union 将 Text RTD 和 URI RTD 两种互斥的类型数据打包在一个结构体中，使得 `NDEFRecordStr` 可以通过 `RTDTypeStr` 统一处理不同类型的记录。

## 在工程中的位置/作用链路

```
nfcForum.h (NDEFRecordStr) → 包含 RTDTypeStr → 包含 RTDTypeUnion
                                ↓
                         RTDTypeStr {
                             uint8_t typeCode;      // 'T' 或 'U'
                             RTDTypeUnion typePayload; // union { text / uri }
                         }
```

---

## 类型定义

### 1. `RTD_TYPE` 宏

```c
#define RTD_TEXT 'T'   // Text Record 类型码
#define RTD_URI  'U'   // URI Record 类型码
```

---

### 2. `RTDTypeUnion` 联合体

```c
typedef union {
    RtdTextTypeStr text;    // Text RTD 专用数据 (Status + Language + Payload)
    RTDUriTypeStr uri;      // URI RTD 专用数据 (URI Type + Payload)
} RTDTypeUnion;
```

**设计要点**: 一条 NDEF Record 只能是 Text 或 URI 之一，union 确保内存复用（占用最大成员的大小）。

---

### 3. `RTDTypeStr` 结构体

```c
typedef struct {
    uint8_t typeCode;           // RTD 类型码 ('T' 或 'U')
    RTDTypeUnion typePayload;   // 具体类型的 payload
} RTDTypeStr;
```

---

## 依赖关系

```
rtdTypes.h
  ├── rtdText.h (RtdTextTypeStr)
  └── rtdUri.h  (RTDUriTypeStr)
```
