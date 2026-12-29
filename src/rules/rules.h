/* What the files of bank rules share. */
#ifndef RULES_H
#define RULES_H

#include "game/state.h"

/* --- in main memory: src/game/common.c --- */
uint8_t chance(void);               /* 0 to 15, in the original's order */
extern uint8_t chance_seed;
/* The place of v in a list of the original, from 1, or 0. */
uint8_t far_find(uint8_t v, uint16_t list, uint8_t n);
#define L_ALIVE     0xE071      /* 9 things that act by themselves. The first 5 kill */
const uint8_t *word_find(const uint8_t *p, uint8_t n);
void understand(void);              /* what talk[] means: sets the answer */

/* --- move.c --- */
extern thing_t *hit;                /* the person that the last move met, or 0 */
extern thing_t *moved;              /* what the last move moved: it, or what it pushes */
uint8_t move(thing_t *t);           /* one step the way it looks: 0 when it cannot */
uint8_t arrive(thing_t *t);         /* walls and doors after a move: 0 when they stop it */
uint8_t fly(thing_t *t);            /* a step with no sliding. Hurts who it meets */
thing_t *meets(thing_t *t, thing_t *from);  /* the next one at the same place, or 0 */
uint8_t distance(uint8_t a, uint8_t b);

/* --- room.c --- */
void places_new(void);
void items_leave(void);
void items_new(void);
void rules_leave(uint8_t old);
extern uint8_t settled;
uint8_t go_out(uint8_t who);        /* 0 to 2, as in at[]: 1 when it left */
void girls_follow(void);

/* --- acts.c --- */
void act_all(uint8_t settle);
void hurt(thing_t *t, uint8_t way);
void vanish(thing_t *t);
extern uint8_t turn_wait;

/* --- mind.c --- */
void minds(void);
void say(thing_t *t, uint8_t n);    /* a phrase of the original */

/* --- talk.c --- */
void balloon_time(void);
void type_run(thing_t *t);
void say_run(thing_t *t);
void say_first(thing_t *t);
extern uint8_t answer, answer_to;   /* what the player said means */

/* --- story.c --- */
void story(void);
extern uint8_t urgent;              /* a phrase that a girl or a story wants, or 0 */
void score_text(void);
void story_new(void);


/* --- panel.c --- */
void panel_run(void);
extern uint8_t panel_off;           /* the end of the game: no more commands */
extern uint8_t stick_off;           /* the player types */

/* --- pass.c --- */
void screen_things(void);           /* what the original does when it draws */

#include "bank.h"

#endif
