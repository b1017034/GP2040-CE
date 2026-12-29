// Vendor-defined HID feature-report channel for real-time HML analog tuning.
//
// A browser (WebHID) talks to the running gamepad without entering web-config
// mode, FireBird-web-tool style: settings are written straight into the RAM
// copy of HMLAnalogOptions (the addon re-reads it every frame) and are only
// persisted to flash on an explicit SAVE command.
//
// Wire protocol (all values little-endian int32 unless noted):
//   Feature report 0x60 (host -> device, 63 bytes):
//     [0]=command
//       0x01 SET_PARAM: [1]=target [2]=paramId [3]=index [4..7]=value
//       0x02 SAVE:      persist current RAM config to flash
//       0x04 REBOOT:    [1]=0 normal, 1 BOOTSEL (UF2), 2 web-config, 3 find out
//                       the host again (v7)
//       0x05 SET_INPUT_MODE: [1]=InputMode enum value; saves and reboots
//       0x03 SELECT:    choose what the next 0x61 GET returns
//               [1]=0x00 INFO
//               [1]=0x01 RAW    (live raw ADC + processed stick output)
//               [1]=0x02 PARAM: [2]=target [3]=paramId [4]=index
//               [1]=0x03 DUMP:  [2]=target [3]=page (9 params per page)
//               [1]=0x05 USBSTATS (report timing diagnostics)
//               [1]=0x06 STICKVEC (pre-curve stick vectors)
//   Feature report 0x61 (device -> host, 63 bytes): response, [0] echoes the
//   selected page type (0xFF if the selection was invalid).
//
// target: 0 = left stick, 1 = right stick, 2 = HMLAnalogOptions globals.
// paramId is the proto field number in HMLStickOptions / HMLAnalogOptions;
// index addresses elements of repeated fields (0 for scalars).

#ifndef _HMLConfigChannel_H_
#define _HMLConfigChannel_H_

#include <stdint.h>
#include "enums.pb.h"
#include "gpusbfunction.h"
#include "inputmodes.h"

namespace HMLConfigChannel {

// InputMode values that can be selected from the config tool / mode combos
inline bool isSelectableInputMode(int32_t mode) {
    return mode >= 0 && mode != INPUT_MODE_CONFIG && inputModeAttributes((InputMode)mode) != nullptr;
}

// Old tools still offer P5General (16), which is now part of the PS5 mode
inline int32_t currentInputMode(int32_t mode) { return mode == 16 ? INPUT_MODE_PS5 : mode; }

constexpr uint8_t REPORT_SET = 0x60;
constexpr uint8_t REPORT_GET = 0x61;
// v2: REBOOT / SET_INPUT_MODE commands, INFO carries current input mode
// v3: global params 25-28, the modes of the Share+Options+face-button combos
// v4 (shared with the converter firmware): INFO [10] = board kind, SELECT
//     page 0x04 HOST and commands 0x06-0x08 (gate calibration) belong to the
//     converter; a pad answers HOST as invalid and ignores those commands
// v5 (pad): RAW page [40..47] = loop avg / loop max (last 1s) / ADC acquire
//     time / sample age at stick processing, all u16 microseconds;
//     [48..51] ADC outlier frames, [52..55] published-value spikes (u32),
//     [56] median window size
//   SELECT page 0x05 USBSTATS (last 1s window, u16 each from [1]): frames,
//     reads, read phase avg/min/max us, arm->read avg/max us, ADC data->read
//     avg/max us, replacements, deferrals, loop avg/max us, ADC acquire us
//   SELECT page 0x06 STICKVEC: [1]=valid, then per stick (left, right) two
//     int16 = the pre-curve stick vector x,y scaled by 32767 (what the angle
//     map sees; used by the 8-direction angle calibration)
//   stick params 46-48 curvesX/curvesY/curvesCount (4 custom curve slots,
//     tenths of a percent, index = slot*10+point), 49 oversampling
// v6 (pad): P5General (16) is part of PS5; params 25-28 also set the modes the
//     buttons select when held at boot
// v7 (pad): global param 29 autoInputMode (find out the host at power-on and
//     use its mode), REBOOT target 3, INFO [16..47] = firmware version string
constexpr uint8_t PROTOCOL_VERSION = 7;

// What kind of board the tool is talking to (INFO [10], v4+)
enum HMLBoardKind : uint8_t {
    HML_BOARD_PAD = 0,        // sticks come from the on-board ADS8332
    HML_BOARD_CONVERTER = 1,  // sticks come from a controller on the USB host
};

// Handle a SET_REPORT (feature) with report id REPORT_SET
void handleSet(const uint8_t *buffer, uint16_t bufsize);

// Handle a GET_REPORT (feature) with report id REPORT_GET.
// Fills buffer (up to reqlen) and returns the number of bytes written.
uint16_t handleGet(uint8_t *buffer, uint16_t reqlen);

} // namespace HMLConfigChannel

// The channel's HID interface. It follows every input mode except PS5, Xbox
// One and the original Xbox, whose consoles check the descriptors strictly.
// Settings are shared, so those are tuned from another mode. XInput takes the
// PC-only composite identity for it.
class HMLConfigFunction : public GPUSBFunction {
public:
    HMLConfigFunction(HMLConfigFunction const&) = delete;
    void operator=(HMLConfigFunction const&) = delete;
    static HMLConfigFunction& getInstance() {
        static HMLConfigFunction instance;
        return instance;
    }

    USBFunctionSetting setting(InputMode mode) override;
    const uint8_t* getReportDescriptor() override;
    uint16_t getReportDescriptorLength() override;
    bool hasOutEndpoint() override { return false; }
    bool allowsConsoleModes() override { return true; }
    // Everything runs over EP0 feature reports; the endpoint only exists
    // because HID requires one
    uint8_t getInterval() override { return 10; }
    uint16_t getReport(uint8_t report_id, hid_report_type_t report_type, uint8_t* buffer, uint16_t reqlen) override;
    void setReport(uint8_t report_id, hid_report_type_t report_type, const uint8_t* buffer, uint16_t bufsize) override;

private:
    HMLConfigFunction() = default;
};

#endif
