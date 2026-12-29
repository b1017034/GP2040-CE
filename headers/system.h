#ifndef SYSTEM_H_
#define SYSTEM_H_

#include <cstdint>

namespace System {
    // Returns the size of on-board flash memory reserved by the config
    uint32_t getTotalFlash();
    // Returns the amount of on-board flash memory used by the firmware in bytes
    uint32_t getUsedFlash();
    // Returns the amount of physical flash memory on the board
    uint32_t getPhysicalFlash();
    // Returns the amount of memory used for static allocations in bytes
    uint32_t getStaticAllocs();
    // Returns the total size of heap memory in bytes
    uint32_t getTotalHeap();
    // Returns the about of heap memory currently allocated in bytes
    uint32_t getUsedHeap();

    enum class BootMode : uint32_t {
        DEFAULT = 0,
        GAMEPAD = 0x43d566cd,
        WEBCONFIG = 0xe77784a5,
        USB = 0xf737e4e1,
        DETECT = 0x5b1d93c6, // find out the host again, as at power-on
    };

    // Reboots the device and places the supplied BootMode value in a watchdog scratch register
    // This value can be retrieved after reboot by client code, which can then take the required actions
    // core1Running: false while core 1 has not been launched yet
    void reboot(BootMode bootMode, bool core1Running = true);
    // Retrieves the BootMode value from the watchdog scratch register and resets its value to BootMode::DEFAULT
    BootMode takeBootMode();
}

#endif
