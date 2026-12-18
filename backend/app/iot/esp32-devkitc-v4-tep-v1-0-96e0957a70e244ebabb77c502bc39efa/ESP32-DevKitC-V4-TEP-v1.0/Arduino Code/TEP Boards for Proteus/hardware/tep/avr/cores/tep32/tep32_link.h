/* TEP Boards for Proteus - the link between the sketch and the board model (TEPNET.DLL).
 *
 * In Proteus the board's sketch runs on a hidden ATmega2560; the board model (the DLL) finds this block in the CPU's RAM by its
 * magic and reads / writes it between instructions - no pins are used. The sketch asks with a request (req / reqSeq) and waits
 * for the answer (resp / respSeq); the model also keeps a few fields up to date on its own (the BOOT button, pin interrupts,
 * the Wi-Fi state, socket data counts).
 *
 * This header is shared by the core (C, AVR) and the DLL (C++, x86): fixed-size fields only, little-endian, packed.
 * The Engineering Projects - www.TheEngineeringProjects.com
 */
#ifndef TEP32_LINK_H
#define TEP32_LINK_H

#include <stdint.h>

#define TL_MAGIC "TEPLINK1"
#define TL_VERSION 1
#define TL_REQ_MAX 264
#define TL_RESP_MAX 264
#define TL_PINS 40
#define TL_SOCKETS 8

/* requests: req[0] = the command, then its arguments (little-endian); the answer in resp */
enum {
    TL_HELLO = 0x01,        /* [board id] -> [version][mac 6][unit][board name...] */
    TL_PINMODE = 0x02,      /* [gpio][mode]: the model's pull-down / stops its PWM on the pin */
    TL_PWM = 0x03,          /* [gpio][bits][freq u32][duty u32]: the model drives the pin (freq 0 = stop) */
    TL_IRQ = 0x04,          /* [gpio][mode] (mode 0xFF = detach): the model counts the pin's edges in irqCount */
    TL_TOUCH = 0x05,        /* [gpio] -> [value u16] */
    TL_DAC = 0x06,          /* [gpio][value]: 0..255 = 0..3.3 V on GPIO25 / GPIO26 */
    TL_TEMP = 0x07,         /* -> [tenths of a degree i16] */
    TL_RESTART = 0x08,      /* the model pulses EN */
    TL_LOG = 0x09,          /* [text]: a line for Proteus' simulation log */
    TL_TIME = 0x0A,         /* -> [unix time u32][ms u16][valid] (set by NTP / configTime) */
    TL_RANDOM = 0x0B,       /* -> [u32] */
    TL_SERIALPINS = 0x0C,   /* [uart][rx][tx]: a begin() with pins (the model logs it if they are not the board's) */
    TL_PINREAD = 0x0D,      /* [gpio] -> [level][pwm on][duty u32] */
    /* Wi-Fi (0x20..) */
    TL_WIFI_MODE = 0x20,    /* [mode 0 off 1 STA 2 AP 3 AP+STA] */
    TL_WIFI_BEGIN = 0x21,   /* [ssid\0][pass\0] */
    TL_WIFI_DISC = 0x22,    /* [wifioff] */
    TL_WIFI_INFO = 0x23,    /* -> [status][ip 4][mask 4][gw 4][dns 4][rssi i8][channel][ssid\0][bssid 6] */
    TL_WIFI_SCAN = 0x24,    /* -> [count]; then TL_WIFI_SCANITEM */
    TL_WIFI_SCANITEM = 0x25,/* [index] -> [rssi i8][enc][channel][bssid 6][ssid\0] */
    TL_WIFI_HOST = 0x26,    /* [name\0]: the station's host name (mDNS / router list) */
    TL_WIFI_AP = 0x27,      /* [ssid\0][pass\0][channel] -> [ok][ip 4] (soft AP) */
    TL_DNS = 0x28,          /* [name\0] -> [ok][ip 4] */
    TL_CONFIG_TIME = 0x29,  /* [gmt offset i32][dst offset i32][server\0] */
    TL_SOCK_OPEN = 0x30,    /* [type 0 TCP 1 UDP][ip 4][port u16][local port u16][host\0] -> [sock] (0xFF = fail) */
    TL_SOCK_STATE = 0x31,   /* [sock] -> [state] */
    TL_SOCK_SEND = 0x32,    /* [sock][data...] -> [ok][len u16] */
    TL_SOCK_READ = 0x33,    /* [sock][max] -> [n][data...] */
    TL_SOCK_CLOSE = 0x34,   /* [sock] */
    TL_SOCK_LISTEN = 0x35,  /* [port u16] -> [ok] */
    TL_SOCK_ACCEPT = 0x36,  /* [port u16] -> [sock] (0xFF = none waiting) */
    TL_SOCK_PEER = 0x37,    /* [sock] -> [ip 4][port u16][local port u16] */
    TL_UDP_SENDTO = 0x38,   /* [sock][ip 4][port u16][data...] -> [ok] */
    TL_UDP_NEXT = 0x39,     /* [sock] -> [size u16][ip 4][port u16] (the next datagram, 0 = none) */
    TL_MDNS = 0x3A,         /* [name\0] -> [ok] */
    TL_HTTPD_NOTE = 0x3B,   /* [text]: what the sketch's WebServer did (the panel's traffic list) */
};

/* socket states (sockState[]) */
enum { TS_FREE = 0, TS_CONNECTING = 1, TS_CONNECTED = 2, TS_CLOSING = 3, TS_CLOSED = 4, TS_FAILED = 5, TS_UDP = 6 };
/* Wi-Fi status (wifiStatus) = the ESP32 core's wl_status_t */
enum { TW_IDLE = 0, TW_NO_SSID = 1, TW_SCAN_DONE = 2, TW_CONNECTED = 3, TW_CONNECT_FAILED = 4, TW_CONNECTION_LOST = 5, TW_DISCONNECTED = 6 };

#if defined(_MSC_VER)
#pragma pack(push, 1)
#define TL_PACKED
#else
#define TL_PACKED __attribute__((packed))
#endif

typedef struct TL_PACKED {
    char magic[8];                        /* "TEPLINK1" */
    uint8_t version;                      /* TL_VERSION */
    volatile uint8_t dllReady;            /* the model found the block (it answers requests) */
    volatile uint8_t reqSeq;              /* the sketch: set after req / reqLen are written */
    volatile uint8_t respSeq;             /* the model: = reqSeq when resp / respLen hold the answer */
    volatile uint16_t reqLen;
    volatile uint16_t respLen;
    /* kept up to date by the model */
    volatile uint8_t boot;                /* the BOOT button (GPIO0): 1 = pressed */
    volatile uint8_t irqAny;              /* set when an irqCount changed; the sketch clears it before it scans */
    volatile uint8_t irqCount[TL_PINS];   /* edges seen per GPIO (mod 256; the sketch keeps its own 'done' counts) */
    volatile uint8_t wifiStatus;          /* TW_* */
    volatile uint8_t wifiEvent;           /* + 1 at every Wi-Fi state change */
    volatile uint8_t sockState[TL_SOCKETS];
    volatile uint16_t sockAvail[TL_SOCKETS];   /* bytes (TCP) / datagrams (UDP) waiting in the model */
    volatile uint8_t acceptWaiting;       /* + 1 when a server port has a new connection */
    volatile uint8_t spare[7];
    uint8_t req[TL_REQ_MAX];
    uint8_t resp[TL_RESP_MAX];
} tep_link_t;

#if defined(_MSC_VER)
#pragma pack(pop)
#endif

#endif
