/* The weapon the player carries from race to race, and the ones the seller at Lost & Found holds. */
#include "owned_weapon.h"
#include "../compat/owned_weapon_bridge.h"

#include <windows.h>
#include <string.h>

#include "MENU.H"

extern BYTE g_abLocalPlayer[32], g_bUnsavedChanges;

/* In `held` each weapon has the bit of its number. */
enum { HOLDABLE = 1 << RR95_CLUB | 1 << RR95_CHAIN | 1 << RR95_IRON };

static int carried;
static unsigned held;
static bool known;

void rr95_owned_weapon_reset(void) { known = false; }

int rr95_owned_weapon(void)
{
    if (!known) {
        known = true;
        held = 0;
        rr95_owned_weapon_set(rr95_weapon_to_start_with());
    }
    return carried;
}

/* The cheats can put other things in the rider's hand; those are not kept. */
void rr95_owned_weapon_set(int weapon)
{
    rr95_owned_weapon();
    carried = weapon > RR95_BARE_HANDS && weapon < RR95_WEAPONS ? weapon : RR95_BARE_HANDS;
}

uint32_t rr95_weapon_price(int weapon)
{
    static const uint32_t price[RR95_WEAPONS] = {[RR95_CLUB] = RR95_CLUB_PRICE, [RR95_CHAIN] = RR95_CHAIN_PRICE, [RR95_IRON] = RR95_IRON_PRICE};
    return weapon > RR95_BARE_HANDS && weapon < RR95_WEAPONS ? price[weapon] : 0;
}

int rr95_weapon_level(int weapon)
{
    return weapon == RR95_CHAIN ? 2 : weapon == RR95_IRON ? 3 : 1;
}

bool rr95_weapon_locked(int weapon)
{
    return g_abLocalPlayer[PLAYER_LEVEL] + 1 < rr95_weapon_level(weapon) && rr95_owned_weapon() != weapon && !rr95_weapon_held(weapon);
}

const char *rr95_weapon_word(int weapon)
{
    static const char *const word[RR95_WEAPONS] = {[RR95_BARE_HANDS] = "nothing", [RR95_CLUB] = "club", [RR95_CHAIN] = "chain", [RR95_IRON] = "tire iron"};
    return word[weapon > RR95_BARE_HANDS && weapon < RR95_WEAPONS ? weapon : RR95_BARE_HANDS];
}

bool rr95_weapon_held(int weapon)
{
    rr95_owned_weapon();
    return weapon > RR95_BARE_HANDS && weapon < RR95_WEAPONS && (held >> weapon & 1);
}

RRWeaponDeal rr95_weapon_take(int weapon)
{
    uint32_t cash, price = rr95_weapon_price(weapon);
    bool here = rr95_weapon_held(weapon);
    if (!price || rr95_owned_weapon() == weapon) return RR95_WEAPON_CARRIED;
    if (rr95_weapon_locked(weapon)) return RR95_WEAPON_LOCKED;
    memcpy(&cash, g_abLocalPlayer + PLAYER_CASH, sizeof cash);
    if (!here) {
        if (cash < price) return RR95_WEAPON_SHORT;
        cash -= price;
        memcpy(g_abLocalPlayer + PLAYER_CASH, &cash, sizeof cash);
    }
    if (carried != RR95_BARE_HANDS) held |= 1u << carried;
    held &= ~(1u << weapon);
    carried = weapon;
    g_bUnsavedChanges = 1;
    return here ? RR95_WEAPON_SWAPPED : RR95_WEAPON_SOLD;
}

void rr95_owned_weapon_store(uint8_t out[2])
{
    out[0] = (uint8_t)(rr95_owned_weapon() + 1);
    out[1] = (uint8_t)held;
}

void rr95_owned_weapon_restore(const uint8_t in[2])
{
    rr95_owned_weapon_reset();
    if (in[0] < 1 || in[0] > RR95_WEAPONS) return;
    known = true;
    carried = in[0] - 1;
    held = in[1] & HOLDABLE;
}
