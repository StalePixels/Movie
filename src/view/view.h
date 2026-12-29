/* What bank view does for the rest: sp_far16(f, SP_BANK16(BANK_VIEW)). */
#ifndef VIEW_H
#define VIEW_H

void *colours_start(void);      /* reads the palettes, while the card still can */
void *view_start(void);         /* puts the pictures together */
void *title_show(void);         /* the yellow page, with the hero on it */
void *room_show(void);          /* a new room */
void *pass_show(void);          /* from the last pass to this one */

#endif
