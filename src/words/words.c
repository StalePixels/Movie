/* What the player's words mean. It is in a bank of its own: rules.h has
 * understand(), which goes there. */
#include <string.h>
#include "rules/rules.h"

#define WORDS       0x7A0D
#define NAMES       0x7808      /* rows of keys that a player hits for fun */
#define WORDS_MAX   27

/* WORKAROUND(z88dk bank-array-integer-range): z80asm warns "integer range" for an
 * index into an array of a 16K bank, so each has a pointer to it. The plain form has none. */
static uint8_t from_body[WORDS_MAX], size_body[WORDS_MAX];      /* of the words in talk[] */
static uint8_t *const from = from_body, *const size = size_body;
static uint8_t count;
static uint8_t last_from, last_size;    /* the last word that was compared */
static const uint8_t *words;

/* Is one of the words from `first` on in the list? The list has n entries, `gap`
 * bytes apart. Returns what is after its number there, or 0. */
static const uint8_t *match(const uint8_t *list, uint8_t n, uint8_t gap, uint8_t first, uint8_t words_n)
{
    uint8_t w, k, i;
    const uint8_t *p, *d;

    for (w = first; words_n; --words_n, ++w)
        for (p = list, k = n; k; --k, p += gap) {
            d = word_find(words, *p);
            last_from = from[w];
            last_size = size[w];
            for (i = 0; ; ) {
                if ((d[i] ^ talk[from[w] + i]) & 0x7F)
                    break;
                ++i;
                if (d[i] & 0x80) {
                    if (i == size[w])
                        return p + 1;
                    break;
                }
                if (i == size[w])
                    break;
            }
        }
    return 0;
}

static uint8_t match_far(uint16_t list, uint8_t n, uint8_t first, uint8_t words_n)
{
    static uint8_t copy[8];
    uint8_t i;
    const uint8_t *p;

    for (i = 0; i != n; ++i)
        copy[i] = far_byte(list + i);
    p = match(copy, n, 1, first, words_n);
    return p ? (uint8_t)(p - copy) : 0;
}

static void says(uint8_t n, uint8_t to)
{
    answer = n;
    answer_to = to;
}

/* A question back: a start from the original, then the player's own word. */
static void ask_back(uint16_t start, uint8_t n, uint8_t room_for)
{
    static uint8_t word_body[TEXT];     /* WORKAROUND(z88dk bank-array-integer-range): as above */
    static uint8_t *const word = word_body;
    uint8_t i, len = last_size;

    memcpy(word, talk + last_from, len);
    for (i = 0; i != n; ++i)
        talk[i] = far_byte(start + i);
    for (i = 0; i != len && n < TEXT; ++i)
        talk[n++] = word[i];
    talk[n] = len < room_for ? 0x20 : T_END;
    talk[n + 1] = T_END;
    says(0, 0xFF);
}

/* One word alone: 1 when it is a row of keys, and it has its answer. */
static uint8_t is_keys(void)
{
    static const uint8_t all[7] = { 0, 1, 2, 3, 4, 5, 6 };
    const uint8_t *p;

    if (count != 1)
        return 0;
    words = ORIG(NAMES);
    p = match(all, 7, 1, 0, 1);
    words = ORIG(WORDS);
    if (!p || last_size >= 7)
        return 0;
    ask_back(0xC5F8, 21, 6);
    return 1;
}

/* The player's three words in another order, if the second one allows it. */
static void turn_round(uint8_t three)
{
    static uint8_t copy_body[TEXT + 3];     /* WORKAROUND(z88dk bank-array-integer-range): as above */
    static uint8_t *const copy = copy_body;
    uint8_t n = 0, k;

    if (three == 3 && match_far(0x76B6, 2, 1, 1)) {
        for (k = 3; k--; ) {
            memcpy(copy + n, talk + from[k], size[k]);
            n += size[k];
            if (k)
                copy[n++] = T_SPACE;
        }
        memset(talk, T_SPACE, TEXT);
        memcpy(talk, copy, n);
        if (n < 0x1A)
            talk[n++] = dice() & 1 ? 0x20 : 0x1E;
        else
            ++n;
        talk[n] = T_END;
    }
    says(0, 0xFF);
}

static void answer_small(uint8_t n)
{
    if (n < 9)
        says(n + 0x13, 3);
}

static void answer_big(uint8_t n)
{
    if (n >= 14)
        says(0x23, 5);
    else
        says((n & 7) + 0x23, 6);
}

static void answer_new(uint8_t three)
{
    uint8_t n = chance();

    if (n >= 14)
        answer_small(n);
    else if (n == 13)
        answer_big(n);
    else if (n >= 11)
        turn_round(three);
    else
        says((n & 7) + 0x26, 6);
}

/* `what is X` for a word that the game does not know. */
static void ask_word(void)
{
    static uint8_t all[100];
    uint8_t n, k;

    if (count < 3 || count > 4)
        return;
    for (n = 0; n != 100; ++n)
        all[n] = n;
    n = count - 2;
    for (k = 2; n; --n, ++k)
        if (!match(all, 100, 1, k, 1)) {
            ask_back(0x77DB, 9, 9);
            return;
        }
    /* A fault of the original: it looks at the length of the last word in place
     * of the number of words. */
    answer_new(size[count - 1]);
}

static void answer_half(void)
{
    uint8_t n = chance();

    if (n >= 14)
        turn_round(count);
    else if (n >= 10)
        ask_word();
    else if (n >= 5)
        answer_small(n);
    else
        says(n + 0x17, 6);
}

/* The original's lists have the address of the code for each answer. */
static void answer_by(const uint8_t *p)
{
    uint8_t n = chance();

    switch (p[0]) {
    case 0xD2:
        if (n >= 10)
            says(0x30, 5);
        else if (n >= 7)
            answer_big(n);
        else
            says(0x31, 5);
        break;
    case 0xF8:
        ask_word();
        break;
    case 0xE1:
        if (n >= 13)
            turn_round(count);
        else
            says((n & 3) + 0x2C, 6);
        break;
    case 0xB4:
        if (n >= 14)
            turn_round(count);
        else if (n >= 10)
            ask_word();
        else if (n >= 5)
            answer_small(n);
        else
            says(n + 0x17, 6);
        break;
    case 0xEC:
        answer_big(n);
        break;
    case 0xA7:
        answer_small(n);
        break;
    case 0xC5:
        n = chance();
        if (n < 12)
            says((n & 7) + 0x1B, 6);
        break;
    }
}

/* Words with an answer of their own, and pairs of words. */
static void answer_words(void)
{
    const uint8_t *p = match(ORIG(0x7630), 8, 3, 0, count), *q;

    if (p) {
        answer_by(p);
        return;
    }
    p = match(ORIG(0x7651), 6, 6, 0, count);
    if (!p) {
        if (!is_keys())
            answer_new(count);
        return;
    }
    q = ORIG(p[1] | (uint16_t)p[2] << 8);
    p = match(q, p[0], 3, 0, count);
    answer_by(p ? p : q + 1);
}

/* The word for the armour: it falls on who stands before it. */
static uint8_t secret(uint8_t word)
{
    thing_t *t;

    if (!match(&word, 1, 1, 0, count))
        return 0;
    for (t = &things[T_ROOM]; t != things + THINGS && t->flags; ++t)
        if (t->flags & F_LONG && t->pic == 0xA9) {
            t->ask = 0x13;
            t->speed = 1;
            return 1;
        }
    return 0;
}

void *understand_run(void)
{
    static const uint8_t cheat = 0x72;
    uint8_t n, i, last = talk[TEXT - 1], c, open = 0;
    const uint8_t *p;

    says(0, 0);
    words = ORIG(WORDS);
    count = 0;
    for (n = 0; n != TEXT; ++n) {
        c = talk[n];
        if (c == 0x1E || c == 0x1F || c == 0x20 || c == 0x21)
            talk[n] = T_SPACE;
    }
    for (n = 0; n != TEXT + 1 && !(talk[n] & 0x80); ++n)
        if (talk[n] == T_SPACE) {
            open = 0;
        } else if (open) {
            ++size[count - 1];
        } else {
            open = 1;
            from[count] = n;
            size[count++] = 1;
        }
    if (!count)
        return 0;
    for (n = 0; n != count; ++n)
        if (size[n] > 9)
            goto nonsense;
    if (here == 0x79) {
        if (match(&cheat, 1, 1, 0, count))
            hero.speed ^= 6;
        return 0;
    }
    p = ORIG(0x77E4);
    for (i = 0; i != 5; ++i)
        if (p[i] == here) {
            if (!secret(p[i + 5]) && i < 2)
                says(0xFF, 0xFF);
            return 0;
        }
    p = ORIG(0x73B0);
    for (i = 0; i != 3; ++i)
        if (p[i] == here) {
            says(p[i + 3], 6);
            return 0;
        }
    for (n = 0; n != TEXT && !(talk[n] & 0x80); ++n)
        if (talk[n] == talk[n + 1] && talk[n] == talk[n + 2])
            goto nonsense;
    if (last != 0x20 && !match_far(0x76A8, 4, 0, 1)) {
        answer_words();
        return 0;
    }
    p = match(ORIG(0x763C), 7, 3, 0, count);
    if (p) {
        answer_by(p);
        return 0;
    }
    n = chance();
    if (n >= 13)
        answer_half();
    else if (n >= 11)
        answer_new(count);
    else if (n >= 8)
        ;
    else if (n >= 4)
        answer_words();
    else if (n >= 2)
        answer_big(n);
    else
        answer_small(n);
    return 0;

nonsense:
    if (is_keys())
        return 0;
    if (chance() >= 15)
        answer_new(count);
    else
        says(chance() + 1, 6);
    return 0;
}
