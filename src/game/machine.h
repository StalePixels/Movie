/* Time, sound and keys. In main memory. */
#ifndef MACHINE_H
#define MACHINE_H

#include <stdint.h>

/* Time goes in parts of 1/300 s, so that a frame is a whole number of them at
 * 50 Hz and at 60 Hz. A pass of the original takes 300000 T-states. */
#define STEP        6           /* 1/50 s */
#define PASS        26

extern volatile uint8_t clock;
extern volatile uint8_t frames;

void frame_50(void);
void frame_60(void);
void frame_wait(void);

/* --- sound.c ----------------------------------------------------------------*/

void sound_start(void);
void sound_step(void);          /* 50 times a second */

/* --- keys.c -----------------------------------------------------------------*/

/* What the player steers with: a choice of the original. */
#define BY_KEYS     0
#define BY_KEMPSTON 1
#define BY_SINCLAIR 2
#define BY_CURSOR   3
extern uint8_t steers_by;

void keys_step(void);           /* in the interrupt */
void keys_read(void);           /* stick, type_end */
uint8_t key_take(void);         /* the key that was typed last, in the original's code, or 0 */

#define K_ENTER     1
#define K_DELETE    2

#endif
