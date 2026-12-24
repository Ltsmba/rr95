#ifndef RR95_OWNED_BIKES_H
#define RR95_OWNED_BIKES_H

#include <stdbool.h>
#include <stdint.h>

enum { RR95_BAYS = 5, RR95_BIKE_TYPES = 15, RR95_NO_BIKE = 0xff, RR95_OWNED_BYTES = 16 };

/* The bikes in the garage. The player rides the one in the active bay; the game's own player record holds it too,
 * so races, repairs and trade-ins all follow it. */
typedef struct { uint8_t bike[RR95_BAYS], active; } RROwnedBikes;

typedef enum { RR95_DEAL_SOLD, RR95_DEAL_OWNED, RR95_DEAL_SHORT, RR95_DEAL_FULL } RRDeal;

RROwnedBikes rr95_owned_one(uint8_t type);
/* The bay with this type of bike, or with RR95_NO_BIKE the first empty bay; -1 for none. */
int rr95_owned_find(const RROwnedBikes *owned, uint8_t type);
/* With a trade the new bike takes the active bay and half the old one's price counts as cash. Without one it goes
 * into the first empty bay and the player keeps riding the old one. Nothing changes unless it is sold. */
RRDeal rr95_owned_deal(RROwnedBikes *owned, uint8_t type, bool trade, const uint32_t prices[RR95_BIKE_TYPES], uint32_t *cash);
/* A bill the cash does not cover: sells the cheapest spare bikes, one by one, for half their price until it is paid.
 * Never the one being ridden. Returns how many were sold, with their types, or 0 with nothing changed if all of them
 * together are not enough. */
int rr95_owned_sell(RROwnedBikes *owned, uint32_t bill, const uint32_t prices[RR95_BIKE_TYPES], uint32_t *cash, uint8_t sold[RR95_BAYS]);
/* The weapon is the two bytes from owned_weapon.h. */
void rr95_owned_pack(const RROwnedBikes *owned, const uint8_t weapon[2], uint32_t image_checksum, uint8_t out[RR95_OWNED_BYTES]);
bool rr95_owned_unpack(const uint8_t *bytes, uint32_t size, uint32_t image_checksum, uint8_t riding, RROwnedBikes *out, uint8_t weapon[2]);

/* The current career. */
const RROwnedBikes *rr95_owned_bikes(void);
bool rr95_owned_ride(int bay);
RRDeal rr95_owned_buy(uint8_t type, bool trade, const uint32_t prices[RR95_BIKE_TYPES]);
int rr95_owned_cover(uint32_t bill, const uint32_t prices[RR95_BIKE_TYPES], uint8_t sold[RR95_BAYS]);

#endif