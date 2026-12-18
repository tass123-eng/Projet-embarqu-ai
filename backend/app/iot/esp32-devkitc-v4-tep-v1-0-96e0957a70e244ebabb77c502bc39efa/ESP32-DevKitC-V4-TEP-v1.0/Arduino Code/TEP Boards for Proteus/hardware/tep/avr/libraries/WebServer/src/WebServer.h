/* TEP Boards for Proteus - WebServer: the Arduino-ESP32 WebServer API (on(), handleClient(), send(), arg() ...) for the TEP ESP32
 * boards in Proteus, written for the board's small RAM: up to 12 routes, 8 arguments (query string and form posts), the request
 * headers it is asked to collect, one client at a time (as the ESP32's). The handlers are plain functions or lambdas without
 * captures. Every request and its answer show in the board panel's traffic list.
 * The Engineering Projects - www.TheEngineeringProjects.com - MIT licence.
 */
#ifndef TEP_WEBSERVER_H
#define TEP_WEBSERVER_H

#include <Arduino.h>
#include <WiFi.h>

enum HTTPMethod { HTTP_ANY = 0, HTTP_GET, HTTP_HEAD, HTTP_POST, HTTP_PUT, HTTP_PATCH, HTTP_DELETE, HTTP_OPTIONS };
enum HTTPUploadStatus { UPLOAD_FILE_START, UPLOAD_FILE_WRITE, UPLOAD_FILE_END, UPLOAD_FILE_ABORTED };
#define CONTENT_LENGTH_UNKNOWN ((size_t)-1)
#define CONTENT_LENGTH_NOT_SET ((size_t)-2)

class WebServer {
public:
    typedef void (*THandlerFunction)(void);
    WebServer(int port = 80) : _server(port), _port(port) {}
    WebServer(IPAddress, int port = 80) : _server(port), _port(port) {}
    void begin() { _server.begin(); }
    void begin(uint16_t port) { _port = port; _server.begin(port); }
    void close() { _server.end(); }
    void stop() { close(); }
    void handleClient();

    void on(const String &uri, THandlerFunction handler) { on(uri, HTTP_ANY, handler); }
    void on(const String &uri, HTTPMethod method, THandlerFunction fn);
    void on(const String &uri, HTTPMethod method, THandlerFunction fn, THandlerFunction ufn) { (void)ufn; on(uri, method, fn); }
    void onNotFound(THandlerFunction fn) { _notFound = fn; }
    void onFileUpload(THandlerFunction) {}

    String uri() { return _uri; }
    HTTPMethod method() { return _method; }
    WiFiClient client() { return _client; }
    String arg(const String &name);
    String arg(int i);
    String argName(int i);
    int args() { return _argCount; }
    bool hasArg(const String &name);
    void collectHeaders(const char *headerKeys[], const size_t headerKeysCount);
    String header(const String &name);
    String header(int i);
    String headerName(int i);
    int headers() { return _headerCount; }
    bool hasHeader(const String &name);
    String hostHeader() { return _host; }

    void send(int code, const char *content_type = NULL, const String &content = String(""));
    void send(int code, char *content_type, const String &content) { send(code, (const char *)content_type, content); }
    void send(int code, const String &content_type, const String &content) { send(code, content_type.c_str(), content); }
    void send(int code, const char *content_type, const char *content) { send(code, content_type, String(content)); }
    void send_P(int code, PGM_P content_type, PGM_P content);
    void send_P(int code, PGM_P content_type, PGM_P content, size_t contentLength);
    void setContentLength(const size_t contentLength) { _contentLength = contentLength; }
    void sendHeader(const String &name, const String &value, bool first = false);
    void sendContent(const String &content);
    void sendContent(const char *content, size_t size);
    void sendContent_P(PGM_P content);
    void sendContent_P(PGM_P content, size_t size);
    void enableCORS(bool on = true) { _cors = on; }
    void enableCrossOrigin(bool on = true) { _cors = on; }
    bool authenticate(const char *, const char *) { return true; }
    void requestAuthentication() { send(401, "text/plain", "Unauthorized"); }
    static String urlDecode(const String &text);
    static const char *codeText(int code);

private:
    struct Route { String uri; HTTPMethod method; THandlerFunction fn; };
    WiFiServer _server;
    WiFiClient _client;
    uint16_t _port;
    Route _routes[12];
    uint8_t _routeCount = 0;
    THandlerFunction _notFound = NULL;
    String _uri, _host;
    HTTPMethod _method = HTTP_GET;
    String _argNames[8], _argValues[8];
    uint8_t _argCount = 0;
    const char **_headerKeys = NULL;
    uint8_t _headerKeyCount = 0;
    String _headerValues[4];
    uint8_t _headerCount = 0;
    String _extraHeaders;
    size_t _contentLength = CONTENT_LENGTH_NOT_SET;
    bool _headersSent = false, _chunked = false, _cors = false;
    int _lastCode = 0;
    bool readRequest();
    void parseArgs(const String &data);
    void sendHeaders(int code, const char *contentType, size_t length);
    void note(const char *what);
};

#endif
