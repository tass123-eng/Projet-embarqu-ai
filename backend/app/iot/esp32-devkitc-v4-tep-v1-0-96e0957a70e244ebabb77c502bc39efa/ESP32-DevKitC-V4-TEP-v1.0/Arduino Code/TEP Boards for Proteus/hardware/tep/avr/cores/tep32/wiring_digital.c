/*
  wiring_digital.c - digital input and output functions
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
  Modified 19 October 2026 by The Engineering Projects (TEP Boards for Proteus, ESP32 boards): the pin numbers are GPIO
  numbers; INPUT_PULLDOWN and the PWM pins go through the board model; GPIO34..39 are input-only; GPIO0 reads the BOOT
  button (or its header pin, TEP_GPIO0_PIN); the AVR timer PWM is not used.
*/

#define ARDUINO_MAIN
#include "wiring_private.h"
#include "pins_arduino.h"
#include "tep32_private.h"

uint8_t tl_pullDown[5];

static void tl_pinMode(uint8_t pin, uint8_t mode)
{
	tep_link.req[0] = TL_PINMODE; tep_link.req[1] = pin; tep_link.req[2] = mode;
	tl_call(3);
}

void pinMode(uint8_t pin, uint8_t mode)
{
	if (pin >= NUM_DIGITAL_PINS) return;
	if (TL_BIT(tl_pwmPins, pin)) tl_pwmStop(pin);                  /* a new mode ends the PWM (as ledcDetach) */
	if (mode == INPUT_PULLDOWN) { TL_SET(tl_pullDown, pin); tl_pinMode(pin, mode); }
	else if (TL_BIT(tl_pullDown, pin)) { TL_CLR(tl_pullDown, pin); tl_pinMode(pin, mode); }

	uint8_t bit = digitalPinToBitMask(pin);
	uint8_t port = digitalPinToPort(pin);
	volatile uint8_t *reg, *out;
	if (port == NOT_A_PIN) return;
	if ((mode == OUTPUT || mode == OUTPUT_OPEN_DRAIN) && !digitalPinCanOutput(pin)) return;   /* GPIO34..39: input only */
	reg = portModeRegister(port);
	out = portOutputRegister(port);

	uint8_t oldSREG = SREG;
	cli();
	if (mode == INPUT || mode == INPUT_PULLDOWN || mode == ANALOG) {
		*reg &= ~bit;
		*out &= ~bit;
	} else if (mode == INPUT_PULLUP) {
		*reg &= ~bit;
		*out |= bit;
	} else {
		*reg |= bit;
	}
	SREG = oldSREG;
}

void digitalWrite(uint8_t pin, uint8_t val)
{
	if (pin >= NUM_DIGITAL_PINS) return;
	if (TL_BIT(tl_pwmPins, pin)) return;                           /* the pin belongs to the PWM (as on the ESP32) */
	uint8_t bit = digitalPinToBitMask(pin);
	uint8_t port = digitalPinToPort(pin);
	volatile uint8_t *out;
	if (port == NOT_A_PIN) return;
	out = portOutputRegister(port);
	uint8_t oldSREG = SREG;
	cli();
	if (val == LOW) *out &= ~bit;
	else *out |= bit;
	SREG = oldSREG;
}

int digitalRead(uint8_t pin)
{
#ifndef TEP_GPIO0_PIN
	if (pin == 0) return tep_link.boot ? LOW : HIGH;               /* GPIO0 = the BOOT button (pressed = LOW) */
#endif                                                          /* else GPIO0 is a header pin (the BOOT button pulls it LOW) */
	if (pin >= NUM_DIGITAL_PINS) return LOW;
	uint8_t bit = digitalPinToBitMask(pin);
	uint8_t port = digitalPinToPort(pin);
	if (port == NOT_A_PIN) return LOW;
	if (*portInputRegister(port) & bit) return HIGH;
	return LOW;
}
