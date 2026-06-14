# BearPi-HM Nano Sample Codes

基于鸿蒙（OpenHarmony）系统的 BearPi-HM Nano 开发板示例代码集合。

## 目录

| 序号 | 项目 | 说明 |
|------|------|------|
| 01 | hello | Hello World 入门程序 |
| 02 | led | GPIO 控制 LED 闪烁 |
| 03 | keyled | 按键控制 LED |
| 04 | pwn | PWM 控制 LED 亮度 |
| 05 | kvstore | 键值对存储 |
| 06 | wifi-sta | WiFi STA 模式连接 |
| 07 | socket | TCP Socket 客户端 |
| 08 | mqtt | MQTT 协议通信 |
| 09 | thread | 多线程编程 |
| 10 | semaphore | 信号量同步 |
| 11 | nfc_simple_test | NFC 标签读写测试 |
| 12 | oled | OLED 显示屏驱动 |
| 13 | e53_ia1_smart_agriculture_sample | E53 IA1 智慧农业物联网应用 |

## E53 IA1 智慧农业

基于 Hi3861 + E53_IA1 传感器扩展板的智慧农业系统：
- 传感器：SHT30 温湿度 + BH1750 光照强度
- 执行器：补光灯 + 通风电机
- 通信：华为云 IoT 平台 MQTT 接入
- 配网：NFC 一键配网
- 控制：本地自动控制 + 云端远程控制 + 按键手动控制

## 硬件平台

- 主控：BearPi-HM Nano（Hi3861V100）
- 系统：OpenHarmony 1.x / HarmonyOS
- 传感器扩展板：E53_IA1（智慧农业）

## 构建

每个子目录包含独立的 `BUILD.gn`，在项目根目录的 `BUILD.gn` 中添加对应模块即可编译。
