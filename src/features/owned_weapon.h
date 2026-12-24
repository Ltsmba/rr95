#ifndef RR95_OWNED_WEAPON_H
#define RR95_OWNED_WEAPON_H

#include <stdbool.h>
#include <stdint.h>

/* The game's own numbers, and the tire iron, which the game does not know: there it is a kick. */
enum { RR95_BARE_HANDS, RR95_CLUB, RR95_CHAIN, RR95_IRON, RR95_WEAPONS };
enum { RR95_CLUB_PRICE = 200, RR95_CHAIN_PRICE = 300, RR95_IRON_PRICE = 500 };

typedef enum { RR95_WEAPON_SOLD, RR95_WEAPON_CARRIED, RR95_WEAPON_SHORT, RR95_WEAPON_SWAPPED, RR95_WEAPON_LOCKED } RRWeaponDeal;

/* What the player carries in this career. A new career starts with what the game gives the rider. */
int rr95_owned_weapon(void);
/* What the rider has after a race. */
void rr95_owned_weapon_set(int weapon);
uint32_t rr95_weapon_price(int weapon);
/* The seller sells it from this level on, 1 to 5. Until then it is locked, unless the player has it already. */
int rr95_weapon_level(int weapon);
bool rr95_weapon_locked(int weapon);
/* "club", "chain", "tire iron". */
const char *rr95_weapon_word(int weapon);
/* The seller holds this one for the player. It is safe there from rivals, wrecks and arrests. */
bool rr95_weapon_held(int weapon);
/* The player carries one weapon. Takes the one the seller holds, or buys it; he then holds the one that was in hand, bought,
 * stolen or the rider's own. Nothing changes if the cash is short or
 * the weapon is locked. */
RRWeaponDeal rr95_weapon_take(int weapon);

/* Two bytes in the save: what is in hand, 0 in a save from before the weapons were kept, and what the seller holds. */
void rr95_owned_weapon_store(uint8_t out[2]);
void rr95_owned_weapon_restore(const uint8_t in[2]);

/* What the game gives the current rider at the start of a race. In weapon_race.c. */
int rr95_weapon_to_start_with(void);

#endif
