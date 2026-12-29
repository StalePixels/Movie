/* The rooms: what is in them, and the way from one to the next. */
#include <string.h>
#include "rules.h"

#define ROOMS       0x5B00
#define WALLS       0x7F00
#define CORNERS     0x7FC0
#define BOXES       0x7D00
#define SPOTS       0xB846
#define WAYS        0xA01C      /* from, to, and the room that is there */
#define PEOPLE      0xB4AF

/* Lists of pictures. */
#define L_BLINK     0x9CF2
#define L_PATROL    0x87EA
#define L_HEAVY     0x962E

#define P_DOOR      0xE2
#define P_ARMOUR    0xA9

/* Things that people move stay where they are: 3 bytes for each. */
#define PLACES      330
static uint8_t places[PLACES][3];
static uint8_t *place_at;
static uint8_t place_n;
static uint8_t at_item;         /* the room that the items of things[] are in */
uint8_t settled;                /* less passes for a room when the last one was left soon */
static uint16_t at_room;        /* the first of the room */
static thing_t *place_thing;

/* Record n of a list where each starts with its length. */
static const uint8_t *list_find(const uint8_t *p, uint8_t n)
{
    while (n--)
        p += p[0];
    return p;
}

static void box_set(thing_t *t, uint8_t pic)
{
    const uint8_t *p = ORIG(BOXES) + 2 * (uint16_t)pic;
    uint16_t b = p[0] | (uint16_t)p[1] << 8;

    t->half_x = b & 31;
    t->half_y = b >> 5 & 31;
    t->high = b >> 10;
}

static uint8_t is_in(uint8_t v, const uint8_t *list, uint8_t n)
{
    uint8_t i;

    for (i = 0; i != n; ++i)
        if (list[i] == v)
            return i + 1;
    return 0;
}

static void spot(uint8_t n, thing_t *t)
{
    uint8_t a = far_byte(SPOTS + 2 * n), b = far_byte(SPOTS + 1 + 2 * n);

    t->x = (a & 0x3F) * 2 + 0x40;
    t->y = ((b << 2 | a >> 6) & 0x3F) * 2 + 0x40;
    t->h = 0x20;
}

/* --- the sides -------------------------------------------------------------*/

static uint8_t ones(uint8_t edge)
{
    uint8_t n = (uint8_t)(edge - 0x40) >> 4;

    return n < 8 ? (1 << n) - 1 : 0xFF;
}

/* The three thin things that make a door. */
static thing_t *door_make(thing_t *t, uint8_t d)
{
    uint8_t along = ((d & 0x0C) << 3) + 0x60, n;

    for (n = 0; n != 3; ++n, ++t) {
        t->flags = 0x80 | (d & 2);
        t->pic = P_DOOR + n;
        if (n == 1 && !((d + 1) & 2))
            t->pic = (uint8_t)(P_DOOR + 3);
        t->half_x = n ? 6 : 2;
        t->half_y = n ? 3 : 2;
        t->h = n ? 0x21 : 0x47;
        t->high = n ? 0x31 : 6;
        if (d & 2) {
            t->x = along;
            t->y = d & 1 ? room.far_y + 4 : 0x3C;
            if (n) {
                t->half_x = 3;
                t->half_y = 6;
                t->x += n == 1 ? 12 : -12;
            }
        } else {
            t->y = along;
            t->x = d & 1 ? room.far_x + 4 : 0x3C;
            if (n)
                t->y += n == 1 ? -12 : 12;
        }
    }
    return t;
}

static thing_t *sides_make(const uint8_t *w, uint8_t n, thing_t *t)
{
    const uint8_t *p = ORIG(CORNERS) + (w[1] & 15) * 4;
    uint8_t d, i, ex, ey;

    room.open = w[0] & 15;
    room.paper = w[1] >> 4;
    room.left = p[0];
    room.up = p[1] + (here >= 0xFC ? 2 : 0);
    room.far_x = p[2];
    room.far_y = p[3];
    ex = room.far_x - 0x40;
    ey = room.far_y - 0x40;
    sides[0] = room.left;
    sides[1] = d = room.up + 0x20;
    sides[2] = sides[5] = ones(room.far_y);
    sides[3] = room.left + ex;
    sides[4] = d - (ex >> 1);
    sides[6] = room.left;
    sides[7] = d -= 8;
    sides[8] = sides[11] = ones(room.far_x);
    sides[9] = room.left + ey;
    sides[10] = d + (ey >> 1);
    for (i = 2; i != n; ++i) {
        d = w[i];
        sides[2 + 3 * (d & 3)] &= (uint8_t)~(d & 0x0C ? (d & 0x0C) == 4 ? 0x18 : (d & 0x0C) == 8 ? 0x60 : 0x81 : 0x06);
    }
    for (i = 2; i != n; ++i)
        t = door_make(t, w[i]);
    return t;
}

/* --- the things ------------------------------------------------------------*/

static const uint8_t *way_byte;
static uint8_t way_bits;

/* Two bits for each thing: 0 to 3, in the order of the flags. */
static uint8_t way_next(void)
{
    uint8_t v;

    if (way_bits == 1)
        way_bits = 0;
    if (!way_bits) {
        way_bits = *++way_byte;
        v = way_bits & 3;
        way_bits = way_bits >> 2 | 0x40;
        return v;
    }
    v = way_bits & 3;
    way_bits >>= 2;
    return v;
}

static void person_make(thing_t *t, uint8_t n)
{
    uint8_t d;

    if (t->h < 0x20) {
        t->flags = 0x80 | F_LONG;
        t->pic = 0;
        t->high = 0;
        return;
    }
    t->half_x = t->half_y = 3;
    t->high = 0x24;
    t->speed = 2;
    t->wait = 2;
    t->base = n & 0xF8 ? (n & 0xF8) == 8 ? 0 : 0x42 : 0x1F;
    d = dice();
    t->flags = 0x80 | F_LONG | (d & 1 ? F_PLUS : F_MIRROR) | (d & 2 ? F_ALONG_X : 0);
    t->pic = t->base + ((d ^ d >> 1) & 1 ? 0x01 : 0x58);
    t->who = far_byte(PEOPLE + (n & 7));
}

static thing_t *thing_make(thing_t *t, uint8_t pic, const uint8_t **from, uint8_t moves)
{
    const uint8_t *p = *from;
    uint8_t v, d, n;

    t->pic = pic;
    box_set(t, pic);
    if (moves) {
        /* Its place can be another one than that in the file. */
        v = place_at[0];
        t->x = place_at[1];
        t->y = place_at[2];
        t->h = v >> 1;
        place_at += 3;
        *from = p + 4;
    } else {
        v = p[1];
        if (v & 1) {
            t->h = v >> 1;
            t->x = p[2];
            t->y = p[3];
            *from = p + 4;
        } else {
            spot(v >> 1, t);
            *from = p + 2;
        }
    }
    d = way_next();
    if ((d ^ d >> 1) & 1) {
        v = t->half_x;
        t->half_x = t->half_y;
        t->half_y = v;
    }
    /* The first bit of the two is the higher one of the flags. */
    t->flags = 0x80 | (d & 1) << 2 | (d & 2);
    n = far_find(pic, L_BLINK, 7);
    if (n) {
        t->up = (n - 1) << 1;
        t->act = 0x0F;
        t->low = 1;
        t->flags |= F_LONG;
    }
    n = far_find(pic, L_PATROL, 4);
    if (n) {
        if (d & 2)
            t->flags |= F_ALONG_X;
        t->act = 0x13;
        if (n > 2) {
            t->base = 0x0C;
            t->h = 0x44;
        }
    }
    if (!moves)
        return t + 1;
    if (pic < 0xA6) {
        person_make(t, pic);
        return t + 1;
    }
    t->flags |= F_LONG | F_LOOSE;
    n = far_find(pic, L_HEAVY, 6);
    t->speed = pic == P_ARMOUR ? 0 : !n ? 2 : n < 5 ? 1 : 3;
    return t + 1;
}

/* A room can take in a list of things that others have too. */
static thing_t *list_make(const uint8_t *p, const uint8_t *end, thing_t *t, uint8_t moves)
{
    const uint8_t *q;

    while (p < end) {
        if (*p == 0xFF) {
            q = ORIG(p[1] | (uint16_t)p[2] << 8);
            t = list_make(q, q + p[3], t, 0);
            p += 4;
            continue;
        }
        t = thing_make(t, *p, &p, moves != 0);
        if (moves)
            --moves;
    }
    return t;
}

/* The records of the things that move: 1 byte or 3 in the file. `to` gets them
 * in the form of places[]. */
static const uint8_t *moves_skip(const uint8_t *p, uint8_t n, uint8_t *to)
{
    thing_t s;

    for (; n; --n) {
        if (to)
            to[0] = *p;
        if (*p & 1) {
            if (to) {
                to[1] = p[1];
                to[2] = p[2];
            }
            p += 3;
        } else {
            if (to) {
                spot(*p >> 1, &s);
                to[0] = 0x41;
                to[1] = s.x;
                to[2] = s.y;
            }
            ++p;
        }
        if (to)
            to += 3;
    }
    return p;
}

/* The first place of room n. fill: all places as the file has them. */
static uint16_t moves_before(uint8_t n, uint8_t fill)
{
    const uint8_t *p = ORIG(ROOMS), *q;
    uint16_t sum = 0;
    uint8_t r = 0, k;

    for (;;) {
        if (*p > 2) {
            q = p + 2;
            k = *q & 15;
            if (!fill && r == n)
                return sum;
            if (fill)
                moves_skip(q + 1 + (*q >> 5) + 1, k, places[sum]);
            sum += k;
        } else if (!fill && r == n) {
            return sum;
        }
        p += *p;
        if (++r == 0)
            return sum;
    }
}

void places_new(void)
{
    moves_before(0, 1);
}

void room_enter(void)
{
    const uint8_t *r = list_find(ORIG(ROOMS), here), *w, *p, *end;
    thing_t *t;
    uint8_t n;

    memset(&things[T_ROOM], 0, sizeof(thing_t) * (THINGS - T_ROOM));
    end = r + r[0];
    room.colour = r[1] >> 5;
    room.set = (r[1] & 31) ^ (r[0] > 2 && r[2] & 16 ? 32 : 0);
    w = list_find(ORIG(WALLS), room.set);
    t = sides_make(w + 1, w[0] - 1, &things[T_ROOM]);
    place_n = 0;
    place_thing = t;
    if (r[0] > 2) {
        p = r + 2;
        n = *p & 15;
        at_room = moves_before(here, 0);
        place_at = places[at_room];
        place_n = n;
        way_byte = p;
        way_bits = 0;
        p = moves_skip(p + (*p >> 5) + 2, n, 0);
        list_make(p, end, t, n);
    }
}

void room_leave(void)
{
    uint8_t n, *p = places[at_room];
    const thing_t *t = place_thing;

    for (n = place_n; n; --n, ++t, p += 3) {
        p[0] = t->h << 1 | 1;
        p[1] = t->x;
        p[2] = t->y;
    }
}

/* --- from room to room -----------------------------------------------------*/

/* 1 when it is at a door, and at[] has the room behind it. */
uint8_t go_out(uint8_t who)
{
    uint8_t v = things[T_GIRL + who].bits, from, to;
    uint16_t p;

    if (v & 0x80)
        to = 0x10;
    else if (v & 0x40)
        to = 0xF0;
    else if (v & 0x20)
        to = 0x01;
    else if (v & 0x10)
        to = 0xFF;
    else
        return 0;
    from = at[who].room;
    to += from;
    for (p = WAYS; (v = far_byte(p)) != 0; p += 3)
        if (v == from && far_byte(p + 1) == to) {
            to = far_byte(p + 2);
            break;
        }
    at[who].room = to;
    return 1;
}

/* Puts one who came through a door at its other side. */
static void come_in(uint8_t who)
{
    thing_t *t = &things[T_GIRL + who];
    uint8_t c = t->bits & 0xF0, side, edge, *p, *q, v, n;

    if (!c)
        return;
    t->bits &= 0x0F;
    if (c & 0x30) {
        p = &t->x;
        q = &t->y;
        edge = room.far_x;
        side = 5;
    } else {
        p = &t->y;
        q = &t->x;
        edge = room.far_y;
        side = 11;
    }
    v = at[who].x;
    if (c & 0xA0) {
        *p = 0x40 - v;
        side -= 3;
    } else {
        *p = edge + v;
    }
    n = at[who].y;
    if (n == 0xFF)
        return;
    v = 0x30;
    c = sides[side];
    ++n;
    do {
        do {
            v += 0x10;
            edge = c & 1;
            c >>= 1;
        } while (edge);
    } while (--n);
    *q = v | (*q & 0x0F);
}

/* A girl who is in this room gets a body. */
static void girl_enter(uint8_t who)
{
    static const uint8_t door_at[4][2] = { { 0x32, 0x60 }, { 0xC8, 0x60 }, { 0x60, 0x32 }, { 0x60, 0xC8 } };
    thing_t *t = &things[T_GIRL + who];
    uint8_t d, s;

    if (at[who].room != here)
        return;
    come_in(who);
    t->pic = girl_pic[who];
    t->h = 0x20;
    t->high = 0x24;
    t->bits &= ~B_LEAVES;
    t->ask = t->ask2 = t->ask3 = t->wait = 1;
    t->mode = M_GO;
    /* Where she wants to go: from a table of the original, by the room. */
    d = here;
    s = far_byte((who ? 0x9392 : 0x9352) + (d >> 2));
    d = (d & 3) + 3;
    while (d--)
        s = s << 2 | s >> 6;
    s = s >> 4 & 3;
    if (room.open == 15) {
        at[who].x = things[T_ROOM + 3 * s].x;
        at[who].y = things[T_ROOM + 3 * s].y;
    } else {
        at[who].x = door_at[s][0];
        at[who].y = door_at[s][1];
    }
}

static void girl_away(uint8_t who)
{
    thing_t *t = &things[T_GIRL + who];

    girl_pic[who] = t->pic;
    t->pic = 0;
    t->h = 0x1E;
    t->high = 0;
    t->flags |= F_CHANGED;
}

void girls_follow(void)
{
    uint8_t n;

    for (n = 0; n != 2; ++n)
        if (things[T_GIRL + n].pic && go_out(n))
            girl_away(n);
}

/* The hero went: a girl in the old room stays there, or goes where he went. */
static void girls_leave(uint8_t old)
{
    uint8_t n;

    for (n = 0; n != 2; ++n)
        if (at[n].room == old) {
            if (things[T_GIRL + n].pic)
                girl_away(n);
            else
                at[n].room = 0;
        }
}

/* --- items -----------------------------------------------------------------*/

void items_leave(void)
{
    uint8_t n, k;
    thing_t *t = &things[T_ITEM];

    for (n = 0; n != 3; ++n, ++t) {
        k = t->who;
        if (k) {
            items[k].room = at_item;
            items[k].x = t->x;
            items[k].y = t->y;
            items[k].h = t->h;
        }
        memset(t, 0, sizeof *t);
        t->flags = 0x80 | F_LONG;
    }
}

/* The items as a new game has them. */
void items_new(void)
{
    uint8_t n;
    const uint8_t *p = ORIG(0x6A00);

    for (n = 1; n != ITEMS + 1; ++n, p += 11) {
        items[n].pic = p[0];
        items[n].room = p[6];
        items[n].x = p[7];
        items[n].y = p[8];
        items[n].h = p[9];
        items[n].shots = p[10];
    }
}

static void items_enter(void)
{
    uint8_t n;
    thing_t *t = &things[T_ITEM];

    at_item = here;
    for (n = 1; n != ITEMS + 1; ++n) {
        if (items[n].room != here || is_in(n, pockets, 4))
            continue;
        t->pic = items[n].pic;
        box_set(t, t->pic);
        t->x = items[n].x;
        t->y = items[n].y;
        t->h = items[n].h;
        t->who = n;
        t->speed = 2;
        t->flags = 0x98;
        ++t;
    }
}

/* --- a new room ------------------------------------------------------------*/

void rules_leave(uint8_t old)
{
    girls_leave(old);
    room_leave();
    items_leave();
}

void *rules_room(void)
{
    uint8_t n, pic, bit;
    room_enter();
    items_enter();
    n = here;
    bit = 1 << (n & 7);
    if (!(seen[n >> 3] & bit)) {
        seen[n >> 3] |= bit;
        ++rooms_seen;
        score_text();
    }
    vanish(&things[T_LOOSE]);
    come_in(2);
    girl_enter(1);
    girl_enter(0);
    /* Everything falls to its place before the room shows. */
    pic = hero.pic;
    hero.pic = 0;
    for (n = 0x29 - settled; n; --n)
        act_all(1);
    settled = 0x28;
    hero.pic = pic;
    bubble_time = 1;
    return 0;
}
