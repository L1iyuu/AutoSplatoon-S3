# AutoSplatoon-S3

Use [AutoSplatoon](https://github.com/jiangotto/AutoSplatoon) with an **ESP32-S3** by turning the board into a **USB wired gamepad bridge**.

[中文说明](README.md) · [License: GPL-3.0](LICENSE) · [Protocol notes](docs/protocol.md)

> Unofficial project, not affiliated with the AutoSplatoon authors. The original `AutoSplatoon.exe` is used unchanged on the PC.

## Why

The original AutoSplatoon ESP32 firmware emulates Joy-Cons / a Pro Controller over **Bluetooth Classic (BR/EDR)**. The ESP32-S3 does not have Bluetooth Classic, so that firmware cannot run on it (it boot-loops with `invalid header: 0xffffffff`).

This project takes another route:

```mermaid
flowchart LR
    PC["PC<br/>AutoSplatoon.exe"] -- "USB serial 19200 8N1<br/>CH343 (COMx)" --> S3["ESP32-S3<br/>this firmware"]
    S3 -- "Native USB OTG HID<br/>VID 0F0D / PID 0092" --> SW["Switch<br/>dock USB port or OTG adapter"]
```

- **PC side:** the same handshake and 9-byte state frames as the original firmware, so the unmodified AutoSplatoon v0.1.2 executable works.
- **Switch side:** the S3 native USB port appears as a wired HORIPAD / Pokken Tournament Pro Pad style HID gamepad. No Bluetooth and no controller authentication handshake.
- Everything is wired: two USB cables, no wireless link between the board and the Switch.

## Hardware

- ESP32-S3 dev board with **two USB Type-C ports**: one USB-UART bridge (CH343 / CH340 / CP2102, for the PC) and one native USB/OTG port (for the Switch).
- Two USB data cables.
- Nintendo Switch, either docked (USB port on the dock) or handheld with a USB-C OTG adapter.
- Windows PC (AutoSplatoon is a Windows Qt application).

Tested on an ESP32-S3 board with a CH343 USB-UART chip and two Type-C ports. Boards without a native USB port cannot use this approach directly.

## Wiring

| ESP32-S3 port | Connect to | Purpose |
| --- | --- | --- |
| `UART` / `COM` / `USB-to-UART` (CH343) | PC USB | Serial link carrying AutoSplatoon button commands |
| `USB` / `OTG` (native S3 USB) | Switch dock USB port, or handheld + USB-C OTG adapter | Wired gamepad HID |

On the Switch enable **System Settings → Controllers and Sensors → Pro Controller Wired Communication → On**. Wired controllers do not appear on the "Change Grip/Order" screen; return to the home screen and they work automatically.

## Quick start

1. Grab a firmware image from [Releases](../../releases/latest) or use `firmware/`. The simplest file is `firmware/AutoSplatoonS3.ino.merged.bin` (4 MB merged image, flash at `0x0`).
2. Flash it:

   ```bash
   pip install esptool
   python -m esptool --chip esp32s3 --port COM3 --baud 921600 write_flash -z 0x0 firmware/AutoSplatoonS3.ino.merged.bin
   ```

   Replace `COM3` with the port of the board. The prebuilt firmware targets the default 4 MB / default partition layout of Arduino-ESP32 3.3.5.
3. Wire both ports as described above and enable "Pro Controller Wired Communication" on the Switch.
4. Start the original `AutoSplatoon.exe`, select the **CH343** COM port, click **连接** (Connect). The status should show **已连接** (Connected).
5. Upload a 320×120 BMP and press **开始** (Start) as usual.

> **Never press the "烧录" (flash) button in AutoSplatoon again.** It writes the classic-ESP32 `PRO-UART0.bin`, which overwrites this firmware and bricks boot on the S3. Reflash this project's firmware with esptool or Arduino instead.

## Build from source

Arduino IDE:

- Install **ESP32 by Espressif Systems** core **3.3.5**.
- Open `AutoSplatoonS3/AutoSplatoonS3.ino`.
- Board: **ESP32S3 Dev Module**; **USB Mode**: `USB-OTG (TinyUSB)`; **USB CDC On Boot**: `Disabled`.
- Upload.

arduino-cli:

```bash
arduino-cli config init
arduino-cli config add board_manager.additional_urls https://espressif.github.io/arduino-esp32/package_esp32_index.json
arduino-cli core update-index
arduino-cli core install esp32:esp32@3.3.5
arduino-cli compile --fqbn "esp32:esp32:esp32s3:USBMode=default,CDCOnBoot=default" AutoSplatoonS3
arduino-cli upload -p COM3 --fqbn "esp32:esp32:esp32s3:USBMode=default,CDCOnBoot=default" AutoSplatoonS3
```

> **Windows path length:** if the compiler reports `bits/c++config.h: No such file or directory` or `bits/os_defines.h`, the GCC 260-character path limit is the cause. Move the Arduino data/toolchain or the checkout to a shorter path (for example `C:\AS3`).

## Serial self-test

Close AutoSplatoon (or any other program holding the port) first:

```powershell
# Handshake + neutral frames only (safe; no buttons pressed)
.\tools\test_handshake.ps1 -PortName COM3

# Also send A and D-pad right (use to verify the Switch reacts)
.\tools\test_handshake.ps1 -PortName COM3 -SendTestInputs
```

Expected handshake:

```text
1) after FF*10 -> FF
2) after FF    -> FF
3) after 44    -> EE
4) after EE    -> 03
```

## Verified

- Windows enumerates the board as `USB\VID_0F0D&PID_0092` (HID-compliant game controller).
- Unmodified AutoSplatoon v0.1.2 selects the CH343 COM port and reports **已连接**.
- With the native USB port connected to the Switch dock, a D-pad right command sent via AutoSplatoon's Manual Control moved the cursor on the Switch home screen, confirming the Switch recognizes and responds to the wired gamepad.

The full in-game automatic drawing run follows AutoSplatoon's original BMP/timing workflow and was not part of the automated checks.

## Limitations

- ESP32-S3 only; classic ESP32 boards should use the original AutoSplatoon firmware.
- Buttons and D-pad only. No analog stick values, motion, rumble, or player LEDs. AutoSplatoon v0.1.2 itself only sends buttons and D-pad (sticks are fixed at `0x80`).
- The gamepad identity is a wired Pokken Tournament Pro Pad / HORIPAD style device. Games that require sticks, motion, or other layouts may behave differently.
- The PC side still depends on the original AutoSplatoon; if its protocol changes, this firmware must be updated.

## Project layout

```text
AutoSplatoonS3/            Arduino sketch (AutoSplatoonS3.ino + SwitchHid.cpp/.h)
docs/protocol.md           Serial protocol and USB HID report documentation
firmware/                  Prebuilt binaries and SHA256SUMS.txt
tools/test_handshake.ps1   Serial handshake / test-input script
.github/workflows/build.yml
LICENSE                    GPL-3.0
NOTICE.md                  Third-party references and attribution
```

## Credits

- [jiangotto/AutoSplatoon](https://github.com/jiangotto/AutoSplatoon) — original PC tool and protocol (GPL-3.0)
- [nullstalgia/UARTSwitchCon](https://github.com/nullstalgia/UARTSwitchCon) — controller protocol reference (GPL-3.0)
- [OpenStickCommunity/GP2040-CE](https://github.com/OpenStickCommunity/GP2040-CE) — Switch-compatible USB HID references (MIT)
- [churunfa/SwitchProControllerEsp32S3](https://github.com/churunfa/SwitchProControllerEsp32S3) — another S3 wired controller approach (MIT)
- [Hzhao-ocad/SwitchController](https://github.com/Hzhao-ocad/SwitchController) — experimental S3 HORIPAD reference (no license declared; no source included here)

## License

GPL-3.0-or-later. See [LICENSE](LICENSE) and [NOTICE.md](NOTICE.md).
