#ifndef HML_BOARD_CONFIG_H_
#define HML_BOARD_CONFIG_H_

#include "enums.pb.h"
#include "class/hid/hid.h"

#define BOARD_CONFIG_LABEL "HML"

// SPI0: ADS8332 external ADC (sticks) lives here on stock hardware
#define SPI0_ENABLED 1
#define SPI0_PIN_RX  0
#define SPI0_PIN_CS  1
#define SPI0_PIN_SCK 2
#define SPI0_PIN_TX  3

#define DEFAULT_DEBOUNCE_DELAY 5

// Request 1ms USB polling (1000Hz) out of the box; changeable in webconfig
#define DEFAULT_USB_POLL_RATE 1000

// Name of the XInput identity that carries the config channel
#define XINPUT_COMPOSITE_MANUFACTURER "WSK"
#define XINPUT_COMPOSITE_PRODUCT "BirdStrike"

// Real pin mappings extracted from stock GNS firmware (v0.7.12-297 fork)
#define GPIO_PIN_08 GpioAction::BUTTON_PRESS_DOWN
#define GPIO_PIN_09 GpioAction::BUTTON_PRESS_B2
#define GPIO_PIN_12 GpioAction::BUTTON_PRESS_A2
#define GPIO_PIN_13 GpioAction::BUTTON_PRESS_B3
#define GPIO_PIN_14 GpioAction::BUTTON_PRESS_B4
#define GPIO_PIN_15 GpioAction::BUTTON_PRESS_B1
#define GPIO_PIN_16 GpioAction::BUTTON_PRESS_LEFT
#define GPIO_PIN_17 GpioAction::BUTTON_PRESS_RIGHT
#define GPIO_PIN_18 GpioAction::BUTTON_PRESS_S1
#define GPIO_PIN_19 GpioAction::BUTTON_PRESS_S2
#define GPIO_PIN_21 GpioAction::BUTTON_PRESS_R1
#define GPIO_PIN_22 GpioAction::BUTTON_PRESS_L1
#define GPIO_PIN_23 GpioAction::BUTTON_PRESS_UP
// Pins 4-7, 10, 11, 20, 24, 25, 26, 27 intentionally left unmapped:
// getHeldPins probes them with pull-downs to find the FPC PS button line.

// ---- HML Analog addon: ADS8332 sticks + analog PS button + ADC triggers ----
#define HML_ANALOG_ENABLED 1
// ADS8332 channel assignment (adjustable live in webconfig). Verified on
// hardware: LX=ch2 LY=ch1 RX=ch6 RY=ch5, PS on ch4 (active-low).
#define HML_ANALOG_CH_LX 2
#define HML_ANALOG_CH_LY 1
#define HML_ANALOG_CH_RX 6
#define HML_ANALOG_CH_RY 5
#define HML_ANALOG_CH_PS 4
// ch4 also carries R3 (~16400 pressed) via a resistor ladder, so the PS
// threshold must sit below that level (PS pressed reads ~29)
#define HML_ANALOG_PS_THRESHOLD 8000
// Analog triggers on RP2040 ADC: L2 = GPIO29 (ADC3), R2 = GPIO28 (ADC2), as in
// the stock pin map. Measured: both idle at ~2050 (mid-rail) and read ~15 fully
// pressed. GPIO26 is not a trigger (it idles near the rail).
#define HML_ANALOG_LT_ADC_PIN 29
#define HML_ANALOG_RT_ADC_PIN 28
// Stick clicks are ANALOG, on ADS8332 channels shared with other buttons via
// resistor ladders (live-identified): ch3 = L3 (~16460 pressed, 65518 idle),
// ch4 = R3 (~16400 pressed) shared with the SMD PS button (~29 pressed).
#define HML_ANALOG_L3_PIN -1
#define HML_ANALOG_R3_PIN -1
#define HML_ANALOG_CH_L3 3
#define HML_ANALOG_CH_R3 4
// PS threshold must sit BELOW the R3 ladder level
#define HML_ANALOG_PS_THRESHOLD_LADDER 8000

// Trigger calibration: raw ADC counts at rest / fully pressed (pressed pulls low)
#define HML_TRIGGER_LT_IDLE 2050
#define HML_TRIGGER_LT_PRESSED 20
#define HML_TRIGGER_RT_IDLE 2057
#define HML_TRIGGER_RT_PRESSED 20
// Digital L2/R2 fire above this fraction of travel (percent)
#define HML_TRIGGER_DIGITAL_PERCENT 40

// Input mode per button, used both by holding it while plugging in and by
// Share+Options+button: x = XInput, o = PS5 (auth dongle), square = PS4,
// triangle = Switch. R2 (boot only) = PS5.
#define DEFAULT_INPUT_MODE_B1 INPUT_MODE_XINPUT
#define DEFAULT_INPUT_MODE_B2 INPUT_MODE_PS5
#define DEFAULT_INPUT_MODE_B3 INPUT_MODE_PS4
#define DEFAULT_INPUT_MODE_B4 INPUT_MODE_SWITCH
#define DEFAULT_INPUT_MODE_R2 INPUT_MODE_PS5

// USB host port for the PS5 auth dongle (VID 0x2B81 PID 0x0101), wiring taken
// from stock GNS firmware defaults: D+ = GPIO6, D- = GPIO7, no 5V enable pin.
// PS5 mode signs every report through the dongle; without it the console
// never authenticates the controller.
#define USB_PERIPHERAL_ENABLED 1
#define USB_PERIPHERAL_PIN_DPLUS 6
#define USB_PERIPHERAL_PIN_ORDER 0

// Lightbar RGB LED = a single WS2812 on GPIO20 (from stock GNS firmware config
// defaults: ledOptions.dataPin=20). We drive it through a dedicated HML path
// (HMLAnalogAddon), NOT the generic NeoPico/player-LED addon, because that path
// zeroes the lightbar via the player-LED level + animation-brightness gates.
// The dedicated path uses pio1/sm1 (the Pico-PIO-USB host for the PS5 dongle
// owns pio0/sm0-2) and shows the user-configured lightbarColor.
#define HML_LIGHTBAR_ENABLED true
#define HML_LIGHTBAR_PIN 20
#define HML_LIGHTBAR_BRIGHTNESS 128

// Keyboard Mapping Configuration (required defaults)
#define KEY_DPAD_UP     HID_KEY_ARROW_UP
#define KEY_DPAD_DOWN   HID_KEY_ARROW_DOWN
#define KEY_DPAD_RIGHT  HID_KEY_ARROW_RIGHT
#define KEY_DPAD_LEFT   HID_KEY_ARROW_LEFT
#define KEY_BUTTON_B1   HID_KEY_SHIFT_LEFT
#define KEY_BUTTON_B2   HID_KEY_Z
#define KEY_BUTTON_R2   HID_KEY_X
#define KEY_BUTTON_L2   HID_KEY_V
#define KEY_BUTTON_B3   HID_KEY_CONTROL_LEFT
#define KEY_BUTTON_B4   HID_KEY_ALT_LEFT
#define KEY_BUTTON_R1   HID_KEY_SPACE
#define KEY_BUTTON_L1   HID_KEY_C
#define KEY_BUTTON_S1   HID_KEY_5
#define KEY_BUTTON_S2   HID_KEY_1
#define KEY_BUTTON_L3   HID_KEY_EQUAL
#define KEY_BUTTON_R3   HID_KEY_MINUS
#define KEY_BUTTON_A1   HID_KEY_9
#define KEY_BUTTON_A2   HID_KEY_F2
#define KEY_BUTTON_FN   HID_KEY_F1

#endif
