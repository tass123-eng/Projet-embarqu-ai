/*
  wiring_analog.c - analog input and output
  Part of Arduino - http://www.arduino.cc/

  Copyright (c) 2005-2006 David A. Mellis

  This library is free software; you can redistribute it and/or
  modify it under the terms of the GNU Lesser General Public
  License as published by the Free Software Foundation; either
  version 2.1 of the License, or (at your option) any later version.

  This library is distributed in the hope that it will be useful,
  but WITHOUT ANY WARRANTY; without even the implied warranty of
  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
  Lesser General Public License for more details.

  You should have received a copy of the GNU Lesser General
  Public License along with this library; if not, write to the
  Free Software Foundation, Inc., 59 Temple Place, Suite 330,
  Boston, MA  02111-1307  USA

  Modified 28 September 2010 by Mark Sproul
  Modified 19 October 2026 by The Engineering Projects (TEP Boards for Proteus, ESP32 boards): analogRead takes GPIO numbers
  and answers 0..4095 for 0..3.3 V (analogReadResolution 9..16 bits), analogReadMilliVolts; analogWrite is the ESP32's
  (LEDC PWM, 1 kHz, 8 bits by default: analogWriteFrequency / analogWriteResolution) - the board model makes the PWM.
*/

#include "wiring_private.h"
#include "pins_arduino.h"
#include "tep32_private.h"

static const int8_t tl_adc[NUM_DIGITAL_PINS] = TEP_ADC_CHANNELS;
static uint8_t tl_readBits = 12;
static uint8_t tl_writeBits = 8;
static uint32_t tl_writeFreq = 1000;

void analogReference(uint8_t mode) { (void)mode; }                 /* the ESP32 has no reference pin: always 0..3.3 V */

static int tl_adcRaw(uint8_t pin)
{
	if (pin >= NUM_DIGITAL_PINS) return -1;
	int8_t ch = tl_adc[pin];
	if (ch < 0) return -1;
	ADCSRB = (ADCSRB & ~(1 << MUX5)) | (((ch >> 3) & 0x01) << MUX5);
	ADMUX = (1 << REFS0) | (ch & 0x07);                           /* AVCC (the 3.3 V rail) */
	sbi(ADCSRA, ADSC);
	while (bit_is_set(ADCSRA, ADSC));
	uint8_t low = ADCL;
	uint8_t high = ADCH;
	return (high << 8) | low;
}

int analogRead(uint8_t pin)
{
	int raw = tl_adcRaw(pin);
	if (raw < 0) return 0;
	uint32_t v = (uint32_t)raw * 4095UL / 1023UL;                  /* 10 bits -> 12 bits */
	if (tl_readBits > 12) v <<= (tl_readBits - 12);
	else if (tl_readBits < 12) v >>= (12 - tl_readBits);
	return (int)v;
}

void analogReadResolution(uint8_t bits) { if (bits >= 1 && bits <= 16) tl_readBits = bits; }
void analogSetWidth(uint8_t bits) { analogReadResolution(bits); }
void analogSetAttenuation(uint8_t attenuation) { (void)attenuation; }
void analogSetPinAttenuation(uint8_t pin, uint8_t attenuation) { (void)pin; (void)attenuation; }
void analogSetClockDiv(uint8_t div) { (void)div; }
void adcAttachPin(uint8_t pin) { (void)pin; }

uint32_t analogReadMilliVolts(uint8_t pin)
{
	int raw = tl_adcRaw(pin);
	if (raw < 0) return 0;
	return (uint32_t)raw * 3300UL / 1023UL;
}

void analogWriteResolution(uint8_t bits) { if (bits >= 1 && bits <= 16) tl_writeBits = bits; }
void analogWriteFrequency(uint32_t freq) { if (freq) tl_writeFreq = freq; }

/* in esp32-hal-ledc.c */
uint8_t tl_ledcPin(uint8_t pin, uint32_t freq, uint8_t bits, uint32_t duty);

void analogWrite(uint8_t pin, int val)
{
	if (pin >= NUM_DIGITAL_PINS || !digitalPinCanOutput(pin)) return;
	if (val < 0) val = 0;
	tl_ledcPin(pin, tl_writeFreq, tl_writeBits, (uint32_t)val);
}
