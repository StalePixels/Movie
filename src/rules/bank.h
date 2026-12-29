/* What bank rules does for the rest. */
#ifndef RULES_BANK_H
#define RULES_BANK_H

#include <stdint.h>

/* For sp_far16. */
void *rules_start(void);        /* once, when the program starts */
void *title_begin(void);        /* the yellow page and the man on it */
void *title_pass(void);
void *title_say(void);          /* title_page: what he says */
void *title_score(void);        /* the numbers of the last game */
void *game_begin(void);         /* a new game, in the first room */
void *rules_room(void);         /* builds the room `here` */
void *rules_pass(void);         /* 1 for a new room, 2 when the game ends */

/* Bank words. */
void *understand_run(void);
void *minds_run(void);

/* In main memory. */
extern uint8_t title_page;      /* 0 to 2 the pages, 3 the score, 4 to 10 the options */
extern uint8_t title_ask;       /* what the man does in the pass */
extern uint8_t helps;           /* the option IQ: he turns or slips round corners */

#endif
