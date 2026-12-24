#ifndef RR95_WEAPON_SHOP_PICTURE_H
#define RR95_WEAPON_SHOP_PICTURE_H

#include <stdbool.h>
#include <stdint.h>

/* Loads our own part of the Lost & Found picture. */
bool rr95_weapon_shop_picture_startup(void);
/* Draws the shop at 640x480 with the light on this weapon: 0 none, 1 club, 2 chain, 3 tire iron. A weapon with its bit
 * (1 << number) in `locked` is behind bars. */
bool rr95_weapon_shop_picture(int lit, unsigned locked, uint32_t *frame);

#endif
