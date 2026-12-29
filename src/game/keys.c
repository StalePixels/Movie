/* The controls, and the letters that the player types. */
#include <stdint.h>
#include <z80.h>

#include "game/state.h"
#include "game/machine.h"

uint8_t steers_by;

static volatile uint8_t last_key;
static uint8_t down;            /* the key that is down, in the original's code */

/* The codes of the original for each half row, from bit 0. 0: no letter. */
static const uint8_t letters[8][5] = {
    { 0x00, 0x1D, 0x1B, 0x06, 0x19 },   /* shift Z X C V */
    { 0x04, 0x16, 0x07, 0x09, 0x0A },   /* A S D F G */
    { 0x14, 0x1A, 0x08, 0x15, 0x17 },   /* Q W E R T */
    { 0x00, 0x00, 0x00, 0x00, 0x00 },   /* 1 to 5 */
    { 0x00, 0x00, 0x00, 0x00, 0x00 },   /* 0 9 8 7 6 */
    { 0x13, 0x12, 0x0C, 0x18, 0x1C },   /* P O I U Y */
    { 0x01, 0x0F, 0x0E, 0x0D, 0x0B },   /* ENTER L K J H */
    { 0x03, 0x00, 0x10, 0x11, 0x05 }    /* space, symbol, M N B */
};

static uint8_t row_read(uint8_t row)
{
    return ~z80_inp((uint16_t)(uint8_t)~(1 << row) << 8 | 0xFE) & 0x1F;
}

/* With SYMBOL SHIFT: . , ? and !, as on the Spectrum's keys. The Next's own
 * keys for them press the same two. */
static uint8_t symbol(uint8_t row, uint8_t bit)
{
    if (row == 7)
        return bit == 2 ? 0x1E : bit == 3 ? 0x1F : 0;
    if (row == 0)
        return bit == 3 ? 0x20 : 0;
    return row == 3 && bit == 0 ? 0x21 : 0;
}

void keys_step(void)
{
    uint8_t row, bit, k, v = 0;
    uint8_t shift = row_read(0) & 1, sym = row_read(7) & 2;

    for (row = 0; row != 8; ++row) {
        k = row_read(row);
        for (bit = 0; k; ++bit, k >>= 1)
            if (k & 1) {
                uint8_t c = sym ? symbol(row, bit) : letters[row][bit];

                if (shift && row == 4 && bit == 0)
                    c = K_DELETE;
                if (c)
                    v = c;
            }
    }
    if (v && v != down)
        last_key = v;
    down = v;
}

uint8_t key_take(void)
{
    uint8_t k = last_key;

    /* The interrupt can set it between the two: a 0 must not clear it. */
    if (k)
        last_key = 0;
    return k;
}

/* The original's keys: each half of the lower row turns or goes to one side, the
 * second row stops, the third walks, and the digits press the icon. */
static uint8_t by_keys(void)
{
    uint8_t a = row_read(0), b = row_read(7);

    if (a & 0x15 || b & 0x0A)
        return S_LEFT;
    if (a & 0x0A || b & 0x15)
        return S_RIGHT;
    if (row_read(3) || row_read(4))
        return S_FIRE;
    if (row_read(2) || row_read(5))
        return S_UP;
    if (row_read(1) || row_read(6))
        return S_DOWN;
    return 0;
}

void keys_read(void)
{
    uint8_t v, k;

    switch (steers_by) {
    case BY_KEYS:
        v = by_keys();
        break;
    case BY_KEMPSTON:
        v = z80_inp(0x1F) & 0x1F;
        break;
    case BY_SINCLAIR:           /* 6 7 8 9 0 */
        k = row_read(4);
        v = (k & 1 ? S_FIRE : 0) | (k & 2 ? S_UP : 0) | (k & 4 ? S_DOWN : 0) | (k & 8 ? S_RIGHT : 0) | (k & 16 ? S_LEFT : 0);
        break;
    default:                    /* 5 6 7 8 and 0 */
        k = row_read(4);
        v = (k & 1 ? S_FIRE : 0) | (k & 4 ? S_RIGHT : 0) | (k & 8 ? S_UP : 0) | (k & 16 ? S_DOWN : 0) | (row_read(3) & 16 ? S_LEFT : 0);
    }
    stick = v;
    /* With a joystick, down or fire also ends what he types. */
    type_end = steers_by && v & (S_FIRE | S_DOWN);
}
