/* The state of the game, in main memory: the rules change it, the drawing and
 * the tests read it. docs/map.md explains each thing. */
#ifndef STATE_H
#define STATE_H

#include <stdint.h>

/* The original's memory. The 16K from 0x4000 are at their own addresses while
 * the rules run. far_byte reads the rest. A test on another computer gives
 * orig_mem. */
#ifdef HOST
extern uint8_t orig_mem[];
#define ORIG(a)     (orig_mem + (a))
#define far_byte(a) (orig_mem[a])
#else
#define ORIG(a)     ((const uint8_t *)(a))
uint8_t far_byte(uint16_t a);
#endif

/* --- things ----------------------------------------------------------------*/

/* flags */
#define F_CHANGED   0x01
#define F_MIRROR    0x02
#define F_LONG      0x08    /* it can act */
#define F_LOOSE     0x10    /* it falls, and can be pushed */
#define F_PLUS      0x20    /* it looks to where x or y grows */
#define F_ALONG_X   0x40    /* it looks along x, not y */
#define F_WAY       (F_PLUS | F_ALONG_X)

/* mode, for people */
#define M_CLOSE     0x20
#define M_GO        0x40
#define M_BLOCKED   0x80

/* bits */
#define B_FOOT      0x01    /* which foot goes first */
#define B_LEAVES    0x02    /* the walls do not stop it at a door */
#define B_TURNED    0x04
#define B_EDGE      0x08    /* it is at a wall */

typedef struct {
    uint8_t flags;          /* 0: there is nothing here */
    uint8_t pic;
    uint8_t x, half_x, y, half_y;
    uint8_t h, high;        /* its foot, and its height */
    uint8_t mode;           /* people. For bodies: how often they were hit */
    uint8_t low, up;        /* people: the next step of the animation. Things
                             * that fly: the fraction of h, and the speed up */
    uint8_t act;            /* what it does: A_* */
    uint8_t ask, ask2, ask3;    /* what it does next */
    uint8_t wait;
    uint8_t base;           /* people: added to the pictures of a man. Things
                             * that fly: how much the speed changes in a pass */
    uint8_t who;            /* the character, or the number of an item */
    uint8_t bits;
    uint8_t speed;          /* pixels in a pass */
} thing_t;

/* In the order of the original's lists. */
#define T_LOOSE     0       /* what flies: a bullet or something thrown */
#define T_ITEM      1       /* three items that lie in the room */
#define T_GIRL      4       /* the two girls */
#define T_HERO      6
#define T_ROOM      7
#define THINGS      40
#define hero        things[T_HERO]

extern thing_t things[THINGS];

/* acts and what a character can ask for */
#define A_WALK      0x01
#define A_LEFT      0x02
#define A_RIGHT     0x03
#define A_TYPE      0x04
#define A_SAY       0x05
#define A_POCKET    0x07
#define A_DROP      0x08
#define A_TAKE      0x09
#define A_THROW     0x0A
#define A_PUNCH     0x0B
#define A_SHOOT     0x0C
#define A_DIE       0x11
#define A_HOLD      0x15
#define A_ABORT     0x16

/* --- the room --------------------------------------------------------------*/

typedef struct {
    uint8_t colour;         /* the Spectrum's, 1 to 7 */
    uint8_t open;           /* walls that show, and which sides have doors */
    uint8_t paper;          /* the picture of the wall */
    uint8_t set;            /* the number of the set of doors */
    uint8_t left, up;       /* where the corner is on the screen */
    uint8_t far_x, far_y;
} room_t;

extern room_t room;

/* Where someone is: the room, and the way in: a place at the door. */
typedef struct {
    uint8_t room, x, y;
} place_t;
extern place_t at[3];       /* the two girls, then the hero */
#define here (at[2].room)
extern uint8_t girl_pic[2]; /* what she was before she left the room */

/* The four parts of the doors, 3 bytes for each side. */
extern uint8_t sides[12];

/* --- items -----------------------------------------------------------------*/

#define ITEMS       23
typedef struct {
    uint8_t pic, room, x, y, h;
    uint8_t shots;
} item_t;
extern item_t items[ITEMS + 1];     /* 1 to 23 */
extern uint8_t pockets[4];
extern uint8_t pocket;              /* the one in use */
extern uint8_t gun;                 /* the item that is the gun, or 0 */

/* --- talk ------------------------------------------------------------------*/

#define TEXT        27
#define T_END       0xFF
#define T_SPACE     3
extern uint8_t talk[TEXT + 2];      /* what is said */
extern uint8_t bubble[TEXT];        /* what the balloon shows of it */
extern uint8_t bubble_at;           /* the next character */
extern uint8_t bubble_time;         /* passes that it stays */
#define bubble_shows    (bubble_time > 1 && bubble_time < 0x15)
extern uint8_t bubble_x, bubble_y;  /* of its left lower corner. y grows upwards */
extern uint8_t bubble_right;        /* the tail is that of a speaker at the left */
extern uint8_t bubble_shift;        /* added to the places in the balloon */

/* --- the panel -------------------------------------------------------------*/

extern uint8_t stick;               /* what the player holds: S_* */
extern uint8_t typed;               /* a key for the balloon: 0 none, 1 enter, 2 delete */
extern uint8_t type_end;            /* the button that ends the typing is down */
#define S_RIGHT     0x01
#define S_LEFT      0x02
#define S_DOWN      0x04
#define S_UP        0x08
#define S_FIRE      0x10
#define P_WALKS     0x20            /* the stick moves the hero */
#define P_WAYS      0x40            /* the stick gives the way, it does not turn */
#define P_HELD      0x80
extern uint8_t panel, icon;
extern uint8_t ways;                /* the option: P_WAYS in a new game */
extern uint16_t arrow;              /* where the arrow is, in 1/256 pixel */
extern int16_t arrow_speed;

/* --- the story -------------------------------------------------------------*/

extern uint8_t score, rooms_seen;
extern uint8_t score_digits[4];     /* characters: percent of the score and of the rooms */
extern uint8_t seen[32];            /* a bit for each room */
extern uint8_t held;                /* the game stands still */
extern uint8_t inverse;             /* the colours change: bits of the attribute */
extern uint8_t dying_time;          /* passes until who dies is gone */
extern uint8_t game_over;

/* The machine gives these. */
uint8_t dice(void);                 /* a byte that nobody can foresee */
void noise(uint8_t n);
#define N_STEP      1
#define N_ICON      2
#define N_KEY       3
#define N_BOUNCE    4
#define N_FALL      5

/* Where a thing is on the screen: x of its left side, y of its foot from the
 * bottom of the screen up. */
void project(const thing_t *t, uint8_t *x, uint8_t *y);

#endif
