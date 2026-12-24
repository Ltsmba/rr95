/* The back room of Der Panzer Klub, put together from the player's own copy of the game.
 *
 * The wall is Pearl's, with other corners of the same room to the right and under it and nobody standing in front. The seller
 * is the furious man from the restroom. The metal board, the weapons, the cages and the counter are our own
 * pictures (tools/shop_art/goods.py). */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "weapon_shop_picture.h"
#include "feature_files.h"
#include "full_color_pictures.h"

void shim_log(const char *format, ...);

enum { W = 640, H = 480, SAMPLES = 3, MOST_POINTS = 1024, COUNTER_ROW = 376, GOODS = 3 };

typedef struct { float x, y; } Point;

/* A piece of one of the game's pictures. The outline is in that picture's pixels; `from` lands on `to`. */
typedef struct {
    const char *picture;
    const Point *outline;
    int count;
    bool curved;
    Point from, to;
    float scale;
    bool mirror, upside_down;
    float soft, tone;                           /* how far the edge fades, in screen pixels, and how bright it is */
} Piece;

#define COUNT(a) ((int)(sizeof(a) / sizeof *(a)))
#define BOX(name, x0, y0, x1, y1) static const Point name[] = {{x0, y0}, {x1, y0}, {x1, y1}, {x0, y1}}

/* The wall with the sign, from where Pearl's shoulder ends. */
static const Point sign_outline[] = {{284, -80}, {297, 60}, {315, 165}, {379, 270}, {390, 380}, {370, 480}, {640, 480}, {640, -80}};
BOX(boards, 380, 196, 640, 480);
BOX(corner, 330, -80, 640, 262);
BOX(bricks, 0, 200, 160, 480);
BOX(planks, 470, 250, 640, 480);
#define HOLE(name, x, y, r) static const Point name[] = { \
    {x - r, y - r * 0.41f}, {x - r * 0.41f, y - r}, {x + r * 0.41f, y - r}, {x + r, y - r * 0.41f}, \
    {x + r, y + r * 0.41f}, {x + r * 0.41f, y + r}, {x - r * 0.41f, y + r}, {x - r, y + r * 0.41f}}
HOLE(hole_a, 368, 169, 31);
HOLE(hole_b, 329, 301, 26);
HOLE(hole_c, 295, 50, 29);
HOLE(hole_d, 385, 226, 18);

#define PATCH(picture, outline, fx, fy, tx, ty, scale, mirror, turn, soft, tone) \
    {picture, outline, COUNT(outline), false, {fx, fy}, {tx, ty}, scale, mirror, turn, soft, tone}
static const Piece wall[] = {
    PATCH("Chars/Pearl-F", boards, 640, 196, -8, -20, 0.76f, true, false, 26, 1),
    PATCH("Chars/Pearl-F", boards, 380, 480, 140, -6, 0.76f, false, true, 26, 1),
    PATCH("Chars/Pearl-F", boards, 640, 196, 120, 170, 0.76f, true, false, 26, 1),
    PATCH("Chars/Pearl-F", boards, 380, 196, -30, 166, 0.76f, false, false, 26, 1),
    PATCH("Chars/Pearl-F", boards, 380, 196, 270, 196, 0.76f, false, false, 30, 1),
    PATCH("Chars/Pearl-F", boards, 640, 196, 424, 128, 0.80f, true, false, 26, 1),
    PATCH("Chars/Axle-N", corner, 330, 0, 446, -4, 0.68f, false, false, 26, 1),
    PATCH("Chars/Pearl-N", bricks, 0, 200, 534, 150, 0.70f, false, false, 26, 1),
    PATCH("Chars/Pearl-F", planks, 470, 480, 430, 214, 0.90f, false, true, 26, 1),
    PATCH("Chars/Pearl-F", sign_outline, 300, 0, 270, 0, 0.65f, false, false, 16, 1),
    PATCH("Chars/Axle-H", hole_a, 368, 169, 262, 214, 0.65f, false, false, 7, 1),
    PATCH("Chars/Axle-H", hole_b, 329, 301, 442, 330, 0.65f, false, false, 7, 1),
    PATCH("Chars/Axle-H", hole_d, 385, 226, 604, 318, 0.65f, true, false, 5, 1),
    PATCH("Chars/Axle-H", hole_c, 295, 50, 40, 140, 0.65f, false, false, 7, 1),
};

static const Point seller_outline[] = {
    {224, 110}, {223, 98}, {227, 76}, {238, 62}, {250, 50}, {263, 40}, {277, 34}, {296, 30}, {325, 30}, {350, 33}, {358, 40}, {359, 50}, {357, 60},
    {362, 72}, {367, 73}, {373, 65}, {381, 60}, {390, 64}, {396, 74}, {400, 88}, {405, 104}, {411, 122}, {410, 134}, {406, 140}, {414, 155}, {422, 167},
    {434, 170}, {455, 180}, {480, 194}, {498, 210}, {508, 222}, {518, 245}, {525, 268}, {525, 290}, {520, 310}, {512, 328}, {270, 328}, {240, 314},
    {227, 305}, {220, 290}, {216, 277}, {217, 268}, {222, 252}, {245, 243}, {262, 240}, {265, 236}, {285, 244}, {286, 262}, {288, 277}, {318, 281},
    {330, 272}, {318, 264}, {304, 254}, {289, 240}, {275, 225}, {263, 210}, {260, 211}, {250, 208}, {238, 197}, {229, 180}, {225, 160}, {222, 141},
    {232, 137}, {234, 130}, {229, 119}};
enum { SELLER_LEFT = 210, SELLER_TOP = 24, SELLER_WIDE = 320, SELLER_HIGH = 306, FIST_RIGHT = 291, FIST_TOP = 230 };
static const Piece seller = {"Restroom/Rest5", seller_outline, COUNT(seller_outline), true, {SELLER_LEFT, SELLER_TOP}, {4, 179}, 0.70f, false, false, 0, 1};

/* The lamp over the counter, and one over each weapon: where, how wide, and what it does to the wall. Red, green, blue. */
static const float lamp_color[3] = {1, 0.769f, 0.408f}, spot_gain[3] = {0.95f, 0.68f, 0.34f}, spot_add[3] = {30, 17, 3};
static const struct { Point at, reach; } spots[GOODS] = {{{349, 240}, {62, 125}}, {{451, 240}, {96, 130}}, {{578, 225}, {66, 120}}};

static uint32_t *board, *counter;
static uint32_t *goods[GOODS][2], *cages[GOODS][2];     /* club, chain and tire iron, dim and lit; the club has no cage */

static uint32_t *load(const char *file)
{
    char relative[64], path[1024];
    uint32_t *pixels = NULL, width = 0, height = 0;
    snprintf(relative, sizeof relative, "rr95data\\SHOP\\%s", file);
    if (!rr95_exe_path(path, sizeof path, relative) || !rr95_load_premultiplied_png(path, &pixels, &width, &height)) {
        shim_log("weapon shop: cannot load %s", relative);
        return NULL;
    }
    if (width == W && height == H) return pixels;
    shim_log("weapon shop: %s is %ux%u, not %dx%d", file, (unsigned)width, (unsigned)height, W, H);
    free(pixels);
    return NULL;
}

static float clamp(float value, float low, float high)
{
    return value < low ? low : value > high ? high : value;
}

/* The outline on the screen; a curved one runs smoothly through its points. */
static int place_outline(const Piece *piece, Point *out)
{
    enum { STEPS = 8 };
    int count = 0, steps = piece->curved ? STEPS : 1;
    float across = piece->mirror ? -piece->scale : piece->scale, down = piece->upside_down ? -piece->scale : piece->scale;
    for (int i = 0; i < piece->count; ++i) {
        const Point *p = piece->outline;
        int n = piece->count;
        Point a = p[(i + n - 1) % n], b = p[i], c = p[(i + 1) % n], d = p[(i + 2) % n];
        for (int k = 0; k < steps && count < MOST_POINTS; ++k) {
            float t = (float)k / steps, t2 = t * t, t3 = t2 * t;
            float x = 0.5f * (2 * b.x + (c.x - a.x) * t + (2 * a.x - 5 * b.x + 4 * c.x - d.x) * t2 + (3 * b.x - a.x - 3 * c.x + d.x) * t3);
            float y = 0.5f * (2 * b.y + (c.y - a.y) * t + (2 * a.y - 5 * b.y + 4 * c.y - d.y) * t2 + (3 * b.y - a.y - 3 * c.y + d.y) * t3);
            out[count++] = (Point){piece->to.x + (x - piece->from.x) * across, piece->to.y + (y - piece->from.y) * down};
        }
    }
    return count;
}

static int by_value(const void *a, const void *b)
{
    float x = *(const float *)a, y = *(const float *)b;
    return (x > y) - (x < y);
}

/* How much of each pixel is inside the outline, 0 to 1, moved by (dx, dy). */
static void fill(const Point *at, int count, float dx, float dy, float *cover)
{
    enum { N = 4 };
    float crossing[MOST_POINTS];
    memset(cover, 0, W * H * sizeof *cover);
    for (int row = 0; row < H * N; ++row) {
        float y = (row + 0.5f) / N - dy;
        int found = 0;
        for (int i = 0, j = count - 1; i < count; j = i++)
            if ((at[i].y > y) != (at[j].y > y))
                crossing[found++] = at[i].x + dx + (y - at[i].y) * (at[j].x - at[i].x) / (at[j].y - at[i].y);
        qsort(crossing, (size_t)found, sizeof *crossing, by_value);
        for (int i = 0; i + 1 < found; i += 2) {
            int first = (int)clamp(crossing[i] * N + 0.5f, 0, W * N), last = (int)clamp(crossing[i + 1] * N + 0.5f, 0, W * N);
            for (int x = first; x < last; ++x) cover[row / N * W + x / N] += 1.0f / (N * N);
        }
    }
}

/* Three running averages, close to a round blur. Past the edge of the screen the last value goes on. */
static void soften(float *map, float *spare, float radius)
{
    int reach = (int)(radius / 2 + 0.5f);
    if (reach < 1) return;
    for (int pass = 0; pass < 6; ++pass) {
        bool rows = pass % 2 == 0;
        int lines = rows ? H : W, length = rows ? W : H, step = rows ? 1 : W, next = rows ? W : 1;
        for (int line = 0; line < lines; ++line) {
            const float *in = map + line * next;
            float *out = spare + line * next, sum = 0;
            for (int d = -reach; d <= reach; ++d) sum += in[(d < 0 ? 0 : d >= length ? length - 1 : d) * step];
            for (int i = 0; i < length; ++i) {
                out[i * step] = sum / (2 * reach + 1);
                int gone = i - reach, come = i + reach + 1;
                sum += in[(come >= length ? length - 1 : come) * step] - in[(gone < 0 ? 0 : gone) * step];
            }
        }
        memcpy(map, spare, W * H * sizeof *map);
    }
}

/* The piece's colour at this pixel of the screen, averaged over a few samples. Red, green, blue. */
static void sample(const Piece *piece, const uint32_t *picture, int x, int y, float out[3])
{
    out[0] = out[1] = out[2] = 0;
    for (int s = 0; s < SAMPLES * SAMPLES; ++s) {
        float sx = (x + (s % SAMPLES + 0.5f) / SAMPLES - piece->to.x) / piece->scale, sy = (y + (s / SAMPLES + 0.5f) / SAMPLES - piece->to.y) / piece->scale;
        sx = clamp(piece->from.x + (piece->mirror ? -sx : sx) - 0.5f, 0, W - 1.01f);
        sy = clamp(piece->from.y + (piece->upside_down ? -sy : sy) - 0.5f, 0, H - 1.01f);
        int ix = (int)sx, iy = (int)sy;
        float fx = sx - ix, fy = sy - iy;
        const uint32_t *p = picture + iy * W + ix;
        const float weight[4] = {(1 - fx) * (1 - fy), fx * (1 - fy), (1 - fx) * fy, fx * fy};
        for (int k = 0; k < 4; ++k)
            for (int c = 0; c < 3; ++c) out[c] += weight[k] * ((p[k / 2 * W + k % 2] >> (16 - 8 * c)) & 255);
    }
    for (int c = 0; c < 3; ++c) out[c] *= piece->tone / (SAMPLES * SAMPLES);
}

typedef struct { float *scene, *cover, *spare; uint32_t *picture; const char *loaded; } Desk;

static bool open_picture(Desk *desk, const char *name)
{
    if (desk->loaded && !strcmp(desk->loaded, name)) return true;
    desk->loaded = rr95_full_color_picture_named(name, desk->picture) ? name : NULL;
    if (!desk->loaded) shim_log("weapon shop: cannot read the game's picture %s", name);
    return desk->loaded != NULL;
}

static bool lay_piece(Desk *desk, const Piece *piece)
{
    Point at[MOST_POINTS];
    if (!open_picture(desk, piece->picture)) return false;
    int count = place_outline(piece, at);
    fill(at, count, 0, 0, desk->cover);
    soften(desk->cover, desk->spare, piece->soft);
    for (int i = 0; i < W * H; ++i) {
        float cover = clamp((desk->cover[i] - 0.5f) * 2, 0, 1), color[3];     /* gone by the outline, so the picture's own edge never shows */
        if (piece->soft < 1) cover = desk->cover[i];
        if (cover <= 0) continue;
        cover = cover * cover * (3 - 2 * cover);
        sample(piece, desk->picture, i % W, i / W, color);
        for (int c = 0; c < 3; ++c) desk->scene[i * 3 + c] += (color[c] - desk->scene[i * 3 + c]) * cover;
    }
    return true;
}

/* The man himself, falling into purple shade to the left and below, with a dark rim that hides the restroom. The second
 * time only his fist, which rests on the counter. */
static bool lay_seller(Desk *desk, bool fist)
{
    static const float light[3] = {1.06f, 1.0f, 0.95f}, shade[3] = {0.36f, 0.25f, 0.52f};
    Point at[MOST_POINTS];
    float *core = malloc(W * H * sizeof *core);
    if (!core || !open_picture(desk, seller.picture)) {
        free(core);
        return false;
    }
    int count = place_outline(&seller, at);
    if (!fist) {
        fill(at, count, 9, 5, desk->cover);
        soften(desk->cover, desk->spare, 11);
        for (int i = 0; i < W * H * 3; ++i) desk->scene[i] *= 1 - 0.6f * desk->cover[i / 3];
    }
    fill(at, count, 0, 0, desk->cover);
    memcpy(core, desk->cover, W * H * sizeof *core);
    soften(core, desk->spare, 3);
    for (int i = 0; i < W * H; ++i) {
        float cover = clamp(core[i] * 2.4f - 0.95f, 0, 1), color[3];
        if (cover <= 0 || desk->cover[i] <= 0) continue;
        float x = (i % W - seller.to.x) / seller.scale, y = (i / W - seller.to.y) / seller.scale;
        if (fist && (x > FIST_RIGHT - SELLER_LEFT || y < FIST_TOP - SELLER_TOP || i / W >= COUNTER_ROW)) continue;
        float dark = clamp((1 - x / SELLER_WIDE) * 0.35f + clamp(y / SELLER_HIGH - 0.45f, 0, 1) * 0.88f, 0, 1);
        float rim = 1 - 0.40f * clamp(1.6f - core[i] * 1.6f, 0, 1);
        sample(&seller, desk->picture, i % W, i / W, color);
        for (int c = 0; c < 3; ++c) {
            float value = color[c] * (light[c] + (shade[c] - light[c]) * dark) * rim * 1.12f;
            desk->scene[i * 3 + c] += (value - desk->scene[i * 3 + c]) * cover;
        }
    }
    free(core);
    return true;
}

static float glow(float x, float y, Point at, Point reach)
{
    float dx = (x - at.x) / reach.x, dy = (y - at.y) / reach.y;
    return expf(-(dx * dx + dy * dy));
}

static void light_wall(float *scene, int lit)
{
    for (int i = 0; i < W * H; ++i) {
        float x = i % W + 0.5f, y = i / W + 0.5f, *pixel = scene + i * 3;
        float room = glow(x, y, (Point){380, 170}, (Point){360, 250}) * (lit ? 0.80f : 1);
        for (int c = 0; c < 3; ++c) {
            pixel[c] = pixel[c] * 1.28f * (0.40f + 0.60f * room * (0.55f + 0.75f * lamp_color[c])) + 14 * lamp_color[c] * room;
            if (!lit) continue;
            float spot = glow(x, y, spots[lit - 1].at, spots[lit - 1].reach);
            pixel[c] = pixel[c] * (1 + spot * spot_gain[c]) + spot * spot_add[c];
        }
        float ex = (x - W / 2) / (W / 2), ey = (y - H / 2) / (H / 2), edge = clamp(sqrtf(ex * ex + ey * ey) - 0.62f, 0, 1);
        for (int c = 0; c < 3; ++c) pixel[c] *= 1.12f * (1 - 0.42f * edge);
    }
}

static void lay_over(float *scene, const uint32_t *art)
{
    for (int i = 0; i < W * H; ++i) {
        float keep = 1 - (art[i] >> 24) / 255.0f;
        for (int c = 0; c < 3; ++c) scene[i * 3 + c] = scene[i * 3 + c] * keep + ((art[i] >> (16 - 8 * c)) & 255);
    }
}

bool rr95_weapon_shop_picture(int lit, unsigned locked, uint32_t *frame)
{
    if (!counter || !frame || lit < 0 || lit > GOODS) return false;
    Desk desk = {malloc(W * H * 3 * sizeof(float)), malloc(W * H * sizeof(float)), malloc(W * H * sizeof(float)), malloc(W * H * sizeof(uint32_t)), NULL};
    bool ok = desk.scene && desk.cover && desk.spare && desk.picture;
    for (int i = 0; ok && i < W * H; ++i) {     /* the plaster where no piece reaches */
        desk.scene[i * 3] = 62;
        desk.scene[i * 3 + 1] = 56;
        desk.scene[i * 3 + 2] = 86;
    }
    for (int i = 0; ok && i < COUNT(wall); ++i) ok = lay_piece(&desk, &wall[i]);
    if (ok) {
        lay_over(desk.scene, board);
        light_wall(desk.scene, lit);
        for (int i = 0; i < GOODS; ++i) lay_over(desk.scene, goods[i][lit == i + 1]);
        for (int i = 0; i < GOODS; ++i)
            if (locked >> (i + 1) & 1 && cages[i][0]) lay_over(desk.scene, cages[i][lit == i + 1]);
        ok = lay_seller(&desk, false);
    }
    if (ok) {
        lay_over(desk.scene, counter);
        ok = lay_seller(&desk, true);
    }
    uint32_t seed = 1996;
    for (int i = 0; ok && i < W * H; ++i) {
        seed = seed * 1664525u + 1013904223u;
        float grain = (float)(seed >> 24) / 255 * 3 - 1.5f;                     /* the paint grain of the game's pictures */
        uint32_t pixel = 0;
        for (int c = 0; c < 3; ++c) pixel = pixel << 8 | (uint32_t)clamp(desk.scene[i * 3 + c] + grain + 0.5f, 0, 255);
        frame[i] = pixel;
    }
    free(desk.scene);
    free(desk.cover);
    free(desk.spare);
    free(desk.picture);
    return ok;
}

bool rr95_weapon_shop_picture_startup(void)
{
    static const char *const files[GOODS][2] = {{"club-dim.png", "club-lit.png"}, {"chain-dim.png", "chain-lit.png"}, {"iron-dim.png", "iron-lit.png"}};
    static const char *const cage_files[GOODS][2] = {{NULL, NULL}, {"chain-cage-dim.png", "chain-cage-lit.png"}, {"iron-cage-dim.png", "iron-cage-lit.png"}};
    bool all = true;
    for (int i = 0; i < GOODS * 2; ++i)
        if (cage_files[i / 2][i % 2]) all = (cages[i / 2][i % 2] = load(cage_files[i / 2][i % 2])) != NULL && all;
    for (int i = 0; i < GOODS * 2; ++i) all = (goods[i / 2][i % 2] = load(files[i / 2][i % 2])) != NULL && all;
    board = load("board.png");
    counter = load("counter.png");
    return all && board && counter;
}
