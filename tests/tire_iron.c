/* The tire iron's drawings: made from both sets of the riders' drawings, used only for the rider who has it. */
#include "../src/features/tire_iron.h"
#include "owned_weapon_bridge.h"

#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "RECORDS.H"
#include "SKINBLIT.H"
#include "../src/features/tire_iron_pixels.h"

BikerFrame g_aBobBikerFrames[BIKER_FRAME_COUNT];
static struct Rider owner;
static struct Rider *holder;
static int failures, colors = 3;
#define CHECK(x) do { if (!(x)) { fprintf(stderr, "%s:%d: %s\n", __FILE__, __LINE__, #x); ++failures; } } while (0)

void shim_log(const char *format, ...) { (void)format; }
struct Rider *rr95_tire_iron_rider(void) { return holder; }
DWORD __fastcall LookupRiderRemapSlot(struct Rider *rider) { return rider == &owner ? (DWORD)colors : (DWORD)-1; }

enum { FRAMES = 12, SKIN = 33 };
static BYTE pixels[FRAMES][256 * 256];

static void load(int set)
{
    memset(pixels, SKIN, sizeof pixels);
    memset(g_aBobBikerFrames, 0, sizeof g_aBobBikerFrames);
    for (int i = 0; i < FRAMES; ++i)
        g_aBobBikerFrames[iron_frames[set * FRAMES + i].frame] = (BikerFrame){.pPixels = pixels[i], .nWidth = iron_frames[set * FRAMES + i].width, .nHeight = iron_frames[set * FRAMES + i].height};
}

static void check_set(int set)
{
    load(set);
    holder = &owner;
    CHECK(rr95_tire_iron_load());
    for (int i = 0; i < FRAMES; ++i) {
        int frame = iron_frames[set * FRAMES + i].frame, bat = 0, iron = 0, skin = 0;
        const BikerFrame *club = &g_aBobBikerFrames[frame], *drawn = rr95_tire_iron_frame(colors, frame);
        CHECK(drawn && drawn != club && drawn->nWidth == club->nWidth && drawn->nHeight == club->nHeight);
        if (!drawn) continue;
        for (int p = 0; p < club->nWidth * club->nHeight; ++p) {
            CHECK(club->pPixels[p] == SKIN);    /* the club keeps its own drawing */
            if (!drawn->pPixels[p]) ++bat;
            else if (drawn->pPixels[p] == SKIN) ++skin;
            else ++iron;
        }
        CHECK(bat > 5 && iron > 15 && skin > (bat + iron) * 5);
        CHECK(!rr95_tire_iron_frame(colors + 1, frame));
    }
    CHECK(!rr95_tire_iron_frame(colors, 0) && !rr95_tire_iron_frame(colors, 81));
    holder = NULL;
    CHECK(!rr95_tire_iron_frame(colors, iron_frames[0].frame));
}

int main(void)
{
    CHECK(sizeof iron_frames / sizeof *iron_frames == 2 * FRAMES);
    for (int i = 0; i < 2 * FRAMES; ++i) {
        const uint8_t *run = iron_pixels + iron_frames[i].start, *end = run + iron_frames[i].length;
        CHECK(iron_frames[i].frame == iron_frames[i % FRAMES].frame && end <= iron_pixels + sizeof iron_pixels);
        for (; run < end; run += 3 + run[2]) CHECK(run[2] && run[0] < iron_frames[i].height && run[1] + run[2] <= iron_frames[i].width);
        CHECK(run == end);
    }
    check_set(0);
    check_set(1);
    check_set(0);
    /* Drawings of another size, or none: the club stays a club. */
    g_aBobBikerFrames[iron_frames[4].frame].nWidth ^= 1;
    holder = &owner;
    CHECK(!rr95_tire_iron_load() && !rr95_tire_iron_frame(colors, iron_frames[0].frame));
    memset(g_aBobBikerFrames, 0, sizeof g_aBobBikerFrames);
    CHECK(!rr95_tire_iron_load() && !rr95_tire_iron_frame(colors, iron_frames[0].frame));
    if (!failures) puts("The tire iron's drawings in both sizes, and who gets them, checked.");
    return failures ? 1 : 0;
}
