/* Replays the log of replay.lua with the rules compiled for this computer, and
 * compares the state at each call: replay MEMORY LOG. With no LOG it prints the list of
 * variables. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "rules/rules.h"

uint8_t orig_mem[65536];
static const struct { const char *name; void *at; int size; } vars[] = {
#define V(n) { #n, &n, sizeof n }
    V(things), V(room), V(at), V(girl_pic), V(sides), V(items), V(pockets), V(pocket), V(gun), V(talk), V(bubble), V(bubble_at),
    V(bubble_time), V(bubble_x), V(bubble_y), V(bubble_right), V(bubble_shift), V(stick), V(typed), V(type_end), V(panel), V(icon), V(ways),
    V(arrow), V(arrow_speed), V(score), V(rooms_seen), V(score_digits), V(seen), V(held), V(inverse), V(dying_time), V(game_over),
    V(title_page), V(title_ask), V(helps), V(chance_seed), V(answer), V(answer_to), V(urgent), V(turn_wait), V(settled), V(panel_off), V(stick_off)
};
#define N ((int)(sizeof vars / sizeof *vars))
static uint8_t dice_row[4096]; static int dice_n, dice_at;
uint8_t dice(void) { return dice_at < dice_n ? dice_row[dice_at++] : (printf("one dice too many\n"), exit(1), 0); }
void noise(uint8_t n) { (void)n; }
void understand(void) { understand_run(); }
void minds(void) { minds_run(); }

static uint8_t *poked[64]; static int pokes;
static int was_poked(const uint8_t *q) { int i; for (i = 0; i < pokes; ++i) if (poked[i & 63] == q) return 1; return 0; }

static int hex(const char *s) { int v; char t[3] = { s[0], s[1], 0 }; sscanf(t, "%x", &v); return v; }

int main(int c, char **v)
{
    static char line[1 << 16], name[32], next[32]; int i, k, bad = 0, calls = 0, passes = 0, rooms = 0; FILE *f;
    if (c < 3) { for (i = 0; i < N; ++i) printf("%s:%d ", vars[i].name, vars[i].size); return 0; }
    f = fopen(v[1], "rb"); if (!f || fread(orig_mem, 1, 65536, f) != 65536) return 2; fclose(f);
    f = fopen(v[2], "r"); if (!f) return 2;
    next[0] = 0;
    while (fgets(line, sizeof line, f)) {
        char *p; int o, b;
        if (!strncmp(line, "rate", 4)) continue;
        /* A change by the test: the state of the next call has it already. */
        if (sscanf(line, "poke %31s %d %d", name, &o, &b) == 3) {
            for (i = 0; i < N; ++i) if (!strcmp(vars[i].name, name)) poked[pokes++ & 63] = (uint8_t *)vars[i].at + o;
            continue;
        }
        p = strchr(line, ' ') + 1;
        if (next[0]) {          /* do the call before this one, with its dice */
            for (dice_n = dice_at = 0; *p != ' '; p += 2) dice_row[dice_n++] = hex(p);
            if (!strcmp(next, "rules_start")) rules_start();
            else if (!strcmp(next, "title_begin")) title_begin();
            else if (!strcmp(next, "title_pass")) title_pass();
            else if (!strcmp(next, "title_say")) title_say();
            else if (!strcmp(next, "title_score")) title_score();
            else if (!strcmp(next, "game_begin")) game_begin();
            else if (!strcmp(next, "rules_room")) { rules_room(); ++rooms; }
            else { rules_pass(); ++passes; }
            ++calls;
            if (dice_at != dice_n) { printf("%d dice, the Next took %d\n", dice_at, dice_n); bad = 1; }
        } else while (*p != ' ') ++p;
        ++p;
        for (i = 0; i < N; ++i)
            for (k = 0; k < vars[i].size; ++k, p += 2) {
                uint8_t *q = (uint8_t *)vars[i].at + k, theirs = hex(p);
                const char *n = vars[i].name;
                /* The main program writes these before a call. */
                int free = !strcmp(n, "stick") || !strcmp(n, "typed") || !strcmp(n, "type_end") || !strncmp(n, "title_", 6) || !strcmp(n, "helps") || !strcmp(n, "ways")
                    || (strncmp(line, "rules_", 6) && (!strcmp(n, "bubble_time") || !strcmp(n, "rooms_seen") || (!strcmp(n, "things") && k == 6 * 20 + 11)));
                if (*q != theirs && !free && next[0] && !was_poked(q)) { printf("  %s+%d is %x here, %x on the Next, after %s, call %d\n", n, k, *q, theirs, next, calls); bad = 1; }
                *q = theirs;
            }
        pokes = 0;
        if (bad) break;
        strncpy(name, line, 31); name[31] = 0; strcpy(next, strtok(name, " "));
    }
    printf("%s: %d calls, %d passes, %d rooms, score %d\n", bad ? "DIFFERENT" : "same", calls, passes, rooms, score);
    return bad;
}
