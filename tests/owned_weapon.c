/* The weapon a career carries: buying, races, wrecks, arrests, theft and the byte in the save. */
#include "../src/features/owned_weapon.h"
#include "owned_weapon_bridge.h"

#include <windows.h>
#include <stdio.h>
#include <string.h>

#include "FRONTEND.H"
#include "RECORDS.H"

BYTE g_abLocalPlayer[32], g_abRiderStatsTable[1024], g_bDemoMode, g_bUnsavedChanges;
DWORD g_dwGameMode;
int g_nGameRaceState;
struct Racer *g_pPlayerRacer;
void shim_log(const char *format, ...) { (void)format; }
char __fastcall CharacterToRacerIndex(char character) { return (char)(character + 5); }

static int failures;
static struct Racer racer;
static struct Rider rider;
#define CHECK(x) do { if (!(x)) { fprintf(stderr, "%s:%d: %s\n", __FILE__, __LINE__, #x); ++failures; } } while (0)

static uint32_t cash(void)
{
    uint32_t value;
    memcpy(&value, g_abLocalPlayer + PLAYER_CASH, sizeof value);
    return value;
}

static void start(int issued, uint32_t money)
{
    struct RiderStats *stats = (struct RiderStats *)g_abRiderStatsTable;
    memset(g_abRiderStatsTable, 0, sizeof g_abRiderStatsTable);
    g_abLocalPlayer[PLAYER_CHARACTER] = 2;
    g_abLocalPlayer[PLAYER_LEVEL] = 2;          /* level 3, where the seller sells everything */
    for (int level = 0; level < LEVEL_COUNT; ++level) stats[7].anWeaponByLevel[level] = issued;
    memcpy(g_abLocalPlayer + PLAYER_CASH, &money, sizeof money);
    rr95_owned_weapon_reset();
    g_dwGameMode = GAME_MODE_BIG_GAME;
    g_bDemoMode = g_bUnsavedChanges = 0;
}

enum { WIN = 2, LOSE, BUST, WRECK, QUIT };

/* The game first hands the rider what it always does. */
static int race(int issued, int in_hand_at_the_end, int outcome)
{
    racer.pRider = &rider;
    g_pPlayerRacer = &racer;
    rider.nWeapon = rider.nAttack = issued;
    rr95_weapon_race_begin();
    int began = rider.nWeapon;
    CHECK(rider.nAttack == began);
    if (in_hand_at_the_end >= 0) rider.nWeapon = in_hand_at_the_end;
    if (outcome != QUIT) rr95_weapon_race_outcome(outcome);
    g_nGameRaceState = outcome == QUIT ? WRECK : outcome;
    rr95_weapon_race_end();
    return began;
}

static void check_buying(void)
{
    start(RR95_BARE_HANDS, 499);
    CHECK(rr95_owned_weapon() == RR95_BARE_HANDS && rr95_weapon_take(RR95_CLUB) == RR95_WEAPON_SOLD && cash() == 299);
    CHECK(g_bUnsavedChanges && rr95_owned_weapon() == RR95_CLUB);
    g_bUnsavedChanges = 0;
    CHECK(rr95_weapon_take(RR95_CLUB) == RR95_WEAPON_CARRIED && rr95_weapon_take(RR95_CHAIN) == RR95_WEAPON_SHORT);
    CHECK(cash() == 299 && rr95_owned_weapon() == RR95_CLUB && !g_bUnsavedChanges);
    start(RR95_CLUB, RR95_CHAIN_PRICE);
    CHECK(rr95_weapon_take(RR95_CHAIN) == RR95_WEAPON_SOLD && !cash() && rr95_owned_weapon() == RR95_CHAIN);
}

static void check_races(void)
{
    char text[64] = "Bill.";
    /* Bought once, there in every race, until the wreck. */
    start(RR95_BARE_HANDS, 1000);
    CHECK(rr95_weapon_take(RR95_CHAIN) == RR95_WEAPON_SOLD);
    CHECK(race(RR95_BARE_HANDS, -1, WIN) == RR95_CHAIN && race(RR95_BARE_HANDS, -1, LOSE) == RR95_CHAIN);
    /* Quitting pays the bill of a wreck but keeps the weapon, unless a rival already has it. */
    CHECK(race(RR95_BARE_HANDS, -1, QUIT) == RR95_CHAIN && rr95_owned_weapon() == RR95_CHAIN);
    rr95_weapon_lost_note(text, sizeof text);
    CHECK(!strcmp(text, "Bill."));
    CHECK(race(RR95_BARE_HANDS, -1, WRECK) == RR95_CHAIN && rr95_owned_weapon() == RR95_BARE_HANDS);
    rr95_weapon_lost_note(text, sizeof text);
    CHECK(!strcmp(text, "Bill, and your chain is gone."));
    CHECK(race(RR95_BARE_HANDS, -1, WIN) == RR95_BARE_HANDS);

    /* A rider who always starts with a chain: a rival takes it, and it stays gone. */
    start(RR95_CHAIN, 0);
    CHECK(race(RR95_CHAIN, RR95_BARE_HANDS, WIN) == RR95_CHAIN && g_bUnsavedChanges);
    CHECK(race(RR95_CHAIN, -1, WIN) == RR95_BARE_HANDS && rr95_owned_weapon() == RR95_BARE_HANDS);
    CHECK(race(RR95_CHAIN, RR95_CLUB, QUIT) == RR95_BARE_HANDS && race(RR95_CHAIN, RR95_BARE_HANDS, QUIT) == RR95_CLUB);
    CHECK(rr95_owned_weapon() == RR95_BARE_HANDS);
    /* Taken from a rival and kept; an arrest takes it. */
    CHECK(race(RR95_CHAIN, RR95_CLUB, LOSE) == RR95_BARE_HANDS && race(RR95_CHAIN, -1, BUST) == RR95_CLUB);
    CHECK(rr95_owned_weapon() == RR95_BARE_HANDS);
    rr95_owned_weapon_reset();
    CHECK(rr95_owned_weapon() == RR95_CHAIN);   /* a new career */

    /* Thrash mode, the demo and the cheats' other weapons change nothing. */
    g_dwGameMode = GAME_MODE_THRASH;
    CHECK(race(RR95_CLUB, RR95_BARE_HANDS, WRECK) == RR95_CLUB && rr95_owned_weapon() == RR95_CHAIN);
    g_dwGameMode = GAME_MODE_BIG_GAME;
    g_bDemoMode = 1;
    CHECK(race(RR95_CLUB, RR95_BARE_HANDS, WRECK) == RR95_CLUB && rr95_owned_weapon() == RR95_CHAIN);
    g_bDemoMode = 0;
    race(RR95_CHAIN, 7, WIN);
    CHECK(rr95_owned_weapon() == RR95_BARE_HANDS);
    g_pPlayerRacer = NULL;
    rr95_weapon_race_end();
}

/* Both owned: one in hand, the other on the seller's wall, where nothing happens to it. */
static void check_holding(void)
{
    start(RR95_BARE_HANDS, 500);
    CHECK(rr95_weapon_take(RR95_CLUB) == RR95_WEAPON_SOLD && !rr95_weapon_held(RR95_CLUB));
    CHECK(rr95_weapon_take(RR95_CHAIN) == RR95_WEAPON_SOLD && !cash() && rr95_weapon_held(RR95_CLUB) && !rr95_weapon_held(RR95_CHAIN));
    g_bUnsavedChanges = 0;
    CHECK(rr95_weapon_take(RR95_CLUB) == RR95_WEAPON_SWAPPED && g_bUnsavedChanges && !cash());
    CHECK(rr95_owned_weapon() == RR95_CLUB && rr95_weapon_held(RR95_CHAIN) && !rr95_weapon_held(RR95_CLUB));
    CHECK(rr95_weapon_take(RR95_CLUB) == RR95_WEAPON_CARRIED);
    CHECK(race(RR95_BARE_HANDS, -1, WRECK) == RR95_CLUB && rr95_owned_weapon() == RR95_BARE_HANDS && rr95_weapon_held(RR95_CHAIN));
    CHECK(rr95_weapon_take(RR95_CLUB) == RR95_WEAPON_SHORT);
    CHECK(rr95_weapon_take(RR95_CHAIN) == RR95_WEAPON_SWAPPED && !rr95_weapon_held(RR95_CHAIN) && !rr95_weapon_held(RR95_CLUB));
    CHECK(race(RR95_BARE_HANDS, -1, WIN) == RR95_CHAIN);

    /* The rider's own weapon and a stolen one are held just the same. */
    start(RR95_CHAIN, 200);
    CHECK(rr95_weapon_take(RR95_CLUB) == RR95_WEAPON_SOLD && !cash() && rr95_weapon_held(RR95_CHAIN));
    CHECK(rr95_weapon_take(RR95_CHAIN) == RR95_WEAPON_SWAPPED && rr95_weapon_held(RR95_CLUB));
    start(RR95_BARE_HANDS, 200);
    CHECK(race(RR95_BARE_HANDS, RR95_CHAIN, WIN) == RR95_BARE_HANDS && rr95_weapon_take(RR95_CHAIN) == RR95_WEAPON_CARRIED);
    CHECK(rr95_weapon_take(RR95_CLUB) == RR95_WEAPON_SOLD && rr95_weapon_take(RR95_CHAIN) == RR95_WEAPON_SWAPPED && !cash());
    /* One in hand and another of the same kind on the wall: a wreck takes only the first. */
    CHECK(race(RR95_BARE_HANDS, RR95_CLUB, WIN) == RR95_CHAIN && rr95_weapon_held(RR95_CLUB));
    CHECK(race(RR95_BARE_HANDS, -1, WRECK) == RR95_CLUB && rr95_weapon_take(RR95_CLUB) == RR95_WEAPON_SWAPPED);
    /* A new career leaves nothing with the seller. */
    start(RR95_BARE_HANDS, 500);
    CHECK(rr95_weapon_take(RR95_CLUB) == RR95_WEAPON_SOLD && rr95_weapon_take(RR95_CHAIN) == RR95_WEAPON_SOLD);
    rr95_owned_weapon_reset();
    CHECK(rr95_owned_weapon() == RR95_BARE_HANDS && !rr95_weapon_held(RR95_CLUB));
}

/* The game knows the iron as a club in the hand of one certain rider. */
static void check_iron(void)
{
    static struct Rider rival, other;
    char text[64] = "Bill.";
    start(RR95_BARE_HANDS, 700);
    CHECK(rr95_weapon_take(RR95_IRON) == RR95_WEAPON_SOLD && cash() == 200 && rr95_owned_weapon() == RR95_IRON);
    CHECK(race(RR95_BARE_HANDS, -1, WIN) == RR95_CLUB && rr95_owned_weapon() == RR95_IRON);
    CHECK(rr95_weapon_take(RR95_CLUB) == RR95_WEAPON_SOLD && rr95_weapon_held(RR95_IRON) && !cash());
    CHECK(race(RR95_BARE_HANDS, -1, WIN) == RR95_CLUB && rr95_owned_weapon() == RR95_CLUB && !rr95_tire_iron_rider());
    CHECK(rr95_weapon_take(RR95_IRON) == RR95_WEAPON_SWAPPED && rr95_weapon_held(RR95_CLUB));

    /* The bike suffers; a kick and other riders' clubs stay as they are. */
    rider.nWeapon = 0;
    rr95_weapon_race_begin();
    CHECK(rr95_tire_iron_rider() == &rider && rider.nWeapon == RR95_CLUB && rider.nAttack == RR95_CLUB);
    CHECK(rr95_weapon_bike_damage(&rider, 7) == 28);
    rider.nAttack = 3;
    CHECK(!rr95_weapon_bike_damage(&rider, 7));
    rival.nWeapon = rival.nAttack = RR95_CLUB;
    CHECK(!rr95_weapon_bike_damage(&rival, 7));

    /* A rival takes it, and then it hits like that in their hand. The game moves the weapon first. */
    other.nWeapon = RR95_CLUB;
    rr95_weapon_stolen(&rival, &other);
    CHECK(rr95_tire_iron_rider() == &rider);
    rider.nWeapon = rider.nAttack = 0;
    rr95_weapon_stolen(&rival, &rider);
    CHECK(rr95_tire_iron_rider() == &rival && rr95_weapon_bike_damage(&rival, 7) == 28);
    /* Another rival's club in the player's hand is a club. */
    rider.nWeapon = RR95_CLUB;
    rr95_weapon_race_outcome(WIN);
    rr95_weapon_race_end();
    CHECK(rr95_owned_weapon() == RR95_CLUB);

    /* Lost and won back in the same race. */
    start(RR95_BARE_HANDS, 500);
    CHECK(rr95_weapon_take(RR95_IRON) == RR95_WEAPON_SOLD);
    rr95_weapon_race_begin();
    rider.nWeapon = 0;
    rival.nWeapon = RR95_CLUB;
    rr95_weapon_stolen(&rival, &rider);
    rider.nWeapon = RR95_CLUB;
    rival.nWeapon = 0;
    rr95_weapon_stolen(&rider, &rival);
    rr95_weapon_race_outcome(LOSE);
    rr95_weapon_race_end();
    CHECK(rr95_owned_weapon() == RR95_IRON);
    CHECK(race(RR95_BARE_HANDS, RR95_BARE_HANDS, WIN) == RR95_CLUB && rr95_owned_weapon() == RR95_BARE_HANDS);

    /* A wreck, and a race in another mode right after one with the iron. */
    start(RR95_BARE_HANDS, 500);
    CHECK(rr95_weapon_take(RR95_IRON) == RR95_WEAPON_SOLD && race(RR95_BARE_HANDS, -1, WRECK) == RR95_CLUB && rr95_owned_weapon() == RR95_BARE_HANDS);
    rr95_weapon_lost_note(text, sizeof text);
    CHECK(!strcmp(text, "Bill, and your tire iron is gone."));
    start(RR95_BARE_HANDS, 500);
    CHECK(rr95_weapon_take(RR95_IRON) == RR95_WEAPON_SOLD);
    rr95_weapon_race_begin();
    g_dwGameMode = GAME_MODE_THRASH;
    rider.nWeapon = RR95_CLUB;
    rr95_weapon_race_begin();
    CHECK(!rr95_tire_iron_rider());
    g_dwGameMode = GAME_MODE_BIG_GAME;
}

/* The chain from level 2 and the iron from level 3, but what the player has is never locked. */
static void check_levels(void)
{
    start(RR95_BARE_HANDS, 5000);
    CHECK(!rr95_weapon_locked(RR95_IRON));
    g_abLocalPlayer[PLAYER_LEVEL] = 0;
    CHECK(!rr95_weapon_locked(RR95_CLUB) && rr95_weapon_locked(RR95_CHAIN) && rr95_weapon_locked(RR95_IRON));
    CHECK(rr95_weapon_take(RR95_CHAIN) == RR95_WEAPON_LOCKED && rr95_weapon_take(RR95_IRON) == RR95_WEAPON_LOCKED);
    CHECK(cash() == 5000 && rr95_owned_weapon() == RR95_BARE_HANDS && !g_bUnsavedChanges);
    CHECK(rr95_weapon_take(RR95_CLUB) == RR95_WEAPON_SOLD);
    g_abLocalPlayer[PLAYER_LEVEL] = 1;
    CHECK(!rr95_weapon_locked(RR95_CHAIN) && rr95_weapon_locked(RR95_IRON) && rr95_weapon_take(RR95_IRON) == RR95_WEAPON_LOCKED);
    CHECK(rr95_weapon_take(RR95_CHAIN) == RR95_WEAPON_SOLD);
    g_abLocalPlayer[PLAYER_LEVEL] = 4;
    CHECK(!rr95_weapon_locked(RR95_IRON) && rr95_weapon_level(RR95_CLUB) == 1 && rr95_weapon_level(RR95_CHAIN) == 2 && rr95_weapon_level(RR95_IRON) == 3);

    /* A rider who starts with a chain can leave it with the seller and take it back, until it is lost. */
    start(RR95_CHAIN, 5000);
    g_abLocalPlayer[PLAYER_LEVEL] = 0;
    CHECK(!rr95_weapon_locked(RR95_CHAIN) && rr95_weapon_take(RR95_CLUB) == RR95_WEAPON_SOLD);
    CHECK(rr95_weapon_held(RR95_CHAIN) && !rr95_weapon_locked(RR95_CHAIN) && rr95_weapon_take(RR95_CHAIN) == RR95_WEAPON_SWAPPED);
    CHECK(race(RR95_CHAIN, -1, WRECK) == RR95_CHAIN && rr95_weapon_locked(RR95_CHAIN) && rr95_weapon_take(RR95_CHAIN) == RR95_WEAPON_LOCKED);
    /* Stolen in a race. */
    CHECK(race(RR95_CHAIN, RR95_CHAIN, WIN) == RR95_BARE_HANDS && !rr95_weapon_locked(RR95_CHAIN) && rr95_weapon_take(RR95_CHAIN) == RR95_WEAPON_CARRIED);
}

static void check_saving(void)
{
    uint8_t bytes[2];
    start(RR95_CLUB, 500);
    rr95_owned_weapon_store(bytes);
    CHECK(bytes[0] == RR95_CLUB + 1);
    rr95_owned_weapon_restore(bytes);
    CHECK(rr95_owned_weapon() == RR95_CLUB);
    start(RR95_BARE_HANDS, 500);
    rr95_owned_weapon_store(bytes);
    CHECK(bytes[0]);
    CHECK(rr95_weapon_take(RR95_CLUB) == RR95_WEAPON_SOLD && rr95_weapon_take(RR95_CHAIN) == RR95_WEAPON_SOLD);
    rr95_owned_weapon_restore(bytes);
    CHECK(rr95_owned_weapon() == RR95_BARE_HANDS && !rr95_weapon_held(RR95_CLUB));
    start(RR95_BARE_HANDS, 500);
    CHECK(rr95_weapon_take(RR95_CLUB) == RR95_WEAPON_SOLD && rr95_weapon_take(RR95_CHAIN) == RR95_WEAPON_SOLD);
    rr95_owned_weapon_store(bytes);
    rr95_owned_weapon_reset();
    rr95_owned_weapon_restore(bytes);
    CHECK(rr95_owned_weapon() == RR95_CHAIN && rr95_weapon_held(RR95_CLUB));
    start(RR95_BARE_HANDS, 700);
    CHECK(rr95_weapon_take(RR95_CLUB) == RR95_WEAPON_SOLD && rr95_weapon_take(RR95_IRON) == RR95_WEAPON_SOLD);
    rr95_owned_weapon_store(bytes);
    rr95_owned_weapon_reset();
    rr95_owned_weapon_restore(bytes);
    CHECK(rr95_owned_weapon() == RR95_IRON && rr95_weapon_held(RR95_CLUB) && !rr95_weapon_held(RR95_IRON) && !rr95_weapon_held(RR95_CHAIN));
    /* From before the weapons were kept, from the shop's first build, and nonsense. */
    start(RR95_CLUB, 0);
    rr95_owned_weapon_restore((const uint8_t[2]){0, 0});
    CHECK(rr95_owned_weapon() == RR95_CLUB);
    rr95_owned_weapon_restore((const uint8_t[2]){RR95_CHAIN + 1, 0});
    CHECK(rr95_owned_weapon() == RR95_CHAIN && !rr95_weapon_held(RR95_CLUB));
    rr95_owned_weapon_restore((const uint8_t[2]){200, 255});
    CHECK(rr95_owned_weapon() == RR95_CLUB && !rr95_weapon_held(RR95_CHAIN));
}

int main(void)
{
    check_buying();
    check_races();
    check_holding();
    check_iron();
    check_levels();
    check_saving();
    if (!failures) puts("Buying a weapon, keeping, losing and stealing one, and the saved byte checked.");
    return failures ? 1 : 0;
}
