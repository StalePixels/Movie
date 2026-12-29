/* The icons and the arrow, the pockets, and the balloon. */
#include <stdint.h>
#include <string.h>
#include <z80.h>

#include "inside.h"
#include "dma/dma.h"

#define ICONS_Y     168
#define POCKETS_Y   143
#define POCKET_W    14
#define POCKET_H    16
#define ARROW_Y     152
#define ARROW_SLOT  63

#define C_DARK      2           /* greys and gold of the common colours */
#define C_LINE      4
#define C_GOLD      (13 * 8)
#define DIGIT_0     0x23        /* characters of the original */

static uint8_t was_pocket, was_pockets[4], was_shots;
static uint8_t was_shown, was_x, was_y, was_right, was_shift;
/* WORKAROUND(z88dk bank-array-integer-range): z80asm warns "integer range" for an
 * index into an array of a 16K bank, so it has a pointer to it. The plain form has none. */
static uint8_t was_text_body[TEXT];
static uint8_t *const was_text = was_text_body;
static uint8_t arrow_from, arrow_to;

static void box(uint8_t x, uint8_t y, uint8_t w, uint8_t h, uint8_t c)
{
    uint8_t n;

    for (n = 0; n != h; ++n)
        memset(back_at(x, y + n), c, w);
}

static void picture(uint16_t pic, int16_t x, int16_t y)
{
    blit.pic = pic;
    blit.x = x;
    blit.y = y;
    blit.top = blit.mirror = blit.add = 0;
    blit.rows = pics[pic].h;
    blit_run();
}

static void letter(uint8_t c, uint8_t x, uint8_t y)
{
    blit.pic = P_FONT;
    blit.x = x;
    blit.y = y;
    blit.top = c * 6;
    blit.rows = 6;
    blit.mirror = blit.add = 0;
    blit_run();
}

static void icons_put(void)
{
    const where_t *p = &pics[P_ICONS];

    ZXN_WRITE_MMU0(p->page);
    ZXN_WRITE_MMU1(PAGE_BACK + 5);
    sp_dma_copy((void *)p->at, (void *)0x2800, 24 * 256);
}

/* The four pockets, the one in use with a gold line, and the shots in the gun. */
static void pockets_put(void)
{
    uint8_t n, x, c, pic, shots;
    area_t was = clip;

    for (n = 0, x = 0; n != 4; ++n, x += POCKET_W) {
        c = n == pocket ? C_GOLD + 6 : C_LINE;
        box(x, POCKETS_Y, POCKET_W - 1, POCKET_H, c);
        box(x + 1, (uint8_t)(POCKETS_Y + 1), POCKET_W - 3, POCKET_H - 2, C_DARK);
        if (!pockets[n])
            continue;
        pic = items[pockets[n]].pic;
        clip.x0 = x + 1;
        clip.x1 = x + POCKET_W - 2;
        clip.y0 = (uint8_t)(POCKETS_Y + 1);
        clip.y1 = (uint8_t)(POCKETS_Y + POCKET_H - 1);
        /* Pictures of 16 pixels have an empty edge at the right. */
        picture(pic, pics[pic].w == 8 ? x + 3 : x, POCKETS_Y + 1 + ((uint8_t)(POCKET_H - 2 - pics[pic].h) >> 1));
    }
    clip = was;
    if (gun) {
        shots = items[gun].shots;
        box(86, (uint8_t)(ICONS_Y + 14), 8, 8, C_LINE + 3);
        clip.x0 = 0;
        clip.x1 = 256;
        clip.y0 = 0;
        clip.y1 = 192;
        letter(DIGIT_0 + shots, 87, (uint8_t)(ICONS_Y + 15));
        clip = was;
    }
}

static void balloon_put(void)
{
    uint8_t n, y = 192 - 28 - bubble_y;
    area_t was = clip;

    clip.y1 = clip.y1 < ICONS_Y ? clip.y1 : ICONS_Y;
    if (clip.y1 > clip.y0) {
        picture(P_BALLOON, bubble_x, y);
        blit.pic = P_TAIL;
        blit.x = bubble_right ? bubble_x + 0x30 : bubble_x;
        blit.y = y + 27;
        blit.top = 0;
        blit.rows = 12;
        blit.mirror = !bubble_right;
        blit_run();
        for (n = 0; n != TEXT; ++n)
            if (bubble[n] != T_SPACE)
                letter(bubble[n], bubble_x + 6 + n % 9 * 6, y + 4 + n / 9 * 7 + (bubble_shift >> 3));
    }
    clip = was;
}

void panel_put(void)
{
    if (on_title) {
        if (bubble_shows)
            balloon_put();
        return;
    }
    if (clip.y1 > ICONS_Y)
        icons_put();
    if (bubble_shows)
        balloon_put();
    if (clip.x0 < 4 * POCKET_W && clip.y1 > POCKETS_Y || clip.y1 > ICONS_Y)
        pockets_put();
}

/* --- what changes in a pass ------------------------------------------------*/

static void take(void)
{
    memcpy(was_pockets, pockets, 4);
    was_pocket = pocket;
    was_shots = gun ? items[gun].shots : 0xFF;
    was_shown = bubble_shows;
    was_x = bubble_x;
    was_y = bubble_y;
    was_right = bubble_right;
    was_shift = bubble_shift;
    memcpy(was_text, bubble, TEXT);
    arrow_from = arrow_to;
    arrow_to = arrow >> 8;
}

void panel_reset(void)
{
    take();
    arrow_from = arrow_to;
}

/* Paints a part again, and lets it show with the next picture. */
static void again(uint8_t x, uint8_t y, uint8_t w, uint8_t h)
{
    area_t a;

    a.x0 = x;
    a.x1 = (int16_t)x + w;
    if (a.x1 > 256)
        a.x1 = 256;
    a.y0 = y;
    a.y1 = y + h;
    room_paint(&a);
    movers_patch(&a);
}

static void balloon_again(uint8_t x, uint8_t y)
{
    again(x, 192 - 28 - y, 64, 40);
}

void panel_pass(void)
{
    uint8_t n, first = 0xFF, last = 0, shows = bubble_shows;

    if (memcmp(was_pockets, pockets, 4) || was_pocket != pocket || was_shots != (gun ? items[gun].shots : 0xFF)) {
        if (!on_title) {
            again(0, POCKETS_Y, 4 * POCKET_W, POCKET_H);
            again(80, ICONS_Y, 16, 24);
        }
    }
    if (was_shown != shows || shows && (was_x != bubble_x || was_y != bubble_y || was_right != bubble_right || was_shift != bubble_shift)) {
        if (was_shown)
            balloon_again(was_x, was_y);
        if (shows)
            balloon_again(bubble_x, bubble_y);
    } else if (shows) {
        /* WORKAROUND(z88dk array-same-index-one-read): was_text[n] != bubble[n]
         * reads bubble[n] twice, so it is never true. */
        for (n = 0; n != TEXT; ++n)
            if (memcmp(was_text + n, bubble + n, 1)) {
                if (first == 0xFF)
                    first = n;
                last = n;
            }
        if (first != 0xFF) {
            if (last - first < 3)
                for (n = first; n <= last; ++n)
                    again(bubble_x + 6 + n % 9 * 6, 192 - 28 - bubble_y + 4 + n / 9 * 7 + (bubble_shift >> 3), 6, 7);
            else
                balloon_again(bubble_x, bubble_y);
        }
    }
    take();
}

/* --- the arrow -------------------------------------------------------------*/

/* It is a sprite with a pattern of its own: 16 rows, from the seventh on. */
/* WORKAROUND(z88dk bank-array-integer-range): z80asm warns "integer range" for an
 * index into an array of a 16K bank, so it has a pointer to it. The plain form has none. */
static const uint16_t arrow_body[9] = { 0x0180, 0x03C0, 0x07E0, 0x0FF0, 0x1FF8, 0x03C0, 0x03C0, 0x03C0, 0x03C0 };
static const uint16_t *const arrow_rows = arrow_body;

/* Once, at the start. Interrupts are off, and must stay off: the game's handler
 * is not there yet. */
void arrow_send(void)
{
    uint8_t row, n, c;
    uint16_t m;

    z80_outp(0x303B, ARROW_SLOT);
    for (row = 0; row != 16; ++row) {
        m = row < 7 ? 0 : arrow_rows[row - 7];
        for (n = 0; n != 16; ++n) {
            c = m & 0x8000 ? C_GOLD + (n < 8 ? 7 : 5) : CLEAR;
            if (c == CLEAR && row >= 7 && (m << 1 & 0x8000 || n && arrow_rows[row - 7] << (n - 1) & 0x8000))
                c = 0;
            z80_outp(0x5B, c);
            m <<= 1;
        }
    }
}

/* Writes its attributes and returns the place after them. */
uint8_t *arrow_sprite(uint8_t *a, uint8_t part)
{
    int16_t x;

    if (on_title)
        return a;
    x = arrow_from + ((int16_t)(arrow_to - arrow_from) * part) / PASS + 32 + 4;
    *a++ = (uint8_t)x;
    *a++ = (uint8_t)(ARROW_Y + 32);
    *a++ = (uint8_t)(x >> 8);
    *a++ = 0x80 | ARROW_SLOT;
    return a;
}
