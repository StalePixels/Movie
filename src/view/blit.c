/* Pictures to the hidden screen, and from there to the visible one. */
#include <stdint.h>

#include "inside.h"
#include "dma/dma.h"

area_t clip;
blit_t blit;

uint8_t *back_at(uint8_t x, uint8_t y)
{
    ZXN_WRITE_MMU1(PAGE_BACK + (y >> 5));
    return (uint8_t *)(0x2000 | (uint16_t)(y & 31) << 8 | x);
}

/* --- rows of pixels --------------------------------------------------------*/

static const uint8_t *row_from;
static uint8_t *row_to;
static uint8_t row_n, row_count;
static int16_t row_step;

/* row_count rows of row_n pixels. Index 227 leaves what is there. */
static void rows_copy(void) __naked __preserves_regs(iyl,iyh)
{
/* for (; row_count; --row_count) {
 *     for (n = 0; n != row_n; ++n)
 *         if (row_from[n] != CLEAR)
 *             row_to[n] = row_from[n];
 *     row_from += row_n + row_step;
 *     row_to += 256;
 * } */
__asm
    ld hl,(_row_from)
    ld de,(_row_to)
rows_copy_1:
    push de
    ld a,(_row_n)
    ld c,a
    ld b,0
    ld a,227
    ldirx
    ld de,(_row_step)
    add hl,de
    pop de
    inc d
    ld a,(_row_count)
    dec a
    ld (_row_count),a
    jr nz,rows_copy_1
    ret
__endasm;
}

/* The same from right to left: row_from is the last pixel of the row. */
static void rows_mirror(void) __naked __preserves_regs(iyl,iyh)
{
/* for (; row_count; --row_count) {
 *     for (n = 0; n != row_n; ++n)
 *         if (row_from[-n] != CLEAR)
 *             row_to[n] = row_from[-n];
 *     row_from += row_step - row_n;
 *     row_to += 256;
 * } */
__asm
    ld hl,(_row_from)
    ld de,(_row_to)
rows_mirror_1:
    push de
    ld a,(_row_n)
    ld c,a
    ld b,0
    ld a,227
    lddrx
    ld de,(_row_step)
    add hl,de
    pop de
    inc d
    ld a,(_row_count)
    dec a
    ld (_row_count),a
    jr nz,rows_mirror_1
    ret
__endasm;
}

/* The same with another set of colours, and slower. */
static void rows_add(void)
{
    uint8_t n, v, add = blit.add;
    const uint8_t *s;
    uint8_t *to;

    for (; row_count; --row_count) {
        s = row_from;
        to = row_to;
        for (n = row_n; n; --n) {
            v = *s;
            if (v != CLEAR)
                *to = v + add;
            ++to;
            if (blit.mirror)
                --s;
            else
                ++s;
        }
        row_from += blit.mirror ? row_step - row_n : row_step + row_n;
        row_to += 256;
    }
}

/* --- pictures --------------------------------------------------------------*/

void blit_run(void)
{
    const where_t *p = &pics[blit.pic];
    int16_t x0 = blit.x, x1 = x0 + p->w, y0 = blit.y, y1;
    uint8_t rows = blit.rows, w = p->w, n, y, left;

    if (!rows)
        return;
    ZXN_WRITE_MMU0(p->page);
    y1 = y0 + rows;
    if (x0 < clip.x0)
        x0 = clip.x0;
    if (x1 > clip.x1)
        x1 = clip.x1;
    if (y0 < (int16_t)clip.y0)
        y0 = clip.y0;
    if (y1 > (int16_t)clip.y1)
        y1 = clip.y1;
    if (x0 >= x1 || y0 >= y1)
        return;
    row_n = (uint8_t)(x1 - x0);
    row_from = p->at + (uint16_t)(uint8_t)(blit.top + (uint8_t)(y0 - blit.y)) * w;
    if (blit.mirror) {
        row_from += w - 1 - (uint8_t)(x0 - blit.x);
        row_step = w + row_n;
    } else {
        row_from += (uint8_t)(x0 - blit.x);
        row_step = w - row_n;
    }
    y = (uint8_t)y0;
    left = (uint8_t)(y1 - y0);
    while (left) {
        n = 32 - (y & 31);
        if (n > left)
            n = left;
        row_to = back_at((uint8_t)x0, y);
        row_count = n;
        if (blit.add) {
            rows_add();
            y += n;
            left -= n;
            continue;
        }
        if (blit.mirror) {
            rows_mirror();
            row_from += (uint16_t)n * w;
        } else {
            rows_copy();
            row_from += (uint16_t)n * w;
        }
        y += n;
        left -= n;
    }
}

/* --- whole screens ---------------------------------------------------------*/

/* Copies clip from the pages of the empty room. */
void room_copy(void)
{
    uint8_t y, page = 0xFF;
    uint16_t at, n = clip.x1 - clip.x0;

    if (clip.x0 >= clip.x1)
        return;
    for (y = clip.y0; y < clip.y1; ++y) {
        if (y >> 5 != page) {
            page = y >> 5;
            ZXN_WRITE_MMU0(PAGE_ROOM + page);
            ZXN_WRITE_MMU1(PAGE_BACK + page);
        }
        at = (uint16_t)(y & 31) << 8 | (uint8_t)clip.x0;
        sp_dma_copy((void *)at, (void *)(0x2000 | at), n);
    }
}

static void pages_copy(uint8_t from, uint8_t to)
{
    uint8_t n;

    for (n = 6; n; --n) {
        ZXN_WRITE_MMU0(from);
        ZXN_WRITE_MMU1(to);
        ++from;
        ++to;
        sp_dma_copy((void *)0, (void *)0x2000, 0x2000);
    }
}

void room_keep(void)
{
    pages_copy(PAGE_BACK, PAGE_ROOM);
}

void screen_show(void)
{
    pages_copy(PAGE_BACK, PAGE_FRONT);
}

void screen_fill(uint8_t c)
{
    uint8_t n;

    for (n = 0; n != 6; ++n) {
        ZXN_WRITE_MMU1(PAGE_BACK + n);
        sp_dma_fill((void *)0x2000, 0x2000, c);
    }
}
