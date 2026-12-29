#include <algorithm>
#include "drivers/shared/HMLConfigChannel.h"

#include <string.h>
#include <stddef.h>

#include "tusb.h"
#include "storagemanager.h"
#include "eventmanager.h"
#include "events/GPStorageSaveEvent.h"
#include "events/GPRestartEvent.h"
#include "addons/hml_analog.h"
#include "config.pb.h"
#include "BoardConfig.h"
#include "version.h"

#ifndef HML_ANALOG_ENABLED
#define HML_ANALOG_ENABLED 0
#endif

namespace {

// PK_MODE: an InputMode in GamepadOptions, whatever the target's struct
// PK_PAD_BOOL: a bool there
enum ParamKind : uint8_t { PK_U32, PK_I32, PK_BOOL, PK_MODE, PK_PAD_BOOL };

struct ParamDef {
    uint8_t id;         // proto field number
    ParamKind kind;
    uint16_t offset;    // offsetof(struct, field); repeated: offset of element 0
    uint16_t auxOffset; // scalar: offsetof(has_flag); repeated: offsetof(field_count)
    uint8_t maxCount;   // 0 = scalar, else repeated capacity
};

#define P_SCALAR(st, id, field, kind) \
    { id, kind, (uint16_t)offsetof(st, field), (uint16_t)offsetof(st, has_##field), 0 }
#define P_ARRAY(st, id, field, kind, maxc) \
    { id, kind, (uint16_t)offsetof(st, field), (uint16_t)offsetof(st, field##_count), maxc }

static const ParamDef stickParams[] = {
    P_SCALAR(HMLStickOptions,  1, calMinX, PK_U32),
    P_SCALAR(HMLStickOptions,  2, calCenterX, PK_U32),
    P_SCALAR(HMLStickOptions,  3, calMaxX, PK_U32),
    P_SCALAR(HMLStickOptions,  4, calMinY, PK_U32),
    P_SCALAR(HMLStickOptions,  5, calCenterY, PK_U32),
    P_SCALAR(HMLStickOptions,  6, calMaxY, PK_U32),
    P_SCALAR(HMLStickOptions,  7, innerDeadzone, PK_U32),
    P_SCALAR(HMLStickOptions,  8, outerDeadzone, PK_U32),
    P_SCALAR(HMLStickOptions,  9, curvePreset, PK_U32),
    P_SCALAR(HMLStickOptions, 10, curvePointCount, PK_U32),
    P_ARRAY (HMLStickOptions, 11, curveX, PK_U32, 10),
    P_ARRAY (HMLStickOptions, 12, curveY, PK_U32, 10),
    P_SCALAR(HMLStickOptions, 13, rcFilterStrength, PK_I32),
    P_SCALAR(HMLStickOptions, 14, rcSnapback, PK_U32),
    P_SCALAR(HMLStickOptions, 15, rcAdvanced, PK_BOOL),
    P_SCALAR(HMLStickOptions, 16, rcCurvePointCount, PK_U32),
    P_ARRAY (HMLStickOptions, 17, rcCurveX, PK_U32, 7),
    P_ARRAY (HMLStickOptions, 18, rcCurveY, PK_I32, 7),
    P_SCALAR(HMLStickOptions, 19, rcVelocityMult100, PK_U32),
    P_SCALAR(HMLStickOptions, 20, invertX, PK_BOOL),
    P_SCALAR(HMLStickOptions, 21, invertY, PK_BOOL),
    P_SCALAR(HMLStickOptions, 22, diagScaleX, PK_U32),
    P_SCALAR(HMLStickOptions, 23, diagScaleY, PK_U32),
    P_SCALAR(HMLStickOptions, 24, noiseSuppress, PK_BOOL),
    P_SCALAR(HMLStickOptions, 25, noiseX, PK_U32),
    P_SCALAR(HMLStickOptions, 26, noiseY, PK_U32),
    P_SCALAR(HMLStickOptions, 27, scaleUp, PK_U32),
    P_SCALAR(HMLStickOptions, 28, scaleDown, PK_U32),
    P_SCALAR(HMLStickOptions, 29, scaleLeft, PK_U32),
    P_SCALAR(HMLStickOptions, 30, scaleRight, PK_U32),
    P_SCALAR(HMLStickOptions, 31, innerX, PK_U32),
    P_SCALAR(HMLStickOptions, 32, innerY, PK_U32),
    P_SCALAR(HMLStickOptions, 33, outerX, PK_U32),
    P_SCALAR(HMLStickOptions, 34, outerY, PK_U32),
    P_SCALAR(HMLStickOptions, 35, antiX, PK_U32),
    P_SCALAR(HMLStickOptions, 36, antiY, PK_U32),
    P_SCALAR(HMLStickOptions, 37, resolution, PK_U32),
    P_SCALAR(HMLStickOptions, 38, delayMs, PK_U32),
    P_SCALAR(HMLStickOptions, 39, angleOffset100, PK_I32),
    P_SCALAR(HMLStickOptions, 40, angleSnap, PK_U32),
    P_SCALAR(HMLStickOptions, 41, angleMapCount, PK_U32),
    P_ARRAY (HMLStickOptions, 42, angleMapIn100, PK_I32, 16),
    P_ARRAY (HMLStickOptions, 43, angleMapOut100, PK_I32, 16),
    P_ARRAY (HMLStickOptions, 44, angleMapDz100, PK_U32, 16),
    P_SCALAR(HMLStickOptions, 45, angleMapEnable, PK_U32),
    P_ARRAY (HMLStickOptions, 46, curvesX, PK_U32, 40),
    P_ARRAY (HMLStickOptions, 47, curvesY, PK_U32, 40),
    P_ARRAY (HMLStickOptions, 48, curvesCount, PK_U32, 4),
    P_SCALAR(HMLStickOptions, 49, oversampling, PK_U32),
};

static const ParamDef globalParams[] = {
    P_SCALAR(HMLAnalogOptions,  1, enabled, PK_BOOL),
    P_SCALAR(HMLAnalogOptions,  2, chLX, PK_I32),
    P_SCALAR(HMLAnalogOptions,  3, chLY, PK_I32),
    P_SCALAR(HMLAnalogOptions,  4, chRX, PK_I32),
    P_SCALAR(HMLAnalogOptions,  5, chRY, PK_I32),
    P_SCALAR(HMLAnalogOptions,  6, chPsButton, PK_I32),
    P_SCALAR(HMLAnalogOptions,  7, psThreshold, PK_U32),
    P_SCALAR(HMLAnalogOptions,  8, psActiveHigh, PK_BOOL),
    P_SCALAR(HMLAnalogOptions, 16, l3Threshold, PK_U32),
    P_SCALAR(HMLAnalogOptions, 17, l3ActiveHigh, PK_BOOL),
    P_SCALAR(HMLAnalogOptions, 19, r3Threshold, PK_U32),
    P_SCALAR(HMLAnalogOptions, 20, r3ActiveHigh, PK_BOOL),
    P_SCALAR(HMLAnalogOptions, 21, lightbarEnabled, PK_BOOL),
    P_SCALAR(HMLAnalogOptions, 23, lightbarBrightness, PK_U32),
    P_SCALAR(HMLAnalogOptions, 24, lightbarColor, PK_U32),
    P_SCALAR(GamepadOptions, 25, inputModeB1, PK_MODE),
    P_SCALAR(GamepadOptions, 26, inputModeB2, PK_MODE),
    P_SCALAR(GamepadOptions, 27, inputModeB3, PK_MODE),
    P_SCALAR(GamepadOptions, 28, inputModeB4, PK_MODE),
    P_SCALAR(GamepadOptions, 29, autoInputMode, PK_PAD_BOOL),
};

// target 0/1/2 -> (base pointer, table, table size); returns false if invalid
static bool resolveTarget(uint8_t target, uint8_t *&base, const ParamDef *&table, size_t &tableLen) {
    HMLAnalogOptions &opts = Storage::getInstance().getAddonOptions().hmlAnalogOptions;
    switch (target) {
    case 0:
        opts.has_leftStick = true;
        base = (uint8_t *)&opts.leftStick;
        table = stickParams; tableLen = sizeof(stickParams) / sizeof(stickParams[0]);
        return true;
    case 1:
        opts.has_rightStick = true;
        base = (uint8_t *)&opts.rightStick;
        table = stickParams; tableLen = sizeof(stickParams) / sizeof(stickParams[0]);
        return true;
    case 2:
        base = (uint8_t *)&opts;
        table = globalParams; tableLen = sizeof(globalParams) / sizeof(globalParams[0]);
        return true;
    default:
        return false;
    }
}

static const ParamDef *findParam(const ParamDef *table, size_t tableLen, uint8_t id) {
    for (size_t i = 0; i < tableLen; i++)
        if (table[i].id == id)
            return &table[i];
    return nullptr;
}

static bool readParam(const uint8_t *base, const ParamDef &def, uint8_t index, int32_t &out) {
    if (def.maxCount == 0) {
        if (index != 0) return false;
    } else if (index >= def.maxCount) {
        return false;
    }
    if (def.kind == PK_MODE || def.kind == PK_PAD_BOOL)
        base = (const uint8_t *)&Storage::getInstance().getGamepadOptions();
    const uint8_t *p = base + def.offset;
    switch (def.kind) {
    case PK_MODE:
    case PK_U32: out = (int32_t)((const uint32_t *)p)[index]; return true;
    case PK_I32: out = ((const int32_t *)p)[index]; return true;
    case PK_PAD_BOOL:
    case PK_BOOL: out = ((const bool *)p)[index] ? 1 : 0; return true;
    }
    return false;
}

static bool writeParam(uint8_t *base, const ParamDef &def, uint8_t index, int32_t value) {
    if (def.maxCount == 0) {
        if (index != 0) return false;
    } else if (index >= def.maxCount) {
        return false;
    }
    if (def.kind == PK_MODE) {
        value = HMLConfigChannel::currentInputMode(value);
        if (value != -1 && !HMLConfigChannel::isSelectableInputMode(value)) return false;
        base = (uint8_t *)&Storage::getInstance().getGamepadOptions();
    } else if (def.kind == PK_PAD_BOOL) {
        base = (uint8_t *)&Storage::getInstance().getGamepadOptions();
    }
    uint8_t *p = base + def.offset;
    switch (def.kind) {
    case PK_MODE:
    case PK_U32: ((uint32_t *)p)[index] = (uint32_t)value; break;
    case PK_I32: ((int32_t *)p)[index] = value; break;
    case PK_PAD_BOOL:
    case PK_BOOL: ((bool *)p)[index] = (value != 0); break;
    }
    if (def.maxCount == 0) {
        *(bool *)(base + def.auxOffset) = true; // has_ flag
    } else {
        // grow the nanopb element count to cover the written index
        pb_size_t *count = (pb_size_t *)(base + def.auxOffset);
        if (*count <= index) *count = index + 1;
    }
    return true;
}

// Pending GET selection, set by SELECT and consumed (repeatedly) by handleGet
struct Selection {
    uint8_t page = 0x00; // INFO
    uint8_t target = 0;
    uint8_t paramId = 0;
    uint8_t index = 0;
};
static Selection selection;

static void put32(uint8_t *p, int32_t v) {
    p[0] = v & 0xFF; p[1] = (v >> 8) & 0xFF; p[2] = (v >> 16) & 0xFF; p[3] = (v >> 24) & 0xFF;
}
static void put16(uint8_t *p, uint16_t v) {
    p[0] = v & 0xFF; p[1] = (v >> 8) & 0xFF;
}
static int32_t get32(const uint8_t *p) {
    return (int32_t)(p[0] | (p[1] << 8) | (p[2] << 16) | ((uint32_t)p[3] << 24));
}

constexpr uint8_t RESP_LEN = 63;
constexpr uint8_t DUMP_PER_PAGE = 9; // 9 x (id, idx, i32) = 54 bytes + header

} // namespace

namespace HMLConfigChannel {

void handleSet(const uint8_t *buffer, uint16_t bufsize) {
    if (bufsize < 1) return;

    switch (buffer[0]) {
    case 0x01: { // SET_PARAM
        if (bufsize < 8) return;
        uint8_t *base; const ParamDef *table; size_t tableLen;
        if (!resolveTarget(buffer[1], base, table, tableLen)) return;
        const ParamDef *def = findParam(table, tableLen, buffer[2]);
        if (def == nullptr) return;
        writeParam(base, *def, buffer[3], get32(buffer + 4));
        break;
    }
    case 0x02: // SAVE (deferred to the main loop via the storage-save event)
        EventManager::getInstance().triggerEvent(new GPStorageSaveEvent(true));
        break;
    case 0x03: // SELECT
        if (bufsize < 2) return;
        selection.page = buffer[1];
        selection.target = (bufsize > 2) ? buffer[2] : 0;
        selection.paramId = (bufsize > 3) ? buffer[3] : 0;
        selection.index = (bufsize > 4) ? buffer[4] : 0;
        break;
    case 0x04: { // REBOOT (deferred to the main loop via the restart event)
        if (bufsize < 2) return;
        System::BootMode mode = System::BootMode::DEFAULT;
        if (buffer[1] == 1) mode = System::BootMode::USB;       // BOOTSEL / UF2
        else if (buffer[1] == 2) mode = System::BootMode::WEBCONFIG;
        else if (buffer[1] == 3) mode = System::BootMode::DETECT;
        EventManager::getInstance().triggerEvent(new GPRestartEvent(mode));
        break;
    }
    case 0x05: { // SET_INPUT_MODE: persist and reboot into the new driver
        if (bufsize < 2) return;
        const int32_t mode = currentInputMode(buffer[1]);
        if (!isSelectableInputMode(mode)) return;
        GamepadOptions &gamepadOptions = Storage::getInstance().getGamepadOptions();
        gamepadOptions.inputMode = (InputMode)mode;
        EventManager::getInstance().triggerEvent(new GPStorageSaveEvent(true, true));
        break;
    }
    default:
        break;
    }
}

uint16_t handleGet(uint8_t *buffer, uint16_t reqlen) {
    if (reqlen < RESP_LEN) return 0;
    memset(buffer, 0, RESP_LEN);
    buffer[0] = 0xFF; // invalid marker unless a branch below succeeds

    switch (selection.page) {
    case 0x00: { // INFO
        buffer[0] = 0x00;
        buffer[1] = 'H'; buffer[2] = 'M'; buffer[3] = 'L'; buffer[4] = 'C';
        buffer[5] = PROTOCOL_VERSION;
        buffer[6] = (uint8_t)(sizeof(stickParams) / sizeof(stickParams[0]));
        buffer[7] = (uint8_t)(sizeof(globalParams) / sizeof(globalParams[0]));
        buffer[8] = DUMP_PER_PAGE;
        buffer[9] = (uint8_t)Storage::getInstance().getGamepadOptions().inputMode;
        buffer[10] = HML_BOARD_PAD;
        strncpy((char *)buffer + 16, GP2040VERSION, 32);
        break;
    }
    case 0x01: { // RAW: live ADC channels + processed stick output
        buffer[0] = 0x01;
        buffer[1] = HMLAnalogAddon::rawValid ? 1 : 0;
        for (int i = 0; i < ADS8332_CHANNEL_COUNT && i < 8; i++)
            put16(buffer + 2 + i * 2, HMLAnalogAddon::rawChannels[i]);
        put16(buffer + 18, HMLAnalogAddon::rawAdc[0]);
        put16(buffer + 20, HMLAnalogAddon::rawAdc[1]);
        Gamepad *gamepad = Storage::getInstance().GetProcessedGamepad();
        if (gamepad != nullptr) {
            put16(buffer + 22, gamepad->state.lx);
            put16(buffer + 24, gamepad->state.ly);
            put16(buffer + 26, gamepad->state.rx);
            put16(buffer + 28, gamepad->state.ry);
            buffer[30] = gamepad->state.lt;
            buffer[31] = gamepad->state.rt;
        }
        // ADC link diagnostics (warm-reboot debugging)
        if (HMLAnalogAddon::instance != nullptr && HMLAnalogAddon::instance->getAds() != nullptr) {
            ADS8332 *ads = HMLAnalogAddon::instance->getAds();
            buffer[32] = 1; // diag present
            buffer[33] = ads->linkOk ? 1 : 0;
            buffer[34] = ads->scanCompleted ? 1 : 0;
            buffer[35] = (uint8_t)ads->probedCs;
            buffer[36] = ads->probedMode;
            buffer[37] = ads->hwCs ? 1 : 0;
            buffer[38] = ads->stitch ? 1 : 0;
        }
        // v4: pipeline timing (us, little-endian u16)
        put16(buffer + 40, HMLAnalogAddon::timing.loopAvgUs);
        put16(buffer + 42, HMLAnalogAddon::timing.loopMaxUs);
        put16(buffer + 44, HMLAnalogAddon::timing.acquireUs);
        put16(buffer + 46, HMLAnalogAddon::timing.ageUs);
        if (HMLAnalogAddon::instance != nullptr && HMLAnalogAddon::instance->getAds() != nullptr) {
            ADS8332 *ads = HMLAnalogAddon::instance->getAds();
            put32(buffer + 48, (int32_t)ads->outlierFrames);
            put32(buffer + 52, (int32_t)ads->spikes);
            buffer[56] = ADS8332_MEDIAN_WINDOW;
        }
        break;
    }
    case 0x06: { // STICKVEC: pre-curve stick vectors (angle calibration)
        buffer[0] = 0x06;
        buffer[1] = HMLAnalogAddon::rawValid ? 1 : 0;
        for (int i = 0; i < 2; i++) {
            float x = std::clamp(HMLAnalogAddon::preCurveX[i], -1.0f, 1.0f);
            float y = std::clamp(HMLAnalogAddon::preCurveY[i], -1.0f, 1.0f);
            put16(buffer + 2 + i * 4, (uint16_t)(int16_t)(x * 32767.0f));
            put16(buffer + 4 + i * 4, (uint16_t)(int16_t)(y * 32767.0f));
        }
        break;
    }
    case 0x05: { // USBSTATS: report scheduler timing, last 1s window (u16 us / counts)
        buffer[0] = 0x05;
        const HMLTimingStats &t = HMLAnalogAddon::timing;
        const uint16_t v[] = { t.usbFrames, t.usbReads, t.usbPhaseAvgUs, t.usbPhaseMinUs, t.usbPhaseMaxUs,
                               t.usbArmAgeAvgUs, t.usbArmAgeMaxUs, t.usbDataAgeAvgUs, t.usbDataAgeMaxUs,
                               t.usbReplaced, t.usbDeferred, t.loopAvgUs, t.loopMaxUs, t.acquireUs };
        for (size_t i = 0; i < sizeof(v) / sizeof(v[0]); i++) put16(buffer + 1 + i * 2, v[i]);
        break;
    }
    case 0x02: { // PARAM: single value
        uint8_t *base; const ParamDef *table; size_t tableLen;
        if (!resolveTarget(selection.target, base, table, tableLen)) break;
        const ParamDef *def = findParam(table, tableLen, selection.paramId);
        int32_t value;
        if (def == nullptr || !readParam(base, *def, selection.index, value)) break;
        buffer[0] = 0x02;
        buffer[1] = selection.target;
        buffer[2] = selection.paramId;
        buffer[3] = selection.index;
        put32(buffer + 4, value);
        break;
    }
    case 0x03: { // DUMP: page of (id, idx, value) tuples over the expanded table
        uint8_t *base; const ParamDef *table; size_t tableLen;
        if (!resolveTarget(selection.target, base, table, tableLen)) break;
        buffer[0] = 0x03;
        buffer[1] = selection.target;
        buffer[2] = selection.paramId; // page number (reuses the SELECT byte)
        uint32_t skip = (uint32_t)selection.paramId * DUMP_PER_PAGE;
        uint8_t count = 0;
        uint8_t *out = buffer + 4;
        for (size_t i = 0; i < tableLen && count < DUMP_PER_PAGE; i++) {
            uint8_t slots = (table[i].maxCount == 0) ? 1 : table[i].maxCount;
            for (uint8_t idx = 0; idx < slots && count < DUMP_PER_PAGE; idx++) {
                if (skip > 0) { skip--; continue; }
                int32_t value;
                if (!readParam(base, table[i], idx, value)) continue;
                out[0] = table[i].id;
                out[1] = idx;
                put32(out + 2, value);
                out += 6;
                count++;
            }
        }
        buffer[3] = count;
        break;
    }
    default:
        break;
    }
    return RESP_LEN;
}

} // namespace HMLConfigChannel

static const uint8_t reportDescriptor[] = {
    0x06, 0x60, 0xFF,  // Usage Page (Vendor Defined 0xFF60)
    0x09, 0x01,        // Usage (0x01)
    0xA1, 0x01,        // Collection (Application)
    0x85, HMLConfigChannel::REPORT_SET, //   Report ID
    0x09, 0x02,        //   Usage (0x02)
    0x15, 0x00,        //   Logical Minimum (0)
    0x26, 0xFF, 0x00,  //   Logical Maximum (255)
    0x75, 0x08,        //   Report Size (8)
    0x95, 0x3F,        //   Report Count (63)
    0xB1, 0x02,        //   Feature (Data,Var,Abs)
    0x85, HMLConfigChannel::REPORT_GET, //   Report ID
    0x09, 0x03,        //   Usage (0x03)
    0x95, 0x3F,        //   Report Count (63)
    0xB1, 0x02,        //   Feature (Data,Var,Abs)
    0xC0               // End Collection
};

USBFunctionSetting HMLConfigFunction::setting(InputMode mode) {
    // On an HML board the channel stays up with the add-on disabled, so the
    // tool can enable it again
    if (!HML_ANALOG_ENABLED && !Storage::getInstance().getAddonOptions().hmlAnalogOptions.enabled)
        return USBFunctionSetting::OFF;
    switch (mode) {
    case INPUT_MODE_PS5:
    case INPUT_MODE_XBONE:
    case INPUT_MODE_XBOXORIGINAL:
    case INPUT_MODE_CONFIG:
        return USBFunctionSetting::OFF;
    default:
        return USBFunctionSetting::ON;
    }
}

const uint8_t* HMLConfigFunction::getReportDescriptor() { return reportDescriptor; }
uint16_t HMLConfigFunction::getReportDescriptorLength() { return sizeof(reportDescriptor); }

uint16_t HMLConfigFunction::getReport(uint8_t report_id, hid_report_type_t report_type, uint8_t* buffer, uint16_t reqlen) {
    if (report_type != HID_REPORT_TYPE_FEATURE || report_id != HMLConfigChannel::REPORT_GET) return 0;
    return HMLConfigChannel::handleGet(buffer, reqlen);
}

void HMLConfigFunction::setReport(uint8_t report_id, hid_report_type_t report_type, const uint8_t* buffer, uint16_t bufsize) {
    if (report_type == HID_REPORT_TYPE_FEATURE && report_id == HMLConfigChannel::REPORT_SET)
        HMLConfigChannel::handleSet(buffer, bufsize);
}
