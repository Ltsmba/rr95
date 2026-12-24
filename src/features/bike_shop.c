/* Olley's bike screen offers "Buy with Trade" and "Buy Without Trade" in place of the game's single Buy. */
#include "bike_shop.h"
#include "bike_stats.h"
#include "owned_bikes.h"
#include "../compat/widescreen_bridge.h"

#include <windows.h>
#include <stdio.h>
#include <string.h>

#include "FRONTEND.H"
#include "MENUINPUT.H"
#include "RESULT.H"
#include "UIRENDER.H"

int __fastcall BikeTypeToModelNameId(BYTE bType);
BYTE __fastcall TranslateControlId(DWORD dwId);
void __fastcall DrawDialogMessage(int nId, DWORD dwFlags);
void __fastcall DrawControlHelpText(MenuControl *pControl);
void __fastcall RenderDialogItem(MenuControl *pControl, MenuControl *pFocused);
void __fastcall InvalidateWindowArea(HWND hWnd, LPDIRECTDRAWSURFACE pSource, const RECT *pRect);
extern BYTE g_abLocalPlayer[32];
extern DWORD g_adwBikePrices[RR95_BIKE_TYPES];

/* The game's own texts and flags for the answer to a purchase; see OnBuyBike. */
enum {
    DREAMS_TITLE = 185, DREAMS_HELP, WAKE_UP_TITLE, WAKE_UP_HELP, SOLD_TITLE, SOLD_HELP,
    ANSWER_TITLE_FLAGS = 0x4854, ANSWER_HELP_FLAGS = 0x900c, QUESTION_FLAGS = 0x100d, BUTTON_FLAGS = 0x184,
    DESCRIPTION = 1, EXIT = 218
};
enum { TRADE, LEAVE, CASH, BUTTONS };           /* the game writes to the first two itself */

static char note[160];
static DWORD __fastcall buy_with_trade(MenuControl *control);

static uint32_t cash_now(void)
{
    uint32_t cash;
    memcpy(&cash, g_abLocalPlayer + PLAYER_CASH, sizeof cash);
    return cash;
}

static uint32_t trade_value(void) { return g_adwBikePrices[g_abLocalPlayer[PLAYER_BIKE]] / 2; }
static uint8_t shown(void) { return TranslateControlId(g_dwSelectedBikeLocaleId); }
static const char *model(uint8_t type) { return g_pLocaleStrings[BikeTypeToModelNameId(type)]; }

/* The title across the picture and the line under it. Leaving is all that is left to do. */
static DWORD answer(int title, int help)
{
    MenuControl *leave = &g_bikeShowcaseControls[LEAVE];
    g_bikeShowcaseControls[TRADE].bEnabled = g_bikeShowcaseControls[CASH].bEnabled = 0;
    EnableWindow(g_bikeShowcaseControls[TRADE].hWnd, FALSE);
    EnableWindow(g_bikeShowcaseControls[CASH].hWnd, FALSE);
    RenderDialogItem(&g_bikeShowcaseControls[TRADE], leave);
    RenderDialogItem(&g_bikeShowcaseControls[CASH], leave);
    leave->dwHelpId = (DWORD)help;
    DrawDialogMessage(title, ANSWER_TITLE_FLAGS);
    leave->dwFlags = ANSWER_HELP_FLAGS;
    DrawControlHelpText(leave);
    SetFocus(leave->hWnd);
    return 0;
}

static DWORD __fastcall ride_it(MenuControl *control)
{
    (void)control;
    rr95_owned_ride(rr95_owned_find(rr95_owned_bikes(), shown()));
    return MENU_SCREEN_OLLEYS;
}

static DWORD __fastcall park_it(MenuControl *control)
{
    (void)control;
    return MENU_SCREEN_OLLEYS;
}

static void set_button(int which, int label, void *press, DWORD flags, int help)
{
    MenuControl *button = &g_bikeShowcaseControls[which];
    button->dwCtrlId = (DWORD)label;
    button->pCallback = press;
    button->dwFlags = flags;
    button->dwHelpId = (DWORD)help;
}

/* A further bike is bought: ride it now, or leave it in its bay? Escape still presses the hidden Exit, which parks it. */
static DWORD ask_to_ride(void)
{
    MenuControl *leave = &g_bikeShowcaseControls[LEAVE];
    set_button(TRADE, RR95_SHOP_RIDE, (void *)ride_it, QUESTION_FLAGS, RR95_SHOP_BLANK);
    set_button(CASH, RR95_SHOP_PARK, (void *)park_it, QUESTION_FLAGS, RR95_SHOP_BLANK);
    leave->dwCtrlId = RR95_SHOP_BLANK;
    leave->bEnabled = 0;
    EnableWindow(leave->hWnd, FALSE);
    RenderDialogItem(leave, NULL);
    /* The question is the title of both buttons, so it is drawn again whichever one has the focus. */
    g_bikeShowcaseControls[TRADE].dwDrawFlags = g_bikeShowcaseControls[CASH].dwDrawFlags = ANSWER_TITLE_FLAGS;
    SetFocus(g_bikeShowcaseControls[TRADE].hWnd);
    return 0;
}

/* The cash is there but all five bays are taken. Trading still works, and has to: whoever can pay the whole price can
 * trade. The focus goes to Exit, so pressing Enter twice does not trade a bike away. */
static DWORD no_room(void)
{
    MenuControl *button = g_bikeShowcaseControls;
    snprintf(note, sizeof note, "All five bays at Greasy Pete's Garage are taken. Trade a bike in instead.");
    set_button(TRADE, RR95_SHOP_TRADE, (void *)buy_with_trade, QUESTION_FLAGS, RR95_SHOP_NOTE);
    button[LEAVE].dwCtrlId = RR95_SHOP_LEAVE;
    button[LEAVE].dwFlags = ANSWER_HELP_FLAGS | QUESTION_FLAGS;
    button[LEAVE].dwHelpId = RR95_SHOP_NOTE;
    button[TRADE].dwDrawFlags = button[LEAVE].dwDrawFlags = ANSWER_TITLE_FLAGS;     /* the title goes with both, as in ask_to_ride */
    button[CASH].bEnabled = 0;
    EnableWindow(button[CASH].hWnd, FALSE);
    RenderDialogItem(&button[CASH], NULL);
    SetFocus(button[LEAVE].hWnd);
    return 0;
}

static DWORD buy(MenuControl *control, bool trade)
{
    uint8_t type = shown();
    bool trade_would_do = !trade && cash_now() + trade_value() >= g_adwBikePrices[type];
    switch (rr95_owned_buy(type, trade, (const uint32_t *)g_adwBikePrices)) {
    case RR95_DEAL_OWNED:
        return answer(WAKE_UP_TITLE, WAKE_UP_HELP);
    case RR95_DEAL_SOLD:
        g_bikeShowcaseControls[LEAVE].nNextScreen = MENU_SCREEN_OLLEYS;
        return trade ? answer(SOLD_TITLE, SOLD_HELP) : ask_to_ride();
    case RR95_DEAL_FULL:
        return no_room();
    case RR95_DEAL_SHORT:
        if (!trade_would_do) return answer(DREAMS_TITLE, DREAMS_HELP);
        snprintf(note, sizeof note, "You can't cover this one with cash alone. Throw in your %s and we'll talk.",
                 model(g_abLocalPlayer[PLAYER_BIKE]));
        break;
    }
    /* Trading still works, so stay on the screen and say it where the description was. */
    control->dwHelpId = RR95_SHOP_NOTE;
    RenderDialogItem(control, control);
    return 0;
}

static DWORD __fastcall buy_with_trade(MenuControl *control) { return buy(control, true); }
static DWORD __fastcall buy_for_cash(MenuControl *control) { return buy(control, false); }

void rr95_bike_shop_startup(void)
{
    MenuControl *button = g_bikeShowcaseControls;
    button[CASH] = button[TRADE];
    /* Left, right, up, down, next, previous. */
    static const BYTE way[BUTTONS][6] = {{LEAVE, CASH, TRADE, TRADE, CASH, LEAVE}, {CASH, TRADE, LEAVE, LEAVE, TRADE, CASH},
                                         {TRADE, LEAVE, CASH, CASH, LEAVE, TRADE}};
    static const int left[BUTTONS] = {0, 480, 240}, wide[BUTTONS] = {240, 160, 240};
    for (int i = 0; i < BUTTONS; ++i) {
        memcpy(button[i].abNav, way[i], sizeof way[i]);
        button[i].nX = left[i];
        button[i].nW = wide[i];
    }
    g_aMenuScreens[MENU_SCREEN_BIKE].nCount = BUTTONS;      /* the rest are blanks that would lie over the buttons */
}

/* Before the screen opens: the game has just set up its own two buttons for the bike picked in the showroom. */
void rr95_bike_shop_prepare(void)
{
    MenuControl *button = g_bikeShowcaseControls;
    set_button(TRADE, RR95_SHOP_TRADE, (void *)buy_with_trade, BUTTON_FLAGS, DESCRIPTION);
    set_button(CASH, RR95_SHOP_CASH, (void *)buy_for_cash, BUTTON_FLAGS, DESCRIPTION);
    button[LEAVE].dwCtrlId = EXIT;
    button[TRADE].bEnabled = button[CASH].bEnabled = button[LEAVE].bEnabled = 1;
    button[CASH].nNextScreen = button[TRADE].nNextScreen;
    button[CASH].dwDrawFlags = button[TRADE].dwDrawFlags;
}

char *rr95_bike_shop_text(uint32_t id, int heading)
{
    static char trade[40], cash[40];
    static char no_space[] = "NO ROOM!", question[] = "RIDE IT NOW?", ride[] = "Yes, Ride It", park[] = "No, Park It", blank[] = "";
    bool owned = (id == RR95_SHOP_TRADE || id == RR95_SHOP_CASH) && rr95_owned_find(rr95_owned_bikes(), shown()) >= 0;
    if (heading && id == RR95_SHOP_TRADE) return no_space;
    switch (id) {
    case RR95_SHOP_TRADE: {
        uint32_t price = g_adwBikePrices[shown()], value = trade_value();
        if (owned) return strcpy(trade, "Buy with Trade");
        if (price >= value) snprintf(trade, sizeof trade, "Buy with Trade: $%u", (unsigned)(price - value));
        else snprintf(trade, sizeof trade, "Trade, Get Back: $%u", (unsigned)(value - price));
        return trade;
    }
    case RR95_SHOP_CASH:
        if (owned) return strcpy(cash, "Buy Without Trade");
        snprintf(cash, sizeof cash, "Buy Without Trade: $%u", (unsigned)g_adwBikePrices[shown()]);
        return cash;
    case RR95_SHOP_NOTE:
        return note;
    case RR95_SHOP_LEAVE:
        return heading ? no_space : g_pLocaleStrings[EXIT];
    case RR95_SHOP_RIDE:
        return heading ? question : ride;
    case RR95_SHOP_PARK:
        return heading ? question : park;
    case RR95_SHOP_BLANK:
        return blank;
    }
    return NULL;
}

/* The stat bars of the bike on show. In the showrooms they stay at the top left, below the line of the bike's name,
 * so the eye need not move while the bikes change. On a bike's own page they take the lower corner of the picture across from the description. Both leave the game's own text alone. */
void rr95_bike_shop_stats(uint32_t help_id)
{
    enum { MARGIN = 14, UNDER_NAME = 119, PICTURE_FOOT = 361, FIRST_BIKE = 128, LAST_BIKE = 142 };
    static int place;                           /* its address names this part of the screen to the widescreen code */
    float unused[BIKE_STATS];
    bool right;
    int type, top;
    HDC dc;
    if (g_dwCurrentScreen == MENU_SCREEN_BIKE) {
        if (help_id != DESCRIPTION) return;
        right = !(g_dwBikeShowcaseMessageFlags & DT_RIGHT);
        type = shown();
        top = PICTURE_FOOT - RR95_BIKE_STATS_HIGH;
    } else if (g_dwCurrentScreen == MENU_SCREEN_RAT || g_dwCurrentScreen == MENU_SCREEN_SPORT || g_dwCurrentScreen == MENU_SCREEN_SUPER) {
        const MenuControl *bike = g_pFocusedDialogItem;
        if (help_id || !bike || bike->dwHelpId < FIRST_BIKE || bike->dwHelpId > LAST_BIKE) return;    /* the price has no help id */
        right = false;
        type = TranslateControlId(bike->dwHelpId);
        top = UNDER_NAME;
    } else {
        return;
    }
    if (!rr95_bike_stats(type, unused)) return;
    int left = right ? 640 - MARGIN - RR95_BIKE_STATS_WIDE : MARGIN;
    RECT panel = {left, top, left + RR95_BIKE_STATS_WIDE, top + RR95_BIKE_STATS_HIGH};
    rr95_wide_menu_text(&place, &panel, right ? DT_RIGHT : 0, 0);
    InvalidateWindowArea(NULL, g_pOverlaySurface, &panel);
    if (!IDirectDrawSurface_GetDC(g_pPrimarySurface, &dc)) {
        rr95_bike_stats_draw(dc, type, panel.left, panel.top);
        IDirectDrawSurface_ReleaseDC(g_pPrimarySurface, dc);
    }
    rr95_wide_menu_clear();
}

void rr95_bike_shop_status(char *out, int capacity)
{
    uint32_t cash = cash_now();
    snprintf(out, (size_t)capacity, "  %s   Cash On Hand: $%u   Cash + Trade In Value: $%u   Bike: %s  ", GetPlayerDisplayName(),
             (unsigned)cash, (unsigned)(cash + trade_value()), model(g_abLocalPlayer[PLAYER_BIKE]));
}