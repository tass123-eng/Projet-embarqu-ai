/* TEP Boards for Proteus - WiFi: the Arduino-ESP32 WiFi API (WiFi, WiFiClient, WiFiServer, WiFiUDP) for the ESP32 boards in
 * Proteus. The board model (TEPNET.DLL) is the radio: it joins the router named by the board's WIFISSID / WIFIPASS properties,
 * shares the TEP network with the other TEP Wi-Fi parts in the design (ESP-01, ...), and answers internet names with the virtual
 * internet host (HTTP on port 80 / 443). The sketch talks to it through the core's link (tep32_link.h).
 * Not here (yet): the soft access point, WPS, ESP-NOW, WiFi events.
 * The Engineering Projects - www.TheEngineeringProjects.com - MIT licence.
 */
#ifndef TEP_WIFI_H
#define TEP_WIFI_H

#include <Arduino.h>
#include <IPAddress.h>
#include "WiFiType.h"
#include "WiFiClient.h"
#include "WiFiServer.h"
#include "WiFiUdp.h"

class WiFiClass {
public:
    wl_status_t begin(const char *ssid, const char *passphrase = NULL, int32_t channel = 0, const uint8_t *bssid = NULL, bool connect = true);
    wl_status_t begin(const String &ssid, const String &passphrase) { return begin(ssid.c_str(), passphrase.c_str()); }
    wl_status_t begin();                                          // the last network again
    wl_status_t status();
    bool isConnected() { return status() == WL_CONNECTED; }
    uint8_t waitForConnectResult(unsigned long timeoutLength = 60000);
    bool disconnect(bool wifioff = false, bool eraseap = false);
    bool reconnect();
    bool mode(wifi_mode_t m);
    wifi_mode_t getMode() { return _mode; }
    bool enableSTA(bool on) { return mode(on ? WIFI_STA : WIFI_OFF); }
    bool setAutoReconnect(bool on) { _autoReconnect = on; return true; }
    bool getAutoReconnect() { return _autoReconnect; }
    bool setAutoConnect(bool) { return true; }
    bool setSleep(bool) { return true; }
    bool setTxPower(int) { return true; }
    bool config(IPAddress local, IPAddress gateway, IPAddress subnet, IPAddress dns1 = (uint32_t)0, IPAddress dns2 = (uint32_t)0);
    bool setHostname(const char *name);
    const char *getHostname() { return _host; }
    IPAddress localIP();
    IPAddress subnetMask();
    IPAddress gatewayIP();
    IPAddress dnsIP(uint8_t n = 0);
    IPAddress broadcastIP();
    String macAddress();
    uint8_t *macAddress(uint8_t *mac);
    String SSID();
    String psk() { return String(_pass); }
    int8_t RSSI();
    uint8_t *BSSID();
    String BSSIDstr();
    int32_t channel();
    int hostByName(const char *host, IPAddress &result);
    // the scan
    int16_t scanNetworks(bool async = false, bool show_hidden = false, bool passive = false, uint32_t max_ms_per_chan = 300, uint8_t channel = 0);
    int16_t scanComplete() { return _scanCount; }
    void scanDelete() { _scanCount = -2; }
    String SSID(uint8_t i);
    int32_t RSSI(uint8_t i);
    wifi_auth_mode_t encryptionType(uint8_t i);
    int32_t channel(uint8_t i);
    String BSSIDstr(uint8_t i);
    // the soft access point (not in V1.0 of the board: the calls answer "no")
    bool softAP(const char *ssid, const char *passphrase = NULL, int channel = 1, int ssid_hidden = 0, int max_connection = 4);
    bool softAPConfig(IPAddress, IPAddress, IPAddress) { return false; }
    bool softAPdisconnect(bool = false) { return true; }
    IPAddress softAPIP() { return IPAddress((uint32_t)0); }
    uint8_t softAPgetStationNum() { return 0; }
    String softAPmacAddress() { return macAddress(); }
    // events: the status can be polled (WiFi.status()); onEvent is accepted and not called in V1.0
    typedef void (*WiFiEventCb)(int event);
    int onEvent(WiFiEventCb, int = 0) { return 0; }
    void removeEvent(int) {}
    void printDiag(Print &p);

private:
    wifi_mode_t _mode = WIFI_STA;
    bool _autoReconnect = true;
    char _ssid[33] = "";
    char _pass[65] = "";
    char _host[24] = "esp32";
    int16_t _scanCount = -2;
    uint8_t _bssid[6] = {};
    bool info(uint8_t *buf);
};

extern WiFiClass WiFi;

#endif
