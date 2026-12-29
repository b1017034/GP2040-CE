/*
 * SPDX-License-Identifier: MIT
 * SPDX-FileCopyrightText: Copyright (c) 2024 OpenStickCommunity (gp2040-ce.info)
 */

#include "drivers/hostdetect/HostDetectDriver.h"
#include "drivers/shared/driverhelper.h"

// The IDs of the generic HID mode, with a bcdDevice of its own: Windows caches
// what it learned about a device under these three numbers.
static const uint8_t probe_device_descriptor[] = {
    0x12, 0x01,             // bLength, bDescriptorType (Device)
    0x00, 0x02,             // bcdUSB 2.00
    0x00, 0x00, 0x00,       // class, subclass, protocol: per interface
    0x40,                   // bMaxPacketSize0 64
    0xC4, 0x10,             // idVendor 0x10C4
    0xC0, 0x82,             // idProduct 0x82C0
    0x01, 0x7D,             // bcdDevice
    0x01, 0x02, 0x00,       // iManufacturer, iProduct, iSerialNumber
    0x01,                   // bNumConfigurations
};

static const uint8_t probe_report_descriptor[] = {
    0x05, 0x01,             // Usage Page (Generic Desktop)
    0x09, 0x05,             // Usage (Game Pad)
    0xA1, 0x01,             // Collection (Application)
    0x85, 0x01,             //   Report ID (1)
    0x15, 0x00,             //   Logical Minimum (0)
    0x25, 0x01,             //   Logical Maximum (1)
    0x75, 0x01,             //   Report Size (1)
    0x95, 0x10,             //   Report Count (16)
    0x05, 0x09,             //   Usage Page (Button)
    0x19, 0x01,             //   Usage Minimum (1)
    0x29, 0x10,             //   Usage Maximum (16)
    0x81, 0x02,             //   Input (Data,Var,Abs)
    0x05, 0x01,             //   Usage Page (Generic Desktop)
    0x26, 0xFF, 0x00,       //   Logical Maximum (255)
    0x75, 0x08,             //   Report Size (8)
    0x95, 0x04,             //   Report Count (4)
    0x09, 0x30,             //   Usage (X)
    0x09, 0x31,             //   Usage (Y)
    0x09, 0x32,             //   Usage (Z)
    0x09, 0x35,             //   Usage (Rz)
    0x81, 0x02,             //   Input (Data,Var,Abs)
    0x06, 0x00, 0xFF,       //   Usage Page (Vendor Defined)
    0x0A, 0x21, 0x26,       //   Usage (0x2621)
    0x95, 0x08,             //   Report Count (8)
    0x91, 0x02,             //   Output (Data,Var,Abs)
    // A PS4 or PS5 looks for usage 0x2721 and a PS3 for 0x2621. The PS3 only
    // asks if they share a report.
    0x85, HostDetector::PS_REPORT_ID,
    0x0A, 0x21, 0x27,       //   Usage (0x2721)
    0x95, 0x2F,             //   Report Count (47)
    0xB1, 0x02,             //   Feature (Data,Var,Abs)
    0x0A, 0x21, 0x26,       //   Usage (0x2621)
    0x95, 0x20,             //   Report Count (32)
    0xB1, 0x02,             //   Feature (Data,Var,Abs)
    0xC0,                   // End Collection
};

static_assert(sizeof(probe_report_descriptor) < 256);

// Both directions have an endpoint, since a Switch clears the halt on each
static const uint8_t probe_configuration_descriptor[] = {
    0x09, 0x02, 41, 0x00, 0x01, 0x01, 0x00, 0x80, 0xFA,     // Configuration, 500 mA
    0x09, 0x04, 0x00, 0x00, 0x02, 0x03, 0x00, 0x00, 0x00,   // Interface 0, HID, 2 endpoints
    0x09, 0x21, 0x11, 0x01, 0x00, 0x01, 0x22, sizeof(probe_report_descriptor), 0x00,
    0x07, 0x05, 0x81, 0x03, 0x40, 0x00, 0x01,               // EP 1 IN, interrupt, 64 bytes
    0x07, 0x05, 0x02, 0x03, 0x40, 0x00, 0x01,               // EP 2 OUT
};

static_assert(sizeof(probe_configuration_descriptor) == 41);

// "MSFT100" and our vendor request code
static const uint16_t probe_ms_os_string[] = {
    0x0312, 'M', 'S', 'F', 'T', '1', '0', '0', HostDetector::VENDOR_CODE_MS_OS,
};

static HostDetector * activeDetector = nullptr;

void HostDetectDriver::onSetup(const uint8_t setup[8]) {
    if (activeDetector != nullptr)
        activeDetector->onSetup(setup, getMillis());
}

void HostDetectDriver::initialize() {
    class_driver = {
#if CFG_TUSB_DEBUG >= 2
        .name = "HOSTDETECT",
#endif
        .init = hidd_init,
        .reset = hidd_reset,
        .open = hidd_open,
        .control_xfer_cb = hidd_control_xfer_cb,
        .xfer_cb = hidd_xfer_cb,
        .sof = NULL
    };
}

HostKind HostDetectDriver::run() {
    const tusb_rhport_init_t dev_init = { .role = TUSB_ROLE_DEVICE, .speed = TUSB_SPEED_AUTO };
    HostKind kind;

    activeDetector = &detector;
    tusb_init(TUD_OPT_RHPORT, &dev_init);
    while (!detector.decide(getMillis(), kind))
        tud_task();
    activeDetector = nullptr;
    return kind;
}

const uint16_t * HostDetectDriver::get_descriptor_string_cb(uint8_t index, uint16_t langid) {
    if (index == HostDetector::STRING_MS_OS)
        return probe_ms_os_string;
    if (index == 0) {
        static const uint16_t language[] = { 0x0304, 0x0409 };
        return language;
    }
    if (index == 1)
        return getStringDescriptor("Open Stick Community", index);
    if (index == 2)
        return getStringDescriptor("GP2040-CE", index);
    return nullptr;
}

const uint8_t * HostDetectDriver::get_descriptor_device_cb() {
    return probe_device_descriptor;
}

const uint8_t * HostDetectDriver::get_hid_descriptor_report_cb(uint8_t itf) {
    return probe_report_descriptor;
}

const uint8_t * HostDetectDriver::get_descriptor_configuration_cb(uint8_t index) {
    return probe_configuration_descriptor;
}
