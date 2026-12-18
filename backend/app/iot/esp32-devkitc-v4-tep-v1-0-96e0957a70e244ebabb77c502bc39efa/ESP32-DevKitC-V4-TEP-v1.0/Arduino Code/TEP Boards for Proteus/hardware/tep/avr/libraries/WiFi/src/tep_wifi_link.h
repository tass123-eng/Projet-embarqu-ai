/* TEP Boards for Proteus - WiFi: the requests the WiFi / WebServer / HTTPClient classes send to the board model (internal).
 * The Engineering Projects - www.TheEngineeringProjects.com - MIT licence.
 */
#ifndef TEP_WIFI_LINK_H
#define TEP_WIFI_LINK_H

#include <Arduino.h>
#include <IPAddress.h>
#include "tep32_link.h"

#define TW_CHUNK 250                                              /* bytes per TL_SOCK_SEND */

int8_t tw_open(uint8_t type, uint32_t ip, uint16_t port, uint16_t localPort, const char *host);   /* -1 = failed */
uint8_t tw_state(int8_t sock);
bool tw_send(int8_t sock, const uint8_t *data, size_t n, bool progmem);
int tw_avail(int8_t sock);
int tw_read(int8_t sock, uint8_t *buf, uint8_t max);
void tw_close(int8_t sock);
bool tw_peer(int8_t sock, uint8_t *out8);                         /* ip 4, remote port, local port */
bool tw_listen(uint16_t port);
int8_t tw_accept(uint16_t port);
bool tw_udpSendTo(int8_t sock, uint32_t ip, uint16_t port, const uint8_t *data, size_t n);
uint16_t tw_udpNext(int8_t sock, bool drop, uint32_t *ip, uint16_t *port);
bool tw_dns(const char *host, uint32_t *ip);
void tw_note(const char *text);
IPAddress tw_localIP();
uint8_t tw_status();

#endif
