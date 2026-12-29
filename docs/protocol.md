# 协议说明

本文档描述 **AutoSplatoon-S3** 实现的串口协议与 USB HID 报告格式。协议来自对原版 AutoSplatoon v0.1.2 的观察与源码核对（`serialcontroller.cpp`、`inputemulator.h`）。

## 线路

| 链路 | 物理层 | 参数 |
| --- | --- | --- |
| PC ↔ ESP32-S3 | CH343 USB-UART → S3 UART0 | 19200 baud, 8N1, 无流控 |
| ESP32-S3 ↔ Switch | S3 原生 USB OTG（TinyUSB） | USB Full Speed HID，8 字节输入报告 |

> S3 的 UART0 默认引脚为 GPIO43（TX）/ GPIO44（RX）。常见的双 Type-C 口 S3 开发板已把 CH343 接到这两个引脚。

## 串口协议（AutoSplatoon "Chocolate" 握手）

以下字节均为十六进制。

| 步骤 | PC 发送 | 固件回复 | 说明 |
| --- | --- | --- | --- |
| 1 | `FF FF FF FF FF FF FF FF FF FF` | `FF` | 打开串口后的初始同步 |
| 2 | `FF` | `FF` | |
| 3 | `44` | `EE` | |
| 4 | `EE` | `03` | `PRO_CON`，PC 显示“已连接” |
| 5 | 9 字节状态帧 | 无 | 可连续发送 |

握手完成后，PC 会立即发送一帧空白状态（`00 00 08 80 80 80 80 00 <crc>`）。

### 状态帧（9 字节）

```text
byte 0  buttonsHigh   bit8..bit15 按键
byte 1  buttonsLow    bit0..bit7  按键
byte 2  hat           D-pad，0=上 … 7=左上，8=中
byte 3  lx            左摇杆 X（AutoSplatoon v0.1.2 固定 0x80）
byte 4  ly            左摇杆 Y（固定 0x80）
byte 5  rx            右摇杆 X（固定 0x80）
byte 6  ry            右摇杆 Y（固定 0x80）
byte 7  vendor        0x00
byte 8  crc8          byte0..byte7 的 CRC8
```

CRC8 参数：多项式 `0x07`，初值 `0x00`，MSB first，无最终异或。等价实现：

```cpp
uint8_t crc8_update(uint8_t crc, uint8_t b) {
    uint8_t data = crc ^ b;
    for (int i = 0; i < 8; i++) {
        if (data & 0x80) data = (uint8_t)((data << 1) ^ 0x07);
        else             data = (uint8_t)(data << 1);
    }
    return data;
}
```

### 按键位

与 AutoSplatoon `inputemulator.h` 一致，固件直接使用同样的位布局，因此字符串复制到 HID 报告即可：

| 位 | 按键 | 位 | 按键 |
| --- | --- | --- | --- |
| 0 | Y | 8 | MINUS |
| 1 | B | 9 | PLUS |
| 2 | A | 10 | LCLICK |
| 3 | X | 11 | RCLICK |
| 4 | L | 12 | HOME |
| 5 | R | 13 | CAPTURE |
| 6 | ZL | 14–15 | 未使用 |
| 7 | ZR | | |

`buttonsLow` 为 bit0..7，`buttonsHigh` 为 bit8..15。

### Hat（D-pad）值

```text
0=上   1=右上  2=右   3=右下
4=下   5=左下  6=左   7=左上  8=中立
```

### 固件状态机特性

- **握手突发检测**：串口以空闲 25 ms 作为一帧握手突发的结束；与 AutoSplatoon 的 75 ms 读取超时配合使用。
- **自动重试**：PC 在 5 秒连接超时后会重新发送 `FF`，固件会把任意以 `FF` 开头的突发当作重新同步信号并重新走握手流程。
- **连接状态重同步**：连接建立后，如果连续收到 4 个 `FF`（合法状态帧内不可能出现），固件认为 PC 重新打开了串口，会清空接收缓冲并重新握手。
- **帧重同步**：9 字节缓冲逐字节寻找 CRC 正确的边界；校验失败时丢弃 1 字节继续寻找。
- **短按保持**：从非中立状态回到完全中立（`buttons==0` 且 `hat==8`）时，如果当前非中立状态持续时间不足 50 ms，固件会继续保持原状态直到满 50 ms，再接受中立帧。这样手动控制里“点一下 A”不会被 8 ms 的 USB 轮询周期漏掉。自动绘制时默认 `interval=70ms`，不会触发该保持逻辑。
- **不向 UART 打印任何调试信息**：AutoSplatoon 会检查握手期间收到的每个字节，任何调试文本都会破坏握手。

## USB HID

| 项目 | 值 |
| --- | --- |
| VID / PID | `0x0F0D` / `0x0092`（HORI） |
| 产品名 | `POKKEN CONTROLLER` |
| 制造商 | `HORI CO.,LTD.` |
| 设备类型 | HID 游戏手柄，无认证握手 |
| 报告描述符长度 | 86 字节 |
| 输入报告 | 8 字节，定义见下 |
| 报告间隔 | 固件每 8 ms 重发当前状态 |

### 输入报告（8 字节，小端）

```text
byte 0..1  buttons   uint16 little-endian，位定义同 AutoSplatoon
byte 2     hat       0..8
byte 3     lx        0x80（中立）
byte 4     ly        0x80（中立）
byte 5     rx        0x80（中立）
byte 6     ry        0x80（中立）
byte 7     vendor    0x00
```

报告描述符（完整字节见 `AutoSplatoonS3/SwitchHid.cpp`）公开了：

- 16 个 1-bit 按钮字段（实际使用前 14 个）
- 1 个 4-bit Hat Switch（带 null state）
- 4 个 8-bit 摇杆轴（X/Y/Z/Rz）
- 1 个厂商自定义输入字节
- 1 个 8 字节厂商自定义输出报告

该描述符是 HORIPAD / Pokken Tournament Pro Pad 风格的公开接口定义，Switch 接受它以有线手柄方式工作。参考项目见 [NOTICE.md](../NOTICE.md)。

## 与原版固件的差别

| 项目 | 原版（经典 ESP32） | 本项目（ESP32-S3） |
| --- | --- | --- |
| Switch 连接 | 蓝牙经典模拟 Joy-Con / Pro 手柄 | USB 有线 HID（Pokken / HORIPAD 风格） |
| PC 串口协议 | 相同 | **相同**（直接兼容原版 AutoSplatoon.exe） |
| 需要的硬件 | 经典 ESP32 + 蓝牙 | ESP32-S3 双 USB 口开发板 + 两根数据线 |
| Joy-Con L/R 身份 | 支持 | 只做 Pro 身份；AutoSplatoon 对身份只用于显示连接状态 |
| 摇杆量 / 体感 | 协议中未实际发送摇杆量 | 不实现 |
