#ifndef RR95_WEAPON_SHOP_H
#define RR95_WEAPON_SHOP_H

#include <stdbool.h>
#include <stdint.h>

/* Lost & Found, the back room of Der Panzer Klub. Text ids outside the game's own string table; the first is also the
 * control that opens the shop, and the shop's own name for its picture before anything has the focus. */
enum { RR95_LOST_LABEL = 0x474400, RR95_LOST_HELP, RR95_LOST_CLUB, RR95_LOST_CHAIN, RR95_LOST_IRON, RR95_LOST_LEAVE, RR95_LOST_LEAVE_HELP,
       RR95_LOST_CLUB_HELP, RR95_LOST_CHAIN_HELP, RR95_LOST_IRON_HELP, RR95_LOST_SOLD, RR95_LOST_HOLDING, RR95_LOST_CARRIED, RR95_LOST_SHORT, RR95_LOST_END };

bool rr95_weapon_shop_startup(void);
void rr95_weapon_shop_prepare(void);
char *rr95_weapon_shop_text(uint32_t id, int heading);
/* The name of the picture with the light on the entry with the focus and what is locked, "Lost/<light><locked>", or NULL for
 * another screen's entry. */
char *rr95_weapon_shop_scene(int control_id);
/* Draws the picture with this name, or returns false for a name that is not the shop's. */
bool rr95_weapon_shop_draw(const char *name, uint32_t *frame);
const char *rr95_weapon_shop_carrying(void);

#endif
