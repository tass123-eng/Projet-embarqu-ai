/* TEP Boards for Proteus: attachInterrupt() / attachInterruptArg() / detachInterrupt() are in tep32_link.c - every GPIO
 * interrupt goes through the board model (Proteus has no pin-change interrupts; the AVR's INT pins are not on the board).
 * The Arduino AVR core's WInterrupts.c (LGPL 2.1) is not used. */
