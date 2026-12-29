/* Runs the rules of the original and those of src/rules side by side, with the
 * same keys, and compares the state after each pass.
 *
 *   compare MEMORY ROM SEED PASSES
 *
 * Now and then both get a change that a player would need long for: another
 * room, other places for the items, an act out of order. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "z80.h"
#include "../../src/rules/rules.h"

uint8_t orig_mem[65536];
static u8 key, code;
static uint32_t seed;
static uint32_t rnd(void) { seed ^= seed << 13; seed ^= seed >> 17; seed ^= seed << 5; return seed; }

/* Both take the same row of dice. */
static u8 row[1 << 16]; static unsigned took_a, took_b;
uint8_t dice(void) { return row[took_a++ & 65535]; }
static u8 read_r(void) { return row[took_b++ & 65535]; }
static u8 port_in(u16 p) { return 0xFF; }
void noise(uint8_t n) { }
void understand(void) { understand_run(); }
void minds(void) { minds_run(); }

static int bad; static long pass; static const char *lost; static u8 ended, crashed;
static void same(const char *what, unsigned mine, unsigned theirs)
{
    if (mine != theirs) { printf("  %s is %x, the original has %x\n", what, mine, theirs); bad = 1; }
}

static void diff(void)
{
    int i, a = 0x8140, n; char s[60]; const thing_t *t;
    for (i = 0; i < THINGS && (a < 0x8220 || M[a]); ++i, a += n) {
        const u8 *o = M + a; t = things + i;
        n = o[0] & 8 ? 32 : 16;
#define F(name, mine, theirs) if ((mine) != (theirs)) { sprintf(s, "thing %d (%x) " name, i, a); same(s, mine, theirs); }
        F("flags", t->flags & 0xFE, o[0] & 0xFE); F("pic", t->pic, o[1]); F("x", t->x, o[2]); F("half_x", t->half_x, o[3]);
        F("y", t->y, o[4]); F("half_y", t->half_y, o[5]); F("h", t->h, o[6]); F("high", t->high, o[7]);
        if (n == 16) continue;
        if (i) F("mode", t->mode, o[20]); if (i) { F("low", t->low, o[21]); F("up", t->up, o[22]); } F("act", t->act, o[23]);
        F("ask", t->ask, o[24]); F("ask2", t->ask2, o[25]); F("ask3", t->ask3, o[26]); F("wait", t->wait, o[27]);
        F("base", t->base, o[28]); F("who", t->who, o[29]); F("bits", t->bits, o[30]); F("speed", t->speed, o[31]);
    }
    if (i < THINGS) same("no more things", things[i].flags, 0);
    same("room", at[2].room, M[0x8154]); same("at x", at[2].x, M[0x8155]); same("at y", at[2].y, M[0x8156]);
    for (i = 0; i < 2; ++i) { same("girl room", at[i].room, M[0x8114 + 32 * i]); same("girl x", at[i].x, M[0x8115 + 32 * i]); same("girl y", at[i].y, M[0x8116 + 32 * i]); same("girl pic", girl_pic[i], M[0x811B + 32 * i]); }
    for (i = 0; i < 12; ++i) same("sides", sides[i], M[0x8430 + i]);
    for (i = 1; i <= ITEMS; ++i) { const u8 *o = M + 0x6A00 + 11 * (i - 1); same("item room", items[i].room, o[1]); same("item x", items[i].x, o[2]); same("item y", items[i].y, o[3]); same("item h", items[i].h, o[4]); same("shots", items[i].shots, o[5]); }
    for (i = 0; i < 4; ++i) same("pocket", pockets[i], M[0xFC2E + i]);
    same("which pocket", pocket, M[0xFC37]); same("gun", gun, M[0x94FF]);
    same("panel", panel, M[0xED51]); same("icon", icon, M[0xED53]); same("arrow", arrow, rd16(0xEE23)); same("arrow_speed", (u16)arrow_speed, rd16(0xEE2F));
    same("score", score, M[0x9CDB]); same("rooms", rooms_seen, M[0x9CDC]);
    same("bubble_time", bubble_time, M[0x71B6]); same("bubble_at", bubble_at, M[0x71E5]); if (answer_to != 0xFF || answer == 0xFF || M[0x9634] == 0xFF) same("answer", answer, M[0x9634]); /* else only answer_to counts */ same("answer_to", answer_to, M[0x9635]);
    for (i = 0; i < 27; ++i) if (talk[i] != M[0xB9AD + i]) { same("talk", talk[i], M[0xB9AD + i]); break; }
    same("urgent", urgent, M[0x94FE]); same("chance", chance_seed, M[0xE54F]); same("settled", settled, M[0xE6C9]);
    same("dice", took_a, took_b);
}

static void screen_clean(void) { int i; for (i = 0; i < THINGS; ++i) things[i].flags &= 0xFE; }
/* The original up to the top of its loop, 0xE59B, or to `stop`. */
static void original(u16 stop)
{
    unsigned long long end = ticks + 400000000ull;
    for (;;) {
        step();
        if (Z.pc == stop) return;
        switch (Z.pc) {
        case 0xE000: ended = 1; return;
        case 0: printf("the original crashes: a wrong address for an answer\n"); crashed = 1; return;
        case 0xE5D5: case 0xEFE6: case 0xFCD8: Z.pc = pop(); break;
        case 0xF088: {
            /* No drawing: it can write over the bytes after its buffer. It clears
             * the marks, and looks at the stick when it has drawn the hero. */
            int a; Z.pc = M[0x8200] & 1 ? 0xED4D : pop();
            for (a = 0x8100; M[a]; a += M[a] & 8 ? 32 : 16) M[a] &= 0xFE;
            break; }
        case 0xEF15: Z.r[A] = key; Z.pc = pop(); break;
        case 0x7283: Z.r[A] = code; Z.pc = pop(); break;
        case 0x6EDA: /* The curtain draws the room. Only its first run changes more. */
            { int a; for (a = 0x8100; M[a]; a += M[a] & 8 ? 32 : 16) M[a] &= 0xFE; }
            if (M[0x6F9D] == 0) { M[0x6F9D] = 0xC9; Z.pc = 0xEFB5; } else Z.pc = pop(); break;
        }
        if (Z.pc == stop) return;
        if (ticks > end) { lost = "the original does not come back"; return; }
    }
}

/* The things before the pass that went wrong. */
static thing_t before[THINGS]; static u8 was_talk[29], was_time, was_at, was_urgent, was_answer[2];
static void tell(void)
{
    int i; const thing_t *t;
    for (i = 0; i < THINGS; ++i) if ((t = before + i)->flags)
        printf("    %d: flags %02x pic %02x x %02x/%x y %02x/%x h %02x/%x mode %02x low %02x up %02x act %x ask %x %x %x wait %x base %x who %x bits %x speed %x\n", i, t->flags, t->pic, t->x, t->half_x, t->y, t->half_y, t->h, t->high, t->mode, t->low, t->up, t->act, t->ask, t->ask2, t->ask3, t->wait, t->base, t->who, t->bits, t->speed);
    printf("    stick %x typed %x time %x at %x urgent %x answer %x %x talk", key, code, was_time, was_at, was_urgent, was_answer[0], was_answer[1]); for (i = 0; i < 28; ++i) printf(" %02x", was_talk[i]); puts("");
}

int main(int c, char **v)
{
    FILE *f = fopen(v[1], "rb"); long n = atol(v[4]); int i, k, until = 0, phrase_at = 0; static u8 phrase[40]; static unsigned acts[32], ways_seen;
    fread(orig_mem, 1, 65536, f); fclose(f); memcpy(M, orig_mem, 65536);
    f = fopen(v[2], "rb"); fread(M, 1, 16384, f); fclose(f);
    seed = atol(v[3]) * 2654435761u | 1;
    for (i = 0; i < 65536; ++i) row[i] = rnd() >> 9 & 127;
    /* No title: straight to the game, with the hero where it leaves him. */
    Z.pc = 0xE562; 
    rules_start();
    original(0xEB47);
    title_begin();
    for (i = 0, title_ask = 1, k = 0x24; k; --k) { title_pass(); bubble_time = 1; title_ask = k >= 12; }
    /* the walk: as 0xEC55 does */
    Z.r[A] = 3; Z.pc = 0xEC55; Z.sp = 0x940A;
    original(0xE574);
    for (i = 0, title_ask = 3, k = 0x24; k; --k) { title_pass(); bubble_time = 1; title_ask = k >= 12; }
    hero.ask = title_ask;
    game_begin();
    wr16(0x9634, 0); M[0x94FE] = 0; memcpy(talk, M + 0xB9AD, 29);
    original(0xE59B);
    rules_room(); screen_clean();
    if (!atoi(v[3])) {                          /* seed 0: every room, as it is when it shows */
        for (i = 1; i < 256; ++i) {
            M[0x8154] = at[2].room = i; Z.pc = 0xE574; Z.sp = 0x940C;
            original(0xE59B);
            rules_room(); screen_clean();
            diff(); if (bad) { printf("room %x\n", i); return 1; }
            M[0xE6C9] = settled = 1;
        }
        puts("seed 0: same rooms");
        return 0;
    }
    for (pass = 0; pass < n; ++pass) {
        diff();
        if (bad || lost) { if (getenv("TELL")) tell(); break; }
        memcpy(before, things, sizeof things); memcpy(was_talk, talk, 29); was_time = bubble_time; was_at = bubble_at; was_urgent = urgent; was_answer[0] = answer; was_answer[1] = answer_to;
        if (pass >= until) { static const u8 ks[] = { 0, 1, 2, 4, 8, 8, 8, 16, 0, 17 }; until = pass + 1 + rnd() % 20; key = ks[rnd() % 10]; }
        stick = key;
        code = 0;
        if (hero.act == A_TYPE) {
            if (!phrase_at) {
                u8 *q = phrase + 1; int w = 1 + rnd() % 4;
                while (w-- && q < phrase + 25) { k = rnd() % 0x86; if (rnd() % 3 == 0) k = orig_mem[rnd() % 2 ? 0x7630 + 3 * (rnd() % 11) : 0x7651 + 6 * (rnd() % 6)];
                    const u8 *d = word_find(rnd() % 12 ? orig_mem + 0x7A0D : orig_mem + 0x7808, k % 0x86); if (d > orig_mem + 0x7D00) d = word_find(orig_mem + 0x7A0D, 3);
                    do { *q++ = *d++ & 127; } while (!(*d & 128) && q < phrase + 27); *q++ = 3; }
                if (rnd() % 3 == 0) q[-1] = 0x20;
                if (rnd() % 9 == 0) *q++ = 2;
                *q++ = 1; *q = 0; phrase_at = 1;
            }
            code = phrase[phrase_at]; if (code) ++phrase_at; else phrase_at = 0;
        } else phrase_at = 0;
        typed = code;
        if (rnd() % 60 == 0) M[0x821A] = hero.ask3 = 1 + rnd() % 12;
        if (rnd() % 250 == 0) { static const u8 e[] = { 0x80, 0x40, 0x20, 0x10 }; k = e[rnd() & 3]; if (rnd() % 2) { M[0x8154] = at[2].room; k |= 0; }
            hero.bits = M[0x821E] = (hero.bits & 15) | k; at[2].x = M[0x8155] = 4; at[2].y = M[0x8156] = rnd() % 3 ? 0xFF : 0; }
        if (rnd() % 150 == 0) { k = 1 + rnd() % 255; if (at[0].room != at[2].room && at[1].room != at[2].room) {   /* the next door leads to anywhere */
                static const u8 e[] = { 0x80, 0x40, 0x20, 0x10 }; extern uint8_t room_now(void);
                } }
        if (rnd() % 200 == 0) { k = 1 + rnd() % ITEMS; for (i = 0; i < 4; ++i) if (pockets[i] == k) k = 0; for (i = 1; i < 4; ++i) if (things[i].who == k) k = 0;
            if (k) { int r = (u8)(at[2].room + "\x01\xFF\x10\xF0"[rnd() & 3]), m = 0; for (i = 1; i <= ITEMS; ++i) m += items[i].room == r; if (m < 2) items[k].room = M[0x6A01 + 11 * (k - 1)] = r; } }
        if (rnd() % 300 == 0) for (i = 0; i < 2; ++i) if (!things[T_GIRL + i].pic && at[i].room != at[2].room) at[i].room = M[0x8114 + 32 * i] = at[2].room + (rnd() % 2 ? 1 : 16);
        if (rnd() % 400 == 0 && hero.act < A_DIE) hero.mode = M[0x8214] = 31;
        ++acts[hero.act & 31];
        /* Room 0 has no data. No door of the game goes there. */
        { u8 b = hero.bits, to = at[2].room; to += b & 0x80 ? 16 : b & 0x40 ? -16 : b & 0x20 ? 1 : b & 0x10 ? -1 : 0; if (!to) { hero.bits &= 15; M[0x821E] &= 15; } }
        original(0xE59B);
        if (crashed) break;
        k = (int)(long)rules_pass();
        if ((k == 2) != ended) { printf("the end: ours %d, the original's %d\n", k, ended); bad = 1; break; }
        if (ended) { printf("ended at pass %ld\n", pass); break; }
        if (k == 1) { rules_room(); screen_clean(); ++ways_seen; }
    }
    if (lost) printf("%s\n", lost);
    printf("seed %s: %s after %ld passes, room %x, rooms entered %u, score %u, acts", v[3], bad || lost ? "DIFFERENT" : "same", pass, here, ways_seen, score);
    for (i = 0; i < 32; ++i) if (acts[i]) printf(" %x:%u", i, acts[i]);
    puts("");
    return bad || lost;
}
