/* The bars that show how good a bike is: speed, handling, toughness and nitro.
 *
 * The numbers come from DATA/BIKESPEC.RSC in the player's own game, the same records the race uses, and every bar
 * is measured against the best bike in that file. The artwork is stat-bars.png (tools/stat_bars.py), our own work. */
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "bike_stats.h"
#include "feature_files.h"
#include "sharp_text.h"
struct Rider;
#include "RACEINIT.H"

void shim_log(const char *format, ...);
extern char g_szGamePath[256];
extern HFONT g_pFontItemBold;

/* Keep these in step with tools/stat_bars.py. On screen everything is 15% smaller than in the artwork. */
enum { UNIT = 4, W = 234 * UNIT, H = 84 * UNIT, SHOWN = 85 /* percent */, BAR_X = 99, BAR_W = 126, BAR_H = 13, ROW_Y = 5, PITCH = 20 };
static const float slant = 0.42f;

/* Words of BikeHandling.an; see the Racer fields from nUnused1C4 on in RECORDS.H. */
enum { GEARS = 2, THROTTLE_POWER = 35, THROTTLE_RISE = 36, BRAKE_POWER = 42, LEAN_IN_TIME = 55, HEALTH = 74 };
enum { NITRO_BOOST = 1, NITRO_SHOTS = 3 };                                  /* words of BikeSpec.adwNitro */
enum { AIR_DRAG = 130, ROLL_DRAG = 8, TICKS = 60, LONGEST = 90 * TICKS };   /* the player's bike in RACERS.C */

static float stats[BIKE_SPEC_COUNT][BIKE_STATS];
static uint32_t *art, *panels[BIKE_SPEC_COUNT];

static int drag(int speed)
{
    return (AIR_DRAG * (speed >> 8) >> 8) + ROLL_DRAG;
}

/* Top speed and the ticks to 60 mph, to 100 mph and from 60 mph to a stop, on a flat straight road with the
 * game's own throttle, gear and drag steps. 100 speed units are 1 mph. */
static void ride(const int *an, int out[4])
{
    int speed = 0, gear = 0, level = 0, power = an[THROTTLE_POWER] * 256, rise = an[THROTTLE_RISE];
    if (rise > 15) rise = 15;
    if (rise < 1) rise = 1;
    out[1] = out[2] = LONGEST;
    for (int tick = 1; tick < LONGEST; ++tick) {
        const int *now = an + GEARS + gear * 4;
        level += power / rise;
        if (level > power) level = power;
        speed += (int)((int64_t)now[1] * level >> 16) - drag(speed);
        if (speed < 100) speed = 100;
        if (now[2] < speed) gear += gear < 5;
        else if (speed < now[3]) gear -= gear > 0;
        if (speed >= 6000 && out[1] == LONGEST) out[1] = tick;
        if (speed >= 10000 && out[2] == LONGEST) out[2] = tick;
    }
    out[0] = speed;
    out[3] = 0;
    for (speed = 6000; speed > 0 && out[3] < LONGEST; ++out[3]) speed += an[BRAKE_POWER] - drag(speed);
}

static bool read_specs(BikeSpec *specs)
{
    char path[MAX_PATH * 2];
    snprintf(path, sizeof path, "%s/DATA/BIKESPEC.RSC", g_szGamePath);
    FILE *file = fopen(path, "rb");
    if (!file) file = fopen("DATA/BIKESPEC.RSC", "rb");
    if (!file) return false;
    int found = 0;
    for (int i = 0; i < BIKE_SPEC_COUNT; ++i) {
        struct { char tag[4]; int id, offset, size, unused[4]; } entry;     /* the archive's index, from 0x50 */
        if (fseek(file, 0x50 + i * (long)sizeof entry, SEEK_SET) || fread(&entry, sizeof entry, 1, file) != 1) break;
        if (memcmp(entry.tag, "CEPS", 4) || entry.id < 1 || entry.id > BIKE_SPEC_COUNT || entry.size != sizeof *specs) break;
        if (fseek(file, entry.offset, SEEK_SET) || fread(&specs[entry.id - 1], sizeof *specs, 1, file) != 1) break;
        ++found;
    }
    fclose(file);
    return found == BIKE_SPEC_COUNT;
}

static bool measure(void)
{
    BikeSpec *specs = calloc(BIKE_SPEC_COUNT, sizeof *specs);
    bool ok = specs && read_specs(specs);
    if (ok) {
        int rides[BIKE_SPEC_COUNT][4], best[4] = {1, LONGEST, LONGEST, LONGEST};
        float top[BIKE_STATS] = {0.001f, 0.001f, 0.001f, 0.001f};
        for (int i = 0; i < BIKE_SPEC_COUNT; ++i) {
            ride(specs[i].handling.an, rides[i]);
            if (rides[i][0] > best[0]) best[0] = rides[i][0];
            for (int k = 1; k < 4; ++k)
                if (rides[i][k] < best[k]) best[k] = rides[i][k];
        }
        for (int i = 0; i < BIKE_SPEC_COUNT; ++i) {
            const int *an = specs[i].handling.an;
            stats[i][BIKE_SPEED] = 0.40f * rides[i][0] / best[0] + 0.20f * best[1] / rides[i][1] +
                                   0.25f * best[2] / rides[i][2] + 0.15f * best[3] / rides[i][3];
            stats[i][BIKE_HANDLING] = an[LEAN_IN_TIME] > 0 ? 1.0f / an[LEAN_IN_TIME] : 0;
            stats[i][BIKE_TOUGHNESS] = (float)an[HEALTH];
            /* 256 is no push at all, so only what is above it counts. */
            stats[i][BIKE_NITRO] = specs[i].adwNitro[NITRO_SHOTS] ? (float)((int)specs[i].adwNitro[NITRO_BOOST] - 256) : 0;
            for (int k = 0; k < BIKE_STATS; ++k) {
                if (stats[i][k] < 0) stats[i][k] = 0;
                if (stats[i][k] > top[k]) top[k] = stats[i][k];
            }
        }
        for (int i = 0; i < BIKE_SPEC_COUNT; ++i) {
            for (int k = 0; k < BIKE_STATS; ++k) stats[i][k] /= top[k];
            shim_log("bike stats: type %d speed %.3f handling %.3f toughness %.3f nitro %.3f", i, stats[i][0], stats[i][1], stats[i][2], stats[i][3]);
        }
    }
    free(specs);
    return ok;
}

bool rr95_bike_stats(int type, float out[BIKE_STATS])
{
    static int state;
    if (!state) {
        state = measure() ? 1 : -1;
        if (state < 0) shim_log("bike stats: cannot read the game's DATA/BIKESPEC.RSC, so no bars are shown");
    }
    if (state < 0 || type < 0 || type >= BIKE_SPEC_COUNT) return false;
    memcpy(out, stats[type], sizeof stats[type]);
    return true;
}

static bool load_art(void)
{
    static bool tried;
    char path[MAX_PATH * 2];
    uint32_t width = 0, height = 0;
    if (tried) return art != NULL;
    tried = true;
    if (rr95_exe_path(path, sizeof path, "rr95data\\GARAGE\\stat-bars.png") &&
        rr95_load_premultiplied_png(path, &art, &width, &height) && width == W && height == H * 3) return true;
    shim_log("bike stats: cannot use %s", path);
    free(art);
    art = NULL;
    return false;
}

/* Premultiplied over premultiplied, with the upper one faded to part / 256. */
static uint32_t over(uint32_t under, uint32_t upper, uint32_t part)
{
    uint32_t keep = 255 - (upper >> 24) * part / 256, out = 0;
    for (int shift = 0; shift < 32; shift += 8) {
        uint32_t value = ((upper >> shift) & 255) * part / 256 + (((under >> shift) & 255) * keep + 127) / 255;
        out |= (value > 255 ? 255 : value) << shift;
    }
    return out;
}

/* The menu keeps a copy of each picture by its address, so every bike has its own. */
static const uint32_t *panel(int type)
{
    float value[BIKE_STATS];
    if (!rr95_bike_stats(type, value) || !load_art()) return NULL;
    if (panels[type]) return panels[type];
    uint32_t *out = malloc((size_t)W * H * sizeof *out);
    if (!out) return NULL;
    for (int y = 0; y < H; ++y) {
        int row = (y - (ROW_Y * UNIT - (PITCH - BAR_H) * UNIT / 2)) / (PITCH * UNIT);
        if (row > BIKE_STATS - 1) row = BIKE_STATS - 1;
        float middle = (ROW_Y + row * PITCH + BAR_H / 2.0f) * UNIT;
        float ragged = (float)((unsigned)(y / 3) * 2654435761u >> 29) * 0.45f;     /* a brush does not stop dead */
        float end = (BAR_X + BAR_W * value[row]) * UNIT - ragged;
        for (int x = 0; x < W; ++x) {
            size_t at = (size_t)y * W + x;
            uint32_t pixel = art[at];
            float left = end - (x + 0.5f + (y + 0.5f - middle) * slant);
            if (value[row] <= 0) {
                pixel = over(pixel, art[(size_t)W * H * 2 + at], 256);
            } else if (value[row] > 0.999f || left > 0) {
                uint32_t paint = art[(size_t)W * H + at];
                pixel = over(pixel, paint, value[row] > 0.999f || left > 1 ? 256 : (uint32_t)(left * 256));
                if (value[row] <= 0.999f && left < 7) {        /* the hot front edge */
                    uint32_t a = (uint32_t)((paint >> 24) * (1 - left / 7) * 0.6f);
                    pixel = over(pixel, a << 24 | a << 16 | (a * 244 / 255) << 8 | a * 214 / 255, 256);
                }
            }
            uint32_t a = pixel >> 24, plain = a << 24;
            for (int shift = 0; a && shift < 24; shift += 8) {
                uint32_t c = ((pixel >> shift) & 255) * 255 / a;
                plain |= (c > 255 ? 255 : c) << shift;
            }
            out[at] = plain;
        }
    }
    return panels[type] = out;
}

bool rr95_bike_stats_draw(void *context, int type, int x, int y)
{
    static const char *const names[BIKE_STATS] = {"Speed", "Handling", "Toughness", "Nitro"};
    HDC dc = context;
    float value[BIKE_STATS];
    const uint32_t *picture = dc ? panel(type) : NULL;
    if (!picture || !rr95_bike_stats(type, value)) return false;
    rr95_sharp_text_image(dc, &(RRRect){x, y, RR95_BIKE_STATS_WIDE, RR95_BIKE_STATS_HIGH}, picture, W, H);
    static HFONT small;
    LOGFONTA letters;
    if (!small && GetObjectA(g_pFontItemBold, sizeof letters, &letters)) {
        letters.lfHeight = letters.lfHeight * SHOWN / 100;
        small = CreateFontIndirectA(&letters);
    }
    HGDIOBJ font = SelectObject(dc, small ? small : g_pFontItemBold);
    int mode = SetBkMode(dc, TRANSPARENT);
    for (int i = 0; i < BIKE_STATS; ++i) {
        int middle = y + (2 * (ROW_Y + i * PITCH) + BAR_H) * SHOWN / 200 + 1;
        RECT box = {x + 10, middle - 12, x + BAR_X * SHOWN / 100 - 2, middle + 12};
        for (int shadow = 1; shadow >= 0; --shadow) {
            SetTextColor(dc, shadow ? 0 : value[i] > 0 ? 0xf0ffde : 0x7c8078);
            DrawTextA(dc, names[i], -1, &box, DT_SINGLELINE | DT_VCENTER | DT_LEFT | DT_NOPREFIX);
            OffsetRect(&box, -2, -2);
        }
    }
    SetBkMode(dc, mode);
    SelectObject(dc, font);
    return true;
}