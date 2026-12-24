/* Greasy Pete's Garage on The Street, between Der Panzer Klub and Olley's.
 *
 * The Street pictures come from the player's own game. They are decoded as usual, the two buildings are
 * slid apart, and our own garage picture (tools/garage_art.py) is laid into the gap. The Klub's and
 * Olley's lit pictures take the same path, so their lights keep working. In the doorway stand the bike the
 * player rides and, behind it, the next one they own.
 *
 * The room itself is our own picture too (tools/garage_room.py), one for each bay with the light on. The bikes
 * are the ones the player owns (owned_bikes.c), cut from their showroom pictures; Pete is the mechanic from the game's
 * "wrecked" picture. Their outlines are in garage_bikes.h (tools/garage_bikes.py). */
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "garage.h"
#include "bike_bill.h"
#include "bike_shop.h"
#include "bike_stats.h"
#include "owned_bikes.h"
#include "weapon_shop.h"
#include "../compat/garage_bridge.h"
#include "../compat/display_menu_bridge.h"
#include "../compat/widescreen_bridge.h"
#include "feature_files.h"
#include "full_color_pictures.h"
#include "gamepad_glyphs.h"
#include "widescreen.h"
#include "../shim/shim.h"
#include "../shim/input_source.h"
#include "FRONTEND.H"
#include "MENUINPUT.H"
#include "RESULT.H"
#include "UIRENDER.H"

void shim_log(const char *format, ...);
int __fastcall BikeTypeToLocaleId(BYTE bType);
int __fastcall BikeTypeToModelNameId(BYTE bType);
DWORD __fastcall RestroomGoHome(MenuControl *pControl);
void __fastcall RenderDialogItem(MenuControl *pControl, MenuControl *pFocused);
void __fastcall DrawDialogText(HWND hWnd, char *pszText, UINT nFormat, DWORD dwFlags);
extern HFONT g_pFontPrimary, g_pFontItemBold;
extern HWND g_dwTrackNameWindow;
extern int g_nDialogExtent;

enum { W = 640, H = 480, SKY_ROWS = 190, GROUND_ROW = 415, SKY_REACH = 7, SLOTS = 5 };

/* Keep these in step with tools/garage_art.py. */
static const float left_src[2] = {22, 243}, left_dst[2] = {0, 205};
static const float right_src[2] = {318, 612}, right_dst[2] = {375, 640};
static const float sky_keep[2] = {276, 290};
typedef struct { float x, y, scale, across, slope; } BikePlace; /* across: how much narrower it looks; slope: of its bay */
typedef struct { float top[3], bottom[3]; } Shade; /* blue, green, red */

/* A figure cut from the game's pictures, back part first. A borrowed part is moved from one hub to the other,
 * scaled, sloped and, if painted, given this bike's colour. */
typedef struct {
    const char *picture;
    const short (*outline)[2];
    int count;
    short from[2], to[2];
    float across, down, slope;
    int painted;
    float paint[3];
} Part;
typedef struct { int count; Part parts[3]; short front[2], back[2]; int mirror; float scale; } Bike;
#include "garage_bikes.h"
/* In the doorway on The Street, clear of the game's name and cash strip; the scale is a share of the one in a bay. */
static const BikePlace door_front = {281, 400, 0.60f, 0.92f, -0.26f}, door_back = {239, 389, 0.54f, 0.92f, -0.26f};
static const BikePlace door_alone = {263, 398, 0.62f, 0.92f, -0.26f};
static const BikePlace pete_place = {591, 452, 0.72f, 1, 0};
static const float first_bay = 49, bay_row = 357, bay_step = 96.8f, most_tilt = 0.17f;
/* The bays fan out from where the player stands: further right, a bike is seen more from the front. */
static const float bay_across[SLOTS] = {1, 0.93f, 0.86f, 0.79f, 0.72f}, bay_slope[SLOTS] = {-0.24f, -0.27f, -0.31f, -0.36f, -0.42f};
static const Shade door_lit = {{0.86f, 1.28f, 1.60f}, {0.80f, 1.10f, 1.36f}}, door_dark = {{0.40f, 0.26f, 0.28f}, {0.28f, 0.18f, 0.20f}};
static const Shade bay_lit = {{0.80f, 1.14f, 1.42f}, {0.72f, 0.96f, 1.18f}}, bay_dark = {{0.48f, 0.44f, 0.54f}, {0.42f, 0.37f, 0.44f}};
static const Shade pete_shade = {{0.66f, 0.92f, 1.10f}, {0.44f, 0.50f, 0.68f}};

static uint32_t *art_off, *art_lit, *art_room[SLOTS];
static bool active;

/* The widths are close to the least that keeps each name on one line. */
static MenuControl street[4] = {
    {0, MENU_SCREEN_KLUB, 48, 0, 420, 145, 60, {3,1,0,0,1,3,0,0}, 0x805, 1, {0}, 0, 49, 0x4850},
    {0, MENU_SCREEN_GARAGE, RR95_GARAGE_LABEL, 145, 420, 190, 60, {0,2,1,1,2,0,0,0}, 0x805, 1, {0}, 0, RR95_GARAGE_HELP, 0x4850},
    {0, MENU_SCREEN_OLLEYS, 50, 335, 420, 200, 60, {1,3,2,2,3,1,0,0}, 0x805, 1, {0}, 0, 51, 0x4850},
    {0, 6, 8, 535, 420, 105, 60, {2,0,3,3,0,2,0,0}, 0x805, 1, {0}, (void *)RestroomGoHome, 9, 0x4850},
};
static DWORD __fastcall ride(MenuControl *control);

/* Left and right walk through all six; up and down stay in the column. */
#define BAY(n, x, y, w, left, right, other) \
    {0, MENU_SCREEN_GARAGE, RR95_GARAGE_SLOT + n, x, y, w, 30, {left,right,other,other,right,left,0,0}, 0x805, 1, {0}, (void *)ride, RR95_GARAGE_SLOT_HELP + n, 0x4850}
static MenuControl room[SLOTS + 1] = {
    BAY(0, 0, 420, 213, 5, 1, 3), BAY(1, 213, 420, 213, 0, 2, 4), BAY(2, 426, 420, 214, 1, 3, 5),
    BAY(3, 0, 450, 213, 2, 4, 0), BAY(4, 213, 450, 213, 3, 5, 1),
    {0, MENU_SCREEN_STREET, 56, 426, 450, 214, 30, {4,0,2,2,0,4,0,0}, 0x8806, 1, {0}, 0, RR95_GARAGE_LEAVE_HELP, 0x4850},
};

/* Enter on a bay: that bike is now the one the player races and trades in. */
static DWORD __fastcall ride(MenuControl *control)
{
    if (!rr95_owned_ride((int)(control - room))) return 0;
    for (int bay = 0; bay < SLOTS; ++bay)
        if (&room[bay] != control) RenderDialogItem(&room[bay], control);
    RenderDialogItem(control, control);
    return 0;
}

static void prepare(int screen)
{
    if (screen == MENU_SCREEN_GARAGE) g_aMenuScreens[screen].nFocus = rr95_owned_bikes()->active;
    if (screen == MENU_SCREEN_BIKE) rr95_bike_shop_prepare();
    if (screen == RR95_BILL_SCREEN) rr95_bike_bill_prepare();
    if (screen == MENU_SCREEN_WEAPONS) {
        g_aMenuScreens[screen].nFocus = 0;
        rr95_weapon_shop_prepare();
    }
}

static bool owns(const char *name)
{
    return active && name && (!strcmp(name, "Street") || !strncmp(name, "Street/", 7) || !strncmp(name, "Street+", 7) ||
                              !strncmp(name, "Garage/", 7) || !strncmp(name, "Lost/", 5));
}

static uint32_t *load(const char *file)
{
    char relative[64], path[MAX_PATH * 2];
    uint32_t *pixels = NULL, width = 0, height = 0;
    snprintf(relative, sizeof relative, "rr95data\\GARAGE\\%s", file);
    if (!rr95_exe_path(path, sizeof path, relative) || !rr95_load_premultiplied_png(path, &pixels, &width, &height)) {
        shim_log("garage: cannot load %s", path);
        return NULL;
    }
    if (width == W && height == H) return pixels;
    shim_log("garage: %s is %ux%u, not %dx%d", file, (unsigned)width, (unsigned)height, W, H);
    free(pixels);
    return NULL;
}

static float piecewise(float x, const float *dst, const float *src, int count)
{
    for (int i = 1; i < count; ++i)
        if (x <= dst[i] || i == count - 1)
            return src[i - 1] + (x - dst[i - 1]) * (src[i] - src[i - 1]) / (dst[i] - dst[i - 1]);
    return src[0];
}

static uint32_t between(uint32_t a, uint32_t b, uint32_t t)
{
    uint32_t out = 0;
    for (int shift = 0; shift < 24; shift += 8)
        out |= ((((a >> shift) & 255) * (256 - t) + ((b >> shift) & 255) * t + 128) >> 8) << shift;
    return out;
}

/* Slides the buildings apart. Above the ground the gap is filled from a strip of sky without stars. */
static void spread(const uint32_t *in, uint32_t *out)
{
    const float sky_dst[2] = {left_dst[1] + sky_keep[0] - left_src[1], right_dst[0] - (right_src[0] - sky_keep[1])};
    const float upper_dst[6] = {left_dst[0], left_dst[1], sky_dst[0], sky_dst[1], right_dst[0], right_dst[1]};
    const float upper_src[6] = {left_src[0], left_src[1], sky_keep[0], sky_keep[1], right_src[0], right_src[1]};
    const float lower_dst[4] = {left_dst[0], left_dst[1], right_dst[0], right_dst[1]};
    const float lower_src[4] = {left_src[0], left_src[1], right_src[0], right_src[1]};
    uint16_t from[2][W], part[2][W];
    for (int x = 0; x < W; ++x) {
        for (int lower = 0; lower < 2; ++lower) {
            float at = (lower ? piecewise(x + 0.5f, lower_dst, lower_src, 4) : piecewise(x + 0.5f, upper_dst, upper_src, 6)) - 0.5f;
            if (at < 0) at = 0;
            if (at > W - 1.001f) at = W - 1.001f;
            from[lower][x] = (uint16_t)at;
            part[lower][x] = (uint16_t)((at - (int)at) * 256);
        }
    }
    for (int y = 0; y < H; ++y) {
        const uint32_t *row = in + y * W;
        int lower = y >= GROUND_ROW;
        for (int x = 0; x < W; ++x)
            out[y * W + x] = between(row[from[lower][x]], row[from[lower][x] + 1], part[lower][x]);
    }
    /* The stretched sky would show as streaks: average it down the column, then put the paint grain back. */
    uint32_t seed = 1996;
    for (int x = (int)sky_dst[0]; x < (int)sky_dst[1]; ++x) {
        uint32_t column[SKY_ROWS];
        for (int y = 0; y < SKY_ROWS; ++y) column[y] = out[y * W + x];
        for (int y = 0; y < SKY_ROWS; ++y) {
            int sum[3] = {0, 0, 0};
            for (int d = -SKY_REACH; d <= SKY_REACH; ++d) {
                int at = y + d < 0 ? 0 : y + d >= SKY_ROWS ? SKY_ROWS - 1 : y + d;
                for (int c = 0; c < 3; ++c) sum[c] += (column[at] >> (c * 8)) & 255;
            }
            seed = seed * 1664525u + 1013904223u;
            int grain = (int)(seed >> 24) % 7 - 3;
            uint32_t pixel = 0;
            for (int c = 0; c < 3; ++c) {
                int value = sum[c] / (2 * SKY_REACH + 1) + grain;
                pixel |= (uint32_t)(value < 0 ? 0 : value > 255 ? 255 : value) << (c * 8);
            }
            out[y * W + x] = pixel;
        }
    }
}

static void lay_over(uint32_t *frame, const uint32_t *art)
{
    for (int i = 0; i < W * H; ++i) {
        if (!art[i]) continue;
        uint32_t keep = 255 - (art[i] >> 24), pixel = 0;
        for (int shift = 0; shift < 24; shift += 8) {
            uint32_t value = ((art[i] >> shift) & 255) + (((frame[i] >> shift) & 255) * keep + 127) / 255;
            pixel |= (value > 255 ? 255 : value) << shift;
        }
        frame[i] = pixel;
    }
}

static int by_value(const void *a, const void *b)
{
    float x = *(const float *)a, y = *(const float *)b;
    return (x > y) - (x < y);
}

/* How much of each pixel lies inside a part's outline, from 4 x 4 samples, 0 to 16. */
static void fill_outline(const Part *part, uint8_t *cover)
{
    enum { N = 4, CORNERS = 256 };
    float at[CORNERS][2], crossing[CORNERS];
    int count = part->count < CORNERS ? part->count : CORNERS;
    for (int i = 0; i < count; ++i) {
        float x = part->outline[i][0] - part->from[0], y = part->outline[i][1] - part->from[1];
        at[i][0] = (part->to[0] + x * part->across) * N;
        at[i][1] = (part->to[1] + y * part->down + x * part->across * part->slope) * N;
    }
    memset(cover, 0, W * H);
    for (int row = 0; row < H * N; ++row) {
        float y = row + 0.5f;
        int found = 0;
        for (int i = 0, j = count - 1; i < count; j = i++)
            if ((at[i][1] > y) != (at[j][1] > y))
                crossing[found++] = at[i][0] + (y - at[i][1]) * (at[j][0] - at[i][0]) / (at[j][1] - at[i][1]);
        qsort(crossing, (size_t)found, sizeof *crossing, by_value);
        for (int i = 0; i + 1 < found; i += 2) {
            int first = (int)(crossing[i] + 0.5f), last = (int)(crossing[i + 1] + 0.5f);
            if (first < 0) first = 0;
            if (last > W * N) last = W * N;
            for (int x = first; x < last; ++x) ++cover[row / N * W + x / N];
        }
    }
}

/* The figure as a premultiplied picture, still where it stands in the game's own picture. */
static uint32_t *cut_out(const Bike *bike)
{
    uint32_t *out = calloc(W * H, sizeof *out), *picture = malloc(W * H * sizeof *picture);
    uint8_t *cover = malloc(W * H);
    const char *loaded = NULL;
    for (int p = 0; out && p < bike->count; ++p) {
        const Part *part = &bike->parts[p];
        if (!picture || !cover || ((!loaded || strcmp(loaded, part->picture)) && !rr95_full_color_picture_named(part->picture, picture))) {
            shim_log("garage: cannot read the game's picture %s", part->picture);
            free(out);
            out = NULL;
            break;
        }
        loaded = part->picture;
        fill_outline(part, cover);
        for (int i = 0; i < W * H; ++i) {
            if (!cover[i]) continue;
            float dx = (float)(i % W - part->to[0]), dy = (float)(i / W - part->to[1]), alpha = cover[i] / 16.0f, colour[3];
            float x = dx / part->across + part->from[0], y = (dy - dx * part->slope) / part->down + part->from[1];
            x = x < 0 ? 0 : x > W - 1.01f ? W - 1.01f : x;
            y = y < 0 ? 0 : y > H - 1.01f ? H - 1.01f : y;
            int ix = (int)x, iy = (int)y;
            uint32_t tx = (uint32_t)((x - ix) * 256), ty = (uint32_t)((y - iy) * 256);
            const uint32_t *from = picture + iy * W + ix;
            uint32_t pixel = between(between(from[0], from[1], tx), between(from[W], from[W + 1], tx), ty);
            float top = 0, low = 255;
            for (int c = 0; c < 3; ++c) {
                colour[c] = (float)((pixel >> (c * 8)) & 255);
                if (colour[c] > top) top = colour[c];
                if (colour[c] < low) low = colour[c];
            }
            if (part->painted && top > 0) {
                float much = ((top - low) / top - 0.25f) / 0.3f;
                much = much < 0 ? 0 : much > 1 ? 1 : much;
                for (int c = 0; c < 3; ++c) colour[c] += (top * part->paint[c] - colour[c]) * much;
            }
            uint32_t under = out[i], result = 0;
            for (int c = 0; c < 3; ++c)
                result |= (uint32_t)(((under >> (c * 8)) & 255) * (1 - alpha) + colour[c] * alpha + 0.5f) << (c * 8);
            out[i] = result | (uint32_t)((under >> 24) * (1 - alpha) + 255 * alpha + 0.5f) << 24;
        }
    }
    free(picture);
    free(cover);
    return out;
}

/* Darkens the floor under the line between the two points that touch it. Like put_figure, this paints on a
 * premultiplied layer that is laid over the room later. */
static void ground_shadow(uint32_t *layer, const Bike *figure, BikePlace place, float tilt)
{
    float bx = (float)(figure->back[0] - figure->front[0]) * (figure->mirror ? -place.scale : place.scale);
    float by = (float)(figure->back[1] - figure->front[1]) * place.scale + bx * tilt;
    bx *= place.across;
    float length = bx * bx + by * by;
    for (int y = (int)place.y - 60; y < (int)place.y + 24; ++y) {
        for (int x = 0; x < W; ++x) {
            float px = x + 0.5f - place.x, py = y + 0.5f - place.y;
            float t = (px * bx + py * by) / length;
            t = t < 0 ? 0 : t > 1 ? 1 : t;
            float dx = (px - bx * t) / 26, dy = (py - by * t) / 8, d = dx * dx + dy * dy;
            if (d >= 1) continue;
            uint32_t keep = (uint32_t)(256 * (1 - 0.82f * (1 - d) * (1 - d)));
            layer[y * W + x] = (255 - keep * 255 / 256) << 24;
        }
    }
}

static void put_figure(uint32_t *layer, const uint32_t *cut, const Bike *figure, BikePlace place, const Shade *shade)
{
    enum { N = 4 };
    float scale = place.scale, wide = place.scale * place.across;
    int first = H, last = 0, left = W, right = 0;
    for (int i = 0; i < W * H; ++i)
        if (cut[i] >> 24 > 127) {
            if (i / W < first) first = i / W;
            last = i / W;
        }
    for (int i = 0; i < W * H; ++i)
        if (cut[i] >> 24) {
            if (i % W < left) left = i % W;
            if (i % W > right) right = i % W;
        }
    if (first >= last) return;
    float tilt = 0;
    if (figure->front[0] != figure->back[0]) {      /* a bike: line its tyres up with the bay. Pete stands off screen. */
        float across = (float)(figure->back[0] - figure->front[0]) * (figure->mirror ? -1 : 1);
        tilt = place.slope * place.across - (float)(figure->back[1] - figure->front[1]) / across;
        tilt = tilt < -most_tilt ? -most_tilt : tilt > most_tilt ? most_tilt : tilt;
        ground_shadow(layer, figure, place, tilt);
    }
    for (int y = 0; y < H; ++y) {
        float row = figure->front[1] + (y + 0.5f - place.y) / scale, low = (row - first) / (last - first);
        if (row < first - 50 || row > last + 50) continue;
        low = low < 0 ? 0 : low > 1 ? 1 : low;
        for (int x = 0; x < W; ++x) {
            float column = (x + 0.5f - place.x) / wide;
            column = figure->front[0] + (figure->mirror ? -column : column);
            if (column < left - 4 || column > right + 4) continue;
            float sum[4] = {0, 0, 0, 0};
            for (int s = 0; s < N * N; ++s) {
                float dx = (x + (s % N + 0.5f) / N - place.x) / wide;
                float sx = figure->front[0] + (figure->mirror ? -dx : dx) - 0.5f;
                float sy = figure->front[1] + (y + (s / N + 0.5f) / N - place.y) / scale - dx * tilt - 0.5f;
                if (sx < 0 || sy < 0 || sx >= W - 1 || sy >= H - 1) continue;
                int ix = (int)sx, iy = (int)sy;
                const uint32_t *from = cut + iy * W + ix;
                if (!((from[0] | from[1] | from[W] | from[W + 1]) >> 24)) continue;
                float fx = sx - ix, fy = sy - iy;
                const float weight[4] = {(1 - fx) * (1 - fy), fx * (1 - fy), (1 - fx) * fy, fx * fy};
                for (int k = 0; k < 4; ++k)
                    for (int c = 0; c < 4; ++c) sum[c] += weight[k] * ((from[k / 2 * W + k % 2] >> (c * 8)) & 255);
            }
            float cover = sum[3] / (N * N * 255);
            if (cover <= 0) continue;
            uint32_t *out = layer + y * W + x, pixel = (uint32_t)(255 * cover + (*out >> 24) * (1 - cover) + 0.5f) << 24;
            for (int c = 0; c < 3; ++c) {
                float value = sum[c] / (N * N) * (shade->top[c] * (1 - low) + shade->bottom[c] * low);
                if (value > 255 * cover) value = 255 * cover;
                value += ((*out >> (c * 8)) & 255) * (1 - cover) + 0.5f;
                pixel |= (uint32_t)(value > 255 ? 255 : value) << (c * 8);
            }
            *out = pixel;
        }
    }
}

/* The table follows the showroom's order (title ids 128 to 142), which is not the order of the bike types. */
static const Bike *bike_of(int type)
{
    int at = type < 0 || type > 255 ? -1 : BikeTypeToLocaleId((BYTE)type) - 128;
    return at < 0 || at >= (int)(sizeof bikes / sizeof *bikes) ? NULL : &bikes[at];
}

/* The type of bike in a bay, or -1. */
static int bay_bike(int bay)
{
    int type = rr95_owned_bikes()->bike[bay];
    return type == RR95_NO_BIKE ? -1 : type;
}

/* A bike in its bay, or Pete, on an empty layer. They are slow to draw, so each is drawn once per lamp state. */
static const uint32_t *bike_layer(int bay, int type, int lit)
{
    static struct { int type; uint32_t *cut, *layer[2]; } drawn[SLOTS];
    const Bike *bike = bike_of(type);
    if (!bike) return NULL;
    if (!drawn[bay].cut || drawn[bay].type != type) {
        free(drawn[bay].cut);
        free(drawn[bay].layer[0]);
        free(drawn[bay].layer[1]);
        memset(&drawn[bay], 0, sizeof drawn[bay]);
        drawn[bay].type = type;
        drawn[bay].cut = cut_out(bike);
    }
    if (drawn[bay].cut && !drawn[bay].layer[lit] && (drawn[bay].layer[lit] = calloc(W * H, sizeof(uint32_t))) != NULL) {
        BikePlace place = {first_bay + bay_step * bay, bay_row, bike->scale, bay_across[bay], bay_slope[bay]};
        put_figure(drawn[bay].layer[lit], drawn[bay].cut, bike, place, lit ? &bay_lit : &bay_dark);
    }
    return drawn[bay].layer[lit];
}

static const uint32_t *pete_layer(void)
{
    static uint32_t *layer;
    uint32_t *cut = layer ? NULL : cut_out(mechanic);
    if (cut && (layer = calloc(W * H, sizeof *layer)) != NULL) put_figure(layer, cut, mechanic, pete_place, &pete_shade);
    free(cut);
    return layer;
}

/* "Garage/<bay with the light on, 1 to 5>/<bike in each bay>": the name also keeps the game's picture cache right. */
static bool inside(const char *name, uint32_t *frame)
{
    int bay = 0, bike[SLOTS];
    if (sscanf(name, "Garage/%d/%d,%d,%d,%d,%d", &bay, &bike[0], &bike[1], &bike[2], &bike[3], &bike[4]) != 1 + SLOTS ||
        bay < 1 || bay > SLOTS) return false;
    for (int i = 0; i < W * H; ++i) frame[i] = art_room[bay - 1][i] & 0xffffff;
    for (int i = 0; i < SLOTS; ++i) {           /* each bike's front wheel stands before its neighbour's back wheel */
        const uint32_t *layer = bike_layer(i, bike[i], i == bay - 1);
        if (layer) lay_over(frame, layer);
    }
    if (pete_layer()) lay_over(frame, pete_layer());
    return true;
}

char *rr95_garage_scene(int control_id)
{
    static char name[32];
    int bay = control_id - RR95_GARAGE_SLOT;
    char *shop = rr95_weapon_shop_scene(control_id);
    if (shop) return shop;
    if (!control_id) bay = rr95_owned_bikes()->active;
    if (bay < 0 || bay >= SLOTS) return NULL;
    snprintf(name, sizeof name, "Garage/%d/%d,%d,%d,%d,%d", bay + 1, bay_bike(0), bay_bike(1), bay_bike(2), bay_bike(3), bay_bike(4));
    return name;
}

/* "<the game's name>+<bike being ridden>,<next bike owned, or -1>" for the pictures of The Street. A few names are kept,
 * because the game may still hold one when it asks for the next. */
char *rr95_garage_street(char *scene)
{
    static char names[4][32];
    static unsigned next;
    int ride = rr95_owned_bikes()->active, other = -1;
    if (!active) return scene;
    for (int i = 1; i < SLOTS && other < 0; ++i) other = bay_bike((ride + i) % SLOTS);
    char *name = names[next++ % 4];
    snprintf(name, sizeof names[0], "%s+%d,%d", scene, bay_bike(ride), other);
    return name;
}

/* The bikes in the doorway on an empty layer, kept until other bikes stand there. */
static const uint32_t *door_layer(int front, int back, bool lit)
{
    static uint32_t *cut[2], *layer[2];
    static int type[2] = {-1, -1};
    const int wanted[2] = {back, front};
    for (int n = 0; n < 2; ++n) {
        if (type[n] == wanted[n]) continue;
        const Bike *bike = bike_of(wanted[n]);
        free(cut[n]);
        cut[n] = bike ? cut_out(bike) : NULL;
        type[n] = wanted[n];
        for (int i = 0; i < 2; ++i) {
            free(layer[i]);
            layer[i] = NULL;
        }
    }
    if (!layer[lit] && (layer[lit] = calloc(W * H, sizeof(uint32_t))) != NULL) {
        for (int n = 0; n < 2; ++n) {
            if (!cut[n]) continue;
            BikePlace place = !n ? door_back : cut[0] ? door_front : door_alone;
            place.scale *= bike_of(type[n])->scale;
            put_figure(layer[lit], cut[n], bike_of(type[n]), place, lit ? &door_lit : &door_dark);
        }
    }
    return layer[lit];
}

static bool compose(const char *name, uint32_t *frame);

/* The game asks for each picture twice, in 16-bit and in full colour, and keeps too few of them to walk through
 * the bays without asking again. */
bool rr95_garage_picture(const char *name, uint32_t *frame)
{
    enum { KEPT = 13 };                         /* five on The Street, five bays, three at Lost & Found; the oldest go when the bikes change */
    static struct { char name[32]; uint32_t *pixels; unsigned used; } kept[KEPT];
    static unsigned uses;
    int at = 0;
    if (!owns(name) || !frame) return false;
    for (int i = 0; i < KEPT; ++i) {
        if (kept[i].pixels && !strcmp(kept[i].name, name)) {
            kept[i].used = ++uses;
            memcpy(frame, kept[i].pixels, W * H * sizeof *frame);
            return true;
        }
        if (kept[i].used < kept[at].used) at = i;
    }
    if (!compose(name, frame)) return false;
    if (strlen(name) >= sizeof kept[at].name) return true;
    if (!kept[at].pixels) kept[at].pixels = malloc(W * H * sizeof *frame);
    if (!kept[at].pixels) return true;
    memcpy(kept[at].pixels, frame, W * H * sizeof *frame);
    strcpy(kept[at].name, name);
    kept[at].used = ++uses;
    return true;
}

static bool compose(const char *name, uint32_t *frame)
{
    if (!strncmp(name, "Garage/", 7)) return inside(name, frame);
    if (!strncmp(name, "Lost/", 5)) return rr95_weapon_shop_draw(name, frame);
    char plain[32];
    int front = -1, back = -1;
    snprintf(plain, sizeof plain, "%.*s", (int)strcspn(name, "+"), name);
    if (strchr(name, '+')) sscanf(strchr(name, '+'), "+%d,%d", &front, &back);
    bool lit = !strcmp(plain, "Street/Garage");
    uint32_t *scene = calloc(W * H, sizeof *scene);
    bool ok = scene && rr95_full_color_picture_named("Street", scene) &&
              (lit || !strcmp(plain, "Street") || rr95_full_color_picture_named(plain, scene));
    if (ok) {
        spread(scene, frame);
        lay_over(frame, lit ? art_lit : art_off);
        const uint32_t *bikes_in_door = door_layer(front, back, lit);
        if (bikes_in_door) lay_over(frame, bikes_in_door);
    } else {
        shim_log("garage: cannot read the game's picture for %s", name);
    }
    free(scene);
    return ok;
}

int rr95_garage_screen_image(const char *name, void *frame)
{
    if (!owns(name) || !frame) return 0;
    uint32_t *picture = malloc(W * H * sizeof *picture);
    bool ok = picture && rr95_garage_picture(name, picture);
    uint16_t *out = frame;
    for (int i = 0; ok && i < W * H; ++i)
        out[i] = (uint16_t)((picture[i] >> 9 & 0x7c00) | (picture[i] >> 6 & 0x3e0) | (picture[i] >> 3 & 0x1f));
    free(picture);
    return ok;
}

static char *text(uint32_t id, int heading)
{
    static char label[] = "Greasy Pete's Garage";
    static char help[] = "Your bikes. Pete's mess.";
    static char leave[] = "Back out to where the air is cleaner.";
    static char slot[48], slot_help[192];
    static char empty[] = "Empty";
    if (heading && id >= RR95_GARAGE_SLOT && id <= RR95_GARAGE_LEAVE_HELP) return label;
    if (id >= RR95_GARAGE_SLOT && id < RR95_GARAGE_SLOT + SLOTS) {
        int bay = (int)(id - RR95_GARAGE_SLOT), bike = bay_bike(bay);
        const char *state = bike < 0 ? "" : bay == rr95_owned_bikes()->active ? " (Riding)" : "";
        snprintf(slot, sizeof slot, "%d: %s%s", bay + 1, bike < 0 ? "Empty" : g_pLocaleStrings[BikeTypeToModelNameId((BYTE)bike)], state);
        return slot;
    }
    if (id >= RR95_GARAGE_SLOT_HELP && id < RR95_GARAGE_SLOT_HELP + SLOTS) {
        int bay = (int)(id - RR95_GARAGE_SLOT_HELP), bike = bay_bike(bay);
        if (bike < 0) return empty;
        snprintf(slot_help, sizeof slot_help, "%s", g_pLocaleStrings[BikeTypeToLocaleId((BYTE)bike)]);
        return slot_help;
    }
    switch (id) {
    case RR95_GARAGE_LABEL:
    case RR95_GARAGE_HEADING:
        return label;
    case RR95_GARAGE_HELP:
        return help;
    case RR95_GARAGE_LEAVE_HELP:
        return leave;
    }
    char *weapon = rr95_weapon_shop_text(id, heading);
    if (weapon) return weapon;
    char *bill = rr95_bike_bill_text(id);
    return bill ? bill : rr95_bike_shop_text(id, heading);
}

/* The strip over the menu: at Olley's what the player can spend, in the garage what they ride. The line is as large as
 * it can be without leaving the screen; the game's own size is 32. */
int rr95_garage_status(unsigned flags)
{
    enum { PLAYER_STRIP = 0x800, BIKE_STRIP = 0x100, WIDEST = 616, LARGEST = 32, SMALLEST = 20 };
    static HFONT fonts[LARGEST + 1];
    static char line[160];
    HDC dc;
    LOGFONTA letters;
    if (!active) return 0;
    if (flags & PLAYER_STRIP) {
        bool weapons = g_dwCurrentScreen == MENU_SCREEN_WEAPONS;
        if (g_dwCurrentScreen != MENU_SCREEN_GARAGE && !weapons) return 0;
        DWORD cash;
        memcpy(&cash, g_abLocalPlayer + PLAYER_CASH, sizeof cash);
        snprintf(line, sizeof line, "  %s     %s     Cash: $%lu     %s: %s  ", GetPlayerDisplayName(),
                 g_pLocaleStrings[g_abLocalPlayer[PLAYER_LEVEL] + 91], (unsigned long)cash, weapons ? "Weapon" : "Riding",
                 weapons ? rr95_weapon_shop_carrying() : g_pLocaleStrings[BikeTypeToModelNameId(g_abLocalPlayer[PLAYER_BIKE])]);
    } else if (flags & BIKE_STRIP) {
        rr95_bike_shop_status(line, sizeof line);
    } else {
        return 0;
    }
    if (!GetObjectA(g_pFontPrimary, sizeof letters, &letters) || IDirectDrawSurface_GetDC(g_pPrimarySurface, &dc)) return 0;
    HFONT usual = g_pFontPrimary, fitting = usual;
    HGDIOBJ before = SelectObject(dc, usual);
    for (int size = LARGEST; size >= SMALLEST; --size) {
        SIZE extent = {0, 0};
        letters.lfHeight = size;
        if (size < LARGEST && !fonts[size]) fonts[size] = CreateFontIndirectA(&letters);
        fitting = size < LARGEST && fonts[size] ? fonts[size] : usual;
        SelectObject(dc, fitting);
        if (GetTextExtentPoint32A(dc, line, (int)strlen(line), &extent) && extent.cx <= WIDEST) break;
    }
    SelectObject(dc, before);
    IDirectDrawSurface_ReleaseDC(g_pPrimarySurface, dc);
    g_pFontPrimary = fitting;
    DrawDialogText(g_dwTrackNameWindow, line, 0x4852, flags | 0xc);
    g_pFontPrimary = usual;
    return 1;
}

/* Right of the bars: the button that makes this bike the ride, or that it is the ride already. */
static void ride_prompt(HDC dc, int bay, int x, int middle)
{
    enum { ENTER_KEY = 13, BOTTOM_BUTTON = 1, BADGE = 34 };
    bool riding = bay == rr95_owned_bikes()->active;
    char *words = riding ? "This is your ride" : "Ride this bike";
    if (!riding) {
        RRPadState pad = {0};
        bool keyboard = !rr_input_source_controller();
        uint8_t code = keyboard ? ENTER_KEY : BOTTOM_BUTTON;
        shim_joystick_state(&pad);
        int wide = rr95_gamepad_glyphs_width(code, keyboard, pad.type, BADGE);
        if (wide > 0) rr95_gamepad_glyphs_badge(dc, code, keyboard, pad.type, (RRRect){x, middle - BADGE / 2, (uint32_t)wide, BADGE}, false);
        else words = keyboard ? "Enter: Ride this bike" : "A: Ride this bike";
        x += wide > 0 ? wide + 8 : 0;
    }
    RECT box = {x + 2, middle - 13, x + 240, middle + 15};
    HGDIOBJ font = SelectObject(dc, g_pFontItemBold);
    for (int shadow = 1; shadow >= 0; --shadow) {
        SetTextColor(dc, shadow ? 0 : riding ? 0x7ee08a : 0x80e1e1);     /* green, or the menu's own yellow */
        DrawTextA(dc, words, -1, &box, DT_SINGLELINE | DT_VCENTER | DT_LEFT | DT_NOPREFIX);
        OffsetRect(&box, -2, -2);
    }
    SelectObject(dc, font);
}
/* Called before the game draws a help text or a showroom price. At Olley's that adds the stat bars to it.
 * In the garage it is the bike in the bay with the focus: its name where the game puts the help text, and its stat bars under it. */
static int bike_panel(void *window, uint32_t help_id)
{
    float unused[BIKE_STATS];
    HDC dc;
    if (rr95_bike_bill_draw(window, help_id)) return 1;
    rr95_bike_shop_stats(help_id);
    if (help_id < RR95_GARAGE_SLOT_HELP || help_id >= RR95_GARAGE_SLOT_HELP + SLOTS || !window) return 0;
    int bay = (int)(help_id - RR95_GARAGE_SLOT_HELP), bike = bay_bike(bay);
    if (!rr95_bike_stats(bike, unused)) return 0;
    if (IDirectDrawSurface_GetDC(g_pPrimarySurface, &dc)) return 0;
    char *name = text(help_id, 0);
    RECT line = {0, 0, 300, 0};
    HGDIOBJ font = SelectObject(dc, g_pFontPrimary);
    DrawTextA(dc, name, -1, &line, 0x4c50);
    RECT panel = {8, 122, 8 + RR95_BIKE_STATS_WIDE + 215,
                  122 + line.bottom + 9 + RR95_BIKE_STATS_HIGH};
    /* The game wipes this window's area when the focus moves on, so it has to cover everything drawn here. */
    g_nDialogExtent = panel.right - panel.left;
    MoveWindow(window, panel.left, panel.top, g_nDialogExtent, panel.bottom - panel.top, FALSE);
    rr95_wide_menu_text(window, &panel, 0, 0);
    int mode = SetBkMode(dc, TRANSPARENT);
    line = (RECT){18, 132, 18 + line.right + 2, 132 + line.bottom + 4};
    for (int shadow = 1; shadow >= 0; --shadow) {
        SetTextColor(dc, shadow ? 0 : 0xf0ffde);
        DrawTextA(dc, name, -1, &line, 0x4850);
        OffsetRect(&line, -2, -2);
    }
    rr95_bike_stats_draw(dc, bike, panel.left, panel.bottom - RR95_BIKE_STATS_HIGH);
    ride_prompt(dc, bay, panel.left + RR95_BIKE_STATS_WIDE + 14, panel.bottom - RR95_BIKE_STATS_HIGH / 2);
    SetBkMode(dc, mode);
    SelectObject(dc, font);
    IDirectDrawSurface_ReleaseDC(g_pPrimarySurface, dc);
    rr95_wide_menu_clear();
    return 1;
}

bool rr95_garage_startup(void)
{
    art_off = load("street-off.png");
    art_lit = load("street-lit.png");
    bool rooms = true;
    for (int i = 0; i < SLOTS; ++i) {
        char file[] = "room-1.png";
        file[5] = (char)('1' + i);
        art_room[i] = load(file);
        rooms = rooms && art_room[i];
    }
    if (!art_off || !art_lit || !rooms) {
        shim_log("garage: off, its pictures are missing");
        return false;
    }
    active = true;
    g_aMenuScreens[MENU_SCREEN_STREET].pControls = street;
    g_aMenuScreens[MENU_SCREEN_STREET].nCount = 4;
    g_aMenuScreens[MENU_SCREEN_GARAGE] = (MenuScreenState){SLOTS + 1, room, RR95_GARAGE_HEADING, 0x4850, 0};
    rr95_menu_text_hook = text;
    rr95_menu_help_hook = bike_panel;
    rr95_menu_prepare_hook = prepare;
    rr95_bike_shop_startup();
    rr95_bike_bill_startup();
    rr95_weapon_shop_startup();
    rr95_full_color_picture_hook = rr95_garage_picture;
    rr95_menu_art_skip_hook = owns;
    shim_log("garage: open on The Street");
    return true;
}
