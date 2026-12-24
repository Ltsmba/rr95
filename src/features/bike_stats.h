#ifndef RR95_BIKE_STATS_H
#define RR95_BIKE_STATS_H

#include <stdbool.h>

enum { BIKE_SPEED, BIKE_HANDLING, BIKE_TOUGHNESS, BIKE_NITRO, BIKE_STATS };
enum { RR95_BIKE_STATS_WIDE = 199, RR95_BIKE_STATS_HIGH = 71 }; /* menu units */

/* Each value runs from 0 to 1, where 1 is the best bike in the game. A bike without nitro has 0 there. */
bool rr95_bike_stats(int type, float out[BIKE_STATS]);
/* The four labelled bars with their top left corner at x, y in the menu's 640x480 units. */
bool rr95_bike_stats_draw(void *dc, int type, int x, int y);

#endif