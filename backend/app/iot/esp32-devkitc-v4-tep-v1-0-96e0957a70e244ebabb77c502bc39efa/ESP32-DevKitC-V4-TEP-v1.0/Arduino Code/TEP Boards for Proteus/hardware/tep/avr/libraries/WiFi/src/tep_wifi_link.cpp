/* TEP Boards for Proteus - WiFi: the link requests (see tep_wifi_link.h and the core's tep32_link.h).
 * The Engineering Projects - www.TheEngineeringProjects.com - MIT licence.
 */
#include "tep_wifi_link.h"
#include "tep32_private.h"
#include <string.h>

static uint8_t *req() { return tep_link.req; }
static const uint8_t *resp() { return tep_link.resp; }

static void put16(uint8_t *p, uint16_t v) { p[0] = (uint8_t)v; p[1] = (uint8_t)(v >> 8); }
static void putIp(uint8_t *p, uint32_t ip) { memcpy(p, &ip, 4); }   /* IPAddress' uint32_t: byte 0 = the first octet */

int8_t tw_open(uint8_t type, uint32_t ip, uint16_t port, uint16_t localPort, const char *host)
{
    uint8_t *r = req();
    r[0] = TL_SOCK_OPEN; r[1] = type;
    putIp(r + 2, ip); put16(r + 6, type == 1 ? localPort : port);
    size_t n = host ? strlen(host) : 0;
    if (n > 200) n = 200;
    if (n) memcpy(r + 8, host, n);
    r[8 + n] = 0;
    if (tl_call((uint16_t)(9 + n)) < 1 || resp()[0] == 0xFF) return -1;
    return (int8_t)resp()[0];
}

uint8_t tw_state(int8_t sock) { return (sock >= 0 && sock < TL_SOCKETS) ? tep_link.sockState[sock] : TS_FREE; }
int tw_avail(int8_t sock) { return (sock >= 0 && sock < TL_SOCKETS) ? tl_read16(&tep_link.sockAvail[sock]) : 0; }
uint8_t tw_status() { return tep_link.wifiStatus; }

bool tw_send(int8_t sock, const uint8_t *data, size_t n, bool progmem)
{
    uint8_t *r = req();
    r[0] = TL_SOCK_SEND; r[1] = (uint8_t)sock;
    if (progmem) memcpy_P(r + 2, data, n); else memcpy(r + 2, data, n);
    return tl_call((uint16_t)(2 + n)) >= 1 && resp()[0];
}

int tw_read(int8_t sock, uint8_t *buf, uint8_t max)
{
    uint8_t *r = req();
    r[0] = TL_SOCK_READ; r[1] = (uint8_t)sock; r[2] = max;
    if (tl_call(3) < 1) return 0;
    const uint8_t n = resp()[0];
    memcpy(buf, resp() + 1, n);
    return n;
}

void tw_close(int8_t sock) { uint8_t *r = req(); r[0] = TL_SOCK_CLOSE; r[1] = (uint8_t)sock; tl_call(2); }

bool tw_peer(int8_t sock, uint8_t *out8)
{
    uint8_t *r = req();
    r[0] = TL_SOCK_PEER; r[1] = (uint8_t)sock;
    if (tl_call(2) < 8) return false;
    memcpy(out8, resp(), 8);
    return true;
}

bool tw_listen(uint16_t port) { uint8_t *r = req(); r[0] = TL_SOCK_LISTEN; put16(r + 1, port); return tl_call(3) >= 1 && resp()[0]; }

int8_t tw_accept(uint16_t port)
{
    if (!tep_link.acceptWaiting) return -1;                       /* the board mirrors its accept queue: no request while it is empty */
    uint8_t *r = req();
    r[0] = TL_SOCK_ACCEPT; put16(r + 1, port);
    if (tl_call(3) < 1 || resp()[0] == 0xFF) return -1;
    return (int8_t)resp()[0];
}

bool tw_udpSendTo(int8_t sock, uint32_t ip, uint16_t port, const uint8_t *data, size_t n)
{
    uint8_t *r = req();
    if (n > TL_REQ_MAX - 8) n = TL_REQ_MAX - 8;
    r[0] = TL_UDP_SENDTO; r[1] = (uint8_t)sock; putIp(r + 2, ip); put16(r + 6, port);
    memcpy(r + 8, data, n);
    return tl_call((uint16_t)(8 + n)) >= 1 && resp()[0];
}

uint16_t tw_udpNext(int8_t sock, bool drop, uint32_t *ip, uint16_t *port)
{
    uint8_t *r = req();
    r[0] = TL_UDP_NEXT; r[1] = (uint8_t)sock; r[2] = drop;
    if (tl_call(3) < 8) return 0;
    const uint8_t *a = resp();
    if (ip) memcpy(ip, a + 2, 4);
    if (port) *port = (uint16_t)(a[6] | (a[7] << 8));
    return (uint16_t)(a[0] | (a[1] << 8));
}

bool tw_dns(const char *host, uint32_t *ip)
{
    uint8_t *r = req();
    size_t n = strlen(host);
    if (n > 200) n = 200;
    r[0] = TL_DNS; memcpy(r + 1, host, n); r[1 + n] = 0;
    if (tl_call((uint16_t)(2 + n)) < 5 || !resp()[0]) return false;
    memcpy(ip, resp() + 1, 4);
    return true;
}

void tw_note(const char *text)
{
    uint8_t *r = req();
    size_t n = strlen(text);
    if (n > 120) n = 120;
    r[0] = TL_HTTPD_NOTE; memcpy(r + 1, text, n);
    tl_call((uint16_t)(1 + n));
}

IPAddress tw_localIP()
{
    uint8_t *r = req();
    r[0] = TL_WIFI_INFO;
    if (tl_call(1) < 5) return IPAddress((uint32_t)0);
    const uint8_t *a = resp();
    return IPAddress(a[1], a[2], a[3], a[4]);
}
