/*
 * SPDX-License-Identifier: MIT
 * SPDX-FileCopyrightText: Copyright (c) 2024 OpenStickCommunity (gp2040-ce.info)
 */

#ifndef _HOST_DETECTOR_H_
#define _HOST_DETECTOR_H_

#include <stdint.h>

enum class HostKind : uint8_t { Unknown, PC, PlayStation, PS3, Switch };

//
// Tells hosts apart by the control requests they send while enumerating the
// probe in HostDetectDriver. No Pico dependencies, so it can be tested on the
// host. Which host sends what comes from the documented behaviour of Santroller
// (console_detection.md) and QMK (os_detection.c).
//
class HostDetector {
public:
    static constexpr uint8_t STRING_MS_OS = 0xEE;       // Microsoft OS string descriptor
    static constexpr uint8_t VENDOR_CODE_MS_OS = 0x90;  // our code in that descriptor
    static constexpr uint8_t PS_REPORT_ID = 0x03;       // controller definition feature report

    static constexpr uint32_t PC_SETTLE_MS = 400;           // after configuration, for a console to speak up
    static constexpr uint32_t CONFIGURED_TIMEOUT_MS = 4000; // after configuration
    static constexpr uint32_t TIMEOUT_MS = 6000;            // after the first request

    // Called for every SETUP packet, in interrupt context
    void onSetup(const uint8_t setup[8], uint32_t nowMs) {
        const uint8_t type = setup[0], request = setup[1];
        const uint16_t value = setup[2] | (setup[3] << 8), length = setup[6] | (setup[7] << 8);
        const uint8_t valueLow = value & 0xFF, valueHigh = value >> 8;

        if (!seen) {
            firstMs = nowMs;
            seen = true;
        }
        if (type == 0x80 && request == 0x06 && valueHigh == 0x03) {         // GET_DESCRIPTOR string
            strings++;
            if (length == 0x02) strings02++;
            else if (length == 0x04) strings04++;
            else if (length == 0xFF) stringsFF++;
            if (valueLow == STRING_MS_OS) microsoft = true;
        } else if (type == 0x81 && request == 0x06 && valueHigh == 0x22) {  // GET_DESCRIPTOR HID report
            hidDescriptorRead = true;
        } else if ((type == 0xC0 || type == 0xC1) && request == VENDOR_CODE_MS_OS) {
            microsoft = true;
        } else if (type == 0x00 && request == 0x09 && valueLow != 0) {      // SET_CONFIGURATION
            if (!configured) configuredMs = nowMs;
            configured = true;
        } else if (type == 0x02 && request == 0x01 && value == 0) {         // CLEAR_FEATURE endpoint halt
            if (setup[4] & 0x80) haltClearedIn = true;
            else haltClearedOut = true;
        } else if (type == 0xA1 && request == 0x01 && value == (0x0300 | PS_REPORT_ID)) {
            // A PS4 or PS5 reads its 48-byte report, a PS3 any other length
            if (length == 0x30) playStation = true;
            else playStation3 = true;
        } else if (type == 0x21 && request == 0x09 && value == 0x03F4) {    // PS3 "start streaming"
            playStation3 = true;
        }
    }

    // True once the host is known, or known to give no sign (Unknown)
    bool decide(uint32_t nowMs, HostKind & kind) const {
        kind = HostKind::Unknown;
        if (!seen) return false;    // no host yet: charger, or a console asleep
        if (playStation) {
            kind = HostKind::PlayStation;
        } else if (microsoft) {
            // PC software may poke at a new controller, so its other requests count for nothing
            if (configured && (nowMs - configuredMs) >= PC_SETTLE_MS) kind = HostKind::PC;
        } else if (playStation3) {
            kind = HostKind::PS3;
        } else if (haltClearedIn && haltClearedOut) {
            kind = HostKind::Switch;
        }
        if (kind != HostKind::Unknown) return true;

        if (!(configured && (nowMs - configuredMs) >= CONFIGURED_TIMEOUT_MS) && (nowMs - firstMs) < TIMEOUT_MS)
            return false;
        // No clear sign: go by how the strings were read
        if (microsoft || (stringsFF >= 2 && strings04 >= 1 && strings02 < 2)) {
            kind = HostKind::PC;
        } else if (stringsFF == 0 && strings02 == 3 && strings04 == 1) {
            kind = HostKind::PlayStation;   // PS5
        } else if (strings == 0 && hidDescriptorRead) {
            kind = HostKind::Switch;        // Switch 2
        }
        return true;
    }

private:
    volatile bool seen = false;
    volatile bool configured = false;
    volatile uint32_t firstMs = 0;
    volatile uint32_t configuredMs = 0;
    volatile bool microsoft = false;
    volatile bool playStation = false;
    volatile bool playStation3 = false;
    volatile bool haltClearedIn = false;
    volatile bool haltClearedOut = false;
    volatile bool hidDescriptorRead = false;
    volatile uint8_t strings = 0;
    volatile uint8_t strings02 = 0;
    volatile uint8_t strings04 = 0;
    volatile uint8_t stringsFF = 0;
};

#endif // _HOST_DETECTOR_H_
