/* The state of the game. */
#include "state.h"

thing_t things[THINGS];
room_t room;
place_t at[3];
uint8_t girl_pic[2];
uint8_t sides[12];

item_t items[ITEMS + 1];
uint8_t pockets[4], pocket, gun;

uint8_t talk[TEXT + 2], bubble[TEXT];
uint8_t bubble_at, bubble_time, bubble_x, bubble_y, bubble_right, bubble_shift;

uint8_t stick, typed, type_end;
uint8_t panel, icon, ways;
uint16_t arrow;
int16_t arrow_speed;

uint8_t score, rooms_seen, score_digits[4], seen[32];
uint8_t held, inverse, dying_time, game_over;

uint8_t title_page, title_ask;
uint8_t helps;
