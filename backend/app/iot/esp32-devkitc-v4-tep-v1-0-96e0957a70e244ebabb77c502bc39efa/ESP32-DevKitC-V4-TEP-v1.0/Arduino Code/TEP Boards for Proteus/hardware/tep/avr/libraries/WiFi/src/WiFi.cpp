/* TEP Boards for Proteus - WiFi (see WiFi.h).
 * The Engineering Projects - www.TheEngineeringProjects.com - MIT licence.
 */
#include "WiFi.h"
#include "tep_wifi_link.h"
#include "tep32_private.h"
#include <string.h>

WiFiClass WiFi;

static uint8_t *req() { return tep_link.req; }

bool WiFiClass::info(uint8_t *buf)
{
    req()[0] = TL_WIFI_INFO;
    const uint16_t n = tl_call(1);
    if (n == 0xFFFF || n < 26) return false;
    memcpy(buf, tep_link.resp, n < 60 ? n : 60);
    return true;
}

wl_status_t WiFiClass::begin(const char *ssid, const char *passphrase, int32_t channel, const uint8_t *bssid, bool connect)
{
    (void)channel; (void)bssid;
    if (!ssid || !*ssid) return WL_CONNECT_FAILED;
    strncpy(_ssid, ssid, sizeof _ssid - 1); _ssid[sizeof _ssid - 1] = 0;
    strncpy(_pass, passphrase ? passphrase : "", sizeof _pass - 1); _pass[sizeof _pass - 1] = 0;
    if (_mode == WIFI_OFF || _mode == WIFI_AP) mode(WIFI_STA);
    if (!connect) return status();
    uint8_t *r = req();
    const size_t a = strlen(_ssid), b = strlen(_pass);
    r[0] = TL_WIFI_BEGIN;
    memcpy(r + 1, _ssid, a + 1);
    memcpy(r + 2 + a, _pass, b + 1);
    tl_call((uint16_t)(3 + a + b));
    return WL_DISCONNECTED;
}

wl_status_t WiFiClass::begin() { return _ssid[0] ? begin(_ssid, _pass) : WL_CONNECT_FAILED; }

wl_status_t WiFiClass::status()
{
    if (!tl_alive()) return WL_NO_SHIELD;
    if (_mode == WIFI_OFF) return WL_STOPPED;
    return (wl_status_t)tw_status();
}

uint8_t WiFiClass::waitForConnectResult(unsigned long timeoutLength)
{
    const unsigned long start = millis();
    for (;;) {
        const wl_status_t s = status();
        if (s == WL_CONNECTED || s == WL_CONNECT_FAILED || s == WL_NO_SSID_AVAIL) return s;
        if (millis() - start >= timeoutLength) return s;
        delay(100);
    }
}

bool WiFiClass::disconnect(bool wifioff, bool eraseap)
{
    if (eraseap) { _ssid[0] = 0; _pass[0] = 0; }
    req()[0] = TL_WIFI_DISC; req()[1] = wifioff;
    tl_call(2);
    if (wifioff) _mode = WIFI_OFF;
    return true;
}

bool WiFiClass::reconnect() { disconnect(false); return begin() != WL_CONNECT_FAILED; }

bool WiFiClass::mode(wifi_mode_t m)
{
    _mode = m;
    req()[0] = TL_WIFI_MODE; req()[1] = (uint8_t)m;
    tl_call(2);
    return true;
}

bool WiFiClass::config(IPAddress local, IPAddress gateway, IPAddress subnet, IPAddress dns1, IPAddress dns2)
{
    (void)local; (void)gateway; (void)subnet; (void)dns1; (void)dns2;
    tl_log("WiFi.config(): fixed addresses are not simulated - the router gives the board its DHCP address");
    return true;
}

bool WiFiClass::setHostname(const char *name)
{
    strncpy(_host, name, sizeof _host - 1); _host[sizeof _host - 1] = 0;
    uint8_t *r = req();
    const size_t n = strlen(_host);
    r[0] = TL_WIFI_HOST; memcpy(r + 1, _host, n + 1);
    tl_call((uint16_t)(2 + n));
    return true;
}

IPAddress WiFiClass::localIP() { uint8_t b[60]; return info(b) ? IPAddress(b[1], b[2], b[3], b[4]) : IPAddress((uint32_t)0); }
IPAddress WiFiClass::subnetMask() { uint8_t b[60]; return info(b) ? IPAddress(b[5], b[6], b[7], b[8]) : IPAddress((uint32_t)0); }
IPAddress WiFiClass::gatewayIP() { uint8_t b[60]; return info(b) ? IPAddress(b[9], b[10], b[11], b[12]) : IPAddress((uint32_t)0); }
IPAddress WiFiClass::dnsIP(uint8_t) { uint8_t b[60]; return info(b) ? IPAddress(b[13], b[14], b[15], b[16]) : IPAddress((uint32_t)0); }
IPAddress WiFiClass::broadcastIP() { IPAddress ip = localIP(); if ((uint32_t)ip == 0) return ip; ip[3] = 255; return ip; }

uint8_t *WiFiClass::macAddress(uint8_t *mac)
{
    req()[0] = TL_HELLO; req()[1] = 0;
    if (tl_call(2) >= 7) memcpy(mac, tep_link.resp + 1, 6); else memset(mac, 0, 6);
    return mac;
}

String WiFiClass::macAddress()
{
    uint8_t m[6];
    macAddress(m);
    char b[18];
    snprintf(b, sizeof b, "%02X:%02X:%02X:%02X:%02X:%02X", m[0], m[1], m[2], m[3], m[4], m[5]);
    return String(b);
}

String WiFiClass::SSID() { uint8_t b[60]; return info(b) ? String((const char *)b + 25) : String(); }
int8_t WiFiClass::RSSI() { uint8_t b[60]; return info(b) ? (int8_t)b[17] : 0; }
int32_t WiFiClass::channel() { uint8_t b[60]; return info(b) ? b[18] : 0; }
uint8_t *WiFiClass::BSSID() { uint8_t b[60]; if (info(b)) memcpy(_bssid, b + 19, 6); return _bssid; }

String WiFiClass::BSSIDstr()
{
    const uint8_t *m = BSSID();
    char b[18];
    snprintf(b, sizeof b, "%02X:%02X:%02X:%02X:%02X:%02X", m[0], m[1], m[2], m[3], m[4], m[5]);
    return String(b);
}

int WiFiClass::hostByName(const char *host, IPAddress &result)
{
    uint32_t ip;
    if (!tw_dns(host, &ip)) return 0;
    result = IPAddress(ip);
    return 1;
}

int16_t WiFiClass::scanNetworks(bool async, bool show_hidden, bool passive, uint32_t max_ms_per_chan, uint8_t channel)
{
    (void)show_hidden; (void)passive; (void)max_ms_per_chan; (void)channel;
    req()[0] = TL_WIFI_SCAN;
    if (tl_call(1) < 1) return WIFI_SCAN_FAILED;
    _scanCount = tep_link.resp[0];
    if (!async) delay(1500);                                       /* a real scan takes 1-2 s */
    return _scanCount;
}

static bool scanItem(uint8_t i, uint8_t *out)
{
    tep_link.req[0] = TL_WIFI_SCANITEM; tep_link.req[1] = i;
    const uint16_t n = tl_call(2);
    if (n == 0xFFFF || n < 10) return false;
    memcpy(out, tep_link.resp, n < 48 ? n : 48);
    out[47] = 0;
    return true;
}

String WiFiClass::SSID(uint8_t i) { uint8_t b[48]; return scanItem(i, b) ? String((const char *)b + 9) : String(); }
int32_t WiFiClass::RSSI(uint8_t i) { uint8_t b[48]; return scanItem(i, b) ? (int8_t)b[0] : 0; }
wifi_auth_mode_t WiFiClass::encryptionType(uint8_t i) { uint8_t b[48]; return scanItem(i, b) ? (wifi_auth_mode_t)b[1] : WIFI_AUTH_OPEN; }
int32_t WiFiClass::channel(uint8_t i) { uint8_t b[48]; return scanItem(i, b) ? b[2] : 0; }

String WiFiClass::BSSIDstr(uint8_t i)
{
    uint8_t b[48];
    if (!scanItem(i, b)) return String();
    char s[18];
    snprintf(s, sizeof s, "%02X:%02X:%02X:%02X:%02X:%02X", b[3], b[4], b[5], b[6], b[7], b[8]);
    return String(s);
}

bool WiFiClass::softAP(const char *ssid, const char *passphrase, int channel, int ssid_hidden, int max_connection)
{
    (void)ssid; (void)passphrase; (void)channel; (void)ssid_hidden; (void)max_connection;
    tl_log("WiFi.softAP(): the access point mode is not in this version of the board - use WiFi.begin() with the router");
    return false;
}

void WiFiClass::printDiag(Print &p)
{
    p.print(F("Mode: STA\nChannel: ")); p.println(channel());
    p.print(F("SSID: ")); p.println(SSID());
    p.print(F("IP: ")); p.println(localIP());
    p.print(F("MAC: ")); p.println(macAddress());
}
