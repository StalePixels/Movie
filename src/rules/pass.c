/* The order of a pass, and the start of a game. */
#include <string.h>
#include "rules.h"

#define PAGES       0xEC8A      /* what the man says before the game, 27 characters each */
#define OPTIONS     0xECDB
#define SCORES      0xD5A6

/* The original draws here, and looks at the stick once more when it has drawn
 * the hero. */
void screen_things(void)
{
    thing_t *t;

    if (hero.flags & F_CHANGED)
        panel_run();
    for (t = things; t != things + THINGS; ++t)
        t->flags &= ~F_CHANGED;
}

void *rules_pass(void)
{
    uint8_t old;

    panel_run();
    screen_things();
    panel_run();
    act_all(0);
    if (game_over)
        return (void *)2;
    panel_run();
    story();
    if (game_over)
        return (void *)2;
    minds();
    panel_run();
    balloon_time();
    panel_run();
    girls_follow();
    if (settled > 1)
        --settled;
    old = here;
    if (!go_out(2))
        return 0;
    rules_leave(old);
    return (void *)1;
}

void *rules_start(void)
{
    uint8_t n;

    chance_seed = dice();
    for (n = 0; n != T_ROOM; ++n)
        things[n].flags = 0x98;
    things[T_GIRL].speed = things[T_GIRL + 1].speed = 1;
    things[T_GIRL + 1].mode = 2;
    things[T_LOOSE].x = things[T_LOOSE].y = 0x80;
    girl_pic[0] = girl_pic[1] = 0x9B;
    hero.half_x = hero.half_y = 3;
    turn_wait = 0x24;
    helps = 1;
    return 0;
}

/* --- before the game -------------------------------------------------------*/

void *title_begin(void)
{
    uint8_t n;
    thing_t *t;

    game_over = held = inverse = 0;
    memset(&things[T_ROOM], 0, sizeof(thing_t) * (THINGS - T_ROOM));
    room.left = 0x10;
    room.up = 0x30;
    room.open = 0;
    panel_off = 1;
    hero.speed = 2;
    hero.flags = 0x8B;
    hero.pic = 0x58;
    hero.x = 0x78;
    hero.y = 0xD2;
    hero.h = 0x20;
    hero.high = 0x24;
    hero.mode = 0;
    for (n = 0; n != 2; ++n) {
        t = &things[T_GIRL + n];
        t->pic = 0;
        t->x = n ? 0x64 : 0x6E;
        t->y = 0x64;
        t->half_x = t->half_y = 3;
        t->h = 0x1E;
        t->high = 0;
        if (!n)         /* the other girl keeps this from the last game */
            t->low = t->up = t->act = t->ask = t->ask2 = t->ask3 = t->who = t->mode = t->bits = 0;
        t->wait = 1;
        t->base = 0x42;
        at[n].room = far_byte((n ? 0xEAB3 : 0xEAAD) + (chance() & 7));
    }
    here = 0x96;
    items_leave();
    hero.act = 0;
    return 0;
}

void *title_pass(void)
{
    hero.ask = title_ask;
    act_all(0);
    screen_things();
    balloon_time();
    return 0;
}

void *title_say(void)
{
    uint8_t n;
    uint16_t from = PAGES + TEXT * title_page;
    static const uint16_t choices[8] = { 0xECFE, 0xED07, 0xED10, 0xED19, 0xED20, 0xED29, 0xECEC, 0xECF5 };

    if (title_page == 3)
        from = SCORES;
    if (title_page >= 4) {
        /* A question, and the choice that is on. */
        for (n = 0; n != 18; ++n)
            talk[n] = far_byte(OPTIONS + n);
        from = choices[title_page - 4] - 18;
    } else {
        n = 0;
    }
    for (; n != TEXT; ++n)
        talk[n] = far_byte(from + n);
    talk[TEXT] = T_END;
    if (title_page == 3)
        for (n = 0; n != 4; ++n)
            talk[(n & 2 ? 24 : 20) + (n & 1)] = score_digits[n];
    return 0;
}

void *title_score(void)
{
    score_text();
    return 0;
}

void *game_begin(void)
{


    places_new();
    story_new();
    items_new();
    memset(pockets, 0, 4);
    pocket = gun = 0;
    score = rooms_seen = 0;
    memset(seen, 0, sizeof seen);
    panel = ways ? P_WALKS | P_WAYS : P_WALKS;
    icon = 4;
    arrow = arrow_speed = 0;
    panel_off = stick_off = 0;
    hero.bits = B_LEAVES;
    return 0;
}
