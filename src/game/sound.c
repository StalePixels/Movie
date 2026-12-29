/* The sounds. The original has clicks and one tone at a time, on the beeper:
 * here each is on a channel of the AY of its own. */
#include <stdint.h>
#include <z80.h>

#include "game/state.h"
#include "game/machine.h"

/* A period of the tone is 3.5 times the original's delay between two edges. All
 * tones last 16 ms, one step of the clock. */
static const uint16_t tones[6] = { 0, 0, 18, 28, 140, 420 };

static volatile uint8_t wanted, step_wanted;

void noise(uint8_t n)
{
    if (n == N_STEP)
        step_wanted = 1;
    else
        wanted = n;
}

static void ay(uint8_t reg, uint8_t value)
{
    z80_outp(0xFFFD, reg);
    z80_outp(0xBFFD, value);
}

void sound_start(void)
{
    z80_outp(0xFFFD, 0xFF);     /* the first of the three chips, on both sides */
    ay(7, 0x2E);                /* a tone on A, noise on B */
    ay(6, 6);
    ay(8, 0);
    ay(9, 0);
    ay(10, 0);
}

void sound_step(void)
{
    uint8_t n = wanted;

    wanted = 0;
    if (n) {
        ay(0, (uint8_t)tones[n]);
        ay(1, tones[n] >> 8);
    }
    ay(8, n ? 13 : 0);
    ay(9, step_wanted ? 9 : 0);
    step_wanted = 0;
}
