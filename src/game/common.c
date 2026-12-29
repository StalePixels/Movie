/* What more than one bank uses, so it is in main memory. */
#include "rules/rules.h"

uint8_t chance_seed;
uint8_t answer, answer_to;
uint8_t urgent;

uint8_t far_find(uint8_t v, uint16_t list, uint8_t n)
{
    uint8_t i;

    for (i = 0; i != n; ++i)
        if (far_byte(list + i) == v)
            return i + 1;
    return 0;
}

uint8_t distance(uint8_t a, uint8_t b)
{
    return a >= b ? a - b : b - a;
}

uint8_t chance(void)
{
    chance_seed = (uint8_t)(chance_seed + 1) * 21;
    return chance_seed >> 4;
}

/* Word n of the original's list: its characters have bit 7 on the first one. */
const uint8_t *word_find(const uint8_t *p, uint8_t n)
{
    do {
        while (!(*++p & 0x80))
            ;
    } while (n--);
    return p;
}

void project(const thing_t *t, uint8_t *x, uint8_t *y)
{
    uint8_t p = t->pic, d, a = t->x - t->half_x, b = t->x + t->half_x, e = t->y - t->half_y, v;
    uint16_t at = t->flags & F_MIRROR ? 0x6997 : 0x695F;

    /* Some pictures go a bit to the side. */
    d = 0xFE;
    for (;;) {
        v = ORIG(++at)[0];
        if (!v) {
            d = 0;
            break;
        }
        if (v == 0xFF)
            ++d;
        else if (v == p)
            break;
    }
    if (p < 0xA4)
        d += 2;
    v = e + a + room.left - 0x80 - d;
    *x = v ? v : 1;
    d = e - b;
    *y = (uint8_t)((int8_t)d >> 1) + t->h + room.up;
}
