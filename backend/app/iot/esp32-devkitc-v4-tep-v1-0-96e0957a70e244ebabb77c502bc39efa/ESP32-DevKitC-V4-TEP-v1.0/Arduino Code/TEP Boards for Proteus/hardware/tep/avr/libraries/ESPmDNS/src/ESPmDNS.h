/* TEP Boards for Proteus - ESPmDNS: MDNS.begin("name") makes the board answer as name.local on the TEP network (the panel's phone
 * and the other ESP32 boards resolve it). The Engineering Projects - www.TheEngineeringProjects.com - MIT licence. */
#ifndef TEP_ESPMDNS_H
#define TEP_ESPMDNS_H
#include <Arduino.h>
#include "tep32_private.h"

class MDNSResponder {
public:
    bool begin(const char *hostName) {
        size_t n = strlen(hostName);
        if (n > 60) n = 60;
        tep_link.req[0] = TL_MDNS; memcpy(tep_link.req + 1, hostName, n); tep_link.req[1 + n] = 0;
        return tl_call((uint16_t)(2 + n)) >= 1 && tep_link.resp[0];
    }
    bool begin(const String &hostName) { return begin(hostName.c_str()); }
    void end() { begin(""); }
    void setInstanceName(const char *) {}
    bool addService(const char *, const char *, uint16_t) { return true; }
    bool addService(const String &, const String &, uint16_t) { return true; }
    bool addServiceTxt(const char *, const char *, const char *, const char *) { return true; }
    void disableArduino() {}
    void enableArduino(uint16_t = 3232, bool = false) {}
};
static MDNSResponder MDNS;
#endif