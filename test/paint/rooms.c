/* Paints rooms with src/view/paint.c on a computer: rooms MEMORY PICTURES OUT ROOM...
 * PICTURES has for each of 256 numbers the width, the height and the pixels. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "view/inside.h"
#include "rules/rules.h"

uint8_t orig_mem[65536];
where_t pics[256 + PANEL_PICS];
area_t clip;
blit_t blit;
static uint8_t screen[192 * 256 + 65536], empty[192 * 256];
static uint8_t moves[THINGS];

uint8_t dice(void) { static uint8_t d; return d += 37; }
void noise(uint8_t n) { (void)n; }
void understand(void) { }
void minds(void) { }
uint8_t is_mover(uint8_t n) { return moves[n]; }
uint8_t *back_at(uint8_t x, uint8_t y) { return screen + y * 256 + x; }
void screen_fill(uint8_t c) { memset(screen, c, 192 * 256); }
void room_keep(void) { memcpy(empty, screen, 192 * 256); }
void room_copy(void) { memcpy(screen, empty, 192 * 256); }
void panel_put(void) { }
void blit_run(void)
{
    const where_t *p = &pics[blit.pic];
    int x, y;
    for (y = 0; y < blit.rows; ++y)
        for (x = 0; x < p->w; ++x) {
            int sx = blit.x + x, sy = blit.y + y;
            uint8_t v = p->at[(blit.top + y) * p->w + (blit.mirror ? p->w - 1 - x : x)];
            if (v != CLEAR && sx >= clip.x0 && sx < clip.x1 && sy >= clip.y0 && sy < clip.y1)
                screen[sy * 256 + sx] = v + blit.add;
        }
}

int main(int c, char **v)
{
    static uint8_t raw[1 << 20];
    static const area_t whole = { 0, 256, 0, 192 };
    uint8_t *p = raw;
    FILE *f = fopen(v[1], "rb");
    int i, k;
    if (!f || fread(orig_mem, 1, 65536, f) != 65536) return 2;
    fclose(f);
    f = fopen(v[2], "rb");
    if (!f || !fread(raw, 1, sizeof raw, f)) return 2;
    fclose(f);
    for (i = 0; i < 256; ++i) { pics[i].w = p[0]; pics[i].h = p[1]; pics[i].at = p + 2; p += 2 + p[0] * p[1]; }
    f = fopen(v[3], "wb");
    rules_start();
    title_begin();
    game_begin();
    hero.x = hero.y = 0x68;
    for (k = 4; k < c; ++k) {
        here = strtol(v[k], 0, 16);
        rules_room();
        empty_paint();
        order_make();
        room_paint(&whole);
        fputc(room.colour, f); fputc(room.paper & 7, f);
        fwrite(screen, 1, 192 * 256, f);
        settled = 1;
    }
    fclose(f);
    return 0;
}
