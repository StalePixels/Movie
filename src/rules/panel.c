/* The icons and the arrow under them. */
#include "rules.h"

#define DOES        0x8821      /* what each icon asks for */
#define PLACES      0x882B      /* where the arrow stands for each */
#define ICONS       10
#define I_WALK      4

uint8_t panel_off, stick_off;

/* The arrow goes to its icon like a weight on a spring. */
static void arrow_run(void)
{
    uint8_t to = far_byte(PLACES + icon), high;
    int16_t pull = (int16_t)(arrow - ((uint16_t)to << 8)) >> 1, v;

    pull += arrow_speed;
    v = arrow_speed - (pull >> 4) - (pull >> 3 & 1);
    high = (uint16_t)v >> 8;
    if (high < 0x80 && high >= 8)
        v = 0x700 | (v & 0xFF);
    else if (high >= 0x80 && high < 0xF8)
        v = (int16_t)(0xF800 | (v & 0xFF));
    if ((uint8_t)((arrow >> 8) - to + 1) < 3 && v >= -0x80 && v <= 0x80) {
        v = 0;
        arrow = (uint16_t)to << 8;
    }
    arrow_speed = v;
    arrow += v;
}

void panel_run(void)
{
    uint8_t c, a = 0, way, d;

    if (panel_off)
        return;
    c = stick_off ? 0 : stick;
    if (!c) {
        panel &= ~P_HELD;
        goto ask;
    }
    if (panel & P_HELD)
        goto ask;
    if (c & S_FIRE) {
        if (panel & S_FIRE)
            goto ask;
        noise(N_ICON);
        if (icon == I_WALK) {
            panel ^= P_WALKS;
        } else {
            d = far_byte(DOES + icon);
            if (!(d & 0x80))
                a = d & 0x1F;
        }
        goto ask;
    }
    if (panel & P_WALKS) {
        if (!(panel & P_WAYS)) {
            a = c & S_UP ? A_WALK : c & S_RIGHT ? A_RIGHT : c & S_LEFT ? A_LEFT : 0;
            goto ask;
        }
        d = c & S_RIGHT ? 3 : c & S_LEFT ? 2 : c & S_DOWN ? 0 : 1;
        way = hero.flags >> 5 & 3;
        if (way == d)
            a = A_WALK;
        else if (((d >> 1) ^ d ^ way) & 2)
            a = (d >> 1) ^ d ^ way;
        else
            a = (dice() & 1) | 2;
        goto ask;
    }
    if (!(c & (S_RIGHT | S_LEFT))) {
        if (c & S_DOWN) {
            icon = I_WALK;
            panel |= P_WALKS | P_HELD;
        }
        goto ask;
    }
    panel |= P_HELD;
    if (c & S_RIGHT)
        icon = icon == ICONS - 1 ? 0 : icon + 1;
    else
        icon = icon ? icon - 1 : ICONS - 1;
ask:
    if (panel & P_WALKS || !hero.ask3)
        hero.ask3 = a;
    panel = (panel & 0xE0) | (c & 0x1F);
    arrow_run();
}
