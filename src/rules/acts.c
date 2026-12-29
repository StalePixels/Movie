/* What each thing does in a pass. */
#include "rules.h"

#define STEPS       0xE003      /* the original's animations: pictures, bit 7 starts one */
#define TURNS       0xCED6      /* by the way and the side: the new way and a picture */

#define ARMOUR      0xA9
#define BOMB        0xA6
#define BULLET      0xAD
#define DYING       0xAE
#define GUN         0xF3

uint8_t turn_wait;              /* who turns waits two passes in eight */
static uint8_t count_take, count_put;   /* passes that are left */
static uint8_t backwards;

/* --- pictures of people ----------------------------------------------------*/

/* Two of the four ways show the same side. */
static uint8_t front(const thing_t *t)
{
    return (t->flags >> 5 ^ t->flags >> 6) & 1;
}

static void picture(thing_t *t, uint8_t pic)
{
    t->pic = pic + t->base;
    t->flags = (t->flags & ~F_MIRROR) | F_CHANGED;
    if (!(t->flags & F_PLUS))
        t->flags |= F_MIRROR;
}

static void stand(thing_t *t)
{
    t->act = 0;
    t->pic = t->base + (front(t) ? 0x01 : 0x58);
}

static void steps_start(thing_t *t, uint8_t n)
{
    uint16_t a = STEPS - 1;

    if (!front(t))
        n += 7;
    do {
        while (!(far_byte(++a) & 0x80))
            ;
    } while (n--);
    t->low = (uint8_t)++a;
    t->up = a >> 8;
    picture(t, far_byte(a - 1) & 0x7F);
}

/* The next picture: 0 when that was the last one. */
static uint8_t steps_next(thing_t *t)
{
    uint16_t a = t->low | (uint16_t)t->up << 8;
    uint8_t v = far_byte(a);

    if (v & 0x80)
        return 0;
    ++a;
    t->low = (uint8_t)a;
    t->up = a >> 8;
    picture(t, v);
    return 1;
}

/* The next thing that it wants to do, or 0. */
static uint8_t take(thing_t *t)
{
    uint8_t a = t->ask;

    t->ask = t->ask2;
    t->ask2 = 0;
    if (!a) {
        a = t->ask3;
        t->ask3 = 0;
    }
    return a;
}

/* --- walking ---------------------------------------------------------------*/

static uint8_t step(thing_t *t)
{
    uint8_t flags = t->flags, r = 0;

    if (backwards)
        t->flags ^= F_PLUS;
    if (move(t))
        r = arrive(moved);
    t->flags = flags;
    return r;
}

static void walk_start(thing_t *t)
{
    if (!step(t)) {
        stand(t);
        return;
    }
    t->bits ^= B_FOOT;
    steps_start(t, t->bits & B_FOOT ? 0 : 1);
}

static void walk_run(thing_t *t)
{
    if (!steps_next(t)) {
        if (t == &hero)
            noise(N_STEP);
        if (t->ask >= 2 || take(t) != A_WALK) {
            stand(t);
            return;
        }
        t->act = A_WALK;
        backwards = 0;
        walk_start(t);
        return;
    }
    if (step(t))
        t->bits &= ~B_TURNED;
}

static void turn(thing_t *t, uint8_t right)
{
    uint8_t v;

    turn_wait = turn_wait << 1 | turn_wait >> 7;
    if (turn_wait & 1)
        return;
    v = far_byte(TURNS + ((t->flags >> 4) & 6) + right);
    t->flags = (t->flags & ~F_WAY) | (v & 0xC0) >> 1;
    picture(t, v & 0x3F);
}

/* --- people who are hit ----------------------------------------------------*/

void hurt(thing_t *t, uint8_t way)
{
    uint8_t keep = t == &hero ? 0xE0 : 0xF8, d;

    t->mode = (t->mode & keep) | ((t->mode - 1) & ~keep);
    if (!t->mode) {
        t->ask = A_DIE;
        return;
    }
    d = t->flags ^ way;
    if (!(d & F_ALONG_X)) {
        t->ask = d & F_PLUS ? A_WALK + 15 : A_WALK;
        return;
    }
    d = d & F_PLUS ? 3 : 2;
    if (t->flags & F_ALONG_X)
        d ^= 1;
    t->ask = d;
}

void vanish(thing_t *t)
{
    t->pic = 0;
    t->h = 0x1E;
    t->high = 1;
    t->act = 0;
    t->who = 0;
}

static void die_start(thing_t *t)
{
    if (t->speed == 4) {        /* the secret word of the original */
        t->act = 0;
        return;
    }
    ++score;
    t->pic = DYING;
    dying_time = 42;
}

/* --- in front of someone ---------------------------------------------------*/

static uint8_t ahead_x, ahead_y;

static void ahead(const thing_t *t, uint8_t n)
{
    ahead_x = t->x;
    ahead_y = t->y;
    if (!(t->flags & F_PLUS))
        n = -n;
    if (t->flags & F_ALONG_X)
        ahead_x += n;
    else
        ahead_y += n;
}

static thing_t *held_thing(const thing_t *t)
{
    return &things[(t->ask2 >> 5) - 2];
}

/* --- pockets ---------------------------------------------------------------*/

static void take_start(thing_t *t)
{
    thing_t *o = &things[T_ITEM];
    uint8_t n, i;

    ahead(t, 8);
    for (n = 0; ; ++n, ++o) {
        if (n == 3) {
            t->act = 0;
            return;
        }
        if (o->who && distance(o->x, ahead_x) < 5 && distance(o->y, ahead_y) < 5 && o->h < 0x40)
            break;
    }
    i = pocket;
    if (pockets[i]) {
        for (i = 0; i != 4 && pockets[i]; ++i)
            ;
        if (i == 4) {
            t->act = 0;
            return;
        }
    }
    if (o->pic == GUN)
        for (n = 0; n != 4; ++n)
            if (pockets[n] && items[pockets[n]].pic == GUN) {
                t->act = 0;
                return;
            }
    pocket = i;
    count_take = 6;
    t->ask = (uint8_t)((int8_t)(uint8_t)(0x34 - o->h) >> 2);
    t->ask2 = ((uint8_t)(o - things) + 2) << 5;    /* the thing, until it is in the pocket */
    o->act = 0;
}

static void take_run(thing_t *t)
{
    thing_t *o = held_thing(t);

    if (count_take == 1)
        return;
    if (--count_take == 1) {
        pockets[pocket] = o->who;
        t->ask = t->ask2 = 0;
        o->h = 0;
        o->flags = 0x80 | F_LONG;
        o->who = 0;
        return;
    }
    o->flags |= F_CHANGED;
    if (count_take == 2) {
        if (o->pic == GUN)
            gun = o->who;
        o->pic = 0;
    }
    o->h += t->ask;
}

/* Puts a thing before the hero that he drops or throws. */
static void put_start(thing_t *t, uint8_t edge)
{
    thing_t *o = &things[T_ITEM];
    uint8_t n;
    uint16_t b;

    if (pockets[pocket])
        for (n = 0; n != 3; ++n, ++o)
            if (!o->who) {
                ahead(t, edge);
                o->x = ahead_x;
                o->y = ahead_y;
                o->h = 0x30;
                b = 0x7D00 + 2 * items[pockets[pocket]].pic;
                b = far_byte(b) | (uint16_t)far_byte(b + 1) << 8;
                o->half_x = b & 31;
                o->half_y = b >> 5 & 31;
                o->high = b >> 10;
                if (meets(o, &things[T_ITEM]) || !arrive(o)) {
                    o->h = 0;
                    break;
                }
                count_put = 4;
                t->ask2 = (n + 3) << 5;
                return;
            }
    t->act = 0;
}

static void put_run(thing_t *t)
{
    thing_t *o = held_thing(t);

    if (count_put == 1)
        return;
    if (--count_put != 1)
        return;
    o->flags = (t->flags & F_WAY) | 0x80 | F_LONG | F_LOOSE | F_CHANGED;
    o->who = pockets[pocket];
    pockets[pocket] = 0;
    o->pic = items[o->who].pic;
    if (o->pic == GUN)
        gun = 0;
    o->ask3 = t->act == A_DROP ? 0x0E : 0x0D;
    t->ask2 = 0;
    for (pocket = 3; pocket && !pockets[pocket]; --pocket)
        ;
}

/* --- shots and blows -------------------------------------------------------*/

/* A bullet is somewhere new: who is there dies. */
static void bullet_check(thing_t *b)
{
    thing_t *o = meets(b, &things[T_ITEM]);

    if (!o && arrive(b))
        return;
    vanish(b);
    if (o && (uint8_t)(o->pic - 1) < 0xA4)
        o->ask = A_DIE;
}

static void bullet_run(thing_t *b)
{
    ahead(b, 8);
    b->x = ahead_x;
    b->y = ahead_y;
    bullet_check(b);
}

static void shoot_start(thing_t *t)
{
    if (!things[T_LOOSE].who) {
        if (t == &hero) {
            if (!gun || (int8_t)(items[gun].shots - 1) < 0)
                goto no;
            --items[gun].shots;
        }
        t->ask = 5;
        ++things[T_LOOSE].who;
        return;
    }
no:
    t->act = 0;
}

static void shoot_run(thing_t *t)
{
    thing_t *b = &things[T_LOOSE];

    if ((int8_t)(t->ask - 1) < 0 || --t->ask)
        return;
    ahead(t, 10);
    b->x = ahead_x;
    b->y = ahead_y;
    b->h = 0x32;
    b->act = 0x12;
    b->flags = t->flags & 0xF9;
    b->pic = BULLET;
    bullet_check(b);
}

static void punch_run(thing_t *t)
{
    uint8_t x = t->x, y = t->y;
    thing_t *o = things;

    if ((int8_t)(t->ask2 - 1) < 0 || --t->ask2)
        return;
    ahead(t, 9);
    t->x = ahead_x;
    t->y = ahead_y;
    for (o = &things[T_ITEM]; (o = meets(t, o)) && o->pic >= 0xA4; ++o)
        ;
    t->x = x;
    t->y = y;
    if (o)
        hurt(o, t->flags);
}

/* --- things that move by themselves ----------------------------------------*/

/* `up` is the speed down, in 1/8 pixel: 0 when something is in the way. */
static uint8_t rise(thing_t *t)
{
    uint16_t old = t->low | (uint16_t)t->h << 8, h = old - ((int16_t)(int8_t)t->up << 5);
    uint8_t up = t->up;

    t->low = (uint8_t)h;
    t->h = h >> 8;
    t->up = up + t->base;
    if (t->h >= 0x20 && !meets(t, &things[T_ITEM]))
        return 1;
    t->low = (uint8_t)old;
    t->h = old >> 8;
    t->up = up;
    return 0;
}

static void turn_back(thing_t *t)
{
    t->flags ^= F_PLUS;
    fly(t);
}

static void thrown_start(thing_t *t, uint8_t up, uint8_t speed)
{
    t->speed = speed;
    t->base = 1;
    t->low = 0;
    t->up = up;
    t->h += 2;
}

static void thrown_run(thing_t *t)
{
    uint8_t was;

    if (rise(t))
        return;
    t->up = -t->up;
    noise(N_FALL);
    if (t->base == 1 || t->base == 3) {
        t->base = t->base == 1 ? 3 : 8;
        rise(t);
        return;
    }
    was = t->act;
    t->act = 0;
    t->speed = 2;
    if (was != 0x0E && t->pic == BOMB)
        t->ask = 0x14;
}

/* It goes to and fro, and up and down. */
static void patrol_run(thing_t *t)
{
    if (!fly(t))
        turn_back(t);
    if (!rise(t)) {
        t->up = t->base - t->up;
        rise(t);
    }
}

static void flash_run(thing_t *t)
{
    uint8_t v;

    if (--t->low) {
        t->flags &= ~F_CHANGED;
        return;
    }
    v = far_byte(0xF7BD + (t->up >> 1));
    t->low = v & 0x7F;
    t->up ^= (chance() & 1) | (v & 0x80 ? 0 : 1);
    t->pic = far_byte(0xF7C4 + t->up);
}

static void bomb_run(thing_t *t)
{
    thing_t *o;
    uint8_t n = t->ask2 - 1, way, x, y;

    if (n & 0x80) {
        vanish(t);
        return;
    }
    if (n == 14) {
        t->half_x = t->half_y = 0x24;
        for (o = &things[T_ITEM]; (o = meets(t, o)) != 0; ++o)
            if (o->pic < 0xA4)
                o->ask = A_DIE;
    }
    /* It pushes to all four sides. */
    t->half_x = t->half_y = 10;
    x = t->x;
    y = t->y;
    way = 0x09;
    do {
        way += F_PLUS;
        t->flags = way;
        if (move(t))
            arrive(moved);
        t->x = x;
        t->y = y;
    } while (!(way & 0x80));
    t->ask2 = n;
    t->pic = far_byte(0xFF7E + n);
}

static void bomb_start(thing_t *t)
{
    t->ask2 = 0x12;
    items[t->who].room = 0;
    t->high = 10;
    bomb_run(t);
}

/* --- one thing -------------------------------------------------------------*/

static void hold(uint8_t colours)
{
    inverse ^= colours;
    held ^= 1;
}

static void start(thing_t *t)
{
    uint8_t a = take(t);

    if (!a)
        return;
    t->flags |= F_CHANGED;
    t->act = a;
    switch (a) {
    case A_HOLD:
        hold(0x08);
        return;
    case A_ABORT:
        hold(0x10);
        return;
    case A_WALK:
        backwards = 0;
        walk_start(t);
        return;
    case A_LEFT:
    case A_RIGHT:
        turn(t, a - A_LEFT);
        return;
    case A_TYPE:
    case A_SAY:
    case 6:
        say_first(t);
        return;
    case A_POCKET:
        t->act = 0;
        pocket = (pocket + 1) & 3;
        return;
    case A_DROP:
        put_start(t, 8);
        break;
    case A_TAKE:
        take_start(t);
        if (t->act)
            take_run(t);
        break;
    case A_THROW:
        put_start(t, 12);
        break;
    case A_PUNCH:
        t->ask2 = 5;
        break;
    case A_SHOOT:
        shoot_start(t);
        break;
    case 0x0D:
        thrown_start(t, 0xEC, t->pic == 0xF4 ? 1 : 3);
        return;
    case 0x0E:
        thrown_start(t, 0x08, t->speed);
        return;
    case 0x0F:
        flash_run(t);
        return;
    case 0x10:
        backwards = 1;
        walk_start(t);
        return;
    case A_DIE:
        die_start(t);
        return;
    case 0x12:
        bullet_run(t);
        return;
    case 0x13:
        patrol_run(t);
        return;
    case 0x14:
        bomb_start(t);
        return;
    }
    if (t->act)
        steps_start(t, a - 6);
}

static void go_on(thing_t *t)
{
    uint8_t a = t->act;

    if (a == A_HOLD || a == A_ABORT) {
        /* The same again: go on, or end the game. */
        uint8_t next = take(t);

        if (a == A_HOLD ? next != A_HOLD : !next)
            return;
        t->act = 0;
        if (next == A_ABORT) {
            t->ask = A_DIE;
            held ^= 1;
        } else {
            hold(a == A_ABORT ? 0x10 : 0x08);
        }
        return;
    }
    t->flags |= F_CHANGED;
    switch (a) {
    case A_WALK:
        backwards = 0;
        walk_run(t);
        return;
    case A_LEFT:
    case A_RIGHT:
        stand(t);
        return;
    case A_TYPE:
        type_run(t);
        return;
    case A_SAY:
    case 6:
        say_run(t);
        return;
    case A_DROP:
    case A_THROW:
        put_run(t);
        break;
    case A_TAKE:
        take_run(t);
        break;
    case A_PUNCH:
        punch_run(t);
        break;
    case A_SHOOT:
        shoot_run(t);
        break;
    case 0x0D:
        if (!fly(t)) {
            noise(N_BOUNCE);
            turn_back(t);
        }
        thrown_run(t);
        return;
    case 0x0E:
        thrown_run(t);
        return;
    case 0x0F:
        flash_run(t);
        return;
    case 0x10:
        backwards = 1;
        walk_run(t);
        if (t->act == 0x10)
            return;
        break;                  /* it walks on: one picture more, as in the original */
    case A_DIE:
        if (dying_time > 1) {
            --dying_time;
        } else {
            if (t == &hero)
                game_over = 1;
            else
                vanish(t);
        }
        return;
    case 0x12:
        bullet_run(t);
        return;
    case 0x13:
        patrol_run(t);
        return;
    case 0x14:
        bomb_run(t);
        return;
    default:
        return;
    }
    if (t->act && !steps_next(t))
        stand(t);
}

static void sink(thing_t *t)
{
    if (t->act == 0x0D || t->act == 0x0E || t->act == 0x13 || !(t->flags & F_LOOSE) || t->h < 0x21)
        return;
    --t->h;
    if (meets(t, &things[T_ITEM]))
        ++t->h;
    else
        t->flags |= F_CHANGED;
}

/* settle: the room gets ready before it shows, and what goes by itself waits. */
void act_all(uint8_t settle)
{
    thing_t *t;
    uint8_t p;

    for (t = things; t != things + THINGS && !game_over; ++t) {
        p = t->pic;
        if (!(t->flags & F_LONG) || !p)
            continue;
        if (settle && far_find(p, L_ALIVE, 9))
            continue;
        sink(t);
        if (t->act)
            go_on(t);
        else if (!held)
            start(t);
    }
}
