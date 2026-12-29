/* The room: walls and floor, then the things that stand still, from the back. */
#include <stdint.h>

#include "inside.h"
#include "dma/dma.h"

#define WALL        0xE9        /* the first of the five papers */
#define WALL_ROWS   57
#define RIGHT_ADD   16          /* the right wall has colours of its own */
#define C_FLOOR     192
#define C_FLOOR_2   200
#define C_EDGE      216
#define PERSON      0xA4

/* WORKAROUND(z88dk bank-array-integer-range): z80asm warns "integer range" for an
 * index into an array of a 16K bank, so each has a pointer to it. The plain form has none. */
static uint8_t order_body[THINGS];
uint8_t *const order = order_body;
uint8_t order_n;
uint8_t on_title;

/* --- walls and floor -------------------------------------------------------*/

static void wall(const uint8_t *side, uint8_t right)
{
    uint8_t x = side[0], y = side[1], m = side[2];

    blit.pic = WALL + (room.paper & 7);
    blit.top = 0;
    blit.rows = WALL_ROWS;
    blit.mirror = right;
    blit.add = right ? RIGHT_ADD : 0;
    for (; m; m >>= 1) {
        if (m & 1) {
            blit.x = x;
            blit.y = 192 - WALL_ROWS - y;
            blit_run();
        }
        x += 16;
        y += right ? -8 : 8;
    }
    blit.add = 0;
}

/* Tiles of 16 x 16 in the room, so 32 x 16 on the screen, with a joint. */
static void floor_row(uint8_t y, int16_t x0, int16_t x1, uint8_t u, uint8_t v)
{
    uint8_t *to, n, c;

    if (x0 < 0) {
        n = (uint8_t)(-x0) >> 1;
        u += n;
        v -= n;
        x0 = 0;
    }
    if (x1 > 256)
        x1 = 256;
    if (x0 >= x1 || y >= FLOOR_Y)
        return;
    to = back_at((uint8_t)x0, y);
    for (n = (uint8_t)((x1 - x0) >> 1); n; --n) {
        c = (u ^ v) & 16 ? C_FLOOR + 4 : C_FLOOR_2 + 4;
        if (!(u & 15) || !(v & 15))
            c -= 2;
        else if ((u & 15) == 1 || (v & 15) == 15)
            ++c;
        *to++ = c;
        *to++ = c;
        ++u;
        --v;
    }
}

/* The front side of the floor, under one column of 2 pixels. */
static void edge(int16_t x, uint8_t y, uint8_t c)
{
    uint8_t n, *to;

    if (x < 0 || x > 254)
        return;
    for (n = 0; n != 5 && y < FLOOR_Y; ++n, ++y) {
        to = back_at((uint8_t)x, y);
        to[0] = to[1] = c - (n > 2);
    }
}

static void floor_paint(void)
{
    uint8_t ex = room.far_x - 0x40, ey = room.far_y - 0x40, n, y, i;
    uint8_t rows = (ex + ey) >> 1;
    int16_t x0 = room.left + ey, x1 = x0;

    y = 192 - (room.up + 0x20) - (ey >> 1);
    for (n = 0; n != rows; ++n, ++y) {
        if (n < ey >> 1)
            x0 -= 2;
        else
            x0 += n == ey >> 1 ? 0 : 2;
        if (n < ex >> 1)
            x1 += 2;
        else
            x1 -= n == ex >> 1 ? 0 : 2;
        /* u and v count along the walls from the corner at the back. */
        i = n < ey >> 1 ? 0 : (n - (ey >> 1)) << 1;
        floor_row(y, x0, x1, i, n < ey >> 1 ? n << 1 : ey - 2);
    }
    y = 192 - (room.up + 0x20);
    if (room.open & 2)
        for (n = 0; n != ex; n += 2)
            edge(room.left + n, y + (n >> 1), sides[8] >> (n >> 4) & 1 ? C_EDGE + 5 : C_EDGE + 2);
    y += ex >> 1;
    if (room.open & 4)
        for (n = 0; n != ey; n += 2)
            edge(room.left + ex + n, y - (n >> 1), sides[5] >> (n >> 4) & 1 ? C_EDGE + 3 : C_EDGE + 1);
}

static const area_t whole = { 0, 256, 0, 192 };

void empty_paint(void)
{
    clip = whole;
    clip.y1 = FLOOR_Y;
    screen_fill(on_title ? C_TITLE : 0);
    if (!on_title) {
        floor_paint();
        if (room.open & 1)
            wall(sides + 9, 1);
        if (room.open & 8)
            wall(sides, 0);
    }
    room_keep();
}

/* --- what is in front of what ----------------------------------------------*/

static uint8_t beside(uint8_t a, uint8_t half_a, uint8_t b, uint8_t half_b)
{
    if ((uint8_t)(b - half_b) >= (uint8_t)(a + half_a))
        return 0;
    return (uint8_t)(a - half_a) < (uint8_t)(b + half_b) ? 1 : 2;
}

/* The rule of the original: a goes first when it is more to the back. */
uint8_t is_behind(const thing_t *a, const thing_t *b)
{
    uint8_t x = beside(a->x, a->half_x, b->x, b->half_x), y, z;

    if (x == 2)
        return 0;
    y = beside(a->y, a->half_y, b->y, b->half_y);
    if (!y)
        return 0;
    z = b->h >= (uint8_t)(a->h + a->high) ? 0 : a->h < (uint8_t)(b->h + b->high) ? 1 : 2;
    if (x)
        return y == 1 ? !z : z != 2;
    return z != 2;
}

static uint8_t state_body[THINGS];
static uint8_t *const state = state_body;   /* 0 to paint, 1 waits for others, 2 done */

static void order_add(uint8_t n)
{
    uint8_t k;

    state[n] = 1;
    for (k = 0; k != THINGS; ++k)
        if (!state[k] && is_behind(&things[k], &things[n]))
            order_add(k);
    state[n] = 2;
    order[order_n++] = n;
}

/* Puts the painted things in order. */
void order_make(void)
{
    uint8_t n;

    for (n = 0; n != THINGS; ++n)
        state[n] = things[n].flags && things[n].pic && !is_mover(n) ? 0 : 2;
    order_n = 0;
    for (n = 0; n != THINGS; ++n)
        if (!state[n])
            order_add(n);
}

/* --- the things ------------------------------------------------------------*/

void blit_thing(const thing_t *t)
{
    uint8_t x, y;

    project(t, &x, &y);
    blit.pic = t->pic;
    blit.top = 0;
    blit.rows = pics[t->pic].h;
    blit.x = x;
    blit.y = 192 - (int16_t)y - blit.rows;
    blit.mirror = t->flags & F_MIRROR;
    blit.add = 0;
}

void room_paint(const area_t *a)
{
    uint8_t n;

    clip = *a;
    room_copy();
    if (clip.y1 > FLOOR_Y)
        clip.y1 = FLOOR_Y;
    for (n = 0; n != order_n; ++n) {
        blit_thing(&things[order[n]]);
        if (blit.y < (int16_t)clip.y1 && blit.y + blit.rows > (int16_t)clip.y0 && blit.x < clip.x1)
            blit_run();
    }
    clip = *a;
    panel_put();
}
