# NOTICE

AutoSplatoon-S3 是一个非官方、独立的兼容实现，与下列项目的作者没有隶属或背书关系。

## 上游与参考项目

| 项目 | 许可证 | 本项目如何使用 |
| --- | --- | --- |
| [jiangotto/AutoSplatoon](https://github.com/jiangotto/AutoSplatoon) | GPL-3.0 | PC 端串口协议的行为参考；本仓库不包含其源代码或可执行文件。用户自行运行原版 AutoSplatoon。 |
| [nullstalgia/UARTSwitchCon](https://github.com/nullstalgia/UARTSwitchCon) | GPL-3.0 | 手柄串口协议与控制器身份设计的来源参考；本仓库不包含其源代码。 |
| [OpenStickCommunity/GP2040-CE](https://github.com/OpenStickCommunity/GP2040-CE) | MIT | Switch 兼容的 USB HID 手柄 / 描述符公开资料参考；本仓库不包含其源代码。 |
| [Hzhao-ocad/SwitchController](https://github.com/Hzhao-ocad/SwitchController) | 仓库未声明许可证（license: null） | ESP32-S3 上使用 USB-OTG 模拟 Pokken/HORIPAD 的实验验证参考。**本仓库不包含该项目的源代码**，HID 封装为本项目独立编写。 |
| [churunfa/SwitchProControllerEsp32S3](https://github.com/churunfa/SwitchProControllerEsp32S3) | MIT | ESP32-S3 有线手柄实现的另一条技术路线参考；本仓库不包含其源代码。 |

## USB HID 身份与描述符

本固件把 ESP32-S3 原生 USB 口枚举为 `VID 0x0F0D / PID 0x0092`、产品名 `POKKEN CONTROLLER`、制造商 `HORI CO.,LTD.` 的 USB HID 游戏手柄，以兼容 Switch 的有线手柄模式。`AutoSplatoonS3/SwitchHid.cpp` 中的 86 字节 HID 报告描述符是 HORIPAD / Pokken Tournament Pro Pad 风格的硬件接口元数据，用于互操作；它不包含 HORI 的固件代码。

## 许可

本仓库原创部分以 **GPL-3.0-or-later** 发布。选择 GPL-3.0 是为了与 AutoSplatoon / UARTSwitchCon 的 GPL-3.0 生态保持一致。完整条文见 [LICENSE](LICENSE)。
