/* TEP Boards for Proteus - the sketch's side of the link to the board model (see tep32_link.h).
 *  * tl_call(): one request at a time, interrupts off while it waits (the model answers within ~20 us of simulation time);
 *    if the model never answers (the HEX on a plain AVR) the link is marked dead and later requests return at once;
 *  * the GPIO interrupt dispatcher: the model counts each attached pin's edges; Timer5 (20 kHz, on while an interrupt or the
 *    clock needs it) calls the handlers - once per edge, in the order the pins were attached;
 *  * the 1 s system tick of the avr-libc clock (time(), localtime()) after configTime().
 * The Engineering Projects - www.TheEngineeringProjects.com
 */
#include "Arduino.h"
#include "tep32_link.h"
#include <string.h>
#include <time.h>

tep_link_t tep_link __attribute__((used)) = { {'T', 'E', 'P', 'L', 'I', 'N', 'K', '1'}, TL_VERSION };
static uint8_t tl_dead;

uint8_t tl_alive(void) { return !tl_dead; }

/* req[0..len-1] is already in tep_link.req; returns the answer's length (0xFFFF: no model) */
uint16_t tl_call(uint16_t len)
{
	if (tl_dead) return 0xFFFF;
	uint8_t sreg = SREG;
	cli();
	tep_link.reqLen = len;
	uint8_t seq = tep_link.reqSeq + 1;
	tep_link.reqSeq = seq;
	uint32_t spins = 0;
	while (tep_link.respSeq != seq) {
		if (++spins > 400000UL) {                                       /* ~0.25 s: no board model */
			tl_dead = 1;
			SREG = sreg;
			return 0xFFFF;
		}
	}
	uint16_t n = tep_link.respLen;
	SREG = sreg;
	return n;
}

uint16_t tl_read16(volatile uint16_t *p)
{
	uint16_t a, b;
	do { a = *p; b = *p; } while (a != b);
	return a;
}

void tl_log(const char *text)
{
	size_t n = strlen(text);
	if (n > TL_REQ_MAX - 2) n = TL_REQ_MAX - 2;
	tep_link.req[0] = TL_LOG;
	memcpy(tep_link.req + 1, text, n);
	tl_call((uint16_t)(n + 1));
}

/* ---------------------------------------------------------------- the GPIO interrupt dispatcher */
typedef struct {
	uint8_t pin, done;
	void (*fn)(void);
	void (*fnArg)(void *);
	void *arg;
} tl_irq_t;
#define TL_MAX_IRQ 12
static tl_irq_t tl_irqs[TL_MAX_IRQ];
static volatile uint8_t tl_nIrq;
static volatile uint8_t tl_timerUsers;                                   /* bit 0: interrupts, bit 1: the clock */
static volatile uint16_t tl_tick;

static void tl_timer(uint8_t user, uint8_t on)
{
	uint8_t sreg = SREG;
	cli();
	if (on) tl_timerUsers |= user; else tl_timerUsers &= (uint8_t)~user;
	if (tl_timerUsers) {
		if (!(TIMSK5 & _BV(OCIE5A))) {
			TCCR5A = 0;
			TCCR5B = _BV(WGM52) | _BV(CS51);                       /* CTC, clk/8 */
			OCR5A = 99;                                            /* 16 MHz / 8 / 100 = 20 kHz */
			TCNT5 = 0;
			TIMSK5 |= _BV(OCIE5A);
		}
	} else {
		TIMSK5 &= (uint8_t)~_BV(OCIE5A);
	}
	SREG = sreg;
}

ISR(TIMER5_COMPA_vect)
{
	if ((tl_timerUsers & 2) && ++tl_tick >= 20000) { tl_tick = 0; system_tick(); }
	if (!tep_link.irqAny) return;
	tep_link.irqAny = 0;
	for (uint8_t i = 0; i < tl_nIrq; ++i) {
		tl_irq_t *q = &tl_irqs[i];
		const uint8_t c = tep_link.irqCount[q->pin];
		while (q->done != c) {
			++q->done;
			if (q->fn) q->fn(); else if (q->fnArg) q->fnArg(q->arg);
		}
	}
}

static void tl_attach(uint8_t pin, void (*fn)(void), void (*fnArg)(void *), void *arg, int mode)
{
	if (pin >= TL_PINS) return;
	uint8_t sreg = SREG;
	cli();
	uint8_t i = 0;
	for (; i < tl_nIrq; ++i) if (tl_irqs[i].pin == pin) break;
	if (i == tl_nIrq) {
		if (tl_nIrq >= TL_MAX_IRQ) { SREG = sreg; return; }
		++tl_nIrq;
	}
	tl_irqs[i].pin = pin; tl_irqs[i].fn = fn; tl_irqs[i].fnArg = fnArg; tl_irqs[i].arg = arg;
	tl_irqs[i].done = tep_link.irqCount[pin];
	SREG = sreg;
	tep_link.req[0] = TL_IRQ; tep_link.req[1] = pin; tep_link.req[2] = (uint8_t)mode;
	tl_call(3);
	tl_timer(1, 1);
}

void attachInterrupt(uint8_t pin, void (*fn)(void), int mode) { tl_attach(pin, fn, 0, 0, mode); }
void attachInterruptArg(uint8_t pin, void (*fn)(void *), void *arg, int mode) { tl_attach(pin, 0, fn, arg, mode); }

void detachInterrupt(uint8_t pin)
{
	if (pin >= TL_PINS) return;
	tep_link.req[0] = TL_IRQ; tep_link.req[1] = pin; tep_link.req[2] = 0xFF;
	tl_call(3);
	uint8_t sreg = SREG;
	cli();
	for (uint8_t i = 0; i < tl_nIrq; ++i)
		if (tl_irqs[i].pin == pin) {
			for (uint8_t j = i; j + 1 < tl_nIrq; ++j) tl_irqs[j] = tl_irqs[j + 1];
			--tl_nIrq;
			break;
		}
	if (!tl_nIrq) tl_timerUsers &= (uint8_t)~1;
	SREG = sreg;
	tl_timer(1, tl_nIrq != 0);
}

/* the avr-libc clock: set from the model's time (NTP) and ticked every second */
void tl_clockStart(void) { tl_timer(2, 1); }
