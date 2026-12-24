/* Owning more than one bike: which bikes stand in Greasy Pete's five bays, which one is ridden, and how that is saved.
 * The weapon the player carries (owned_weapon.c) is saved with them. */
#include "owned_bikes.h"
#include "owned_weapon.h"
#include "save_slots.h"
#include "../common/byte_order.h"
#include "../compat/owned_bikes_bridge.h"
#include "../compat/owned_weapon_bridge.h"

#include <windows.h>
#include <string.h>

#include "MENU.H"

extern BYTE g_abLocalPlayer[32], g_bUnsavedChanges;

enum { OFFSET_ACTIVE = 4, OFFSET_BIKES = 5, OFFSET_WEAPON = 10, OFFSET_CHECKSUM = 12 };
static const char magic[4] = {'G', 'P', 'G', '1'};

static RROwnedBikes career;
static bool known;

RROwnedBikes rr95_owned_one(uint8_t type)
{
    RROwnedBikes owned;
    memset(owned.bike, RR95_NO_BIKE, sizeof owned.bike);
    owned.bike[0] = type;
    owned.active = 0;
    return owned;
}

int rr95_owned_find(const RROwnedBikes *owned, uint8_t type)
{
    for (int bay = 0; bay < RR95_BAYS; ++bay)
        if (owned->bike[bay] == type) return bay;
    return -1;
}

RRDeal rr95_owned_deal(RROwnedBikes *owned, uint8_t type, bool trade, const uint32_t prices[RR95_BIKE_TYPES], uint32_t *cash)
{
    int bay = trade ? owned->active : rr95_owned_find(owned, RR95_NO_BIKE);
    if (rr95_owned_find(owned, type) >= 0) return RR95_DEAL_OWNED;
    uint32_t money = *cash + (trade ? prices[owned->bike[bay]] / 2 : 0);
    if (money < prices[type]) return RR95_DEAL_SHORT;
    if (bay < 0) return RR95_DEAL_FULL;         /* only money and no room: the player could have had it */
    *cash = money - prices[type];
    owned->bike[bay] = type;
    return RR95_DEAL_SOLD;
}

int rr95_owned_sell(RROwnedBikes *owned, uint32_t bill, const uint32_t prices[RR95_BIKE_TYPES], uint32_t *cash, uint8_t sold[RR95_BAYS])
{
    RROwnedBikes left = *owned;
    uint32_t money = *cash;
    int count = 0;
    while (money < bill) {
        int cheapest = -1;
        for (int bay = 0; bay < RR95_BAYS; ++bay)
            if (bay != left.active && left.bike[bay] != RR95_NO_BIKE &&
                (cheapest < 0 || prices[left.bike[bay]] < prices[left.bike[cheapest]])) cheapest = bay;
        if (cheapest < 0) return 0;
        sold[count++] = left.bike[cheapest];
        money += prices[left.bike[cheapest]] / 2;
        left.bike[cheapest] = RR95_NO_BIKE;
    }
    if (count) {
        *owned = left;
        *cash = money - bill;
    }
    return count;
}

static uint32_t seal(const uint8_t *bytes, uint32_t image_checksum)
{
    return rr95_save_checksum(bytes, OFFSET_CHECKSUM) ^ image_checksum;
}

void rr95_owned_pack(const RROwnedBikes *owned, const uint8_t weapon[2], uint32_t image_checksum, uint8_t out[RR95_OWNED_BYTES])
{
    memset(out, 0, RR95_OWNED_BYTES);
    memcpy(out, magic, sizeof magic);
    out[OFFSET_ACTIVE] = owned->active;
    memcpy(out + OFFSET_BIKES, owned->bike, RR95_BAYS);
    memcpy(out + OFFSET_WEAPON, weapon, 2);
    uint32_t checksum = seal(out, image_checksum);
    for (int i = 0; i < 4; ++i) out[OFFSET_CHECKSUM + i] = (uint8_t)(checksum >> (8 * i));
}

/* The image's checksum ties the bikes to that image: another program may have saved over it and left them behind. */
bool rr95_owned_unpack(const uint8_t *bytes, uint32_t size, uint32_t image_checksum, uint8_t riding, RROwnedBikes *out, uint8_t weapon[2])
{
    RROwnedBikes read;
    if (size < RR95_OWNED_BYTES || memcmp(bytes, magic, sizeof magic) ||
        rr_le32(bytes + OFFSET_CHECKSUM) != seal(bytes, image_checksum)) return false;
    read.active = bytes[OFFSET_ACTIVE];
    memcpy(read.bike, bytes + OFFSET_BIKES, RR95_BAYS);
    for (int bay = 0; bay < RR95_BAYS; ++bay)
        if (read.bike[bay] != RR95_NO_BIKE && (read.bike[bay] >= RR95_BIKE_TYPES || rr95_owned_find(&read, read.bike[bay]) != bay))
            return false;
    if (read.active >= RR95_BAYS || read.bike[read.active] == RR95_NO_BIKE || read.bike[read.active] != riding) return false;
    *out = read;
    memcpy(weapon, bytes + OFFSET_WEAPON, 2);
    return true;
}

const RROwnedBikes *rr95_owned_bikes(void)
{
    /* The game changed the bike by itself, as Thrash mode does: these are no longer that player's bikes. */
    if (!known || career.bike[career.active] != g_abLocalPlayer[PLAYER_BIKE]) rr95_owned_bikes_reset();
    return &career;
}

void rr95_owned_bikes_reset(void)
{
    career = rr95_owned_one(g_abLocalPlayer[PLAYER_BIKE]);
    known = true;
}

bool rr95_owned_ride(int bay)
{
    if (bay < 0 || bay >= RR95_BAYS || rr95_owned_bikes()->bike[bay] == RR95_NO_BIKE) return false;
    if (bay == career.active) return true;
    career.active = (uint8_t)bay;
    g_abLocalPlayer[PLAYER_BIKE] = career.bike[bay];
    g_bUnsavedChanges = 1;
    return true;
}

RRDeal rr95_owned_buy(uint8_t type, bool trade, const uint32_t prices[RR95_BIKE_TYPES])
{
    uint32_t cash;
    rr95_owned_bikes();
    memcpy(&cash, g_abLocalPlayer + PLAYER_CASH, sizeof cash);
    RRDeal deal = rr95_owned_deal(&career, type, trade, prices, &cash);
    if (deal != RR95_DEAL_SOLD) return deal;
    memcpy(g_abLocalPlayer + PLAYER_CASH, &cash, sizeof cash);
    g_abLocalPlayer[PLAYER_BIKE] = career.bike[career.active];
    g_bUnsavedChanges = 1;
    return deal;
}

int rr95_owned_cover(uint32_t bill, const uint32_t prices[RR95_BIKE_TYPES], uint8_t sold[RR95_BAYS])
{
    uint32_t cash;
    rr95_owned_bikes();
    memcpy(&cash, g_abLocalPlayer + PLAYER_CASH, sizeof cash);
    int count = rr95_owned_sell(&career, bill, prices, &cash, sold);
    if (!count) return 0;
    memcpy(g_abLocalPlayer + PLAYER_CASH, &cash, sizeof cash);
    g_bUnsavedChanges = 1;
    return count;
}

int rr95_owned_bikes_save(void *file, uint32_t image_checksum)
{
    uint8_t bytes[RR95_OWNED_BYTES], weapon[2];
    DWORD written = 0;
    rr95_owned_weapon_store(weapon);
    rr95_owned_pack(rr95_owned_bikes(), weapon, image_checksum, bytes);
    return WriteFile(file, bytes, sizeof bytes, &written, NULL) && written == sizeof bytes;
}

void rr95_owned_bikes_load(void *file, uint32_t image_checksum)
{
    uint8_t bytes[RR95_OWNED_BYTES], weapon[2] = {0, 0};
    DWORD read = 0;
    if (!ReadFile(file, bytes, sizeof bytes, &read, NULL)) read = 0;
    rr95_owned_bikes_reset();
    rr95_owned_unpack(bytes, read, image_checksum, g_abLocalPlayer[PLAYER_BIKE], &career, weapon);
    rr95_owned_weapon_restore(weapon);
}