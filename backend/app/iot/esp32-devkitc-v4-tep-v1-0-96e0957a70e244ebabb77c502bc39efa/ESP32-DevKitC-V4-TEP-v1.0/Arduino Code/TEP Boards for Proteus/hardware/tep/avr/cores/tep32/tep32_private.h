/* TEP Boards for Proteus - core-internal helpers shared by the core's files (not for sketches).
 * The Engineering Projects - www.TheEngineeringProjects.com
 */
#ifndef TEP32_PRIVATE_H
#define TEP32_PRIVATE_H

#include <stdint.h>
#include "tep32_link.h"

#ifdef __cplusplus
extern "C" {
#endif

extern tep_link_t tep_link;
extern uint8_t tl_pwmPins[5];                  /* bit set: the board model drives this GPIO (ledc / analogWrite / servo) */
extern uint8_t tl_pullDown[5];                 /* bit set: INPUT_PULLDOWN (the model's weak pull-down) */
uint16_t tl_call(uint16_t len);
uint16_t tl_read16(volatile uint16_t *p);
uint8_t tl_alive(void);
void tl_log(const char *text);
void tl_pwmStop(uint8_t pin);
void tl_clockStart(void);

#define TL_BIT(m, p) ((m)[(p) >> 3] & (uint8_t)(1u << ((p) & 7)))
#define TL_SET(m, p) ((m)[(p) >> 3] |= (uint8_t)(1u << ((p) & 7)))
#define TL_CLR(m, p) ((m)[(p) >> 3] &= (uint8_t)~(1u << ((p) & 7)))

#ifdef __cplusplus
}
#endif

#endif
