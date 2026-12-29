/*
 * AutoSplatoon-S3 — minimal wired Switch gamepad HID wrapper.
 *
 * Copyright (C) 2026 AutoSplatoon-S3 contributors
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include "SwitchHid.h"
#include <cstring>

// HID report descriptor for the HORIPAD / Pokken Tournament Pro Pad style
// gamepad (86 bytes).  The descriptor is plain interface metadata required
// for interoperability with the Switch; the surrounding driver code is
// independent.  See NOTICE.md for references and attribution.
static const uint8_t kReportDescriptor[] = {
    0x05, 0x01,        // USAGE_PAGE (Generic Desktop)
    0x09, 0x05,        // USAGE (Game Pad)
    0xa1, 0x01,        // COLLECTION (Application)
    0x15, 0x00,        //   LOGICAL_MINIMUM (0)
    0x25, 0x01,        //   LOGICAL_MAXIMUM (1)
    0x35, 0x00,        //   PHYSICAL_MINIMUM (0)
    0x45, 0x01,        //   PHYSICAL_MAXIMUM (1)
    0x75, 0x01,        //   REPORT_SIZE (1)
    0x95, 0x10,        //   REPORT_COUNT (16)
    0x05, 0x09,        //   USAGE_PAGE (Button)
    0x19, 0x01,        //   USAGE_MINIMUM (Button 1)
    0x29, 0x10,        //   USAGE_MAXIMUM (Button 16)
    0x81, 0x02,        //   INPUT (Data,Var,Abs)
    0x05, 0x01,        //   USAGE_PAGE (Generic Desktop)
    0x25, 0x07,        //   LOGICAL_MAXIMUM (7)
    0x46, 0x3b, 0x01,  //   PHYSICAL_MAXIMUM (315)
    0x75, 0x04,        //   REPORT_SIZE (4)
    0x95, 0x01,        //   REPORT_COUNT (1)
    0x65, 0x14,        //   UNIT (English Rotation, Degrees)
    0x09, 0x39,        //   USAGE (Hat Switch)
    0x81, 0x42,        //   INPUT (Data,Var,Abs,Null state)
    0x65, 0x00,        //   UNIT (None)
    0x95, 0x01,        //   REPORT_COUNT (1)
    0x81, 0x01,        //   INPUT (Const,Arr,Abs) -- 4-bit pad
    0x26, 0xff, 0x00,  //   LOGICAL_MAXIMUM (255)
    0x46, 0xff, 0x00,  //   PHYSICAL_MAXIMUM (255)
    0x09, 0x30,        //   USAGE (X)
    0x09, 0x31,        //   USAGE (Y)
    0x09, 0x32,        //   USAGE (Z)
    0x09, 0x35,        //   USAGE (Rz)
    0x75, 0x08,        //   REPORT_SIZE (8)
    0x95, 0x04,        //   REPORT_COUNT (4)
    0x81, 0x02,        //   INPUT (Data,Var,Abs)
    0x06, 0x00, 0xff,  //   USAGE_PAGE (Vendor Defined 0xFF00)
    0x09, 0x20,        //   USAGE (0x20)
    0x95, 0x01,        //   REPORT_COUNT (1)
    0x81, 0x02,        //   INPUT (Data,Var,Abs)
    0x0a, 0x21, 0x26,  //   USAGE (0x2621)
    0x95, 0x08,        //   REPORT_COUNT (8)
    0x91, 0x02,        //   OUTPUT (Data,Var,Abs)
    0xc0               // END_COLLECTION
};

SwitchHid::SwitchHid() : hid_()
{
    static bool registered = false;
    if (!registered) {
        registered = true;
        USBHID::addDevice(this, sizeof(kReportDescriptor));
    }
}

void SwitchHid::begin()
{
    hid_.begin();
}

bool SwitchHid::ready()
{
    return hid_.ready();
}

bool SwitchHid::setReport(const switch_report_t *r)
{
    if (!r) return false;
    return hid_.SendReport(0, r, sizeof(*r));
}

uint16_t SwitchHid::_onGetDescriptor(uint8_t *buffer)
{
    memcpy(buffer, kReportDescriptor, sizeof(kReportDescriptor));
    return sizeof(kReportDescriptor);
}
