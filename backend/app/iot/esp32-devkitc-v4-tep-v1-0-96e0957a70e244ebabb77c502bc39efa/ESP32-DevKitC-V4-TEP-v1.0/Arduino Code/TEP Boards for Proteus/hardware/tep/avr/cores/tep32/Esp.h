/* TEP Boards for Proteus - the ESP object of the Arduino-ESP32 core (ESP.restart(), ESP.getChipModel(), ...).
 * The chip answers as the board's ESP32 (model, cores, 240 MHz, 4 MB flash, MAC from the board model); the memory figures are
 * the hidden AVR's real ones (8 KB RAM, 256 KB flash) - the simulation's true limits.
 * The Engineering Projects - www.TheEngineeringProjects.com
 */
#ifndef TEP_ESP_H
#define TEP_ESP_H

#include <stdint.h>

class EspClass {
public:
    void restart();
    uint32_t getHeapSize();
    uint32_t getFreeHeap();
    uint32_t getMinFreeHeap();
    uint32_t getMaxAllocHeap();
    uint32_t getPsramSize() { return 0; }
    uint32_t getFreePsram() { return 0; }
    const char *getChipModel();
    uint8_t getChipRevision() { return 1; }
    uint8_t getChipCores() { return 2; }
    uint32_t getCpuFreqMHz() { return 240; }
    uint32_t getCycleCount();
    const char *getSdkVersion() { return "v4.4.7 (TEP Proteus)"; }
    const char *getCoreVersion() { return "TEP Boards for Proteus 1.0"; }
    uint32_t getFlashChipSize() { return 4194304UL; }
    uint32_t getFlashChipSpeed() { return 40000000UL; }
    uint8_t getFlashChipMode() { return 2; }
    uint32_t getSketchSize();
    uint32_t getFreeSketchSpace();
    uint64_t getEfuseMac();
    void deepSleep(uint64_t time_us);
};

extern EspClass ESP;

#endif
