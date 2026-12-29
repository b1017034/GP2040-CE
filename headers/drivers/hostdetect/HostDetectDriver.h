/*
 * SPDX-License-Identifier: MIT
 * SPDX-FileCopyrightText: Copyright (c) 2024 OpenStickCommunity (gp2040-ce.info)
 */

#ifndef _HOST_DETECT_DRIVER_H_
#define _HOST_DETECT_DRIVER_H_

#include "gpdriver.h"
#include "drivers/hostdetect/HostDetector.h"

//
// A plain HID gamepad shown only while finding out which host the board is
// plugged into. It carries the feature reports that make a PlayStation show
// itself and never sends input. The board then reboots into the mode for
// that host.
//
class HostDetectDriver : public GPDriver {
public:
    // Runs USB until the host is known. Called before core 1 starts; waits for
    // as long as there is no host at all.
    HostKind run();

    // Called for every SETUP packet, in interrupt context
    static void onSetup(const uint8_t setup[8]);

    virtual void initialize();
    virtual void initializeAux() {}
    virtual bool process(Gamepad * gamepad) { return false; }
    virtual void processAux() {}
    virtual uint16_t get_report(uint8_t report_id, hid_report_type_t report_type, uint8_t * buffer, uint16_t reqlen) { return 0; }
    virtual void set_report(uint8_t report_id, hid_report_type_t report_type, uint8_t const * buffer, uint16_t bufsize) {}
    virtual bool vendor_control_xfer_cb(uint8_t rhport, uint8_t stage, tusb_control_request_t const * request) { return false; }
    virtual const uint16_t * get_descriptor_string_cb(uint8_t index, uint16_t langid);
    virtual const uint8_t * get_descriptor_device_cb();
    virtual const uint8_t * get_hid_descriptor_report_cb(uint8_t itf);
    virtual const uint8_t * get_descriptor_configuration_cb(uint8_t index);
    virtual const uint8_t * get_descriptor_device_qualifier_cb() { return nullptr; }
    virtual uint16_t GetJoystickMidValue() { return GAMEPAD_JOYSTICK_MID; }
    virtual USBListener * get_usb_auth_listener() { return nullptr; }

private:
    HostDetector detector;
};

#endif // _HOST_DETECT_DRIVER_H_
