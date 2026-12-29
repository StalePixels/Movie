/* The room and its passes. */
#include <stdint.h>
#include <arch/zxn.h>

#include "inside.h"
#include "game/show.h"

static const area_t whole = { 0, 256, 0, 192 };
static uint8_t was_inverse;

void *view_start(void)
{
    pics_make();
    movers_start();
    arrow_send();
    return 0;
}

static void all_show(void)
{
    show_none();
    empty_paint();
    movers_reset();
    room_paint(&whole);
    panel_reset();
    frame_wait();
    was_inverse = inverse;
    palette_invert();
    screen_show();
}

void *title_show(void)
{
    on_title = 1;
    all_show();
    return 0;
}

void *room_show(void)
{
    on_title = 0;
    all_show();
    return 0;
}

/* The pictures from the last pass to this one: one for each frame. */
void *pass_show(void)
{
    static uint8_t due;         /* on the clock: the end of the pass */
    uint8_t part, left;

    movers_pass();
    panel_pass();
    if (was_inverse != inverse) {
        was_inverse = inverse;
        show_all();
        frame_wait();
        palette_invert();
    }
    /* A pass starts when the last one ends. After a long stop it starts now. */
    due += PASS;
    if ((uint8_t)(due - clock) > PASS + WAITING * STEP)
        due = clock + PASS;
    do {
        while (queued == WAITING)
            ;
        left = due - clock - (queued + 1) * frame_parts;
        part = left > PASS ? PASS : PASS - left;
        movers_frame(part);
    } while (part < PASS);
    return 0;
}
