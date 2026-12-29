/* Moves, collisions and walls. */
#include "rules.h"

#define PERSON      0xA0        /* pictures below are people */
#define DOOR        0xE2        /* 7 pictures, the parts of doors */
#define AT_DOOR     0xE44A      /* what a contact with a door becomes, 5 for each kind of post */

thing_t *hit, *moved;
static uint8_t flying;

/* Are both at the same height somewhere? When their feet are level, only the
 * height of b counts. */
static uint8_t level(const thing_t *a, const thing_t *b)
{
    return a->h >= b->h ? (uint8_t)(a->h - b->h) < b->high : (uint8_t)(b->h - a->h) < a->high;
}

/* How a step ends that meets something: 0 stopped, 1 and 2 it can turn or slip
 * round at the low side, 3 and 4 at the other. `over` is how far they overlap
 * across the way. */
static uint8_t contact(const thing_t *o, uint8_t over, uint8_t half, uint8_t low, uint8_t axis)
{
    uint8_t n, c = 0;

    if (flying || !helps)
        return 0;
    half += half;
    if (half > over)
        c = low + 1 + ((uint8_t)(half - over) >= 4);
    n = o->pic - DOOR;
    if (n < 7)
        return far_byte(AT_DOOR + ((n ^ axis) & 1 ? 5 : 0) + c);
    return c;
}

/* The original goes on with a wrong pointer when two contacts disagree: it takes
 * a place in the Spectrum's ROM for the thing. Only the result counts, and it
 * depends on these: the flags, then the place, the sizes and the height that it
 * finds there. */
static const thing_t in_rom[2] = {
    { 0xC3, 0, 0x15, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF },
    { 0xCD, 0, 0x00, 0x18, 0xF7, 0xFF, 0xFF, 0xFF }
};
/* WORKAROUND(z88dk bank-array-integer-range): z80asm warns "integer range" for an
 * index into an array of a 16K bank, so it has a pointer to it. The plain form has none. */
static thing_t wrong_body;
static thing_t *const wrong = &wrong_body;

uint8_t move(thing_t *t)
{
    uint8_t left = 0;           /* 0 free, 1 it slips, 2 it is pushed */
    uint8_t axis = t->flags & F_ALONG_X ? 1 : 0;
    uint8_t way = t->flags, step, plus, code, was, n, d, over, low, old, to;
    thing_t *o, *pushed;
    uint8_t *p, half, cross, half2;

start:
    moved = t;
    step = t->speed;
    plus = way & F_PLUS;
    if (!plus)
        step = -step;
again:
    if (way & F_ALONG_X) {
        p = &t->x;
        half = t->half_x;
        cross = t->y;
        half2 = t->half_y;
    } else {
        p = &t->y;
        half = t->half_y;
        cross = t->x;
        half2 = t->half_x;
    }
    old = *p;
    to = old + step;
    code = 0;
    pushed = 0;
    for (o = things; o != things + THINGS; ++o) {
        uint8_t oc, oh, ox, oh2;

        if (!o->flags || o == t)
            continue;
        if (way & F_ALONG_X) {
            oc = o->x;
            oh = o->half_x;
            ox = o->y;
            oh2 = o->half_y;
        } else {
            oc = o->y;
            oh = o->half_y;
            ox = o->x;
            oh2 = o->half_x;
        }
        if (plus ? old >= oc : old <= oc)
            continue;
        d = distance(to, oc);
        if ((uint8_t)(half + oh) < d || !level(o, t))
            continue;
        low = cross >= ox ? 0 : 2;
        d = distance(cross, ox);
        over = half2 + oh2;
        if (over < d)
            continue;
        over -= d;
        if (o->pic < PERSON)
            hit = o;
        if (o->flags & F_LOOSE) {
            if (t->pic <= PERSON && t != wrong && far_find(o->pic, L_ALIVE, 5))
                t->ask = A_DIE;
            if (code)
                continue;
            code = contact(o, over, half2, low, axis);
            if (o->bits & B_EDGE) {
                o->bits &= ~B_EDGE;
                code = 0;
            }
            code |= 0x80;
            pushed = o;
            continue;
        }
        n = contact(o, over, half2, low, axis);
        if (!n) {
            t->mode |= M_BLOCKED;
            return 0;
        }
        was = code & 0x80 ? 0 : code;
        code = n;
        if (!was)
            continue;
        n = was ^ code;
        if (n == 3 || n == 7)
            code = n >> 1;
        else if (n)
            return 0;
        *wrong = in_rom[o->flags & F_LONG ? 1 : 0];
        t = wrong;
        way = t->flags;
        goto slip;
    }
    if (!code) {
        *p = to;
        return 1;
    }
    if (code & 0x80) {
        /* What is in the way goes first. */
        n = t->flags;
        left = 2;
        if (code != 0x80 && !(code & 1)) {
            left = 1;
            n = ~n & F_ALONG_X;
            if (code != 0x82)
                n |= F_PLUS;
        }
        t = pushed;
        way = t->flags = (t->flags & ~F_WAY) | (n & F_WAY) | F_CHANGED;
        goto start;
    }
slip:
    if (left == 1)
        return 0;
    if (left == 2) {
        code = (code >> 1) + (code & 1);
    } else if (code & 1) {
        /* Turn to the free side, then walk. */
        n = code == 3;
        if (!(way & F_ALONG_X))
            n ^= 1;
        if (!(way & F_PLUS))
            n ^= 1;
        if (!(t->bits & B_TURNED)) {
            t->bits |= B_TURNED;
            t->ask = 2 + n;
            t->ask2 = A_WALK;
        }
        return 0;
    } else {
        code >>= 1;
    }
    left = 1;
    way = ~way;
    plus = code != 2;
    step = plus ? 1 : 0xFF;
    goto again;
}

/* --- walls and doors -------------------------------------------------------*/

static uint8_t rol(uint8_t v)
{
    return v << 1 | v >> 7;
}

/* What the original does with a part of the room's `open` byte: where it ends
 * says which side it is. */
uint8_t arrive(thing_t *t)
{
    uint8_t e = room.open | 0x20, side = 5, n, limit, *p = &t->x, edge = room.far_x, half, bit, v, d;
    place_t *a;

    moved = t;
    t->flags |= F_CHANGED;
    for (n = 0; ; ) {
        half = p[1];
        limit = edge - half - 3;
        if (limit < *p)
            break;
        e = e >> 1 | e << 7;
        side -= 3;
        limit = half + 0x43;
        if (limit >= (uint8_t)(*p + 1)) {
            e &= 0x7F;
            break;
        }
        if (n++)
            return 1;
        e = rol(rol(rol(e))) & 0x8F;
        side = 11;
        edge = room.far_y;
        p = &t->y;
    }
    if (!(t->bits & B_LEAVES)) {
        *p = limit;
        t->bits |= B_EDGE;
        return 0;
    }
    a = at + (t == &hero ? 2 : (uint8_t)(t - things) - T_GIRL);
    if (e & 4) {
        /* A door is at a bit of the side that is 0. */
        n = sides[side];
        v = ((p == &t->x ? t->y : t->x) - 0x30) >> 4 & 15;
        bit = (v - 1) & 7;
        if (n >> bit & 1) {
            *p = limit;
            return 0;
        }
        if (distance(limit, *p) < 12)
            return 1;
        d = 0xFF;
        do {
            if (!(n & 1))
                ++d;
            n >>= 1;
        } while (--v);
        v = 4;
    } else {
        v = 0xF9;
        d = 0xFF;
    }
    t->bits = (t->bits & 0x0F) | (e & 0xF0);
    a->x = v;
    a->y = d;
    return 1;
}

/* --- things that fly -------------------------------------------------------*/

thing_t *meets(thing_t *t, thing_t *o)
{
    for (; o != things + THINGS; ++o)
        if (o->flags && o != t && (uint8_t)(t->half_x + o->half_x) >= distance(t->x, o->x) &&
            (uint8_t)(t->half_y + o->half_y) >= distance(t->y, o->y) && level(t, o))
            return o;
    return 0;
}

uint8_t fly(thing_t *t)
{
    uint8_t went;

    flying = 1;
    hit = 0;
    went = move(t);
    flying = 0;
    if (went) {
        if (moved == t)
            return arrive(t);
        arrive(moved);
    } else if (moved == t && hit) {
        if (hit < &hero)
            hurt(hit, t->flags);
        else
            hit->ask = A_DIE;
    }
    return 0;
}
