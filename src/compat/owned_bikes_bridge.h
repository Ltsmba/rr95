#ifndef RR95_OWNED_BIKES_BRIDGE_H
#define RR95_OWNED_BIKES_BRIDGE_H

#include <stdint.h>

/* The career starts over with the one bike now in the player record. */
void rr95_owned_bikes_reset(void);

/* A repair bill or a fine the player's cash does not cover: sells spare bikes to pay it and sets up the result message
 * to list them. Returns 0, with nothing sold, if that is not possible and the career is over. */
int rr95_bike_bill_pay(uint32_t bill, int busted);

/* Writes or reads the bikes and the weapon just behind the 160-byte save image. The file must stand at the image's end;
 * image_checksum is that image's own. Saving returns 0 on a write error. A save without them has one bike. */
int rr95_owned_bikes_save(void *file, uint32_t image_checksum);
void rr95_owned_bikes_load(void *file, uint32_t image_checksum);

#endif