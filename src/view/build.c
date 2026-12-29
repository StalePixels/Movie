/* Puts the pictures together from their strips, by the original's own table. */
#include <stdint.h>
#include <string.h>

#include "inside.h"
#include "disk/disk.h"
#include "dma/dma.h"
#include "strips.h"

#define TABLE   0xD000

where_t pics[256 + PANEL_PICS];

static uint8_t to_page;
static uint16_t to_at;

static uint16_t far_word(uint16_t a)
{
    return far_byte(a) | (uint16_t)far_byte(a + 1) << 8;
}

/* Copies rows of the strip that has this address of the original. */
static void part_copy(uint16_t image, uint8_t wide, uint8_t rows)
{
    pic_t p;
    uint8_t n;

    for (n = STRIPS; n--; )
        if (strip_at[n] <= image) {
            pic_get(PIC_FIRST_STRIP + n, &p);
            if ((uint8_t)p.w == wide << 3 && image < strip_at[n] + (uint16_t)wide * (uint8_t)p.h)
                break;
            if (!n)
                return;
        }
    p.off += (image - strip_at[n]) << 3;
    ZXN_WRITE_MMU0(p.page);
    ZXN_WRITE_MMU1(to_page);
    sp_dma_copy((void *)p.off, (void *)(0x2000 + to_at), (uint16_t)wide * rows << 3);
    to_at += (uint16_t)wide * rows << 3;
}

static void pic_make(uint8_t n)
{
    uint16_t at = far_word(TABLE + ((uint16_t)n << 1)), size;
    uint8_t head = far_byte(at), rows = far_byte(at + 1), wide = (head & 7) + 1, parts;
    where_t *w = &pics[n];

    size = (uint16_t)wide * rows << 3;
    if (to_at + size > 0x2000) {
        if (++to_page == PAGE_BACK)
            to_page = PAGE_MORE;
        to_at = 0;
    }
    w->page = to_page;
    w->at = (const uint8_t *)to_at;
    w->w = wide << 3;
    w->h = rows;
    at += 2;
    if (head & 0xC0) {
        part_copy((head & 0xC0) == 0x40 ? at + 2 : at, wide, rows);
        return;
    }
    parts = (head >> 4 & 3) + 1 + (head >> 3 & 1);
    for (; parts; --parts, at += 5)
        part_copy(far_word(at + 1), wide, far_byte(at));
}

void pics_make(void)
{
    pic_t p;
    uint8_t n;

    to_page = PAGE_THINGS;
    to_at = 0;
    for (n = 0; n != SHOWN; ++n)
        pic_make(shown[n]);
    for (n = 0; n != PANEL_PICS; ++n) {
        pic_get(PIC_PANEL_ICONS + n, &p);
        pics[256 + n].page = p.page;
        pics[256 + n].at = (const uint8_t *)p.off;
        pics[256 + n].w = p.w;
        pics[256 + n].h = p.h;
    }
}
