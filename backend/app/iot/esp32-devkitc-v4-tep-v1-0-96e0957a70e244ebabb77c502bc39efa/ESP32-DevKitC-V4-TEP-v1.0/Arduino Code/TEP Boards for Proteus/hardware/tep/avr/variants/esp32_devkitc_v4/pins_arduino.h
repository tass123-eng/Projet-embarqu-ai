/*
  pins_arduino.h - TEP Boards for Proteus: ESP32-DevKitC V4 (Espressif, 38 pins).
  The pin numbers are the ESP32's GPIO numbers (0 .. 39), as on the real board (pin 23 = GPIO23 ...). In Proteus the sketch runs on
  a hidden ATmega2560; each GPIO is one of its pins (the board model routes the rest: PWM, interrupts, Wi-Fi):
    GPIO1 / 3 = PE1 / PE0 (Serial), 17 / 16 = PH1 / PH0 (Serial2), 21 / 22 = PD1 / PD0 (Wire), 18 / 19 / 23 / 5 = PB1 / PB3 /
    PB2 / PB0 (SPI), 36 39 32 33 34 35 = PF0 PF3 PF4 PF5 PF6 PF7, 25 / 26 = PF1 / PF2, 4 2 15 13 12 14 27 = PK0 PK2 .. PK7;
    GPIO0 = PK1 (a header pin; the BOOT button pulls it LOW). GPIO6 .. 11 (CLK, SD0 .. SD3, CMD) are the module's flash: not usable.
  The board has no user LED: LED_BUILTIN is not defined (wire an LED to a GPIO).
  Based on the Arduino AVR core's Mega variant (Copyright (c) 2007 David A. Mellis), GNU Lesser General Public License 2.1.
  The Engineering Projects - www.TheEngineeringProjects.com
*/
#ifndef Pins_Arduino_h
#define Pins_Arduino_h

#include <avr/pgmspace.h>

#define TEP_ESP32 1
#define TEP_BOARD_ESP32_DEVKITC_V4 1
#define TEP_BOARD_NAME "ESP32-DevKitC V4"
#define TEP_GPIO0_PIN 1

#define NUM_DIGITAL_PINS            40
#define NUM_ANALOG_INPUTS           16
#define analogInputToDigitalPin(p)  (p)
#define digitalPinHasPWM(p)         ((p) < 34 && digitalPinIsValid(p))
#define digitalPinIsValid(p)        ((p) < 40 && (p) != 20 && (p) != 24 && ((p) < 6 || (p) > 11) && ((p) < 28 || (p) > 31) && (p) != 37 && (p) != 38)
#define digitalPinCanOutput(p)      (digitalPinIsValid(p) && (p) < 34)

#define PIN_SPI_SS    (5)
#define PIN_SPI_MOSI  (23)
#define PIN_SPI_MISO  (19)
#define PIN_SPI_SCK   (18)
static const uint8_t SS   = PIN_SPI_SS;
static const uint8_t MOSI = PIN_SPI_MOSI;
static const uint8_t MISO = PIN_SPI_MISO;
static const uint8_t SCK  = PIN_SPI_SCK;

#define PIN_WIRE_SDA        (21)
#define PIN_WIRE_SCL        (22)
static const uint8_t SDA = PIN_WIRE_SDA;
static const uint8_t SCL = PIN_WIRE_SCL;

static const uint8_t TX = 1;
static const uint8_t RX = 3;
#define TX2 17
#define RX2 16

/* the ESP32 core's analog names (A0 = GPIO36 ...) */
static const uint8_t A0 = 36;
static const uint8_t A3 = 39;
static const uint8_t A4 = 32;
static const uint8_t A5 = 33;
static const uint8_t A6 = 34;
static const uint8_t A7 = 35;
static const uint8_t A10 = 4;
static const uint8_t A11 = 0;
static const uint8_t A12 = 2;
static const uint8_t A13 = 15;
static const uint8_t A14 = 13;
static const uint8_t A15 = 12;
static const uint8_t A16 = 14;
static const uint8_t A17 = 27;
static const uint8_t A18 = 25;
static const uint8_t A19 = 26;
/* touch pads */
static const uint8_t T0 = 4;
static const uint8_t T1 = 0;
static const uint8_t T2 = 2;
static const uint8_t T3 = 15;
static const uint8_t T4 = 13;
static const uint8_t T5 = 12;
static const uint8_t T6 = 14;
static const uint8_t T7 = 27;
static const uint8_t T8 = 33;
static const uint8_t T9 = 32;
/* DAC */
static const uint8_t DAC1 = 25;
static const uint8_t DAC2 = 26;

/* the ATmega2560 ADC channel of each GPIO (-1 = none): ADC1 channel n = AVR channel n; ADC2 on PF1 / PF2 / PK0..PK7 */
#define TEP_ADC_CHANNELS {  9, -1, 10, -1, 8, -1, -1, -1, -1, -1,  -1, -1, 13, 12, 14, 11, -1, -1, -1, -1, \
                           -1, -1, -1, -1, -1, 1, 2, 15, -1, -1,   -1, -1, 4, 5, 6, 7, 0, -1, -1, 3 }

/* no PCINT in Proteus: every GPIO interrupt goes through the board model (attachInterrupt works on any GPIO) */
#define digitalPinToPCICR(p)    ((uint8_t *)0)
#define digitalPinToPCICRbit(p) (0)
#define digitalPinToPCMSK(p)    ((uint8_t *)0)
#define digitalPinToPCMSKbit(p) (0)
#define digitalPinToInterrupt(p) (((p) < 40) ? (p) : NOT_AN_INTERRUPT)

#ifdef ARDUINO_MAIN

const uint16_t PROGMEM port_to_mode_PGM[] = {
	NOT_A_PORT, (uint16_t) &DDRA, (uint16_t) &DDRB, (uint16_t) &DDRC, (uint16_t) &DDRD, (uint16_t) &DDRE, (uint16_t) &DDRF,
	(uint16_t) &DDRG, (uint16_t) &DDRH, NOT_A_PORT, (uint16_t) &DDRJ, (uint16_t) &DDRK, (uint16_t) &DDRL,
};
const uint16_t PROGMEM port_to_output_PGM[] = {
	NOT_A_PORT, (uint16_t) &PORTA, (uint16_t) &PORTB, (uint16_t) &PORTC, (uint16_t) &PORTD, (uint16_t) &PORTE, (uint16_t) &PORTF,
	(uint16_t) &PORTG, (uint16_t) &PORTH, NOT_A_PORT, (uint16_t) &PORTJ, (uint16_t) &PORTK, (uint16_t) &PORTL,
};
const uint16_t PROGMEM port_to_input_PGM[] = {
	NOT_A_PIN, (uint16_t) &PINA, (uint16_t) &PINB, (uint16_t) &PINC, (uint16_t) &PIND, (uint16_t) &PINE, (uint16_t) &PINF,
	(uint16_t) &PING, (uint16_t) &PINH, NOT_A_PIN, (uint16_t) &PINJ, (uint16_t) &PINK, (uint16_t) &PINL,
};

/* GPIO 0..39 -> port (NOT_A_PORT: no such GPIO on the board, or the module's flash pins 6 .. 11) */
const uint8_t PROGMEM digital_pin_to_port_PGM[] = {
	PK, PE, PK, PE, PK, PB, NOT_A_PORT, NOT_A_PORT, NOT_A_PORT, NOT_A_PORT,              /* 0..9   */
	NOT_A_PORT, NOT_A_PORT, PK, PK, PK, PK, PH, PH, PB, PB,                              /* 10..19 */
	NOT_A_PORT, PD, PD, PB, NOT_A_PORT, PF, PF, PK, NOT_A_PORT, NOT_A_PORT,              /* 20..29 */
	NOT_A_PORT, NOT_A_PORT, PF, PF, PF, PF, PF, NOT_A_PORT, NOT_A_PORT, PF,              /* 30..39 */
};
const uint8_t PROGMEM digital_pin_to_bit_mask_PGM[] = {
	_BV(1), _BV(1), _BV(2), _BV(0), _BV(0), _BV(0), 0, 0, 0, 0,                          /* 0 PK1 1 PE1 2 PK2 3 PE0 4 PK0 5 PB0 */
	0, 0, _BV(5), _BV(4), _BV(6), _BV(3), _BV(0), _BV(1), _BV(1), _BV(3),                /* 12 PK5 13 PK4 14 PK6 15 PK3 16 PH0 17 PH1 18 PB1 19 PB3 */
	0, _BV(1), _BV(0), _BV(2), 0, _BV(1), _BV(2), _BV(7), 0, 0,                          /* 21 PD1 22 PD0 23 PB2 25 PF1 26 PF2 27 PK7 */
	0, 0, _BV(4), _BV(5), _BV(6), _BV(7), _BV(0), 0, 0, _BV(3),                          /* 32 PF4 33 PF5 34 PF6 35 PF7 36 PF0 39 PF3 */
};
const uint8_t PROGMEM digital_pin_to_timer_PGM[] = {          /* PWM comes from the board model (ledc), not the AVR timers */
	NOT_ON_TIMER, NOT_ON_TIMER, NOT_ON_TIMER, NOT_ON_TIMER, NOT_ON_TIMER, NOT_ON_TIMER, NOT_ON_TIMER, NOT_ON_TIMER, NOT_ON_TIMER, NOT_ON_TIMER,
	NOT_ON_TIMER, NOT_ON_TIMER, NOT_ON_TIMER, NOT_ON_TIMER, NOT_ON_TIMER, NOT_ON_TIMER, NOT_ON_TIMER, NOT_ON_TIMER, NOT_ON_TIMER, NOT_ON_TIMER,
	NOT_ON_TIMER, NOT_ON_TIMER, NOT_ON_TIMER, NOT_ON_TIMER, NOT_ON_TIMER, NOT_ON_TIMER, NOT_ON_TIMER, NOT_ON_TIMER, NOT_ON_TIMER, NOT_ON_TIMER,
	NOT_ON_TIMER, NOT_ON_TIMER, NOT_ON_TIMER, NOT_ON_TIMER, NOT_ON_TIMER, NOT_ON_TIMER, NOT_ON_TIMER, NOT_ON_TIMER, NOT_ON_TIMER, NOT_ON_TIMER,
};

#endif

#define SERIAL_PORT_MONITOR         Serial
#define SERIAL_PORT_HARDWARE        Serial
#define SERIAL_PORT_HARDWARE1       Serial2
#define SERIAL_PORT_HARDWARE_OPEN   Serial2

#endif
