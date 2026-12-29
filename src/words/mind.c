/* What people want. It is in the bank with the words: rules.h has minds(), which
 * goes there. Each looks for its next act when it stands. */
#include <string.h>
#include "rules/rules.h"

#define PARROT      0xDF
#define PHRASES     0x76B8
#define WORDS       0x7A0D

static const uint8_t *goal_x, *goal_y;
static uint8_t flees;

/* --- phrases ---------------------------------------------------------------*/

/* Puts phrase n in talk[], and makes someone say it. */
void say(thing_t *t, uint8_t n)
{
    const uint8_t *p = ORIG(PHRASES), *w;
    uint8_t *to = talk, v;

    while (n)
        if ((*p++ & 0xC0) == 0xC0)
            --n;
    memset(talk, T_SPACE, TEXT);
    for (;;) {
        v = *p++;
        if (!(v & 0x80)) {
            w = word_find(ORIG(WORDS), v);
            do {
                *to++ = *w++ & 0x7F;
            } while (!(*w & 0x80));
            ++to;
            continue;
        }
        if (v & 0x40)
            break;
        if (v & 0x20)
            *to++ = 0x1F;
        if (v & 0x1F)
            to += v & 0x1F;
        else
            --to;
    }
    if (v & 7)
        to[-1] = far_byte(0xEA92 + (v & 7));
    *to = T_END;
    t->ask3 = A_SAY;
    t->wait = 0x29;
}

/* --- ways ------------------------------------------------------------------*/

static uint8_t gap_x(const thing_t *t)
{
    return distance(t->x, *goal_x);
}

static uint8_t gap_y(const thing_t *t)
{
    return distance(t->y, *goal_y);
}

static uint8_t gap(const thing_t *t)
{
    uint8_t x = gap_x(t), y = gap_y(t);

    return x > y ? x : y;
}

/* Starts to go: turns when it must. way: 0 or 1 along y, 2 or 3 along x. */
static uint8_t go(thing_t *t, uint8_t way)
{
    uint8_t v = far_byte(0xEA96 + ((t->flags & F_WAY) >> 3 | way));

    if (!v)
        return 0;
    if (v >= 4)
        t->ask2 = --v;
    t->ask = v;
    t->wait = 7;
    return 1;
}

static uint8_t approach(thing_t *t)
{
    uint8_t way, closer;

    if (gap_y(t) >= gap_x(t)) {
        closer = *goal_y < t->y;
        way = 0;
    } else {
        closer = *goal_x < t->x;
        way = 2;
    }
    return go(t, way + (closer == flees));
}

static void walk_on(thing_t *t)
{
    t->ask2 = t->ask3 = 1;
}

static void follow(thing_t *t)
{
    walk_on(t);
    approach(t);
}

static void ahead_go(thing_t *t)
{
    t->mode |= M_GO;
    t->ask = 1;
    t->wait = 7;
}

/* Anywhere: often straight on. */
static void wander(thing_t *t)
{
    uint8_t n = chance();

    walk_on(t);
    if (n & 1)
        ahead_go(t);
    else
        go(t, n >> 1);
}

/* Does it look at its goal, with at most `wide` pixels to the side? */
static uint8_t aims(const thing_t *t, uint8_t wide)
{
    uint8_t before, side;

    if (t->flags & F_ALONG_X) {
        before = t->x < *goal_x;
        side = gap_y(t);
    } else {
        before = t->y < *goal_y;
        side = gap_x(t);
    }
    if (t->flags & F_PLUS)
        before ^= 1;
    return !before && wide >= side;
}

static void talk_or_wander(thing_t *t)
{
    uint8_t n;

    if (bubble_time != 1) {
        wander(t);
        return;
    }
    if (answer_to == 0xFF) {
        t->ask3 = A_SAY;
        t->wait = 0x29;
        return;
    }
    n = chance();
    if (answer_to) {
        if ((n & 7) >= (uint8_t)(answer_to + 1))
            wander(t);
        else
            say(t, answer);
        return;
    }
    if (n != 1)
        wander(t);
    else if (here == 0x1B || here == 0x41)
        say(t, 0x16);
    else
        say(t, far_byte(0xEA34 + (chance() & 7)));
}

static void flee(thing_t *t)
{
    flees = 1;
    follow(t);
    flees = 0;
}

static void blocked(thing_t *t)
{
    t->wait = 8;
    t->mode &= ~M_BLOCKED;
    t->ask = t->ask2 = 2;
    t->ask3 = 1;
}

static void later(thing_t *t, uint8_t a, uint8_t wait)
{
    t->ask3 = a;
    t->wait = wait;
}

/* A man who fights. */
static void strike(thing_t *t)
{
    if (t->who & 0x80)
        later(t, A_PUNCH, 1);
    else
        approach(t);
}

static void shoot_at(thing_t *t)
{
    if (!aims(t, 11))
        follow(t);
    else if (t->who & 0x40)
        later(t, A_SHOOT, 0x15);
    else
        strike(t);
}

static void fight(thing_t *t)
{
    uint8_t d;

    if (approach(t))
        return;
    d = gap(t);
    if (d >= 0x24) {
        shoot_at(t);
        return;
    }
    if (d >= 9) {
        if (dice() & 1)
            strike(t);
        else
            follow(t);
        return;
    }
    if (hero.act < 9) {
        if (chance() >= 12)
            shoot_at(t);
        else
            strike(t);
        return;
    }
    if ((hero.act - 9) & 1) {
        t->mode |= M_CLOSE;
        later(t, 0x10, 1);
    } else {
        flee(t);
    }
}

/* --- one person ------------------------------------------------------------*/

static void person(thing_t *t)
{
    uint8_t n = t->mode, r;

    if (t->ask == A_DIE)
        return;
    goal_x = &hero.x;
    goal_y = &hero.y;
    if (n & M_CLOSE) {
        t->mode &= ~M_CLOSE;
        flee(t);
        return;
    }
    if (n & M_BLOCKED) {
        blocked(t);
        return;
    }
    if (n & M_GO)
        t->ask2 = 1;
    if (--t->wait)
        return;
    t->wait = 1;
    if (t->act)
        return;
    t->mode &= ~M_GO;
    if (t->bits & B_EDGE) {
        t->bits &= ~B_EDGE;
        blocked(t);
        return;
    }
    if ((uint8_t)(hero.pic - 1) >= 0xA4) {
        t->mode |= M_CLOSE;
        flee(t);
        return;
    }
    r = chance() & 3;
    if (t < &hero) {
        n = (uint8_t)(t - things) - T_GIRL;
        if (urgent) {
            if (dice() & 1) {
                say(t, urgent);
                return;
            }
        } else {
            /* She goes to her door. */
            goal_x = &at[n].x;
            goal_y = &at[n].y;
            if (r == 1)
                talk_or_wander(t);
            else
                follow(t);
            return;
        }
        n = 2;
    } else {
        n = t->who & 7;
    }
    if (n == 1) {
        n = (t->who >> 3 & 7) + 1;
        if (n != 8 && (!aims(t, 8) || hero.act)) {
            if (gap(t) >= 10)
                ahead_go(t);
        } else {
            fight(t);
        }
    } else if (n == 2) {
        if (r < 2)
            approach(t);
        else
            talk_or_wander(t);
    } else if (r == 1) {
        talk_or_wander(t);
    } else {
        follow(t);
    }
}

void *minds_run(void)
{
    thing_t *t;

    if (answer == 0xFF && answer_to == 0xFF) {
        /* Only a parrot has an answer to that. */
        for (t = &things[T_ROOM]; ; ++t) {
            if (t == things + THINGS || !t->flags)
                return 0;
            if (t->flags & F_LONG && t->pic == PARROT)
                break;
        }
        t->ask = t->ask2 = t->ask3 = A_SAY;
        if (chance() < 4)
            say(t, 0x2B);
    }
    for (t = &things[T_GIRL]; t != things + THINGS; ++t)
        if (t != &hero && t->flags & F_LONG && (uint8_t)(t->pic - 1) < 0xA4)
            person(t);
    return 0;
}
