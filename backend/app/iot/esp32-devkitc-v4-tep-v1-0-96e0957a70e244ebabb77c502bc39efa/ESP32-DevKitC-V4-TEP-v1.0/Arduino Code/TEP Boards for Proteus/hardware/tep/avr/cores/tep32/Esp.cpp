/* TEP Boards for Proteus - the ESP object (see Esp.h).
 * The Engineering Projects - www.TheEngineeringProjects.com
 */
#include "Arduino.h"
#include "tep32_private.h"
#include <string.h>

EspClass ESP;

extern "C" char __data_load_end;

void EspClass::restart() { esp_restart(); }
uint32_t EspClass::getHeapSize() { return RAMEND - RAMSTART + 1; }
uint32_t EspClass::getFreeHeap() { return esp_get_free_heap_size(); }
uint32_t EspClass::getMinFreeHeap() { return esp_get_free_heap_size(); }
uint32_t EspClass::getMaxAllocHeap() { return esp_get_free_heap_size(); }
const char *EspClass::getChipModel() { return "ESP32-D0WDQ6"; }
uint32_t EspClass::getCycleCount() { return micros() * 240UL; }
uint32_t EspClass::getSketchSize() { return pgm_get_far_address(__data_load_end); }
uint32_t EspClass::getFreeSketchSpace() { return 262144UL - getSketchSize(); }
void EspClass::deepSleep(uint64_t time_us) { esp_deep_sleep(time_us); }

uint64_t EspClass::getEfuseMac()
{
    tep_link.req[0] = TL_HELLO; tep_link.req[1] = 0;
    uint64_t mac = 0;
    if (tl_call(2) >= 7)
        for (int8_t k = 6; k >= 1; --k) mac = (mac << 8) | tep_link.resp[k];   /* the ESP32 core's byte order (byte 0 lowest) */
    return mac;
}
