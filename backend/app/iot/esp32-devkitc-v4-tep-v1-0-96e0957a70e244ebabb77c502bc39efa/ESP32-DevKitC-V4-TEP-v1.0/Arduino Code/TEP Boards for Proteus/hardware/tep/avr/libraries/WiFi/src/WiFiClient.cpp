/* TEP Boards for Proteus - WiFiClient (see WiFiClient.h).
 * The Engineering Projects - www.TheEngineeringProjects.com - MIT licence.
 */
#include "WiFiClient.h"
#include "tep32_private.h"
#include "tep_wifi_link.h"

uint8_t tw_refs[TL_SOCKETS];

void tw_ref(int8_t sock) { if (sock >= 0 && sock < TL_SOCKETS) ++tw_refs[sock]; }
void tw_unref(int8_t sock)
{
    if (sock < 0 || sock >= TL_SOCKETS || !tw_refs[sock]) return;
    if (--tw_refs[sock] == 0) tw_close(sock);
}

WiFiClient::WiFiClient(int8_t sock) : _sock(sock) { tw_ref(_sock); }
WiFiClient::WiFiClient(const WiFiClient &o) : Client(), _sock(o._sock), _peek(o._peek), _connectTimeout(o._connectTimeout) { tw_ref(_sock); }
WiFiClient &WiFiClient::operator=(const WiFiClient &o)
{
    if (this == &o) return *this;
    tw_ref(o._sock);
    release();
    _sock = o._sock; _peek = o._peek; _connectTimeout = o._connectTimeout;
    return *this;
}
WiFiClient::~WiFiClient() { release(); }
void WiFiClient::release() { if (_sock >= 0) { tw_unref(_sock); _sock = -1; } _peek = -1; }

int WiFiClient::open(uint32_t ip, const char *host, uint16_t port, int32_t timeout_ms)
{
    release();
    int8_t s = tw_open(0, ip, port, 0, host);
    if (s < 0) return 0;
    _sock = s; tw_ref(s);
    const uint32_t start = millis();
    const uint32_t limit = timeout_ms > 0 ? (uint32_t)timeout_ms : _connectTimeout;
    for (;;) {
        const uint8_t st = tw_state(s);
        if (st == TS_CONNECTED) return 1;
        if (st != TS_CONNECTING) break;
        if (millis() - start >= limit + 1000) break;
        delay(1);
    }
    release();
    return 0;
}

int WiFiClient::connect(IPAddress ip, uint16_t port) { return open((uint32_t)ip, NULL, port, -1); }
int WiFiClient::connect(IPAddress ip, uint16_t port, int32_t timeout_ms) { return open((uint32_t)ip, NULL, port, timeout_ms); }
int WiFiClient::connect(const char *host, uint16_t port) { return open(0, host, port, -1); }
int WiFiClient::connect(const char *host, uint16_t port, int32_t timeout_ms) { return open(0, host, port, timeout_ms); }

size_t WiFiClient::write(uint8_t b) { return write(&b, 1); }

size_t WiFiClient::write(const uint8_t *buf, size_t size)
{
    if (_sock < 0) return 0;
    size_t done = 0;
    while (done < size) {
        size_t n = size - done;
        if (n > TW_CHUNK) n = TW_CHUNK;
        if (!tw_send(_sock, buf + done, n, false)) { setWriteError(); break; }
        done += n;
    }
    return done;
}

size_t WiFiClient::write_P(PGM_P buf, size_t size)
{
    if (_sock < 0) return 0;
    size_t done = 0;
    while (done < size) {
        size_t n = size - done;
        if (n > TW_CHUNK) n = TW_CHUNK;
        if (!tw_send(_sock, (const uint8_t *)buf + done, n, true)) { setWriteError(); break; }
        done += n;
    }
    return done;
}

int WiFiClient::available()
{
    if (_sock < 0) return 0;
    return tw_avail(_sock) + (_peek >= 0 ? 1 : 0);
}

int WiFiClient::read()
{
    if (_sock < 0) return -1;
    if (_peek >= 0) { int c = _peek; _peek = -1; return c; }
    uint8_t b;
    return tw_read(_sock, &b, 1) == 1 ? b : -1;
}

int WiFiClient::read(uint8_t *buf, size_t size)
{
    if (_sock < 0 || !size) return -1;
    size_t got = 0;
    if (_peek >= 0) { buf[got++] = (uint8_t)_peek; _peek = -1; }
    while (got < size) {
        size_t want = size - got;
        if (want > 250) want = 250;
        int n = tw_read(_sock, buf + got, (uint8_t)want);
        if (n <= 0) break;
        got += n;
    }
    return got ? (int)got : -1;
}

int WiFiClient::peek()
{
    if (_peek < 0) { int c = read(); if (c < 0) return -1; _peek = c; }
    return _peek;
}

void WiFiClient::stop()
{
    if (_sock < 0) return;
    tw_close(_sock);
    tw_refs[_sock] = 0;
    _sock = -1; _peek = -1;
}

uint8_t WiFiClient::connected()
{
    if (_sock < 0) return 0;
    const uint8_t st = tw_state(_sock);
    if (st == TS_CONNECTED) return 1;
    return available() > 0;                                       /* closed by the peer: still readable (as the ESP32) */
}

IPAddress WiFiClient::remoteIP() { uint8_t r[8]; if (_sock < 0 || !tw_peer(_sock, r)) return IPAddress((uint32_t)0); return IPAddress(r[0], r[1], r[2], r[3]); }
uint16_t WiFiClient::remotePort() { uint8_t r[8]; if (_sock < 0 || !tw_peer(_sock, r)) return 0; return (uint16_t)(r[4] | (r[5] << 8)); }
IPAddress WiFiClient::localIP() { extern IPAddress tw_localIP(); return tw_localIP(); }
uint16_t WiFiClient::localPort() { uint8_t r[8]; if (_sock < 0 || !tw_peer(_sock, r)) return 0; return (uint16_t)(r[6] | (r[7] << 8)); }
