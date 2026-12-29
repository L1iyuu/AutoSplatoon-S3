/*
 * AutoSplatoon-S3
 *
 * Copyright (C) 2026 AutoSplatoon-S3 contributors
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * ESP32-S3 side replacement for AutoSplatoon's classic-ESP32 Bluetooth firmware.
 *
 *   PC (AutoSplatoon.exe) --USB CH343 / UART0 19200--> ESP32-S3 --USB OTG HID--> Switch
 *
 * The PC program is the untouched AutoSplatoon v0.1.2 executable.  It talks the
 * UARTSwitchCon "Chocolate" protocol:
 *
 *   PC : FF*10                 ESP: FF
 *   PC : FF                    ESP: FF
 *   PC : 44                    ESP: EE
 *   PC : EE                    ESP: 03  (PRO_CON -> app shows "已连接")
 *   PC : 9-byte state frames   ESP: updates the wired HORI/Pokken HID gamepad
 *
 * A state frame is: highButtons, lowButtons, hat(0=up..8=center), lx, ly, rx, ry,
 * 0x00, CRC8(poly 0x07, init 0).  AutoSplatoon only uses the buttons and hat.
 *
 * Hardware / board settings (Arduino IDE or arduino-cli):
 *   Board            : ESP32S3 Dev Module
 *   USB Mode         : USB-OTG (TinyUSB)      -> USBMode=default
 *   USB CDC On Boot  : Disabled               -> CDCOnBoot=default
 *   Board has two USB ports:
 *     - "UART/COM" (CH343)  -> PC
 *     - "USB/OTG"           -> Switch dock or USB-C OTG adapter
 *   Switch: Controllers and Sensors -> Pro Controller Wired Communication = ON
 *
 * This firmware deliberately prints nothing on the UART; AutoSplatoon inspects
 * every received byte while handshaking, so debug text would break the sync.
 */

#include <Arduino.h>
#include <USB.h>
#include "SwitchHid.h"

static const uint32_t kUartBaud       = 19200;
static const uint32_t kBurstIdleMs    = 25;    // end of a handshake burst
static const uint32_t kReportPeriodMs = 8;     // keep the wired pad alive
static const uint32_t kMinTapMs       = 50;    // minimum time a tap stays pressed
static const uint8_t  kProCon         = 0x03;  // handshake identity: Pro Controller

static SwitchHid ctrl;
static switch_report_t targetReport;   // latest state sent by AutoSplatoon
static switch_report_t sentReport;     // state currently visible to the Switch

enum Handshake : uint8_t {
    HS_WAIT_INIT,   // waiting for PC's initial FF burst
    HS_WAIT_FF2,    // sent FF, waiting for PC's second FF
    HS_WAIT_44,     // sent FF, waiting for PC's 0x44
    HS_WAIT_EE,     // sent EE, waiting for PC's 0xEE
    HS_CONNECTED
};

static Handshake hsState = HS_WAIT_INIT;
static uint8_t  burstBuf[128];
static size_t   burstLen = 0;
static uint32_t lastByteMs = 0;

static uint8_t  frameBuf[64];
static size_t   frameLen = 0;
static uint8_t  ffRun = 0;

static bool     reportDirty = true;
static uint32_t lastReportMs = 0;
static uint32_t lastChangeMs = 0;      // when sentReport last changed

// Same CRC-8 AutoSplatoon uses (poly 0x07, MSB first, init 0).
static uint8_t crc8Step(uint8_t crc, uint8_t b)
{
    uint8_t data = (uint8_t)(crc ^ b);
    for (int i = 0; i < 8; i++) {
        if (data & 0x80) data = (uint8_t)((data << 1) ^ 0x07);
        else             data = (uint8_t)(data << 1);
    }
    return data;
}

static void setNeutral()
{
    targetReport.buttons = 0;
    targetReport.hat     = HAT_NEUTRAL;
    targetReport.lx = targetReport.ly = STICK_NEUTRAL;
    targetReport.rx = targetReport.ry = STICK_NEUTRAL;
    targetReport.vendor  = 0;
    sentReport = targetReport;
    reportDirty = true;
}

static void applyFrame(const uint8_t *p)
{
    // p = {highButtons, lowButtons, hat, lx, ly, rx, ry, 0x00, crc}
    uint16_t buttons = (uint16_t)(((uint16_t)p[0] << 8) | p[1]);
    uint8_t  hat     = (p[2] <= HAT_NEUTRAL) ? p[2] : (uint8_t)HAT_NEUTRAL;

    targetReport.buttons = buttons;
    targetReport.hat     = hat;
    targetReport.lx = targetReport.ly = STICK_NEUTRAL;
    targetReport.rx = targetReport.ry = STICK_NEUTRAL;
    targetReport.vendor  = 0;
}

static void resetTrailingFfRun()
{
    ffRun = 0;
    for (int i = (int)frameLen - 1; i >= 0 && frameBuf[i] == 0xFF && ffRun < 4; i--) {
        ffRun++;
    }
}

static void consumeFrames()
{
    while (frameLen >= 9) {
        uint8_t c = 0;
        for (int i = 0; i < 8; i++) c = crc8Step(c, frameBuf[i]);
        if (c == frameBuf[8]) {
            applyFrame(frameBuf);
            memmove(frameBuf, frameBuf + 9, frameLen - 9);
            frameLen -= 9;
            resetTrailingFfRun();
        } else {
            // Not a frame boundary; drop one byte and look again.
            memmove(frameBuf, frameBuf + 1, frameLen - 1);
            frameLen--;
            resetTrailingFfRun();
        }
    }
}

static void feedConnectedByte(uint8_t b)
{
    // AutoSplatoon re-sends FF*10 every time it opens the port.  Four FFs in a
    // row can never occur inside a valid state frame, so use that as re-sync.
    if (b == 0xFF) {
        if (++ffRun >= 4) {
            memset(burstBuf, 0xFF, 4);
            burstLen   = 4;
            lastByteMs = millis();
            hsState    = HS_WAIT_INIT;
            frameLen   = 0;
            ffRun      = 0;
            return;
        }
    } else {
        ffRun = 0;
    }

    if (frameLen < sizeof(frameBuf)) frameBuf[frameLen++] = b;
    consumeFrames();
}

static void processHandshakeBurst()
{
    if (burstLen == 0) return;
    const uint8_t first = burstBuf[0];

    switch (hsState) {
        case HS_WAIT_INIT:
            // PC sent FF*10.
            if (first == 0xFF) {
                Serial.write(0xFF);
                hsState = HS_WAIT_FF2;
            }
            break;

        case HS_WAIT_FF2:
            // PC answered our FF with a single FF; then it expects FF again.
            if (first == 0xFF) {
                Serial.write(0xFF);
                hsState = HS_WAIT_44;
            } else if (first == 0x44) {
                Serial.write(0xEE);
                hsState = HS_WAIT_EE;
            } else {
                Serial.write(0xFF);
                hsState = HS_WAIT_44;
            }
            break;

        case HS_WAIT_44:
            if (first == 0x44) {
                Serial.write(0xEE);
                hsState = HS_WAIT_EE;
            } else if (first == 0xFF) {
                // PC restarted its sync (connection timeout); answer FF again.
                Serial.write(0xFF);
            } else {
                Serial.write(0xFF);
            }
            break;

        case HS_WAIT_EE:
            if (first == 0xEE) {
                Serial.write(kProCon);      // "PRO" controller identity
                hsState  = HS_CONNECTED;
                frameLen = 0;
                ffRun    = 0;
            } else if (first == 0xFF) {
                Serial.write(0xFF);
                hsState = HS_WAIT_44;
            } else {
                Serial.write(0xFF);
                hsState = HS_WAIT_44;
            }
            break;

        default:
            break;
    }
    burstLen = 0;
}

void setup()
{
    // CH343 <-> UART0 (default S3 pins GPIO43 TX / GPIO44 RX).
    Serial.begin(kUartBaud);
    Serial.setTimeout(1);

    // Same identity a Pokken Tournament Pro Pad uses: the Switch accepts it as
    // a wired HORIPAD-style controller without an authentication handshake.
    USB.VID(0x0F0D);
    USB.PID(0x0092);
    USB.manufacturerName("HORI CO.,LTD.");
    USB.productName("POKKEN CONTROLLER");

    setNeutral();
    ctrl.begin();
    USB.begin();
}

void loop()
{
    while (Serial.available() > 0) {
        uint8_t b = (uint8_t)Serial.read();
        if (hsState == HS_CONNECTED) {
            feedConnectedByte(b);
        } else {
            if (burstLen < sizeof(burstBuf)) burstBuf[burstLen++] = b;
            lastByteMs = millis();
        }
    }

    const uint32_t now = millis();

    if (hsState != HS_CONNECTED && burstLen > 0 && (now - lastByteMs) >= kBurstIdleMs) {
        processHandshakeBurst();
    }

    if (ctrl.ready()) {
        const bool targetIsNeutral =
            (targetReport.buttons == 0 && targetReport.hat == HAT_NEUTRAL);
        const bool sentIsNeutral =
            (sentReport.buttons == 0 && sentReport.hat == HAT_NEUTRAL);
        const bool differs = (memcmp(&targetReport, &sentReport, sizeof(sentReport)) != 0);

        if (differs) {
            // A quick tap is press + release only a few milliseconds apart.
            // Hold the pressed state long enough for the USB host to poll it
            // before accepting the neutral frame again.
            const bool holdTap = targetIsNeutral && !sentIsNeutral &&
                                 (now - lastChangeMs) < kMinTapMs;
            if (!holdTap) {
                sentReport = targetReport;
                lastChangeMs = now;
                reportDirty = true;
            }
        }

        if (reportDirty || (now - lastReportMs) >= kReportPeriodMs) {
            ctrl.setReport(&sentReport);
            reportDirty = false;
            lastReportMs = now;
        }
    }
}
