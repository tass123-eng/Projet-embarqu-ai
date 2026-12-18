/* TEP Boards for Proteus - the ESP32 extras: touch pads, DAC, the chip's sensors, random numbers, restart, deep sleep, the
 * FreeRTOS delay, the clock (configTime / getLocalTime) and Print helpers - each answered by the board model.
 * The Engineering Projects - www.TheEngineeringProjects.com
 */
#include "Arduino.h"
#include "tep32_private.h"
#include <string.h>
#include <time.h>

extern "C" {

touch_value_t touchRead(uint8_t pin)
{
	tep_link.req[0] = TL_TOUCH; tep_link.req[1] = pin;
	if (tl_call(2) < 2) return 0;
	uint16_t v; memcpy(&v, tep_link.resp, 2);
	return v;
}

void dacWrite(uint8_t pin, uint8_t value)
{
	tep_link.req[0] = TL_DAC; tep_link.req[1] = pin; tep_link.req[2] = value;
	tl_call(3);
}

void dacDisable(uint8_t pin)
{
	tep_link.req[0] = TL_DAC; tep_link.req[1] = pin | 0x80; tep_link.req[2] = 0;
	tl_call(3);
}

float temperatureRead(void)
{
	tep_link.req[0] = TL_TEMP;
	if (tl_call(1) < 2) return 0;
	int16_t t; memcpy(&t, tep_link.resp, 2);
	return t / 10.0f;
}

int hallRead(void) { return 18; }

uint32_t esp_random(void)
{
	tep_link.req[0] = TL_RANDOM;
	if (tl_call(1) < 4) return (uint32_t)random(0x7FFFFFFFL);
	uint32_t v; memcpy(&v, tep_link.resp, 4);
	return v;
}

void esp_fill_random(void *buf, size_t len)
{
	uint8_t *p = (uint8_t *)buf;
	while (len) { uint32_t r = esp_random(); for (uint8_t k = 0; k < 4 && len; ++k, --len) { *p++ = (uint8_t)r; r >>= 8; } }
}

void esp_restart(void)
{
	tep_link.req[0] = TL_RESTART;
	tl_call(1);
	for (;;) {}                                                    /* the model resets the chip */
}

extern char *__brkval;
extern char __heap_start;
uint32_t esp_get_free_heap_size(void)
{
	char top;
	return (uint32_t)(&top - (__brkval ? __brkval : &__heap_start));
}

uint32_t getCpuFrequencyMhz(void) { return 240; }                  /* the ESP32's (the hidden AVR runs at 16 MHz) */
bool setCpuFrequencyMhz(uint32_t mhz) { (void)mhz; return true; }
uint32_t getXtalFrequencyMhz(void) { return 40; }
uint32_t getApbFrequency(void) { return 80000000UL; }

void tep_log(const char *text) { tl_log(text); }

void vTaskDelay(TickType_t ticks) { delay(ticks); }
TickType_t xTaskGetTickCount(void) { return (TickType_t)millis(); }

static uint64_t tl_sleepUs;
void esp_sleep_enable_timer_wakeup(uint64_t time_in_us) { tl_sleepUs = time_in_us; }
void esp_deep_sleep(uint64_t time_in_us) { tl_sleepUs = time_in_us; esp_deep_sleep_start(); }
void esp_deep_sleep_start(void)
{
	uint8_t *r = tep_link.req;
	r[0] = TL_RESTART;
	uint32_t ms = (uint32_t)(tl_sleepUs / 1000ULL);
	memcpy(r + 1, &ms, 4);
	tl_call(5);
	for (;;) {}
}

}  // extern "C"

/* ---------------------------------------------------------------- the clock */
static bool tl_timeSynced;

static bool tl_syncTime(void)
{
	tep_link.req[0] = TL_TIME;
	if (tl_call(1) < 7 || !tep_link.resp[6]) return false;
	uint32_t unixTime; memcpy(&unixTime, tep_link.resp, 4);
	set_system_time((time_t)(unixTime - UNIX_OFFSET));
	if (!tl_timeSynced) { tl_timeSynced = true; tl_clockStart(); }
	return true;
}

void configTime(long gmtOffset_sec, int daylightOffset_sec, const char *server1, const char *server2, const char *server3)
{
	(void)server2; (void)server3;
	set_zone(gmtOffset_sec + daylightOffset_sec);
	uint8_t *r = tep_link.req;
	r[0] = TL_CONFIG_TIME;
	int32_t g = gmtOffset_sec, d = daylightOffset_sec;
	memcpy(r + 1, &g, 4); memcpy(r + 5, &d, 4);
	size_t n = server1 ? strlen(server1) : 0;
	if (n > 200) n = 200;
	if (n) memcpy(r + 9, server1, n);
	r[9 + n] = 0;
	tl_call((uint16_t)(10 + n));
	tl_timeSynced = false;
}

void configTzTime(const char *tz, const char *server1, const char *server2, const char *server3)
{
	/* POSIX TZ strings ("PKT-5", "CET-1CEST,M3.5.0,M10.5.0/3"): the first offset only */
	long off = 0;
	if (tz) {
		const char *p = tz;
		while (*p && !(*p == '-' || *p == '+' || (*p >= '0' && *p <= '9'))) ++p;
		if (*p) off = -atol(p) * 3600L;
	}
	configTime(off, 0, server1, server2, server3);
}

bool getLocalTime(struct tm *info, uint32_t ms)
{
	uint32_t start = millis();
	while (!tl_timeSynced) {
		if (tl_syncTime()) break;
		if (millis() - start >= ms) return false;
		delay(10);
	}
	time_t now = time(NULL);
	localtime_r(&now, info);
	return info->tm_year > (2016 - 1900);
}
