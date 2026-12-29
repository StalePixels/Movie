/* Pictures of sprites that are ready before their time. The interrupt shows
 * one in each frame, so a frame with much work borrows time from the others. */
#ifndef SHOW_H
#define SHOW_H

#include <stdint.h>

#define QUEUE       3           /* pictures: one that shows and two that wait */
#define WAITING     2
#define SPRITES     128

/* In page PAGE_QUEUE, at 0x2000 when it is in MMU1: 4 bytes for each sprite. */
#define QUEUE_AT(n) ((uint8_t *)0x2000 + ((uint16_t)(n) << 9))

/* In the same page after them: work space for one mover, 48 x 48 pixels. Its
 * rows are 64 apart, and do not cross 256 bytes. */
#define CELL        ((uint8_t *)0x3000)

/* Parts of the room that change with a picture: from the hidden screen. */
#define PATCHES     12
typedef struct {
    uint8_t x, y, w, rows;      /* w: 0 for 256 */
} patch_t;

typedef struct {
    uint8_t sprites;
    uint8_t patches;
    patch_t patch[PATCHES];
} picture_t;

extern picture_t queue[QUEUE];
extern uint8_t queue_in;            /* the next one to fill */
extern volatile uint8_t queued;     /* ready, and not shown yet */
extern uint8_t frame_parts;         /* parts of the clock in a frame */

extern uint8_t slots_short;         /* patterns that found no place: a test reads it */

void show_next(void);               /* the interrupt */
void show_all(void);                /* waits until all are shown */
void show_none(void);               /* no sprites, at once */

#endif
