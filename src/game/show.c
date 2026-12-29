#include <stdint.h>
#include <arch/zxn.h>
#include <z80.h>

#include "game/machine.h"
#include "game/pages.h"
#include "game/show.h"
#include "sprite/sprite.h"

picture_t queue[QUEUE];
uint8_t queue_in;
volatile uint8_t queued;
uint8_t frame_parts;
uint8_t slots_short;

static uint8_t queue_out, shown;

static const uint8_t *send_from;
static uint8_t send_n, send_none;

/* send_n sprites from send_from, then send_none hidden ones. */
static void sprites_send(void) __naked __preserves_regs(iyl,iyh)
{
/* z80_outp(0x303B, 0);
 * for (n = send_n * 4; n; --n)
 *     z80_outp(0x57, *send_from++);
 * for (n = send_none * 4; n; --n)
 *     z80_outp(0x57, 0); */
__asm
    ld bc,0x303B
    xor a
    out (c),a
    ld hl,(_send_from)
    ld c,0x57
    ld a,(_send_n)
    or a
    jr z,sprites_send_2
sprites_send_1:
    outinb
    outinb
    outinb
    outinb
    dec a
    jr nz,sprites_send_1
sprites_send_2:
    ld a,(_send_none)
    or a
    ret z
    ld b,a
    xor a
sprites_send_3:
    out (0x57),a
    out (0x57),a
    out (0x57),a
    out (0x57),a
    djnz sprites_send_3
    ret
__endasm;
}

static uint16_t patch_at, patch_n;
static uint8_t patch_rows;

/* patch_rows rows from 0x0000 to 0x2000, 256 apart. */
static void patch_copy(void) __naked __preserves_regs(iyl,iyh)
{
/* for (; patch_rows; --patch_rows, patch_at += 256)
 *     memcpy((void *)(0x2000 + patch_at), (void *)patch_at, patch_n); */
__asm
    ld hl,(_patch_at)
patch_copy_1:
    push hl
    ld d,h
    ld e,l
    set 5,d
    ld bc,(_patch_n)
    ldir
    pop hl
    inc h
    ld a,(_patch_rows)
    dec a
    ld (_patch_rows),a
    jr nz,patch_copy_1
    ret
__endasm;
}

void show_next(void)
{
    const picture_t *q;
    const patch_t *p;
    uint8_t old0, old1, n, y, rows, part;

    if (!queued)
        return;
    old0 = ZXN_READ_MMU0();
    old1 = ZXN_READ_MMU1();
    q = &queue[queue_out];
    ZXN_WRITE_MMU1(PAGE_QUEUE);
    send_from = QUEUE_AT(queue_out);
    send_n = q->sprites;
    send_none = shown > send_n ? shown - send_n : 0;
    shown = send_n;
    sprites_send();
    for (n = q->patches, p = q->patch; n; --n, ++p) {
        patch_n = p->w ? p->w : 256;
        y = p->y;
        for (rows = p->rows; rows; rows -= part) {
            part = 32 - (y & 31);
            if (part > rows)
                part = rows;
            ZXN_WRITE_MMU0(PAGE_BACK + (y >> 5));
            ZXN_WRITE_MMU1(PAGE_FRONT + (y >> 5));
            patch_at = (uint16_t)(y & 31) << 8 | p->x;
            patch_rows = part;
            patch_copy();
            y += part;
        }
    }
    if (++queue_out == QUEUE)
        queue_out = 0;
    --queued;
    ZXN_WRITE_MMU0(old0);
    ZXN_WRITE_MMU1(old1);
}

void show_all(void)
{
    while (queued)
        ;
}

void show_none(void)
{
    show_all();
    sp_spr_hide_all(0, 0);
    shown = 0;
}
