/* TEP Boards for Proteus - WebServer (see WebServer.h).
 * The Engineering Projects - www.TheEngineeringProjects.com - MIT licence.
 */
#include "WebServer.h"
#include "tep_wifi_link.h"

void WebServer::on(const String &uri, HTTPMethod method, THandlerFunction fn)
{
    if (_routeCount >= 12) return;
    _routes[_routeCount].uri = uri; _routes[_routeCount].method = method; _routes[_routeCount].fn = fn;
    ++_routeCount;
}

static String readLine(WiFiClient &c, uint32_t timeoutMs)
{
    String s;
    const uint32_t start = millis();
    for (;;) {
        if (c.available()) {
            const int ch = c.read();
            if (ch < 0) continue;
            if (ch == '\n') break;
            if (ch != '\r' && s.length() < 160) s += (char)ch;
        } else if (!c.connected() || millis() - start > timeoutMs) break;
        else delay(1);
    }
    return s;
}

bool WebServer::readRequest()
{
    const uint32_t start = millis();
    while (!_client.available()) {                                 /* the request comes a few ms after the connection */
        if (!_client.connected() || millis() - start > 1500) return false;
        delay(1);
    }
    String line = readLine(_client, 1000);
    const int a = line.indexOf(' '), b = line.indexOf(' ', a + 1);
    if (a < 0) return false;
    const String m = line.substring(0, a);
    String target = b < 0 ? line.substring(a + 1) : line.substring(a + 1, b);
    _method = m == "GET" ? HTTP_GET : m == "POST" ? HTTP_POST : m == "PUT" ? HTTP_PUT : m == "DELETE" ? HTTP_DELETE :
              m == "PATCH" ? HTTP_PATCH : m == "HEAD" ? HTTP_HEAD : m == "OPTIONS" ? HTTP_OPTIONS : HTTP_ANY;
    _argCount = 0; _headerCount = 0; _host = "";
    for (uint8_t i = 0; i < _headerKeyCount && i < 4; ++i) _headerValues[i] = "";
    const int q = target.indexOf('?');
    if (q >= 0) { parseArgs(target.substring(q + 1)); target = target.substring(0, q); }
    _uri = urlDecode(target);
    long contentLength = 0;
    bool form = false;
    for (;;) {
        String h = readLine(_client, 1000);
        if (!h.length()) break;
        const int c = h.indexOf(':');
        if (c < 0) continue;
        String name = h.substring(0, c), value = h.substring(c + 1);
        value.trim();
        if (name.equalsIgnoreCase("Host")) _host = value;
        else if (name.equalsIgnoreCase("Content-Length")) contentLength = value.toInt();
        else if (name.equalsIgnoreCase("Content-Type")) form = value.startsWith("application/x-www-form-urlencoded");
        for (uint8_t i = 0; i < _headerKeyCount && i < 4; ++i)
            if (name.equalsIgnoreCase(_headerKeys[i])) { _headerValues[i] = value; }
    }
    _headerCount = _headerKeyCount < 4 ? _headerKeyCount : 4;
    if (contentLength > 0 && contentLength <= 512) {
        String body;
        const uint32_t t0 = millis();
        while ((long)body.length() < contentLength && millis() - t0 < 1500) {
            if (_client.available()) body += (char)_client.read(); else delay(1);
        }
        if (form) parseArgs(body);
        else if (_argCount < 8) { _argNames[_argCount] = "plain"; _argValues[_argCount] = body; ++_argCount; }
    }
    return true;
}

void WebServer::parseArgs(const String &data)
{
    int pos = 0;
    while (pos < (int)data.length() && _argCount < 8) {
        int amp = data.indexOf('&', pos);
        if (amp < 0) amp = data.length();
        const String kv = data.substring(pos, amp);
        const int eq = kv.indexOf('=');
        if (kv.length()) {
            _argNames[_argCount] = urlDecode(eq < 0 ? kv : kv.substring(0, eq));
            _argValues[_argCount] = eq < 0 ? String() : urlDecode(kv.substring(eq + 1));
            ++_argCount;
        }
        pos = amp + 1;
    }
}

void WebServer::handleClient()
{
    if (!_client) {
        _client = _server.available();
        if (!_client) return;
    }
    if (!readRequest()) { _client.stop(); _client = WiFiClient(); return; }
    _headersSent = false; _chunked = false; _contentLength = CONTENT_LENGTH_NOT_SET; _extraHeaders = ""; _lastCode = 0;
    bool handled = false;
    for (uint8_t i = 0; i < _routeCount; ++i) {
        const Route &r = _routes[i];
        if (r.uri == _uri && (r.method == HTTP_ANY || r.method == _method)) { if (r.fn) r.fn(); handled = true; break; }
    }
    if (!handled) {
        if (_notFound) _notFound();
        else send(404, "text/plain", String("Not found: ") + _uri);
    }
    char line[96];
    snprintf(line, sizeof line, "web server: %s %s answered %d", _method == HTTP_POST ? "POST" : "GET", _uri.c_str(), _lastCode);
    note(line);
    _client.stop();
    _client = WiFiClient();
}

String WebServer::arg(const String &name)
{
    for (uint8_t i = 0; i < _argCount; ++i) if (_argNames[i] == name) return _argValues[i];
    return String();
}
String WebServer::arg(int i) { return i >= 0 && i < _argCount ? _argValues[i] : String(); }
String WebServer::argName(int i) { return i >= 0 && i < _argCount ? _argNames[i] : String(); }
bool WebServer::hasArg(const String &name) { for (uint8_t i = 0; i < _argCount; ++i) if (_argNames[i] == name) return true; return false; }

void WebServer::collectHeaders(const char *headerKeys[], const size_t headerKeysCount)
{
    _headerKeys = headerKeys;
    _headerKeyCount = headerKeysCount > 4 ? 4 : (uint8_t)headerKeysCount;
}
String WebServer::header(const String &name)
{
    if (name.equalsIgnoreCase("Host")) return _host;
    for (uint8_t i = 0; i < _headerCount; ++i) if (name.equalsIgnoreCase(_headerKeys[i])) return _headerValues[i];
    return String();
}
String WebServer::header(int i) { return i >= 0 && i < _headerCount ? _headerValues[i] : String(); }
String WebServer::headerName(int i) { return i >= 0 && i < _headerCount ? String(_headerKeys[i]) : String(); }
bool WebServer::hasHeader(const String &name) { for (uint8_t i = 0; i < _headerCount; ++i) if (name.equalsIgnoreCase(_headerKeys[i])) return _headerValues[i].length() > 0; return false; }

const char *WebServer::codeText(int code)
{
    switch (code) {
    case 200: return "OK"; case 201: return "Created"; case 204: return "No Content";
    case 301: return "Moved Permanently"; case 302: return "Found"; case 303: return "See Other"; case 304: return "Not Modified";
    case 400: return "Bad Request"; case 401: return "Unauthorized"; case 403: return "Forbidden"; case 404: return "Not Found";
    case 405: return "Method Not Allowed"; case 500: return "Internal Server Error"; case 503: return "Service Unavailable";
    default: return "";
    }
}

void WebServer::sendHeaders(int code, const char *contentType, size_t length)
{
    if (_headersSent) return;
    _headersSent = true; _lastCode = code;
    _client.print(F("HTTP/1.1 ")); _client.print(code); _client.print(' '); _client.print(codeText(code)); _client.print(F("\r\n"));
    _client.print(F("Content-Type: ")); _client.print(contentType && *contentType ? contentType : "text/html"); _client.print(F("\r\n"));
    if (_contentLength == CONTENT_LENGTH_UNKNOWN) _chunked = true;
    else { _client.print(F("Content-Length: ")); _client.print(_contentLength != CONTENT_LENGTH_NOT_SET ? _contentLength : length); _client.print(F("\r\n")); }
    if (_cors) _client.print(F("Access-Control-Allow-Origin: *\r\n"));
    if (_extraHeaders.length()) _client.print(_extraHeaders);
    _client.print(F("Connection: close\r\n\r\n"));
}

void WebServer::send(int code, const char *content_type, const String &content)
{
    if (!_client) return;
    sendHeaders(code, content_type, content.length());
    if (content.length() && _method != HTTP_HEAD) _client.write((const uint8_t *)content.c_str(), content.length());
}

void WebServer::send_P(int code, PGM_P content_type, PGM_P content)
{
    send_P(code, content_type, content, strlen_P(content));
}

void WebServer::send_P(int code, PGM_P content_type, PGM_P content, size_t contentLength)
{
    if (!_client) return;
    char type[48];
    strncpy_P(type, content_type, sizeof type - 1); type[sizeof type - 1] = 0;
    sendHeaders(code, type, contentLength);
    if (contentLength && _method != HTTP_HEAD) _client.write_P(content, contentLength);
}

void WebServer::sendHeader(const String &name, const String &value, bool first)
{
    const String line = name + ": " + value + "\r\n";
    if (first) _extraHeaders = line + _extraHeaders; else _extraHeaders += line;
}

void WebServer::sendContent(const String &content) { if (_client && content.length()) _client.write((const uint8_t *)content.c_str(), content.length()); }
void WebServer::sendContent(const char *content, size_t size) { if (_client && size) _client.write((const uint8_t *)content, size); }
void WebServer::sendContent_P(PGM_P content) { sendContent_P(content, strlen_P(content)); }
void WebServer::sendContent_P(PGM_P content, size_t size) { if (_client && size) _client.write_P(content, size); }

String WebServer::urlDecode(const String &text)
{
    String out;
    for (unsigned i = 0; i < text.length(); ++i) {
        const char c = text[i];
        if (c == '+') out += ' ';
        else if (c == '%' && i + 2 < text.length()) {
            char h[3] = {text[i + 1], text[i + 2], 0};
            out += (char)strtol(h, NULL, 16);
            i += 2;
        } else out += c;
    }
    return out;
}

void WebServer::note(const char *what) { tw_note(what); }
