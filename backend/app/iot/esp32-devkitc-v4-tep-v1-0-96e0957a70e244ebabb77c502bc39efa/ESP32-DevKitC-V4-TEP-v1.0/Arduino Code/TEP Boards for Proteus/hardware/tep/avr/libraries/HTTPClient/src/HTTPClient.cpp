/* TEP Boards for Proteus - HTTPClient (see HTTPClient.h).
 * The Engineering Projects - www.TheEngineeringProjects.com - MIT licence.
 */
#include "HTTPClient.h"

static const char B64[] PROGMEM = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";

static String base64(const String &in)
{
    String out;
    for (unsigned i = 0; i < in.length(); i += 3) {
        const uint32_t n = ((uint32_t)(uint8_t)in[i] << 16) | ((i + 1 < in.length() ? (uint8_t)in[i + 1] : 0) << 8) | (i + 2 < in.length() ? (uint8_t)in[i + 2] : 0);
        out += (char)pgm_read_byte(&B64[(n >> 18) & 63]);
        out += (char)pgm_read_byte(&B64[(n >> 12) & 63]);
        out += i + 1 < in.length() ? (char)pgm_read_byte(&B64[(n >> 6) & 63]) : '=';
        out += i + 2 < in.length() ? (char)pgm_read_byte(&B64[n & 63]) : '=';
    }
    return out;
}

bool HTTPClient::begin(const String &url)
{
    end();
    String u = url;
    _https = false; _port = 80;
    if (u.startsWith("https://")) { _https = true; _port = 443; u = u.substring(8); }
    else if (u.startsWith("http://")) u = u.substring(7);
    else return false;
    const int slash = u.indexOf('/');
    String hostPort = slash < 0 ? u : u.substring(0, slash);
    _uri = slash < 0 ? String("/") : u.substring(slash);
    const int at = hostPort.indexOf('@');
    if (at >= 0) { _auth = base64(hostPort.substring(0, at)); hostPort = hostPort.substring(at + 1); }
    const int colon = hostPort.indexOf(':');
    if (colon >= 0) { _port = (uint16_t)hostPort.substring(colon + 1).toInt(); hostPort = hostPort.substring(0, colon); }
    _host = hostPort;
    return _host.length() > 0;
}

bool HTTPClient::begin(const String &host, uint16_t port, const String &uri, bool https)
{
    end();
    _host = host; _port = port; _uri = uri.length() ? uri : String("/"); _https = https;
    return _host.length() > 0;
}

void HTTPClient::end()
{
    _client.stop();
    _headers = ""; _code = 0; _size = -1; _location = ""; _bodyRead = false;
    for (uint8_t i = 0; i < 3; ++i) _collected[i] = "";
}

void HTTPClient::setAuthorization(const char *user, const char *password)
{
    String up = String(user) + ":" + password;
    _auth = base64(up);
}

void HTTPClient::addHeader(const String &name, const String &value, bool first, bool replace)
{
    (void)replace;
    if (name.equalsIgnoreCase("Connection") || name.equalsIgnoreCase("Host")) return;
    const String line = name + ": " + value + "\r\n";
    if (first) _headers = line + _headers; else _headers += line;
}

void HTTPClient::collectHeaders(const char *headerKeys[], const size_t headerKeysCount)
{
    _collect = headerKeys;
    _collectCount = headerKeysCount > 3 ? 3 : (uint8_t)headerKeysCount;
}

String HTTPClient::header(const char *name)
{
    for (uint8_t i = 0; i < _collectCount; ++i) if (!strcasecmp(name, _collect[i])) return _collected[i];
    return String();
}

int HTTPClient::GET() { return sendRequest("GET"); }

int HTTPClient::sendRequest(const char *type, const uint8_t *payload, size_t size)
{
    _client.stop();
    _code = 0; _size = -1; _bodyRead = false;
    if (!_client.connect(_host.c_str(), _port, _timeout)) return HTTPC_ERROR_CONNECTION_REFUSED;
    _client.print(type); _client.print(' '); _client.print(_uri); _client.print(F(" HTTP/1.1\r\nHost: ")); _client.print(_host);
    if (_port != 80 && _port != 443) { _client.print(':'); _client.print(_port); }
    _client.print(F("\r\nUser-Agent: ")); _client.print(_agent);
    _client.print(F("\r\nConnection: close\r\n"));
    if (_auth.length()) { _client.print(F("Authorization: Basic ")); _client.print(_auth); _client.print(F("\r\n")); }
    if (payload && size) { _client.print(F("Content-Length: ")); _client.print(size); _client.print(F("\r\n")); }
    else if (!strcmp(type, "POST") || !strcmp(type, "PUT")) _client.print(F("Content-Length: 0\r\n"));
    if (_headers.length()) _client.print(_headers);
    _client.print(F("\r\n"));
    if (payload && size && _client.write(payload, size) != size) return HTTPC_ERROR_SEND_PAYLOAD_FAILED;
    return readResponse();
}

static String readLine(WiFiClient &c, uint32_t timeoutMs)
{
    String s;
    const uint32_t start = millis();
    for (;;) {
        if (c.available()) {
            const int ch = c.read();
            if (ch == '\n') break;
            if (ch >= 0 && ch != '\r' && s.length() < 160) s += (char)ch;
        } else if (!c.connected() || millis() - start > timeoutMs) break;
        else delay(1);
    }
    return s;
}

int HTTPClient::readResponse()
{
    const uint32_t start = millis();
    while (!_client.available()) {
        if (!_client.connected()) return HTTPC_ERROR_CONNECTION_LOST;
        if (millis() - start > _timeout) return HTTPC_ERROR_READ_TIMEOUT;
        delay(1);
    }
    const String status = readLine(_client, _timeout);
    if (!status.startsWith("HTTP/")) return HTTPC_ERROR_NO_HTTP_SERVER;
    _code = status.substring(status.indexOf(' ') + 1).toInt();
    for (;;) {
        const String h = readLine(_client, _timeout);
        if (!h.length()) break;
        const int c = h.indexOf(':');
        if (c < 0) continue;
        const String name = h.substring(0, c);
        String value = h.substring(c + 1); value.trim();
        if (name.equalsIgnoreCase("Content-Length")) _size = value.toInt();
        else if (name.equalsIgnoreCase("Location")) _location = value;
        for (uint8_t i = 0; i < _collectCount; ++i) if (name.equalsIgnoreCase(_collect[i])) _collected[i] = value;
    }
    return _code;
}

String HTTPClient::getString()
{
    String body;
    if (_bodyRead) return body;
    _bodyRead = true;
    const uint32_t start = millis();
    const int want = _size;
    while (want < 0 || (int)body.length() < want) {
        if (_client.available()) {
            const int ch = _client.read();
            if (ch < 0) continue;
            if (body.length() < 1500) body += (char)ch;
            else if (want < 0) break;
        } else if (!_client.connected() || millis() - start > _timeout) break;
        else delay(1);
    }
    return body;
}

int HTTPClient::writeToStream(Stream *stream)
{
    if (!stream) return HTTPC_ERROR_NO_STREAM;
    int n = 0;
    const uint32_t start = millis();
    while (_size < 0 || n < _size) {
        if (_client.available()) { const int ch = _client.read(); if (ch >= 0) { stream->write((uint8_t)ch); ++n; } }
        else if (!_client.connected() || millis() - start > _timeout) break;
        else delay(1);
    }
    return n;
}

String HTTPClient::errorToString(int error)
{
    switch (error) {
    case HTTPC_ERROR_CONNECTION_REFUSED: return F("connection refused");
    case HTTPC_ERROR_SEND_HEADER_FAILED: return F("send header failed");
    case HTTPC_ERROR_SEND_PAYLOAD_FAILED: return F("send payload failed");
    case HTTPC_ERROR_NOT_CONNECTED: return F("not connected");
    case HTTPC_ERROR_CONNECTION_LOST: return F("connection lost");
    case HTTPC_ERROR_NO_STREAM: return F("no stream");
    case HTTPC_ERROR_NO_HTTP_SERVER: return F("no HTTP server");
    case HTTPC_ERROR_TOO_LESS_RAM: return F("too less ram");
    case HTTPC_ERROR_ENCODING: return F("Transfer-Encoding not supported");
    case HTTPC_ERROR_STREAM_WRITE: return F("Stream write error");
    case HTTPC_ERROR_READ_TIMEOUT: return F("read Timeout");
    default: return String();
    }
}
