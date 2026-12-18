/* TEP Boards for Proteus - WiFiMulti: tries the listed networks in turn until one joins (up to 4).
 * The Engineering Projects - www.TheEngineeringProjects.com - MIT licence.
 */
#ifndef TEP_WIFI_MULTI_H
#define TEP_WIFI_MULTI_H
#include "WiFi.h"

class WiFiMulti {
public:
    bool addAP(const char *ssid, const char *pass = NULL) {
        if (_n >= 4) return false;
        _ssid[_n] = ssid; _pass[_n] = pass ? pass : ""; ++_n;
        return true;
    }
    uint8_t run(uint32_t connectTimeout = 5000) {
        if (WiFi.status() == WL_CONNECTED) return WL_CONNECTED;
        for (uint8_t i = 0; i < _n; ++i) {
            WiFi.begin(_ssid[i], _pass[i]);
            if (WiFi.waitForConnectResult(connectTimeout) == WL_CONNECTED) return WL_CONNECTED;
        }
        return WiFi.status();
    }
private:
    const char *_ssid[4];
    const char *_pass[4];
    uint8_t _n = 0;
};
#endif
