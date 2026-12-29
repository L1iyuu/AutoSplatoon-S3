# AutoSplatoon-S3

[English](README.en.md) · 中文

用 **ESP32-S3** 让 [AutoSplatoon](https://github.com/jiangotto/AutoSplatoon) 正常工作 —— 通过 USB 有线手柄桥接。

[![License: GPL-3.0](https://img.shields.io/badge/License-GPL--3.0-blue.svg)](LICENSE)
[![Platform: ESP32-S3](https://img.shields.io/badge/Platform-ESP32--S3-orange.svg)]()
[![Arduino-ESP32: 3.3.5](https://img.shields.io/badge/Arduino--ESP32-3.3.5-green.svg)]()

> 非官方项目，与 AutoSplatoon 原作者无关。PC 端仍然使用原版 `AutoSplatoon.exe`，不需要修改。

## 这是什么

原版 AutoSplatoon 的 ESP32 固件用 **经典蓝牙（Bluetooth Classic / BR-EDR）** 模拟 Joy-Con / Pro 手柄，所以只能跑在经典 ESP32 上。ESP32-S3 没有经典蓝牙，把原固件刷进去无法启动（串口会一直报 `invalid header: 0xffffffff` 并重启）。

本项目换一条路：把 ESP32-S3 做成 **USB 有线手柄桥**。

```mermaid
flowchart LR
    PC["PC<br/>AutoSplatoon.exe"] -- "USB 串口 19200 8N1<br/>CH343 (COMx)" --> S3["ESP32-S3<br/>本固件"]
    S3 -- "原生 USB OTG HID<br/>VID 0F0D / PID 0092" --> SW["Switch<br/>底座 USB 口或 OTG 转接头"]
```

- **电脑侧**：AutoSplatoon 通过 CH343 串口和 S3 通信，握手与按键帧协议和原固件完全一致，所以原版 EXE 不用改。
- **Switch 侧**：S3 的原生 USB 口模拟一个有线 HID 手柄（Pokken Tournament Pro Pad / HORIPAD 风格），Switch 无需认证握手即可识别。
- **全程有线**：不需要经典蓝牙。

## 特性

- 兼容原版 `AutoSplatoon.exe` v0.1.2 的串口协议（`FF/FF/EE/03` 握手 + CRC8 状态帧）。
- 完整映射 AutoSplatoon 的 14 个按键位与 8 向 D-pad。
- 固件把瞬时按键至少保持 50 ms 再回中，手动控制里的“点一下”也不会因 USB 轮询间隔被吞掉。
- 每 8 ms 发送一次 HID 输入报告，保持手柄在线。
- 提供预编译固件、源码、协议文档、串口自测脚本和 GitHub Actions 构建。

## 硬件要求

- **ESP32-S3 开发板**，板上需要有两个 USB Type-C 口：
  - 一个 **USB-UART 口**（CH343 / CH340 / CP2102 等，用于连接电脑）
  - 一个 **原生 USB / OTG 口**（用于模拟手柄连接 Switch）
- 两根能传数据的 USB 线（不是仅充电线）
- **Switch**：底座 USB 口，或掌机模式 + 支持数据传输的 USB-C OTG 转接头
- **Windows 电脑**：原版 AutoSplatoon 是 Windows Qt 程序

> 已在带 CH343 的双 Type-C 口 ESP32-S3 开发板上验证。只有单个 USB 口的板子（或没有引出原生 USB GPIO19/20 的板子）无法直接使用本方案。

## 接线

| ESP32-S3 板上的口 | 接到 | 作用 |
| --- | --- | --- |
| `UART` / `COM` / `USB-to-UART`（CH343） | **电脑 USB** | 串口，传输 AutoSplatoon 的按键指令 |
| `USB` / `OTG`（S3 原生 USB） | **Switch 底座 USB 口**（或掌机 + USB-C OTG 转接头） | 模拟有线 USB 手柄 |

同时还要在 Switch 上打开：

**设置 → 手柄与感应器 → Pro 手柄的有线连接 → 开**

> 有线手柄不会在“更改握法/顺序”页面里显示，这是正常的；退出该页面回到主界面后手柄会直接生效。

## 快速开始

### 1. 获取固件 / 烧录工具

- **省事方式**：从 [Releases](../../releases/latest) 下载 `AutoSplatoon-S3.exe`（一键烧录版，见下文）。
- **手动方式**：从 Releases 下载 `AutoSplatoonS3-*.zip`，或直接使用仓库里的 `firmware/` 目录；最简单的刷写文件是 `firmware/AutoSplatoonS3.ino.merged.bin`（4 MB 合并镜像，从地址 `0x0` 写入）。

### 2. 刷写固件

使用 [esptool](https://github.com/espressif/esptool)（推荐）：

```bash
pip install esptool
python -m esptool --chip esp32s3 --port COM3 --baud 921600 write_flash -z 0x0 firmware/AutoSplatoonS3.ino.merged.bin
```

- `COM3` 换成你板子实际枚举出的串口。插着 CH343 口时通常是 `USB-Enhanced-SERIAL CH343 (COMx)`；如果使用原生 USB 口进入下载模式，则对应 `USB 串行设备 (COMx)`。
- 预编译固件基于 **Arduino-ESP32 3.3.5 默认 4 MB Flash 分区**，适用于常见 4 MB 及以上 Flash 的 S3 板子。如果你的板子分区配置不同，请按[从源码构建](#从源码构建)用相同分区重新编译。

也可以使用 **Arduino IDE** 或 `arduino-cli` 编译上传，见[从源码构建](#从源码构建)。

### 一键烧录版 AutoSplatoon-S3.exe（可选）

- Release 里的 `AutoSplatoon-S3.exe` 是基于原版 AutoSplatoon v0.1.2 的单文件入口：界面与用法不变，内置 esptool 4.2.1 和本项目的 S3 固件。
- 双击运行后会在 exe 同目录生成 `AutoSplatoon-S3-data\` 工作目录（首次约 70 MB）；在界面里点 **烧录** 会先 `erase_flash`，再 `write_flash 0x0` 写入 `AutoSplatoonS3.ino.merged.bin`。
- 已验证通过该按钮完成“擦除成功，烧录中 → 烧录成功”，回读 Flash 内容与合并镜像一致。
- 建议用 CH343 口烧录。如果通过原生 USB 口烧录，烧完后把原生 USB 线拔插一次（或按板子的 RST/EN）让芯片退出下载模式，再连接使用。
- 启动器源码见仓库根目录 `launcher/Launcher.cs`。

### 3. 接好线并打开 Switch 设置

按上面的[接线](#接线)接好两根线，并在 Switch 打开“Pro 手柄的有线连接”。

### 4. 运行 AutoSplatoon

1. 打开原版 `AutoSplatoon.exe`。
2. 串口下拉框里选择 **CH343** 对应的端口（通常显示为 `USB-Enhanced-SERIAL CH343 (COMx)`，不要选“USB 串行设备”）。
3. 点 **连接**，状态显示 **已连接**。
4. 按原版教程正常使用：上传 320×120 的 BMP → 开始。

> ⚠️ **原版 AutoSplatoon.exe 的“烧录”按钮不要点**：它写入的是经典 ESP32 的 `PRO-UART0.bin`，会覆盖本固件，导致 S3 再次无法启动。只有本 Release 里的修改版 `AutoSplatoon-S3.exe` 的“烧录”按钮才是刷入本项目的 S3 固件。需要重刷时，也可以用本文档的 esptool / Arduino 方法。

## 已验证

- Windows 枚举到 USB HID：`USB\VID_0F0D&PID_0092`（HID-compliant game controller）。
- 原版 AutoSplatoon v0.1.2 选择 CH343 的 COM 口并点击“连接”后显示 **已连接**。
- 原生 USB 口接 Switch 底座时，在 Switch 主界面通过“手动控制”发 D-pad 右，**光标右移一格**，确认 Switch 已识别并响应此有线手柄。

未在仓库自动化中覆盖的部分：游戏内完整自动绘画流程依赖原版 AutoSplatoon 的 BMP 上传与计时逻辑，请按原工具用法实际运行。

## 从源码构建

### Arduino IDE

1. 安装 [Arduino IDE](https://www.arduino.cc/en/software) 和 **ESP32 by Espressif Systems** 核心 **3.3.5**。
2. 打开 `AutoSplatoonS3/AutoSplatoonS3.ino`（同一目录下的 `SwitchHid.cpp` / `SwitchHid.h` 会自动参与编译）。
3. 工具 → 开发板 → **ESP32S3 Dev Module**；并设置：
   - **USB Mode**：`USB-OTG (TinyUSB)`
   - **USB CDC On Boot**：`Disabled`
4. 选择串口，点击上传。

### arduino-cli

```bash
arduino-cli config init
arduino-cli config add board_manager.additional_urls https://espressif.github.io/arduino-esp32/package_esp32_index.json
arduino-cli core update-index
arduino-cli core install esp32:esp32@3.3.5

arduino-cli compile \
  --fqbn "esp32:esp32:esp32s3:USBMode=default,CDCOnBoot=default" \
  AutoSplatoonS3

arduino-cli upload -p COM3 \
  --fqbn "esp32:esp32:esp32s3:USBMode=default,CDCOnBoot=default" \
  AutoSplatoonS3
```

> **Windows 路径长度提示**：如果编译时报
> `bits/c++config.h: No such file or directory` 或 `bits/os_defines.h: No such file or directory`，
> 这是 GCC 的 260 字符路径限制导致的。把 Arduino 核心数据目录、工具链或工程放到短路径（例如 `C:\AS3`），
> 或把仓库克隆到更浅的目录后重试。

## 串口自测

不打开 AutoSplatoon 也可以用 PowerShell 测试串口协议（需要先关闭占用串口的程序）：

```powershell
# 仅握手 + 发送中立的空帧（安全，不按任何键）
.\tools\test_handshake.ps1 -PortName COM3

# 额外发送 A 与 D-pad 右，用于确认 Switch 有响应
.\tools\test_handshake.ps1 -PortName COM3 -SendTestInputs
```

预期握手输出：

```text
1) after FF*10 -> FF
2) after FF    -> FF
3) after 44    -> EE
4) after EE    -> 03
```

## 故障排查

| 现象 | 排查 |
| --- | --- |
| AutoSplatoon 一直“连接失败” | 确认选的是 CH343 的 COM 口；关闭串口助手、Arduino 串口监视器等占用端口的程序；点“刷新”后重试。 |
| 显示“已连接”，但 Switch 没反应 | 确认原生 `USB/OTG` 口插在 Switch 底座 USB 口（或掌机 + OTG 转接头），而不是插在电脑上；确认 Switch 的“Pro 手柄的有线连接”为开；退出“更改握法/顺序”页面回主界面。用“手动控制”发 D-pad 方向测试。 |
| 重新烧录后电脑找不到串口 | 原生 USB 口刷完后会变成 HID 手柄，不再显示为“USB 串行设备”，这是正常的。电脑串口请用 CH343 口。 |
| 编译报 `bits/c++config.h` / `os_defines.h` 缺失 | Windows 下工具链路径过长，把核心/工程移到短路径（见构建章节的提示）。 |
| 误点了 AutoSplatoon 的“烧录” | 重新按本文档刷本固件即可；以后不要再点那个按钮。 |
| 只想恢复普通 S3 程序 | 用 Arduino IDE 上传任意其他 S3 sketch 即可。 |

## 项目结构

```text
AutoSplatoon-S3/
├── AutoSplatoonS3/
│   ├── AutoSplatoonS3.ino     # 固件主程序：串口协议 + 状态机 + HID 转发
│   ├── SwitchHid.cpp / .h     # 自研最小 USB HID 手柄封装
├── docs/
│   └── protocol.md            # 串口与 HID 协议说明
├── firmware/
│   ├── AutoSplatoonS3.ino.merged.bin   # 4 MB 合并镜像（0x0 起）
│   ├── AutoSplatoonS3.ino.bootloader.bin
│   ├── AutoSplatoonS3.ino.partitions.bin
│   ├── AutoSplatoonS3.ino.bin
│   ├── boot_app0.bin
│   └── SHA256SUMS.txt
├── launcher/
│   └── Launcher.cs            # 一键烧录版（自解压单文件）的启动器源码
├── tools/
│   └── test_handshake.ps1     # 串口握手/按键自测脚本
├── .github/workflows/build.yml
├── CHANGELOG.md
├── LICENSE                    # GPL-3.0
└── NOTICE.md                  # 第三方项目与归属说明
```

## 限制

- 仅支持 **ESP32-S3**；经典 ESP32 请直接使用原版 AutoSplatoon 固件。
- 只实现了 AutoSplatoon 需要的按键和 D-pad。不提供摇杆量、体感、震动、玩家指示灯；原版 AutoSplatoon v0.1.2 的 PC 端本来就只发按键和 D-pad，摇杆固定为 `0x80`。
- 手柄身份是 Pokken Tournament Pro Pad / HORIPAD 风格的有线手柄。某些依赖摇杆、体感或特殊按键布局的游戏可能表现不同；AutoSplatoon 的广场涂鸦只需要 A、B、D-pad 等基础按键。
- 本项目在电脑上仍依赖原版 AutoSplatoon；如果上游 PC 端将来更改协议，需要同步更新本固件。

## 参考与致谢

- [jiangotto/AutoSplatoon](https://github.com/jiangotto/AutoSplatoon) —— 原版 PC 工具与协议（GPL-3.0）
- [nullstalgia/UARTSwitchCon](https://github.com/nullstalgia/UARTSwitchCon) —— 手柄串口协议参考（GPL-3.0）
- [OpenStickCommunity/GP2040-CE](https://github.com/OpenStickCommunity/GP2040-CE) —— USB HID / Switch 有线手柄兼容资料（MIT）
- [Hzhao-ocad/SwitchController](https://github.com/Hzhao-ocad/SwitchController) —— ESP32-S3 HORIPAD 实验参考（仓库未声明许可证；本仓库不包含其源码）
- [churunfa/SwitchProControllerEsp32S3](https://github.com/churunfa/SwitchProControllerEsp32S3) —— 另一条 S3 有线 Pro 手柄路线参考（MIT）

## 许可

本仓库以 **GPL-3.0-or-later** 发布，完整条文见 [LICENSE](LICENSE)。第三方项目与归属说明见 [NOTICE.md](NOTICE.md)。
