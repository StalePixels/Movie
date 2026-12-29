/* The interrupt, and the time that it counts. */
#include <stdint.h>

#include "game/machine.h"
#include "game/show.h"

volatile uint8_t clock;
volatile uint8_t frames;

static uint8_t part;

static void frame(uint8_t n)
{
    show_next();
    ++frames;
    clock += n;
    keys_step();
    part += n;
    if (part >= STEP) {
        part -= STEP;
        sound_step();
    }
}

void frame_50(void)
{
    frame(6);
}

void frame_60(void)
{
    frame(5);
}

void frame_wait(void)
{
    uint8_t n = frames;

    while (frames == n)
        ;
}
