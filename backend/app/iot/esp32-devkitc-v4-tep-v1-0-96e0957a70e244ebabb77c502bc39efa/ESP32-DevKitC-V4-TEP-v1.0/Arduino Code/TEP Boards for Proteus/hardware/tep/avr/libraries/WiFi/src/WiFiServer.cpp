/* TEP Boards for Proteus - WiFiServer (see WiFiServer.h).
 * The Engineering Projects - www.TheEngineeringProjects.com - MIT licence.
 */
#include "WiFiServer.h"
#include "tep_wifi_link.h"

void WiFiServer::begin(uint16_t port)
{
    if (port) _port = port;
    _listening = tw_listen(_port);
}

bool WiFiServer::hasClient()
{
    if (!_listening) return false;
    if (_pending < 0) _pending = tw_accept(_port);
    return _pending >= 0;
}

WiFiClient WiFiServer::available()
{
    if (!_listening) return WiFiClient();
    int8_t s = _pending;
    _pending = -1;
    if (s < 0) s = tw_accept(_port);
    if (s < 0) return WiFiClient();
    return WiFiClient(s);
}
