/* TEP Boards for Proteus - WiFiClient: a TCP connection of the board's radio (8 sockets). The bytes received wait in the board
 * model; available() / read() pull them (the sketch's RAM is small). Copies of a WiFiClient share the socket (as on the ESP32):
 * it closes at stop() or when the last copy is gone.
 * The Engineering Projects - www.TheEngineeringProjects.com - MIT licence.
 */
#ifndef TEP_WIFI_CLIENT_H
#define TEP_WIFI_CLIENT_H

#include <Arduino.h>
#include <Client.h>
#include <IPAddress.h>

class WiFiClient : public Client {
public:
    WiFiClient() {}
    explicit WiFiClient(int8_t sock);                             // an accepted connection (WiFiServer)
    WiFiClient(const WiFiClient &other);
    WiFiClient &operator=(const WiFiClient &other);
    virtual ~WiFiClient();

    int connect(IPAddress ip, uint16_t port) override;
    int connect(IPAddress ip, uint16_t port, int32_t timeout_ms);
    int connect(const char *host, uint16_t port) override;
    int connect(const char *host, uint16_t port, int32_t timeout_ms);
    size_t write(uint8_t b) override;
    size_t write(const uint8_t *buf, size_t size) override;
    size_t write_P(PGM_P buf, size_t size);
    using Print::write;
    int available() override;
    int read() override;
    int read(uint8_t *buf, size_t size) override;
    int peek() override;
    void flush() override {}
    void stop() override;
    uint8_t connected() override;
    operator bool() override { return connected(); }
    bool operator==(const WiFiClient &o) const { return _sock == o._sock; }
    bool operator!=(const WiFiClient &o) const { return _sock != o._sock; }
    IPAddress remoteIP();
    uint16_t remotePort();
    IPAddress localIP();
    uint16_t localPort();
    int setNoDelay(bool) { return 0; }
    void setConnectionTimeout(uint32_t ms) { _connectTimeout = ms; }
    int8_t socket() const { return _sock; }
    // WiFiClientSecure compatibility (the internet host is reached without real TLS in the simulation)
    void setInsecure() {}
    void setCACert(const char *) {}
    void setCertificate(const char *) {}
    void setPrivateKey(const char *) {}

protected:
    int8_t _sock = -1;
    int16_t _peek = -1;
    uint32_t _connectTimeout = 3000;
    int open(uint32_t ip, const char *host, uint16_t port, int32_t timeout_ms);
    void release();
};

class WiFiClientSecure : public WiFiClient {
public:
    using WiFiClient::WiFiClient;
};

#endif
