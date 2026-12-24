#ifndef RR95_BIKE_SHOP_H
#define RR95_BIKE_SHOP_H

#include <stdbool.h>
#include <stdint.h>

/* Text ids outside the game's own string table. */
enum { RR95_SHOP_TRADE = 0x474200, RR95_SHOP_CASH, RR95_SHOP_NOTE, RR95_SHOP_LEAVE, RR95_SHOP_RIDE, RR95_SHOP_PARK, RR95_SHOP_BLANK };

/* Olley's bike screen with two ways to buy: trading in the bike the player rides, or cash only. */
void rr95_bike_shop_startup(void);
void rr95_bike_shop_prepare(void);
char *rr95_bike_shop_text(uint32_t id, int heading);
/* The stat bars, drawn along with this help text; 0 for the showroom's price. */
void rr95_bike_shop_stats(uint32_t help_id);
/* The strip over the menu at Olley's. */
void rr95_bike_shop_status(char *out, int capacity);

#endif