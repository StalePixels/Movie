/* The colours of the rooms, in RAM from the start, and those of all pictures. */
#include <stdint.h>
#include <arch/zxn.h>

#include "inside.h"

#define COMMON  160             /* indexes 0 to 159 */
#define ROOM    64              /* the 64 after them */

/* In main memory, as they are on the card: 2 bytes for each colour. */
extern uint8_t common_colours[COMMON * 2 + 8];

/* Takes colours from the hardware palette. */
static void save(uint8_t *p, uint8_t first, uint8_t count)
{
    for (; count; --count) {
        ZXN_WRITE_REG(REG_PALETTE_INDEX, first++);
        *p++ = ZXN_READ_REG(REG_PALETTE_VALUE_8);
        *p++ = ZXN_READ_REG(REG_PALETTE_VALUE_16);
    }
}

/* Reads the colours from the card, through the second palette of Layer 2. The
 * loading screen shows with the first one. */
void *colours_start(void)
{
    load_palette(SET_COMMON, RPC_SELECT_LAYER_2_PALETTE_1);
    load_palette(SET_FRONT, RPC_SELECT_LAYER_2_PALETTE_1);
    ZXN_NEXTREG(REG_PALETTE_CONTROL, RPC_SELECT_LAYER_2_PALETTE_1);
    save(common_colours, 0, COMMON);
    save(common_colours + COMMON * 2, C_FRONT, 4);
    return 0;
}

/* Colours to Layer 2 and to the sprites. When the game stands still they turn
 * blue, and before it ends red. front: they hide the sprites. */
static void put(const uint8_t *from, uint8_t first, uint8_t count, uint8_t front)
{
    uint8_t which, n, a, b;
    const uint8_t *p;

    for (which = 0; which != 2; ++which) {
        ZXN_WRITE_REG(REG_PALETTE_CONTROL, which ? RPC_SELECT_SPRITES_PALETTE_0 : RPC_SELECT_LAYER_2_PALETTE_0);
        ZXN_WRITE_REG(REG_PALETTE_INDEX, first);
        p = from;
        for (n = count; n; --n) {
            a = *p++;
            b = *p++ & 1;
            if (inverse & 0x08)
                a = (a >> 1 & 0x6C) | (a & 3) | 1;
            if (inverse & 0x10) {
                a = (a & 0xE0) | (a >> 1 & 0x0C) | (a >> 1 & 1);
                b = 0;
            }
            ZXN_WRITE_REG(REG_PALETTE_VALUE_16, a);
            ZXN_WRITE_REG(REG_PALETTE_VALUE_16, front && !which ? b | 0x80 : b);
        }
    }
}

void palette_common(void)
{
    static const uint8_t title[2] = { 0xF8, 0 };

    put(common_colours, 0, COMMON, 0);
    put(common_colours + COMMON * 2, C_FRONT, 4, 1);
    put(title, C_TITLE, 1, 0);
}

void palette_room(void)
{
    uint8_t paper = room.paper & 7, c = room.colour < 3 ? 7 : room.colour;

    ZXN_WRITE_MMU1(PAGE_PALETTES);
    put((const uint8_t *)0x2000 + ((uint16_t)((uint8_t)(c - 3) * 5 + (paper < 5 ? paper : 4)) << 7), COMMON, ROOM, 0);
}

void palette_invert(void)
{
    palette_common();
    palette_room();
}
