/* TEP Boards for Proteus - the ESP32 Arduino API this board offers (Arduino-ESP32 2.x / 3.x names), on top of the AVR core.
 * In Proteus the sketch runs on a hidden ATmega2560 (16 MHz, 8 KB RAM); the board model (TEPNET.DLL) does what the ESP32's
 * hardware does: the PWM, the GPIO interrupts, the touch pads, the DAC, the BOOT button, Wi-Fi.
 * Not here: FreeRTOS tasks, Bluetooth, the file systems, ESP-IDF calls.
 * The Engineering Projects - www.TheEngineeringProjects.com
 */
#ifndef TEP_ESP32_HAL_H
#define TEP_ESP32_HAL_H

#include <stdint.h>
#include <stdbool.h>
#include <time.h>

#ifdef __cplusplus
extern "C" {
#endif

/* attributes that place code / data on the real chip: nothing to do here */
#define IRAM_ATTR
#define DRAM_ATTR
#define RTC_DATA_ATTR
#define RTC_NOINIT_ATTR
#define RTC_RODATA_ATTR
#define WORD_ALIGNED_ATTR
#define ARDUINO_ISR_ATTR
#define ESP_IDF_VERSION_MAJOR 4

/* the LEDC PWM */
typedef enum { NOTE_C, NOTE_Cs, NOTE_D, NOTE_Eb, NOTE_E, NOTE_F, NOTE_Fs, NOTE_G, NOTE_Gs, NOTE_A, NOTE_Bb, NOTE_B, NOTE_MAX } note_t;
double ledcSetup(uint8_t channel, double freq, uint8_t resolution_bits);
void ledcAttachPin(uint8_t pin, uint8_t channel);
void ledcDetachPin(uint8_t pin);
bool ledcAttach(uint8_t pin, uint32_t freq, uint8_t resolution);
bool ledcAttachChannel(uint8_t pin, uint32_t freq, uint8_t resolution, uint8_t channel);
bool ledcDetach(uint8_t pin);
bool ledcWrite(uint8_t pinOrChannel, uint32_t duty);
uint32_t ledcRead(uint8_t pinOrChannel);
uint32_t ledcReadFreq(uint8_t pinOrChannel);
bool ledcChangeFrequency(uint8_t pin, uint32_t freq, uint8_t resolution);
double ledcWriteTone(uint8_t pinOrChannel, double freq);
double ledcWriteNote(uint8_t pinOrChannel, note_t note, uint8_t octave);

/* the ADC (0..3.3 V) and analogWrite settings */
void analogReadResolution(uint8_t bits);
void analogSetWidth(uint8_t bits);
void analogSetAttenuation(uint8_t attenuation);
void analogSetPinAttenuation(uint8_t pin, uint8_t attenuation);
void analogSetClockDiv(uint8_t div);
void adcAttachPin(uint8_t pin);
uint32_t analogReadMilliVolts(uint8_t pin);
void analogWriteResolution(uint8_t bits);
void analogWriteFrequency(uint32_t freq);
enum { ADC_0db, ADC_2_5db, ADC_6db, ADC_11db, ADC_ATTENDB_MAX };

/* touch pads, DAC, sensors, interrupts with an argument */
typedef uint16_t touch_value_t;
touch_value_t touchRead(uint8_t pin);
void dacWrite(uint8_t pin, uint8_t value);
void dacDisable(uint8_t pin);
float temperatureRead(void);
int hallRead(void);
void attachInterruptArg(uint8_t pin, void (*fn)(void *), void *arg, int mode);

/* chip / system */
uint32_t esp_random(void);
void esp_fill_random(void *buf, size_t len);
void esp_restart(void);
uint32_t esp_get_free_heap_size(void);
uint32_t getCpuFrequencyMhz(void);
bool setCpuFrequencyMhz(uint32_t mhz);
uint32_t getXtalFrequencyMhz(void);
uint32_t getApbFrequency(void);
void tep_log(const char *text);                                    /* a line in Proteus' simulation log */

/* the parts of FreeRTOS a loop() uses */
typedef uint32_t TickType_t;
typedef int BaseType_t;
typedef unsigned int UBaseType_t;
typedef void *TaskHandle_t;
#define portTICK_PERIOD_MS 1
#define portTICK_RATE_MS 1
#define portMAX_DELAY 0xFFFFFFFFUL
#define pdMS_TO_TICKS(ms) ((TickType_t)(ms))
#define pdTRUE 1
#define pdFALSE 0
#define pdPASS 1
#define configTICK_RATE_HZ 1000
void vTaskDelay(TickType_t ticks);
TickType_t xTaskGetTickCount(void);
typedef struct { uint8_t owner; } portMUX_TYPE;
#define portMUX_INITIALIZER_UNLOCKED {0}
#define portENTER_CRITICAL(mux) do { (void)(mux); cli(); } while (0)
#define portEXIT_CRITICAL(mux) do { (void)(mux); sei(); } while (0)
#define portENTER_CRITICAL_ISR(mux) do { (void)(mux); } while (0)
#define portEXIT_CRITICAL_ISR(mux) do { (void)(mux); } while (0)
#define taskENTER_CRITICAL(mux) portENTER_CRITICAL(mux)
#define taskEXIT_CRITICAL(mux) portEXIT_CRITICAL(mux)
#define taskYIELD() yield()

/* the ESP-IDF / Arduino-ESP32 log macros: off (as with the default "None" core debug level) */
#define log_e(...) do {} while (0)
#define log_w(...) do {} while (0)
#define log_i(...) do {} while (0)
#define log_d(...) do {} while (0)
#define log_v(...) do {} while (0)
#define ESP_LOGE(tag, ...) do {} while (0)
#define ESP_LOGW(tag, ...) do {} while (0)
#define ESP_LOGI(tag, ...) do {} while (0)
#define ESP_LOGD(tag, ...) do {} while (0)
#define ESP_LOGV(tag, ...) do {} while (0)

/* deep sleep: the board model holds the board in reset for the time, then it boots again (as the real one) */
void esp_sleep_enable_timer_wakeup(uint64_t time_in_us);
void esp_deep_sleep_start(void);
void esp_deep_sleep(uint64_t time_in_us);

#ifdef __cplusplus
}

/* the clock: configTime() asks the board model's NTP; getLocalTime() / time() / localtime() then run */
void configTime(long gmtOffset_sec, int daylightOffset_sec, const char *server1, const char *server2 = 0, const char *server3 = 0);
void configTzTime(const char *tz, const char *server1, const char *server2 = 0, const char *server3 = 0);
bool getLocalTime(struct tm *info, uint32_t ms = 5000);

#include "Esp.h"
#endif

#endif
