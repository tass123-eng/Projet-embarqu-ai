/* TEP Boards for Proteus - WiFiUDP (see WiFiUdp.h).
 * The Engineering Projects - www.TheEngineeringProjects.com - MIT licence.
 */
#include "WiFiUdp.h"
#include "tep_wifi_link.h"

bool WiFiUDP::ensure()
{
    if (_sock >= 0) return true;
    _sock = tw_open(1, 0, 0, _localPort, NULL);
    return _sock >= 0;
}

uint8_t WiFiUDP::begin(uint16_t port)
{
    stop();
    _localPort = port;
    return ensure() ? 1 : 0;
}

void WiFiUDP::stop()
{
    if (_sock >= 0) tw_close(_sock);
    _sock = -1; _open = false; _left = 0; _peek = -1; _txLen = 0;
}

int WiFiUDP::beginPacket(IPAddress ip, uint16_t port)
{
    if (!ensure()) return 0;
    _txIp = (uint32_t)ip; _txPort = port; _txLen = 0;
    return 1;
}

int WiFiUDP::beginPacket(const char *host, uint16_t port)
{
    uint32_t ip;
    if (!tw_dns(host, &ip)) return 0;
    return beginPacket(IPAddress(ip), port);
}

int WiFiUDP::beginPacket() { return beginPacket(IPAddress(_rip), _rport); }

size_t WiFiUDP::write(uint8_t b) { return write(&b, 1); }

size_t WiFiUDP::write(const uint8_t *buf, size_t size)
{
    size_t n = 0;
    while (n < size && _txLen < sizeof _tx) _tx[_txLen++] = buf[n++];
    return n;
}

int WiFiUDP::endPacket()
{
    if (_sock < 0) return 0;
    const bool ok = tw_udpSendTo(_sock, _txIp, _txPort, _tx, _txLen);
    _txLen = 0;
    return ok ? 1 : 0;
}

int WiFiUDP::parsePacket()
{
    if (_sock < 0) return 0;
    uint32_t ip = 0; uint16_t port = 0;
    const uint16_t n = tw_udpNext(_sock, _open, &ip, &port);       /* drop the one being read, look at the next */
    _open = n > 0; _left = n; _peek = -1;
    if (n) { _rip = ip; _rport = port; }
    return n;
}

int WiFiUDP::read()
{
    uint8_t b;
    return read(&b, 1) == 1 ? b : -1;
}

int WiFiUDP::read(unsigned char *buf, size_t len)
{
    if (_sock < 0 || !_open || !len) return -1;
    size_t got = 0;
    if (_peek >= 0) { buf[got++] = (uint8_t)_peek; _peek = -1; }
    while (got < len && _left > 0) {
        size_t want = len - got;
        if (want > 250) want = 250;
        int n = tw_read(_sock, buf + got, (uint8_t)want);
        if (n <= 0) break;
        got += n; _left -= n;
    }
    return got ? (int)got : -1;
}

int WiFiUDP::peek()
{
    if (_peek < 0) {
        if (!_open || !_left) return -1;
        uint8_t b;
        if (tw_read(_sock, &b, 1) != 1) return -1;
        _peek = b; --_left;
    }
    return _peek;
}
