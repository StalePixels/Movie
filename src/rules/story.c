/* What happens in some rooms, and the end of the game. */
#include "rules.h"

#define EVENTS      0x72F8      /* a room, and what happens there */
#define EVENTS_N    18
#define P_TAPE      0xF6

/* WORKAROUND(z88dk bank-array-integer-range): z80asm warns "integer range" for an
 * index into an array of a 16K bank, so it has a pointer to it. The plain form has none. */
static uint8_t happened_body[EVENTS_N];
static uint8_t *const happened = happened_body;
static uint8_t end_wait;

static void digits(uint8_t *to, uint8_t n)
{
    uint8_t v = ((uint16_t)n * 100) >> 8;

    to[0] = 0x23 + v / 10;
    to[1] = 0x23 + v % 10;
}

void score_text(void)
{
    digits(score_digits, score);
    digits(score_digits + 2, rooms_seen);
}

/* The radio in the first room. */
#define radio       things[T_ROOM + 8]

/* Takes a thing out of the room, if it lies there. */
static uint8_t gives(uint8_t pic)
{
    uint8_t n;

    for (n = 0; n != 3; ++n)
        if (things[T_ITEM + n].pic == pic) {
            vanish(&things[T_ITEM + n]);
            return 1;
        }
    return 0;
}

static uint8_t nobody(void)
{
    const thing_t *t;

    for (t = &things[T_ROOM]; t != things + THINGS && t->flags; ++t)
        if (t->flags & F_LONG && (uint8_t)(t->pic - 1) < 0xA3)
            return 0;
    return 1;
}

void story(void)
{
    uint8_t n, v, done;

    if (score == 0xFF) {
        if (!--end_wait)
            game_over = 1;
        else
            radio.ask = A_SAY;
        return;
    }
    for (n = 0; n != EVENTS_N; ++n)
        if (ORIG(EVENTS)[2 * n] == here)
            break;
    if (n == EVENTS_N || happened[n])
        goto none;
    v = ORIG(EVENTS)[2 * n + 1];
    urgent = 0x32 + (v & 15);
    switch (v >> 4) {
    case 0:
        return;
    case 1:
        done = nobody();
        break;
    case 2:
        done = gun != 0;
        break;
    case 3:
        done = gives(0xD5);
        break;
    case 4:
        done = gives(0xF4);
        break;
    case 5:
        done = gives(0xFD);
        break;
    default:
        if (!gives(P_TAPE))
            goto none;
        panel_off = 1;
        for (n = 0; n != 24; ++n)
            talk[n] = ORIG(0x7939)[n];
        radio.act = 0;
        score = 0xFF;
        goto none;
    }
    if (!done)
        return;
    happened[n] = 1;
    score += 8;
none:
    urgent = 0;
    things[T_GIRL].bits |= B_LEAVES;
    things[T_GIRL + 1].bits |= B_LEAVES;
}

void story_new(void)
{
    uint8_t n;

    for (n = 0; n != EVENTS_N; ++n)
        happened[n] = 0;
}
