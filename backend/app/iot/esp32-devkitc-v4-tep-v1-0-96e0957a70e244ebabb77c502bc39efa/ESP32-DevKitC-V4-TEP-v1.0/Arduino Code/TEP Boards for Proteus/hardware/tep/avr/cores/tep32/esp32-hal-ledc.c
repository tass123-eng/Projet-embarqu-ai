/* TEP Boards for Proteus - the ESP32 LEDC PWM API (Arduino-ESP32 2.x channels and 3.x pins), analogWrite and the tones.
 * The board model makes the PWM on the pin (any GPIO that can output, any frequency / 1..16 bits); the hidden AVR leaves the pin
 * an input meanwhile. ledcWrite(x, duty): x is a 2.x channel if ledcSetup() set it up, else a pin (3.x).
 * The Engineering Projects - www.TheEngineeringProjects.com
 */
#include "Arduino.h"
#include "pins_arduino.h"
#include "tep32_private.h"
#include "esp32-hal.h"

uint8_t tl_pwmPins[5];
#define CH_NONE 0xFF
#define CH_PIN 0xFE                                                 /* attached with the 3.x API (no channel) */
static uint8_t tl_pinChan[NUM_DIGITAL_PINS];
static uint8_t tl_init;
static struct { uint32_t freq; uint32_t duty; uint8_t bits, used; } tl_ch[16];

static void tl_initTables(void)
{
	if (tl_init) return;
	tl_init = 1;
	for (uint8_t i = 0; i < NUM_DIGITAL_PINS; ++i) tl_pinChan[i] = CH_NONE;
}

static void tl_send(uint8_t pin, uint8_t bits, uint32_t freq, uint32_t duty)
{
	uint8_t *r = tep_link.req;
	r[0] = TL_PWM; r[1] = pin; r[2] = bits;
	memcpy(r + 3, &freq, 4); memcpy(r + 7, &duty, 4);
	tl_call(11);
}

static void tl_release(uint8_t pin)                                 /* the AVR pin floats while the model drives it */
{
	uint8_t bit = digitalPinToBitMask(pin), port = digitalPinToPort(pin);
	if (port == NOT_A_PORT) return;
	uint8_t s = SREG; cli();
	*portModeRegister(port) &= (uint8_t)~bit;
	*portOutputRegister(port) &= (uint8_t)~bit;
	SREG = s;
}

static uint8_t tl_start(uint8_t pin, uint8_t chan, uint32_t freq, uint8_t bits, uint32_t duty)
{
	tl_initTables();
	if (pin >= NUM_DIGITAL_PINS || !digitalPinCanOutput(pin)) return 0;
	tl_release(pin);
	tl_pinChan[pin] = chan;
	TL_SET(tl_pwmPins, pin);
	tl_send(pin, bits, freq, duty);
	return 1;
}

void tl_pwmStop(uint8_t pin)
{
	tl_initTables();
	if (pin >= NUM_DIGITAL_PINS) return;
	TL_CLR(tl_pwmPins, pin);
	tl_pinChan[pin] = CH_NONE;
	tl_send(pin, 0, 0, 0);
}

uint8_t tl_ledcPin(uint8_t pin, uint32_t freq, uint8_t bits, uint32_t duty)   /* analogWrite */
{
	tl_initTables();
	if (pin >= NUM_DIGITAL_PINS) return 0;
	if (!TL_BIT(tl_pwmPins, pin)) return tl_start(pin, CH_PIN, freq, bits, duty);
	tl_send(pin, 0, 0xFFFFFFFFUL, duty);
	return 1;
}

/* ---- Arduino-ESP32 2.x: channels */
double ledcSetup(uint8_t channel, double freq, uint8_t resolution_bits)
{
	tl_initTables();
	if (channel >= 16 || resolution_bits < 1 || resolution_bits > 16) return 0;
	tl_ch[channel].freq = (uint32_t)freq; tl_ch[channel].bits = resolution_bits; tl_ch[channel].used = 1;
	for (uint8_t p = 0; p < NUM_DIGITAL_PINS; ++p)
		if (tl_pinChan[p] == channel) tl_send(p, resolution_bits, (uint32_t)freq, tl_ch[channel].duty);
	return freq;
}

void ledcAttachPin(uint8_t pin, uint8_t channel)
{
	if (channel >= 16) return;
	tl_initTables();
	if (!tl_ch[channel].used) { tl_ch[channel].freq = 5000; tl_ch[channel].bits = 8; tl_ch[channel].used = 1; }
	tl_start(pin, channel, tl_ch[channel].freq, tl_ch[channel].bits, tl_ch[channel].duty);
}

void ledcDetachPin(uint8_t pin) { tl_pwmStop(pin); }

/* ---- Arduino-ESP32 3.x: pins */
bool ledcAttach(uint8_t pin, uint32_t freq, uint8_t resolution)
{
	if (resolution < 1 || resolution > 16) return false;
	return tl_start(pin, CH_PIN, freq, resolution, 0);
}

bool ledcAttachChannel(uint8_t pin, uint32_t freq, uint8_t resolution, uint8_t channel)
{
	if (channel >= 16) return false;
	ledcSetup(channel, freq, resolution);
	ledcAttachPin(pin, channel);
	return true;
}

bool ledcDetach(uint8_t pin) { tl_pwmStop(pin); return true; }

bool ledcWrite(uint8_t pinOrChannel, uint32_t duty)
{
	tl_initTables();
	if (pinOrChannel < 16 && tl_ch[pinOrChannel].used) {
		tl_ch[pinOrChannel].duty = duty;
		for (uint8_t p = 0; p < NUM_DIGITAL_PINS; ++p)
			if (tl_pinChan[p] == pinOrChannel) tl_send(p, 0, 0xFFFFFFFFUL, duty);
		return true;
	}
	if (pinOrChannel < NUM_DIGITAL_PINS && TL_BIT(tl_pwmPins, pinOrChannel)) { tl_send(pinOrChannel, 0, 0xFFFFFFFFUL, duty); return true; }
	return false;
}

uint32_t ledcRead(uint8_t pinOrChannel)
{
	tl_initTables();
	if (pinOrChannel < 16 && tl_ch[pinOrChannel].used) return tl_ch[pinOrChannel].duty;
	if (pinOrChannel >= NUM_DIGITAL_PINS) return 0;
	tep_link.req[0] = TL_PINREAD; tep_link.req[1] = pinOrChannel;
	if (tl_call(2) < 6) return 0;
	uint32_t d; memcpy(&d, tep_link.resp + 2, 4);
	return d;
}

uint32_t ledcReadFreq(uint8_t pinOrChannel)
{
	tl_initTables();
	if (pinOrChannel < 16 && tl_ch[pinOrChannel].used) return tl_ch[pinOrChannel].freq;
	return 0;
}

bool ledcChangeFrequency(uint8_t pin, uint32_t freq, uint8_t resolution)
{
	if (pin >= NUM_DIGITAL_PINS || !TL_BIT(tl_pwmPins, pin)) return false;
	tl_send(pin, resolution, freq, 0);
	return true;
}

double ledcWriteTone(uint8_t pinOrChannel, double freq)
{
	tl_initTables();
	const uint32_t f = (uint32_t)freq;
	if (pinOrChannel < 16 && tl_ch[pinOrChannel].used) {
		tl_ch[pinOrChannel].freq = f; tl_ch[pinOrChannel].bits = 10; tl_ch[pinOrChannel].duty = f ? 512 : 0;
		for (uint8_t p = 0; p < NUM_DIGITAL_PINS; ++p)
			if (tl_pinChan[p] == pinOrChannel) tl_send(p, 10, f ? f : 1, tl_ch[pinOrChannel].duty);
		return freq;
	}
	if (pinOrChannel < NUM_DIGITAL_PINS) {
		if (!TL_BIT(tl_pwmPins, pinOrChannel)) tl_start(pinOrChannel, CH_PIN, f ? f : 1, 10, f ? 512 : 0);
		else tl_send(pinOrChannel, 10, f ? f : 1, f ? 512 : 0);
	}
	return freq;
}

double ledcWriteNote(uint8_t pinOrChannel, note_t note, uint8_t octave)
{
	static const uint16_t base[12] = {4186, 4435, 4699, 4978, 5274, 5588, 5920, 6272, 6645, 7040, 7459, 7902};   /* octave 8 */
	if (octave > 8 || note >= NOTE_MAX) return 0;
	return ledcWriteTone(pinOrChannel, (double)base[note] / (double)(1u << (8 - octave)));
}
