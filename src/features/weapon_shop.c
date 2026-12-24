/* Lost & Found: a fifth door in Der Panzer Klub, and the man behind it who sells what other riders left on the road. */
#include "weapon_shop.h"
#include "weapon_shop_picture.h"
#include "owned_weapon.h"

#include <windows.h>
#include <stdio.h>
#include <string.h>

#include "FRONTEND.H"
#include "MENUINPUT.H"

void shim_log(const char *format, ...);
DWORD OnKlubSchmooze(void);
void __fastcall RenderDialogItem(MenuControl *pControl, MenuControl *pFocused);

/* Left, right, up, down, next, previous. The long names need the outer columns. */
static MenuControl klub[5] = {
    {0, MENU_SCREEN_SCHMOOZE, 52, 0, 420, 213, 30, {2,1,3,3,1,4,0,0}, 0x805, 1, {0}, (void *)OnKlubSchmooze, 53, 0x4850},
    {0, MENU_SCREEN_BULLETIN, 54, 213, 420, 213, 30, {0,2,4,4,2,0,0,0}, 0x805, 1, {0}, 0, 55, 0x4850},
    {0, MENU_SCREEN_RESTROOM, 6, 426, 420, 214, 30, {1,0,4,4,3,1,0,0}, 0x805, 1, {0}, 0, 7, 0x4850},
    {0, MENU_SCREEN_WEAPONS, RR95_LOST_LABEL, 0, 450, 213, 30, {4,4,0,0,4,2,0,0}, 0x805, 1, {0}, 0, RR95_LOST_HELP, 0x4850},
    {0, MENU_SCREEN_STREET, 56, 213, 450, 427, 30, {3,3,1,1,0,3,0,0}, 0x8805, 1, {0}, 0, 57, 0x4850},
};

static DWORD __fastcall buy(MenuControl *control);
enum { CLUB, CHAIN, IRON, LEAVE, ENTRIES };     /* as they hang on the board, the cheapest first */
enum { KLUB_NAME = 48 };                       /* the game's own text, as on The Street */
static MenuControl shop[ENTRIES] = {
    {0, MENU_SCREEN_WEAPONS, RR95_LOST_CLUB, 0, 420, 200, 30, {2,1,3,3,1,3,0,0}, 0x805, 1, {0}, (void *)buy, RR95_LOST_CLUB_HELP, 0x4850},
    {0, MENU_SCREEN_WEAPONS, RR95_LOST_CHAIN, 200, 420, 210, 30, {0,2,3,3,2,0,0,0}, 0x805, 1, {0}, (void *)buy, RR95_LOST_CHAIN_HELP, 0x4850},
    {0, MENU_SCREEN_WEAPONS, RR95_LOST_IRON, 410, 420, 230, 30, {1,0,3,3,3,1,0,0}, 0x805, 1, {0}, (void *)buy, RR95_LOST_IRON_HELP, 0x4850},
    {0, MENU_SCREEN_KLUB, RR95_LOST_LEAVE, 200, 450, 440, 30, {2,0,1,1,0,2,0,0}, 0x8805, 1, {0}, 0, RR95_LOST_LEAVE_HELP, 0x4850},
};
static const int weapon_of[ENTRIES] = {[IRON] = RR95_IRON, [CLUB] = RR95_CLUB, [CHAIN] = RR95_CHAIN};
static int put_down;                            /* what the player last left with the seller */

static const char *name_of(int weapon)
{
    static const char *const name[RR95_WEAPONS] = {"None", "Club", "Chain", "Tire Iron"};
    return name[weapon > RR95_BARE_HANDS && weapon < RR95_WEAPONS ? weapon : RR95_BARE_HANDS];
}
const char *rr95_weapon_shop_carrying(void) { return name_of(rr95_owned_weapon()); }

/* The seller's answer takes the place of the help text; the labels show who owns what now. */
static DWORD __fastcall buy(MenuControl *control)
{
    static const int answer[] = {[RR95_WEAPON_SOLD] = RR95_LOST_SOLD, [RR95_WEAPON_CARRIED] = RR95_LOST_CARRIED,
                                 [RR95_WEAPON_SHORT] = RR95_LOST_SHORT, [RR95_WEAPON_SWAPPED] = RR95_LOST_SOLD, [RR95_WEAPON_LOCKED] = 0};
    int weapon = weapon_of[control - shop], before = rr95_owned_weapon();
    RRWeaponDeal deal = rr95_weapon_take(weapon);
    shim_log("weapon shop: %s, answer %d", name_of(weapon), (int)deal);
    rr95_weapon_shop_prepare();
    if (deal == RR95_WEAPON_LOCKED) return 0;   /* the text already says from which level */
    control->dwHelpId = (DWORD)answer[deal];
    if (deal == RR95_WEAPON_SWAPPED && before != RR95_BARE_HANDS) {
        put_down = before;
        control->dwHelpId = RR95_LOST_HOLDING;
    }
    for (int i = 0; i < LEAVE; ++i)
        if (&shop[i] != control) RenderDialogItem(&shop[i], control);
    RenderDialogItem(control, control);
    return 0;
}

void rr95_weapon_shop_prepare(void)
{
    shop[IRON].dwHelpId = RR95_LOST_IRON_HELP;
    shop[CLUB].dwHelpId = RR95_LOST_CLUB_HELP;
    shop[CHAIN].dwHelpId = RR95_LOST_CHAIN_HELP;
}

static char *label(int weapon, char *out, size_t size)
{
    if (rr95_owned_weapon() == weapon || rr95_weapon_held(weapon)) snprintf(out, size, "%s (Already Owned)", name_of(weapon));
    else if (rr95_weapon_locked(weapon)) snprintf(out, size, "%s (Locked)", name_of(weapon));
    else snprintf(out, size, "%s: $%u", name_of(weapon), (unsigned)rr95_weapon_price(weapon));
    return out;
}

/* Two lines at most: the space under the title ends at the seller's hat. */
static char *offer(int weapon, char *out, size_t size)
{
    int now = rr95_owned_weapon();
    const char *does = weapon == RR95_CLUB ? "Hits 25% harder." : weapon == RR95_CHAIN ? "Hits 50% harder." : "Hits 25% harder and damages bikes.";
    if (rr95_weapon_locked(weapon)) snprintf(out, size, "Reach Level %d", rr95_weapon_level(weapon));
    else if (now == weapon) snprintf(out, size, "%s Already Owned.", does);
    else if (now) snprintf(out, size, "%s I'll hold on to the %s for you.", does, rr95_weapon_word(now));
    else if (rr95_weapon_held(weapon)) snprintf(out, size, "%s I held on to it for you.", does);
    else snprintf(out, size, "%s", does);
    return out;
}

char *rr95_weapon_shop_text(uint32_t id, int heading)
{
    static char title[] = "Lost & Found", door[] = "Get something to protect yourself. It's not going to be a cakewalk.";
    static char leave[] = "You were never here.", sold[] = "Don't mention you got it from me.", carried[] = "You already have that, idiot.";
    static char too_little[] = "Get Lost.";
    static char club[32], chain[32], iron[32], club_offer[96], chain_offer[96], iron_offer[96], holding[48];
    if (id < RR95_LOST_LABEL || id >= RR95_LOST_END) return NULL;
    if (heading) return title;
    switch (id) {
    case RR95_LOST_LABEL: return title;
    case RR95_LOST_HELP: return door;
    case RR95_LOST_CLUB: return label(RR95_CLUB, club, sizeof club);
    case RR95_LOST_CHAIN: return label(RR95_CHAIN, chain, sizeof chain);
    case RR95_LOST_IRON: return label(RR95_IRON, iron, sizeof iron);
    case RR95_LOST_LEAVE: return g_pLocaleStrings[KLUB_NAME];
    case RR95_LOST_LEAVE_HELP: return leave;
    case RR95_LOST_CLUB_HELP: return offer(RR95_CLUB, club_offer, sizeof club_offer);
    case RR95_LOST_CHAIN_HELP: return offer(RR95_CHAIN, chain_offer, sizeof chain_offer);
    case RR95_LOST_IRON_HELP: return offer(RR95_IRON, iron_offer, sizeof iron_offer);
    case RR95_LOST_SOLD: return sold;
    case RR95_LOST_HOLDING:
        snprintf(holding, sizeof holding, "I'll hold on to the %s for you.", rr95_weapon_word(put_down));
        return holding;
    case RR95_LOST_CARRIED: return carried;
    default: return too_little;
    }
}

char *rr95_weapon_shop_scene(int control_id)
{
    static char names[4][16];                   /* the game may still hold one when it asks for the next */
    static unsigned next;
    static int focus;
    int lit;
    if (control_id >= RR95_LOST_LABEL && control_id < RR95_LOST_END && control_id != focus) {
        rr95_weapon_shop_prepare();             /* the seller's last answer goes when the player looks at something else */
        focus = control_id;
    }
    switch (control_id) {
    case RR95_LOST_LABEL:                       /* the screen opens on the club */
    case RR95_LOST_CLUB: lit = RR95_CLUB; break;
    case RR95_LOST_CHAIN: lit = RR95_CHAIN; break;
    case RR95_LOST_IRON: lit = RR95_IRON; break;
    case RR95_LOST_LEAVE: lit = 0; break;
    default: return NULL;
    }
    char *name = names[next++ % 4];
    snprintf(name, sizeof names[0], "Lost/%d%d", lit, (rr95_weapon_locked(RR95_CHAIN) ? 1 : 0) + (rr95_weapon_locked(RR95_IRON) ? 2 : 0));
    return name;
}

bool rr95_weapon_shop_draw(const char *name, uint32_t *frame)
{
    int lit, locked;
    return sscanf(name, "Lost/%1d%1d", &lit, &locked) == 2 && rr95_weapon_shop_picture(lit, (unsigned)locked << RR95_CHAIN, frame);
}

bool rr95_weapon_shop_startup(void)
{
    if (!rr95_weapon_shop_picture_startup()) {
        shim_log("weapon shop: closed, its pictures are missing");
        return false;
    }
    g_aMenuScreens[MENU_SCREEN_KLUB].pControls = klub;
    g_aMenuScreens[MENU_SCREEN_KLUB].nCount = 5;
    g_aMenuScreens[MENU_SCREEN_WEAPONS] = (MenuScreenState){ENTRIES, shop, RR95_LOST_LABEL, 0x4850, 0};
    shim_log("weapon shop: open in the Klub");
    return true;
}
