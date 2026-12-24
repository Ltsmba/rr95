#include "../src/features/owned_bikes.h"
#include "owned_bikes_bridge.h"
#include "../src/features/owned_weapon.h"
#include "owned_weapon_bridge.h"

#include <windows.h>
#include <stdio.h>
#include <string.h>

#include "MENU.H"

BYTE g_abLocalPlayer[32], g_bUnsavedChanges;

static int failures, issued;
int rr95_weapon_to_start_with(void) { return issued; }
#define CHECK(x) do { if (!(x)) { fprintf(stderr, "%s:%d: %s\n", __FILE__, __LINE__, #x); ++failures; } } while (0)

static const uint32_t prices[RR95_BIKE_TYPES] = {4495, 3249, 3497, 5489, 2999, 29998, 18999, 40000, 21789, 34888,
                                                13796, 16875, 11988, 9199, 6994};
enum { BANZAI, SWALLOW, ZYX, RAT, PICO, SUPER_SPORT };

static uint32_t cash(void)
{
    uint32_t value;
    memcpy(&value, g_abLocalPlayer + PLAYER_CASH, sizeof value);
    return value;
}

static void start(uint8_t bike, uint32_t money)
{
    g_abLocalPlayer[PLAYER_BIKE] = bike;
    memcpy(g_abLocalPlayer + PLAYER_CASH, &money, sizeof money);
    rr95_owned_bikes_reset();
    g_bUnsavedChanges = 0;
}

static bool bays(int a, int b, int c, int d, int e, int active)
{
    const RROwnedBikes *owned = rr95_owned_bikes();
    const int want[RR95_BAYS] = {a, b, c, d, e};
    for (int i = 0; i < RR95_BAYS; ++i)
        if (owned->bike[i] != (want[i] < 0 ? RR95_NO_BIKE : want[i])) return false;
    return owned->active == active && g_abLocalPlayer[PLAYER_BIKE] == want[active];
}

static void check_buying(void)
{
    /* The user's own career: $2000 and a ZYX 250 worth $1748. */
    start(ZYX, 2000);
    CHECK(rr95_owned_buy(BANZAI, false, prices) == RR95_DEAL_SHORT && cash() == 2000 && !g_bUnsavedChanges);
    CHECK(rr95_owned_buy(RAT, true, prices) == RR95_DEAL_SHORT && bays(ZYX, -1, -1, -1, -1, 0));
    CHECK(rr95_owned_buy(ZYX, true, prices) == RR95_DEAL_OWNED && rr95_owned_buy(ZYX, false, prices) == RR95_DEAL_OWNED);
    CHECK(rr95_owned_buy(SWALLOW, true, prices) == RR95_DEAL_SOLD && cash() == 2000 + 1748 - 3249 && g_bUnsavedChanges);
    CHECK(bays(SWALLOW, -1, -1, -1, -1, 0));

    /* Exactly enough is enough, one dollar less is not. */
    start(ZYX, 4494);
    CHECK(rr95_owned_buy(BANZAI, false, prices) == RR95_DEAL_SHORT);
    start(ZYX, 4495);
    CHECK(rr95_owned_buy(BANZAI, false, prices) == RR95_DEAL_SOLD && cash() == 0 && bays(ZYX, BANZAI, -1, -1, -1, 0));

    /* A trade takes the bay of the bike that is ridden, and a dearer old bike gives change. */
    start(ZYX, 60000);
    CHECK(rr95_owned_buy(SUPER_SPORT, false, prices) == RR95_DEAL_SOLD && cash() == 30002);
    CHECK(rr95_owned_ride(1) && bays(ZYX, SUPER_SPORT, -1, -1, -1, 1));
    CHECK(rr95_owned_buy(ZYX, true, prices) == RR95_DEAL_OWNED);
    CHECK(rr95_owned_buy(PICO, true, prices) == RR95_DEAL_SOLD && cash() == 30002 + 14999 - 2999);
    CHECK(bays(ZYX, PICO, -1, -1, -1, 1));

    CHECK(rr95_owned_buy(BANZAI, false, prices) == RR95_DEAL_SOLD && rr95_owned_buy(SWALLOW, false, prices) == RR95_DEAL_SOLD &&
          rr95_owned_buy(RAT, false, prices) == RR95_DEAL_SOLD && bays(ZYX, PICO, BANZAI, SWALLOW, RAT, 1));
    uint32_t before = cash();
    CHECK(rr95_owned_buy(14, false, prices) == RR95_DEAL_FULL && cash() == before);
    /* No room only matters to those who could pay: with less cash than the price it is the cash that is short. */
    uint32_t little = prices[14] - 1;
    memcpy(g_abLocalPlayer + PLAYER_CASH, &little, sizeof little);
    CHECK(rr95_owned_buy(14, false, prices) == RR95_DEAL_SHORT && cash() == little);
    ++little;
    memcpy(g_abLocalPlayer + PLAYER_CASH, &little, sizeof little);
    CHECK(rr95_owned_buy(14, false, prices) == RR95_DEAL_FULL && cash() == little);
    memcpy(g_abLocalPlayer + PLAYER_CASH, &before, sizeof before);
    CHECK(rr95_owned_buy(14, true, prices) == RR95_DEAL_SOLD && bays(ZYX, 14, BANZAI, SWALLOW, RAT, 1));
}

static void check_riding(void)
{
    start(ZYX, 10000);
    CHECK(rr95_owned_buy(BANZAI, false, prices) == RR95_DEAL_SOLD);
    g_bUnsavedChanges = 0;
    CHECK(!rr95_owned_ride(2) && !rr95_owned_ride(-1) && !rr95_owned_ride(5) && rr95_owned_ride(0) && !g_bUnsavedChanges);
    CHECK(rr95_owned_ride(1) && g_bUnsavedChanges && bays(ZYX, BANZAI, -1, -1, -1, 1));
    g_abLocalPlayer[PLAYER_BIKE] = PICO;            /* the game gave the player another bike */
    CHECK(bays(PICO, -1, -1, -1, -1, 0));
}

static void own(int a, int b, int c, int d, int e, int active, uint32_t money)
{
    const int want[RR95_BAYS] = {a, b, c, d, e};
    start((uint8_t)a, 200000);
    for (int i = 1; i < RR95_BAYS; ++i)
        if (want[i] >= 0) CHECK(rr95_owned_buy((uint8_t)want[i], false, prices) == RR95_DEAL_SOLD);
    CHECK(rr95_owned_ride(active));
    memcpy(g_abLocalPlayer + PLAYER_CASH, &money, sizeof money);
    g_bUnsavedChanges = 0;
}

static void check_bills(void)
{
    uint8_t sold[RR95_BAYS];
    /* $200, a $400 fine and a second bike: it goes for half, and the rest is the player's. */
    own(ZYX, BANZAI, -1, -1, -1, 0, 200);
    CHECK(rr95_owned_cover(400, prices, sold) == 1 && sold[0] == BANZAI && cash() == 200 + 2247 - 400);
    CHECK(bays(ZYX, -1, -1, -1, -1, 0) && g_bUnsavedChanges);
    g_bUnsavedChanges = 0;
    CHECK(!rr95_owned_cover(5000, prices, sold) && cash() == 2047 && !g_bUnsavedChanges);

    /* The cheapest spare goes first, whatever its bay, and never the bike being ridden though it is cheaper still. */
    own(PICO, RAT, ZYX, SWALLOW, BANZAI, 0, 0);
    CHECK(rr95_owned_cover(349, prices, sold) == 1 && sold[0] == SWALLOW && bays(PICO, RAT, ZYX, -1, BANZAI, 0));
    own(ZYX, PICO, -1, -1, -1, 1, 0);
    CHECK(rr95_owned_cover(299, prices, sold) == 1 && sold[0] == ZYX && bays(-1, PICO, -1, -1, -1, 1));

    /* The $2000 fine takes two cheap bikes; wrecking the dearest bike with nothing left can take three. */
    own(BANZAI, PICO, SWALLOW, ZYX, -1, 0, 100);
    CHECK(rr95_owned_cover(2000, prices, sold) == 2 && sold[0] == PICO && sold[1] == SWALLOW && cash() == 100 + 1499 + 1624 - 2000);
    own(ZYX, 7, PICO, SWALLOW, BANZAI, 1, 0);
    CHECK(rr95_owned_cover(4000, prices, sold) == 3 && sold[2] == ZYX && cash() == 1499 + 1624 + 1748 - 4000);
    CHECK(bays(-1, 7, -1, -1, BANZAI, 1));

    /* Exactly enough is enough. One dollar short, nothing is sold. */
    own(ZYX, PICO, -1, -1, -1, 0, 501);
    CHECK(rr95_owned_cover(2000, prices, sold) == 1 && cash() == 0);
    own(ZYX, PICO, -1, -1, -1, 0, 500);
    CHECK(!rr95_owned_cover(2000, prices, sold) && cash() == 500 && bays(ZYX, PICO, -1, -1, -1, 0) && !g_bUnsavedChanges);
    own(ZYX, -1, -1, -1, -1, 0, 0);
    CHECK(!rr95_owned_cover(400, prices, sold));
}

static void check_packing(void)
{
    RROwnedBikes owned = {{ZYX, BANZAI, RR95_NO_BIKE, 14, RR95_NO_BIKE}, 3}, back = {{0}, 0};
    const uint8_t weapons[2] = {3, 2};
    uint8_t weapon[2] = {0, 0};
    uint8_t bytes[RR95_OWNED_BYTES];
    rr95_owned_pack(&owned, weapons, 0x12345678, bytes);
    CHECK(rr95_owned_unpack(bytes, sizeof bytes, 0x12345678, 14, &back, weapon) && !memcmp(&owned, &back, sizeof back) && !memcmp(weapon, weapons, 2));
    back = rr95_owned_one(PICO);
    RROwnedBikes untouched = back;
    CHECK(!rr95_owned_unpack(bytes, sizeof bytes - 1, 0x12345678, 14, &back, weapon));
    CHECK(!rr95_owned_unpack(bytes, sizeof bytes, 0x12345679, 14, &back, weapon));
    CHECK(!rr95_owned_unpack(bytes, sizeof bytes, 0x12345678, ZYX, &back, weapon));
    for (int i = 0; i < RR95_OWNED_BYTES; ++i) {
        bytes[i] ^= 1;
        CHECK(!rr95_owned_unpack(bytes, sizeof bytes, 0x12345678, 14, &back, weapon));
        bytes[i] ^= 1;
    }
    /* Well sealed but impossible: a bike twice, an unknown type, riding an empty bay. */
    const RROwnedBikes wrong[3] = {{{ZYX, ZYX, 255, 255, 255}, 0}, {{ZYX, 15, 255, 255, 255}, 0}, {{ZYX, 255, 255, 255, 255}, 1}};
    for (int i = 0; i < 3; ++i) {
        rr95_owned_pack(&wrong[i], weapons, 7, bytes);
        CHECK(!rr95_owned_unpack(bytes, sizeof bytes, 7, i == 2 ? RR95_NO_BIKE : ZYX, &back, weapon));
    }
    CHECK(!memcmp(&back, &untouched, sizeof back));
}

int main(void)
{
    check_buying();
    check_riding();
    check_bills();
    check_packing();
    if (!failures) puts("Trading in, buying a further bike, choosing the ride, selling to pay a bill and the saved form checked.");
    return failures ? 1 : 0;
}