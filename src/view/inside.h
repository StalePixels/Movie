/* What the files of bank view share. */
#ifndef INSIDE_H
#define INSIDE_H

#include <stdint.h>
#include <arch/zxn.h>
#include "game/state.h"
#include "game/machine.h"
#include "game/pages.h"
#include "disk/pics.h"
#include "spooge.h"
#include "view.h"

#define CLEAR       227         /* no pixel */
#define FLOOR_Y     168         /* the panel starts here */

/* Colours that are in front of the sprites: colours.c copies them. */
#define C_FRONT     232
#define FRONT_N     8
#define C_YELLOW    144
#define C_TITLE     224         /* the background of the title page */

/* A part of the screen in pixels. x1 and y1 are the first ones after it. */
typedef struct {
    int16_t x0, x1;
    uint8_t y0, y1;
} area_t;

/* --- build.c: the pictures -------------------------------------------------*/

typedef struct {
    uint8_t page, w, h;
    const uint8_t *at;          /* at 0x0000, with the page in MMU0 */
} where_t;

#define PANEL_PICS  4
extern where_t pics[256 + PANEL_PICS];  /* by the original's number */
#define P_ICONS     256
#define P_BALLOON   257
#define P_TAIL      258
#define P_FONT      259

void pics_make(void);

/* --- blit.c ----------------------------------------------------------------*/

/* A picture for blit_run, cut at clip. */
typedef struct {
    uint16_t pic;
    int16_t x, y;               /* the left upper corner */
    uint8_t top, rows;
    uint8_t mirror;
    uint8_t add;                /* to each index */
} blit_t;
extern area_t clip;
extern blit_t blit;

void blit_run(void);
/* An address in the hidden screen, with its page in MMU1. */
uint8_t *back_at(uint8_t x, uint8_t y);
void room_copy(void);           /* clip, from the empty room to the hidden screen */
void room_keep(void);           /* the hidden screen becomes the empty room */
void screen_show(void);
void screen_fill(uint8_t c);

/* --- paint.c ---------------------------------------------------------------*/

void empty_paint(void);         /* walls and floor, to PAGE_ROOM */
void order_make(void);
void room_paint(const area_t *a);
uint8_t is_behind(const thing_t *a, const thing_t *b);  /* a is drawn before b */
extern uint8_t *const order, order_n;  /* the painted things, from the back */
extern uint8_t on_title;

/* --- movers.c --------------------------------------------------------------*/

void movers_start(void);
void movers_reset(void);
void movers_pass(void);
void movers_patch(const area_t *a);
void movers_frame(uint8_t part);
uint8_t is_mover(uint8_t n);

/* --- panel.c ---------------------------------------------------------------*/

void panel_put(void);           /* icons, pockets and balloon, inside clip */
void panel_reset(void);
void panel_pass(void);          /* asks for what changed */
uint8_t *arrow_sprite(uint8_t *a, uint8_t part);
void arrow_send(void);

/* --- colours.c -------------------------------------------------------------*/

void palette_common(void);
void palette_room(void);
void palette_invert(void);      /* `inverse` changed */

#endif
