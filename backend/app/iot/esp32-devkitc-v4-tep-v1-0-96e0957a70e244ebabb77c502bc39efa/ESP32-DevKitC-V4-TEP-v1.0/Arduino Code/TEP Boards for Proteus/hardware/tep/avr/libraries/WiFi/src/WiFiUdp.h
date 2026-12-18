/* TEP Boards for Proteus - WiFiUDP: UDP on the board's radio (other devices on the TEP network, broadcast, and NTP to
 * pool.ntp.org / time.nist.gov through the internet host). One datagram at a time, as the ESP32's.
 * The Engineering Projects - www.TheEngineeringProjects.com - MIT licence.
 */
#ifndef TEP_WIFI_UDP_H
#define TEP_WIFI_UDP_H

#include <Arduino.h>
#include <Udp.h>
#include <IPAddress.h>

class WiFiUDP : public UDP {
public:
    WiFiUDP() {}
    ~WiFiUDP() { stop(); }
    uint8_t begin(uint16_t port) override;
    uint8_t begin(IPAddress ip, uint16_t port) { (void)ip; return begin(port); }
    uint8_t beginMulticast(IPAddress ip, uint16_t port) override { (void)ip; return begin(port); }
    void stop() override;
    int beginPacket(IPAddress ip, uint16_t port) override;
    int beginPacket(const char *host, uint16_t port) override;
    int beginPacket();                                            /* answer the sender of the last datagram */
    int endPacket() override;
    size_t write(uint8_t b) override;
    size_t write(const uint8_t *buf, size_t size) override;
    using Print::write;
    int parsePacket() override;
    int available() override { return _left; }
    int read() override;
    int read(unsigned char *buf, size_t len) override;
    int read(char *buf, size_t len) override { return read((unsigned char *)buf, len); }
    int peek() override;
    void flush() override {}
    IPAddress remoteIP() override { return IPAddress(_rip); }
    uint16_t remotePort() override { return _rport; }

private:
    int8_t _sock = -1;
    uint16_t _localPort = 0;
    uint32_t _txIp = 0, _rip = 0;
    uint16_t _txPort = 0, _rport = 0, _left = 0;
    bool _open = false;                                           /* a received datagram is being read */
    int16_t _peek = -1;
    uint8_t _tx[96];
    uint8_t _txLen = 0;
    bool ensure();
};

#endif
