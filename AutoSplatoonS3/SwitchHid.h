/*
 * AutoSplatoon-S3 — minimal wired Switch gamepad HID wrapper.
 *
 * Copyright (C) 2026 AutoSplatoon-S3 contributors
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * The Switch accepts a HORIPAD / Pokken Tournament Pro Pad style USB HID
 * gamepad as a wired controller without the authentication handshake that a
 * real wireless Pro Controller needs.  This class only provides that HID
 * device; the AutoSplatoon protocol lives in the sketch.
 */

#pragma once

#include <Arduino.h>
#include <USBHID.h>

// Button bits.  They are deliberately identical to AutoSplatoon's
// inputemulator.h so a state frame can be copied straight into a report.
#define BTN_Y        (1u << 0)
#define BTN_B        (1u << 1)
#define BTN_A        (1u << 2)
#define BTN_X        (1u << 3)
#define BTN_L        (1u << 4)
#define BTN_R        (1u << 5)
#define BTN_ZL       (1u << 6)
#define BTN_ZR       (1u << 7)
#define BTN_MINUS    (1u << 8)
#define BTN_PLUS     (1u << 9)
#define BTN_LCLICK   (1u << 10)
#define BTN_RCLICK   (1u << 11)
#define BTN_HOME     (1u << 12)
#define BTN_CAPTURE  (1u << 13)

// D-pad hat values.
#define HAT_UP          0
#define HAT_UP_RIGHT    1
#define HAT_RIGHT       2
#define HAT_DOWN_RIGHT  3
#define HAT_DOWN        4
#define HAT_DOWN_LEFT   5
#define HAT_LEFT        6
#define HAT_UP_LEFT     7
#define HAT_NEUTRAL     8

#define STICK_NEUTRAL   0x80

// 8-byte HID input report.
typedef struct __attribute__((packed)) {
    uint16_t buttons;
    uint8_t  hat;
    uint8_t  lx, ly;
    uint8_t  rx, ry;
    uint8_t  vendor;
} switch_report_t;

class SwitchHid : public USBHIDDevice {
public:
    SwitchHid();

    void begin();
    bool ready();

    // Send a complete 8-byte input report.  Returns false when the USB host
    // is not currently able to accept a report.
    bool setReport(const switch_report_t *r);

    // USBHIDDevice override.
    uint16_t _onGetDescriptor(uint8_t *buffer) override;

private:
    USBHID hid_;
};
