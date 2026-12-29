# Changelog

## v1.0.0 — 2026-12-30

首个公开版本。

### Added

- ESP32-S3 固件：通过 CH343 串口实现 AutoSplatoon v0.1.2 的握手与 9 字节状态帧协议。
- 原生 USB OTG 口模拟 Pokken Tournament Pro Pad / HORIPAD 风格有线手柄（VID `0x0F0D` / PID `0x0092`）。
- 按键、D-pad 映射；每 8 ms 发送一次 HID 报告。
- 50 ms 最小短按保持，修复手动控制瞬时点击可能被 USB 轮询漏掉的问题。
- 预编译固件：`firmware/AutoSplatoonS3.ino.merged.bin` 等。
- 协议文档（`docs/protocol.md`）与 PowerShell 串口自测脚本（`tools/test_handshake.ps1`）。
- GitHub Actions 构建工作流（`.github/workflows/build.yml`）。

### Verified

- Windows 端 HID 枚举为 `USB\VID_0F0D&PID_0092`。
- 原版 AutoSplatoon v0.1.2 在原 CH343 COM 口显示“已连接”。
- Switch 主界面响应手动控制的 D-pad 右输入（光标右移一格）。
