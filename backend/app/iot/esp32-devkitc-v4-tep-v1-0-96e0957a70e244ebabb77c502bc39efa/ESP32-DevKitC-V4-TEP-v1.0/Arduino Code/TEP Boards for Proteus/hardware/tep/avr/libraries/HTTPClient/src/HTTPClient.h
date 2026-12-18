/* TEP Boards for Proteus - HTTPClient: the Arduino-ESP32 HTTPClient API (begin(url), GET(), POST(), getString() ...) for the TEP
 * ESP32 boards in Proteus. http:// and https:// URLs (the internet host answers both; TLS is not simulated), devices on the TEP
 * network by address or name.local. getString() keeps up to 1500 bytes of the body (the board's RAM).
 * The Engineering Projects - www.TheEngineeringProjects.com - MIT licence.
 */
#ifndef TEP_HTTPCLIENT_H
#define TEP_HTTPCLIENT_H

#include <Arduino.h>
#include <WiFi.h>

#define HTTPC_ERROR_CONNECTION_REFUSED (-1)
#define HTTPC_ERROR_SEND_HEADER_FAILED (-2)
#define HTTPC_ERROR_SEND_PAYLOAD_FAILED (-3)
#define HTTPC_ERROR_NOT_CONNECTED (-4)
#define HTTPC_ERROR_CONNECTION_LOST (-5)
#define HTTPC_ERROR_NO_STREAM (-6)
#define HTTPC_ERROR_NO_HTTP_SERVER (-7)
#define HTTPC_ERROR_TOO_LESS_RAM (-8)
#define HTTPC_ERROR_ENCODING (-9)
#define HTTPC_ERROR_STREAM_WRITE (-10)
#define HTTPC_ERROR_READ_TIMEOUT (-11)
#define HTTPCLIENT_DEFAULT_TCP_TIMEOUT (5000)

typedef enum {
    HTTP_CODE_CONTINUE = 100, HTTP_CODE_OK = 200, HTTP_CODE_CREATED = 201, HTTP_CODE_ACCEPTED = 202, HTTP_CODE_NO_CONTENT = 204,
    HTTP_CODE_MOVED_PERMANENTLY = 301, HTTP_CODE_FOUND = 302, HTTP_CODE_SEE_OTHER = 303, HTTP_CODE_NOT_MODIFIED = 304,
    HTTP_CODE_BAD_REQUEST = 400, HTTP_CODE_UNAUTHORIZED = 401, HTTP_CODE_FORBIDDEN = 403, HTTP_CODE_NOT_FOUND = 404,
    HTTP_CODE_METHOD_NOT_ALLOWED = 405, HTTP_CODE_INTERNAL_SERVER_ERROR = 500, HTTP_CODE_SERVICE_UNAVAILABLE = 503
} t_http_codes;

typedef enum { HTTPC_DISABLE_FOLLOW_REDIRECTS, HTTPC_STRICT_FOLLOW_REDIRECTS, HTTPC_FORCE_FOLLOW_REDIRECTS } followRedirects_t;

class HTTPClient {
public:
    HTTPClient() {}
    ~HTTPClient() { end(); }
    bool begin(const String &url);
    bool begin(WiFiClient &client, const String &url) { (void)client; return begin(url); }
    bool begin(const String &host, uint16_t port, const String &uri = "/", bool https = false);
    bool begin(WiFiClient &client, const String &host, uint16_t port, const String &uri = "/", bool https = false) { (void)client; return begin(host, port, uri, https); }
    void end();
    bool connected() { return _client.connected(); }
    void setReuse(bool) {}
    void setUserAgent(const String &ua) { _agent = ua; }
    void setAuthorization(const char *user, const char *password);
    void setAuthorization(const char *auth) { _auth = auth; }
    void setTimeout(uint16_t ms) { _timeout = ms; }
    void setConnectTimeout(int32_t ms) { _timeout = (uint16_t)ms; }
    void setFollowRedirects(followRedirects_t) {}
    void useHTTP10(bool) {}
    void addHeader(const String &name, const String &value, bool first = false, bool replace = true);
    void collectHeaders(const char *headerKeys[], const size_t headerKeysCount);
    String header(const char *name);
    int GET();
    int POST(const String &payload) { return sendRequest("POST", (const uint8_t *)payload.c_str(), payload.length()); }
    int POST(uint8_t *payload, size_t size) { return sendRequest("POST", payload, size); }
    int PUT(const String &payload) { return sendRequest("PUT", (const uint8_t *)payload.c_str(), payload.length()); }
    int PATCH(const String &payload) { return sendRequest("PATCH", (const uint8_t *)payload.c_str(), payload.length()); }
    int sendRequest(const char *type, const String &payload) { return sendRequest(type, (const uint8_t *)payload.c_str(), payload.length()); }
    int sendRequest(const char *type, const uint8_t *payload = NULL, size_t size = 0);
    int getSize() { return _size; }
    String getString();
    WiFiClient &getStream() { return _client; }
    WiFiClient *getStreamPtr() { return &_client; }
    int writeToStream(Stream *stream);
    String getLocation() { return _location; }
    static String errorToString(int error);

private:
    WiFiClient _client;
    String _host, _uri, _headers, _agent = "ESP32HTTPClient", _auth, _location;
    uint16_t _port = 80, _timeout = HTTPCLIENT_DEFAULT_TCP_TIMEOUT;
    bool _https = false;
    int _code = 0, _size = -1;
    const char **_collect = NULL;
    uint8_t _collectCount = 0;
    String _collected[3];
    bool _bodyRead = false;
    int readResponse();
};

#endif
