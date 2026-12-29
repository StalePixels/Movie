/* The start-up, then the title and the game. */
#include <stdint.h>
#include <arch/zxn.h>
#include <intrinsic.h>
#include <z80.h>

#include "mem/mem.h"
#include "irq/irq.h"
#include "spooge.h"
#include "game/state.h"
#include "game/machine.h"
#include "game/pages.h"
#include "game/show.h"
#include "view/view.h"
#include "rules/bank.h"

/* Room for the table of 32 bytes, which starts at a multiple of 32. */
static uint8_t vectors[63];
uint8_t common_colours[160 * 2 + 8];

#define RULES(f)    ((uint8_t)(uint16_t)sp_far16(f, SP_BANK16(BANK_RULES)))
#define VIEW(f)     ((uint8_t)(uint16_t)sp_far16(f, SP_BANK16(BANK_VIEW)))

#define WALK        36          /* passes of the original's title */
#define KEY_O       0x12
#define KEY_C       0x06

uint8_t far_byte(uint16_t a)
{
    a -= 0x4000;
    ZXN_WRITE_MMU1(PAGE_ORIG + (uint8_t)(a >> 13));
    return *(const uint8_t *)(0x2000 | (a & 0x1FFF));
}

uint8_t dice(void)
{
    static uint8_t d;

    return d = (d << 1 | d >> 7) + (uint8_t)z80_get_int_state() + ZXN_READ_REG(REG_ACTIVE_VIDEO_LINE_L) + clock;
}

/* Called by the rules: the bank with the words, then theirs again. */
void understand(void)
{
    sp_far16(understand_run, SP_BANK16(BANK_WORDS));
}

void minds(void)
{
    sp_far16(minds_run, SP_BANK16(BANK_WORDS));
}

static void title_go(uint8_t ask)
{
    title_ask = ask;
    RULES(title_pass);
    VIEW(pass_show);
}

/* The man goes on for one page. The first thing that he does is `ask`. */
static void title_walk(uint8_t ask)
{
    uint8_t n;

    hero.act = 0;
    for (n = WALK; n; --n) {
        bubble_time = 1;
        title_go(ask);
        ask = n >= 12 ? A_WALK : 0;
    }
}

/* He says a page. A key ends it at once, if it can: 0 for no key. */
static uint8_t title_text(uint8_t page, uint8_t can)
{
    uint8_t n, k;

    title_page = page;
    RULES(title_say);
    for (n = WALK; n; --n) {
        title_go(n == WALK ? A_SAY : 0);
        if (can) {
            k = key_take();
            if (k)
                return k;
        }
    }
    return 0;
}

static uint8_t key_wait(void)
{
    uint8_t k;

    key_take();
    while (!(k = key_take()))
        ;
    return k;
}

/* One question: C changes the answer, any other key goes on. */
static void option(uint8_t first, uint8_t *value, uint8_t n)
{
    for (;;) {
        hero.act = 0;
        bubble_time = 1;
        title_text(first + *value, 0);
        if (key_wait() != KEY_C)
            return;
        if (++*value == n)
            *value = 0;
    }
}

static void title_run(uint8_t played)
{
    uint8_t page, k, off;

    RULES(title_begin);
    VIEW(title_show);
    title_walk(A_WALK);
    key_take();
    if (played) {
        ++rooms_seen;
        RULES(title_score);
        title_text(3, 0);
        key_wait();
    }
    for (page = 0; ; page = page == 2 ? 0 : page + 1) {
        hero.act = 0;
        bubble_time = 1;
        k = title_text(page, 1);
        if (!k)
            continue;
        if (k != KEY_O)
            break;
        option(4, &steers_by, 4);
        option(8, &ways, 2);
        off = !helps;
        option(10, &off, 2);
        helps = !off;
        page = 2;
    }
    title_walk(A_RIGHT);
}

static void game_run(void)
{
    uint8_t r;

    for (;;) {
        RULES(rules_room);
        VIEW(room_show);
        do {
            keys_read();
            if (hero.act == A_TYPE)
                typed = key_take();
            r = RULES(rules_pass);
            if (r == 2)
                return;
            if (!r)
                VIEW(pass_show);
            if (hero.act != A_TYPE)
                key_take();
        } while (!r);
    }
}

int main(void)
{
    uint8_t played = 0;

    intrinsic_di();
    ZXN_NEXTREG(REG_TURBO_MODE, 0x03);      /* 28 MHz */
    sp_far8(boot_run, SPO_PAGE_BOOT);
    load_group(GROUP_ALL);
    VIEW(colours_start);
    VIEW(view_start);

    /* No more from the card: the low half of the memory is the game's. */
    ZXN_WRITE_MMU2(PAGE_ORIG);
    ZXN_WRITE_MMU3(PAGE_ORIG + 1);
    sound_start();
    RULES(rules_start);
    frame_parts = sp_video_is_60hz() ? 5 : 6;
    sp_irq_im2_on((void *)(((uint16_t)vectors + 31) & 0xFFE0), sp_video_is_60hz() ? frame_60 : frame_50);

    for (;; played = 1) {
        title_run(played);
        RULES(game_begin);
        game_run();
    }
}
