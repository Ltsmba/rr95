/* The player's weapon goes into the race and comes back out of it. */
#include <windows.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

#include "owned_weapon.h"
#include "../compat/owned_weapon_bridge.h"
#include "FRONTEND.H"
#include "RECORDS.H"

void shim_log(const char *format, ...);
char __fastcall CharacterToRacerIndex(char character);
extern BYTE g_abLocalPlayer[32], g_abRiderStatsTable[1024];
extern BYTE g_bDemoMode, g_bUnsavedChanges;
extern DWORD g_dwGameMode;
extern int g_nGameRaceState;
extern struct Racer *g_pPlayerRacer;

enum { BUSTED = 4, WRECKED = 5 };               /* the game gives a race the player quits the outcome of a wreck */
enum { BIKE_PER_HIT = 4 };                      /* times what the rider takes; a bike has 90 to 400 and a kick takes 1 to 3 */

static int lost, outcome;                       /* the outcome of the race itself, 0 while there is none */
static struct Rider *iron;                      /* who has the tire iron */

static struct Rider *player(void)
{
    return g_dwGameMode == GAME_MODE_BIG_GAME && !g_bDemoMode && g_pPlayerRacer ? g_pPlayerRacer->pRider : NULL;
}

int rr95_weapon_to_start_with(void)
{
    const struct RiderStats *stats = (const struct RiderStats *)g_abRiderStatsTable;
    return stats[(BYTE)CharacterToRacerIndex((char)g_abLocalPlayer[PLAYER_CHARACTER])].anWeaponByLevel[g_abLocalPlayer[PLAYER_LEVEL]];
}

struct Rider *rr95_tire_iron_rider(void) { return iron && iron->nWeapon == RR95_CLUB ? iron : NULL; }

void rr95_weapon_stolen(struct Rider *thief, struct Rider *victim)
{
    if (iron && iron == victim) iron = thief;
}

static bool blow_with_iron(const struct Rider *rider) { return rider && rider == rr95_tire_iron_rider() && rider->nAttack == RR95_CLUB; }

int rr95_weapon_bike_damage(struct Rider *rider, int damage)
{
    if (!blow_with_iron(rider)) return 0;
    shim_log("weapon: %s hits with the tire iron, %d off the bike", rider == player() ? "the player" : "a rival", damage * BIKE_PER_HIT);
    return damage * BIKE_PER_HIT;
}

static int in_hand(const struct Rider *rider) { return rider == rr95_tire_iron_rider() ? RR95_IRON : rider->nWeapon == RR95_IRON ? RR95_BARE_HANDS : rider->nWeapon; }

void rr95_weapon_race_begin(void)
{
    struct Rider *rider = player();
    lost = RR95_BARE_HANDS;
    outcome = 0;
    iron = NULL;
    if (!rider) return;
    int weapon = rr95_owned_weapon();
    if (weapon == RR95_IRON) iron = rider;
    rider->nWeapon = rider->nAttack = iron ? RR95_CLUB : weapon;
    shim_log("weapon: the race starts with %d", weapon);
}

void rr95_weapon_race_outcome(int state) { outcome = state; }

void rr95_weapon_race_end(void)
{
    struct Rider *rider = player();
    if (!rider) return;
    int before = rr95_owned_weapon(), weapon = in_hand(rider);
    bool gone = outcome == BUSTED || outcome == WRECKED;
    lost = gone ? weapon : RR95_BARE_HANDS;
    rr95_owned_weapon_set(gone ? RR95_BARE_HANDS : weapon);
    if (rr95_owned_weapon() != before) g_bUnsavedChanges = 1;
    shim_log("weapon: outcome %d%s with %d in hand, the player now has %d", g_nGameRaceState, outcome ? "" : " (quit)", weapon, rr95_owned_weapon());
}

void rr95_weapon_lost_note(char *text, unsigned capacity)
{
    size_t used = strlen(text);
    if (lost <= RR95_BARE_HANDS || lost >= RR95_WEAPONS) return;
    if (used && text[used - 1] == '.') --used;    /* the bill ends without a full stop, but a translation may have one */
    snprintf(text + used, capacity - used, ", and your %s is gone.", rr95_weapon_word(lost));
    lost = RR95_BARE_HANDS;
}
