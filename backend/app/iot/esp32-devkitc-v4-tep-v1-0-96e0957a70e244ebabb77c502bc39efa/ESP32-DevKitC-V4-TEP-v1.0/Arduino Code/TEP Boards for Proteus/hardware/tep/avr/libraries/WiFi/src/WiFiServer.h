/* TEP Boards for Proteus - WiFiServer: a TCP server port of the board's radio; available() / accept() hand over the next new
 * connection (from the panel's phone or another device on the TEP network).
 * The Engineering Projects - www.TheEngineeringProjects.com - MIT licence.
 */
#ifndef TEP_WIFI_SERVER_H
#define TEP_WIFI_SERVER_H

#include <Arduino.h>
#include <Server.h>
#include "WiFiClient.h"

class WiFiServer : public Server {
public:
    WiFiServer(uint16_t port = 80, uint8_t max_clients = 4) : _port(port) { (void)max_clients; }
    WiFiServer(const IPAddress &, uint16_t port = 80, uint8_t max_clients = 4) : _port(port) { (void)max_clients; }
    void begin() override { begin(0); }
    void begin(uint16_t port);
    void end() { _listening = false; }
    void close() { end(); }
    void stop() { end(); }
    WiFiClient available();
    WiFiClient accept() { return available(); }
    bool hasClient();
    size_t write(uint8_t) override { return 0; }
    using Print::write;
    operator bool() { return _listening; }
    void setNoDelay(bool) {}
    uint16_t port() const { return _port; }

private:
    uint16_t _port;
    bool _listening = false;
    int8_t _pending = -1;                                         /* a connection hasClient() took and available() hands over */
};

#endif
