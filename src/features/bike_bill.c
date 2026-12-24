/* When a repair bill or a fine is more than the player's cash, spare bikes are sold to pay it. The game's own result
 * message, over the same "wrecked" or "busted" picture, then lists what was sold instead of ending the career. */
#include "bike_bill.h"
#include "owned_bikes.h"
#include "../compat/owned_bikes_bridge.h"
#include "../compat/widescreen_bridge.h"

#include <windows.h>
#include <stdio.h>
#include <string.h>

#include "FRONTEND.H"
#include "MENUINPUT.H"
#include "RESULT.H"
#include "UIRENDER.H"

int __fastcall BikeTypeToModelNameId(BYTE bType);
void __fastcall InvalidateWindowArea(HWND hWnd, LPDIRECTDRAWSURFACE pSource, const RECT *pRect);
extern MenuControl g_ResultMessageControl;
extern BYTE g_abLocalPlayer[32];
extern DWORD g_adwBikePrices[RR95_BIKE_TYPES];
extern HFONT g_pFontPrimary;
extern int g_nDialogExtent;

/* Text ids outside the game's own string table. */
enum { BILL_LINE = 0x474300, BILL_TITLE, BILL_LIST, BILL_HOPELESS };
enum { GAME_OVER = 198, SHOW_HELP = 4, LEVEL_NAMES = 91, HEADING = 0x4850 };
enum { INK = 0xf0ffde, COST = 0x5a8cff, MONEY = 0x7ee08a, TOTAL = 0x80e1e1 };     /* white, light orange, green, the menus' yellow */

static struct { uint32_t bill, cash, left; int busted, count; uint8_t riding, level, sold[RR95_BAYS]; } sale;
static bool open_for_business, hopeless;
static DWORD usual_flags, usual_help;

static uint32_t cash_now(void)
{
    uint32_t cash;
    memcpy(&cash, g_abLocalPlayer + PLAYER_CASH, sizeof cash);
    return cash;
}

static const char *model(uint8_t type) { return g_pLocaleStrings[BikeTypeToModelNameId(type)]; }

int rr95_bike_bill_pay(uint32_t bill, int busted)
{
    if (!open_for_business) return 0;
    const RROwnedBikes *owned = rr95_owned_bikes();
    int bikes = 0;
    for (int bay = 0; bay < RR95_BAYS; ++bay) bikes += owned->bike[bay] != RR95_NO_BIKE;
    sale.bill = bill;
    sale.cash = cash_now();
    sale.busted = busted;
    sale.riding = g_abLocalPlayer[PLAYER_BIKE];
    sale.level = g_abLocalPlayer[PLAYER_LEVEL];
    sale.count = rr95_owned_cover(bill, (const uint32_t *)g_adwBikePrices, sale.sold);
    sale.left = cash_now();
    hopeless = !sale.count && bikes > 1;
    if (!sale.count) return 0;
    g_ResultMessageControl.dwCtrlId = BILL_LINE;
    return 1;
}

/* The same screen also shows the game's own messages, which have no title and no list. */
void rr95_bike_bill_prepare(void)
{
    MenuControl *message = &g_ResultMessageControl;
    if (message->dwCtrlId == GAME_OVER && hopeless) message->dwCtrlId = BILL_HOPELESS;
    hopeless = false;
    bool ours = message->dwCtrlId == BILL_LINE;
    message->dwFlags = ours ? usual_flags | SHOW_HELP : usual_flags;
    message->dwHelpId = ours ? BILL_LIST : usual_help;
    g_aMenuScreens[RR95_BILL_SCREEN].nTextId = ours ? BILL_TITLE : 0;
    g_aMenuScreens[RR95_BILL_SCREEN].dwFlags = ours ? HEADING : 0;
}

char *rr95_bike_bill_text(uint32_t id)
{
    static char line[96], list[] = "", one[] = "Bike Sold to Cover Costs", more[] = "Bikes Sold to Cover Costs";
    static char no_use[] = "Selling every spare bike still won't cover it.\nGame over, man!";
    switch (id) {
    case BILL_LINE:
        if (sale.count == 1) snprintf(line, sizeof line, "You couldn't cover the %s, so Pete sold a bike.", sale.busted ? "fine" : "repairs");
        else snprintf(line, sizeof line, "You couldn't cover the %s, so Pete sold %d bikes.", sale.busted ? "fine" : "repairs", sale.count);
        return line;
    case BILL_TITLE: return sale.count == 1 ? one : more;
    case BILL_LIST: return list;
    case BILL_HOPELESS: return no_use;
    }
    return NULL;
}

/* The menus' half-dark backdrop is too bright under columns of coloured figures. */
static void darken(HDC dc, const RECT *box)
{
    HDC black = CreateCompatibleDC(dc);
    BITMAPINFO one = {.bmiHeader = {.biSize = sizeof one.bmiHeader, .biWidth = 1, .biHeight = 1, .biPlanes = 1, .biBitCount = 32}};
    void *pixel;                                /* starts out zero, which is black */
    HBITMAP dot = black ? CreateDIBSection(dc, &one, DIB_RGB_COLORS, &pixel, NULL, 0) : NULL;
    if (dot) {
        HGDIOBJ before = SelectObject(black, dot);
        GdiAlphaBlend(dc, box->left, box->top, box->right - box->left, box->bottom - box->top, black, 0, 0, 1, 1,
                      (BLENDFUNCTION){AC_SRC_OVER, 0, 140, 0});
        SelectObject(black, before);
        DeleteObject(dot);
    }
    if (black) DeleteDC(black);
}

static void put(HDC dc, const char *text, RECT box, UINT side, COLORREF ink)
{
    OffsetRect(&box, 2, 2);
    for (int shadow = 1; shadow >= 0; --shadow) {
        SetTextColor(dc, shadow ? 0 : ink);
        DrawTextA(dc, text, -1, &box, DT_SINGLELINE | DT_VCENTER | DT_NOPREFIX | side);
        OffsetRect(&box, -2, -2);
    }
}

static void row(HDC dc, RECT *box, const char *what, char sign, uint32_t amount, COLORREF ink, COLORREF amount_ink)
{
    char money[24];
    if (sign) snprintf(money, sizeof money, "%c$%u", sign, (unsigned)amount);
    else snprintf(money, sizeof money, "$%u", (unsigned)amount);
    put(dc, what, *box, DT_LEFT, ink);
    put(dc, money, *box, DT_RIGHT, amount_ink);
    OffsetRect(box, 0, box->bottom - box->top);
}

bool rr95_bike_bill_draw(void *window, uint32_t help_id)
{
    enum { LEFT = 100, TOP = 132, WIDE = 440, ROW = 34, EDGE = 18, RULE = 12 };
    char what[96];
    HDC dc;
    if (help_id != BILL_LIST || !window) return false;
    RECT panel = {LEFT, TOP, LEFT + WIDE, TOP + 2 * 10 + (sale.count + 3) * ROW + RULE};
    g_nDialogExtent = WIDE;
    MoveWindow(window, panel.left, panel.top, WIDE, panel.bottom - panel.top, FALSE);
    rr95_wide_menu_text(window, &panel, 0, 0x100);
    InvalidateWindowArea(NULL, g_pOverlaySurface, &panel);
    if (IDirectDrawSurface_GetDC(g_pPrimarySurface, &dc)) {
        rr95_wide_menu_clear();
        return true;
    }
    darken(dc, &panel);
    int mode = SetBkMode(dc, TRANSPARENT);
    HGDIOBJ font = SelectObject(dc, g_pFontPrimary);
    RECT box = {panel.left + EDGE, panel.top + 10, panel.right - EDGE, panel.top + 10 + ROW};
    if (sale.busted) snprintf(what, sizeof what, "Fine: %s", g_pLocaleStrings[sale.level + LEVEL_NAMES]);
    else snprintf(what, sizeof what, "Repairs: %s", model(sale.riding));
    row(dc, &box, what, '-', sale.bill, INK, COST);
    row(dc, &box, "Your cash", '+', sale.cash, INK, INK);
    for (int i = 0; i < sale.count; ++i) {
       snprintf(what, sizeof what, "Sold %s Bike", model(sale.sold[i]));
        row(dc, &box, what, '+', g_adwBikePrices[sale.sold[i]] / 2, INK, MONEY);
    }
    RECT rule = {box.left, box.top + RULE / 2 - 1, box.right, box.top + RULE / 2 + 1};
    FillRect(dc, &rule, GetStockObject(LTGRAY_BRUSH));
    OffsetRect(&box, 0, RULE);
    row(dc, &box, "You pocket", 0, sale.left, TOTAL, TOTAL);
    SelectObject(dc, font);
    SetBkMode(dc, mode);
    IDirectDrawSurface_ReleaseDC(g_pPrimarySurface, dc);
    rr95_wide_menu_clear();
    return true;
}

void rr95_bike_bill_startup(void)
{
    usual_flags = g_ResultMessageControl.dwFlags;
    usual_help = g_ResultMessageControl.dwHelpId;
    open_for_business = true;
}