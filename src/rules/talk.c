/* The balloon, and what the player types. */
#include <string.h>
#include "rules.h"



/* --- the balloon -----------------------------------------------------------*/

void balloon_time(void)
{
    if (bubble_time > 1)
        --bubble_time;
}

static void balloon_open(const thing_t *t)
{
    uint8_t x, y;

    project(t, &x, &y);
    bubble_right = x >= 0x78;
    if (!bubble_right)
        x += 0x57;
    bubble_x = (x - 0x40) & 0xF8;
    y += 0x2C;
    bubble_y = y < 0xA8 ? y : 0xA7;
    bubble_shift = 0;
    bubble_at = 0;
    memset(bubble, T_SPACE, TEXT);
}

/* Shows one more character: 0 at the end. */
static uint8_t show(uint8_t c)
{
    if (c == T_END)
        return 0;
    if (c == 2) {
        if (bubble_at)
            --bubble_at;
        talk[bubble_at] = T_END;
        if (bubble_at < TEXT)
            bubble[bubble_at] = T_SPACE;
        return 1;
    }
    if (bubble_at == TEXT)
        return 0;
    bubble[bubble_at++] = c;
    return 1;
}

void say_first(thing_t *t)
{
    t->flags &= ~F_CHANGED;
    answer = answer_to = 0;
    if (bubble_time >= 0x12) {
        t->act = 0;
        return;
    }
    if (t->act == A_TYPE)
        stick_off = 1;
    bubble_time = 0xFF;
}

void say_run(thing_t *t)
{
    uint8_t n;

    if (bubble_time >= 0x15) {
        balloon_open(t);
        for (n = 0; n != TEXT && talk[n] != T_END; ++n)
            ;
        /* A short text goes in the lower rows. */
        bubble_shift = n > 18 ? 0 : n > 9 ? 0x18 : 0x38;
        if (!n) {               /* nothing to say: it ends in the next pass */
            bubble_time = 0x14;
            answer = answer_to = 0;
            return;
        }
    }
    bubble_time = 0x14;
    if (!show(talk[bubble_at]))
        say_first(t);
}

/* --- the player types ------------------------------------------------------*/

void type_run(thing_t *t)
{
    static uint8_t was;
    uint8_t c;

    t->flags &= ~F_CHANGED;
    if (bubble_time >= 0x15) {
        was = 1;
        talk[0] = T_END;
        balloon_open(t);
    }
    bubble_time = 0x14;
    c = typed;
    typed = 0;
    if (!type_end || was) {
        was = type_end;
        if (!c)
            return;
        if (c != 1) {
            noise(N_KEY);
            talk[bubble_at] = c;
            talk[bubble_at + 1] = T_END;
            show(c);
            return;
        }
    }
    understand();
    noise(N_KEY);
    stick_off = 0;
    t->act = 0;
}
