/* The tire iron in the rider's hand. In a race it is the game's club with another look, so the twelve drawings of a rider
 * swinging the club are copied here with the bat taken out and the iron put in (tools/race_art). */
#include "tire_iron.h"
#include "../compat/owned_weapon_bridge.h"

#include <windows.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "RECORDS.H"
#include "SKINBLIT.H"
#include "tire_iron_pixels.h"

void shim_log(const char *format, ...);
DWORD __fastcall LookupRiderRemapSlot(struct Rider *rider);

enum { SETS = 2, DRAWINGS = (int)(sizeof iron_frames / sizeof *iron_frames) / SETS };

static BikerFrame drawn[DRAWINGS];

/* The large or the small set, whichever the game has loaded. */
bool rr95_tire_iron_load(void)
{
    for (int i = 0; i < DRAWINGS; ++i) free(drawn[i].pPixels);
    memset(drawn, 0, sizeof drawn);
    for (int set = 0; set < SETS; ++set) {
        int fits = 0;
        for (int i = 0; i < DRAWINGS; ++i) {
            const BikerFrame *club = &g_aBobBikerFrames[iron_frames[set * DRAWINGS + i].frame];
            fits += club->pPixels && club->nWidth == iron_frames[set * DRAWINGS + i].width && club->nHeight == iron_frames[set * DRAWINGS + i].height;
        }
        if (fits != DRAWINGS) continue;
        for (int i = 0; i < DRAWINGS; ++i) {
            const BikerFrame *club = &g_aBobBikerFrames[iron_frames[set * DRAWINGS + i].frame];
            size_t size = (size_t)club->nWidth * club->nHeight;
            const uint8_t *run = iron_pixels + iron_frames[set * DRAWINGS + i].start, *end = run + iron_frames[set * DRAWINGS + i].length;
            drawn[i] = *club;
            drawn[i].pPixels = malloc(size);
            if (!drawn[i].pPixels) return false;
            memcpy(drawn[i].pPixels, club->pPixels, size);
            for (; run < end; run += 3 + run[2]) memcpy(drawn[i].pPixels + run[0] * club->nWidth + run[1], run + 3, run[2]);
        }
        return true;
    }
    shim_log("tire iron: the riders' drawings are not the ones it was made for, so it looks like the club");
    return false;
}

const struct BikerFrame *rr95_tire_iron_frame(int sprite, int frame)
{
    struct Rider *rider = rr95_tire_iron_rider();
    if (!rider || (int)LookupRiderRemapSlot(rider) != sprite) return NULL;
    for (int i = 0; i < DRAWINGS; ++i)
        if (iron_frames[i].frame == frame) return drawn[i].pPixels ? &drawn[i] : NULL;
    return NULL;
}
