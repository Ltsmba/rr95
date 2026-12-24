// Renders the inside of Greasy Pete's Garage. Everything here is our own; no game art is used. The game itself
// adds the player's bike and Pete, both cut from the player's own pictures (see garage_bikes.py).
// Driven by garage_room.py, which draws the flat decals, compiles this file and mixes the lamp layers.
//
//   room <x0> <y0> <x1> <y1> <scale> <samples> <wall.raw> <floor.raw> <out.raw>
//
// The window is given in pixels of the 640x480 screen. Output: float32, 6 layers of RGB per pixel:
// layer 0 is always on (Pete's lamp, the moon, the gloom), layers 1-5 are the lamps over the five bays.
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <algorithm>
#include <vector>

struct V { float x, y, z; };
static inline V v(float x, float y, float z) { return {x, y, z}; }
static inline V operator+(V a, V b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
static inline V operator-(V a, V b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
static inline V operator*(V a, float k) { return {a.x * k, a.y * k, a.z * k}; }
static inline V operator*(V a, V b) { return {a.x * b.x, a.y * b.y, a.z * b.z}; }
static inline float dot(V a, V b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
static inline float len(V a) { return sqrtf(dot(a, a)); }
static inline V norm(V a) { return a * (1 / std::max(len(a), 1e-9f)); }
static inline V mix(V a, V b, float t) { return a * (1 - t) + b * t; }
static inline float mix(float a, float b, float t) { return a + (b - a) * t; }
static inline float clamp(float x, float a = 0, float b = 1) { return x < a ? a : x > b ? b : x; }
static inline float step(float a, float b, float x) { x = clamp((x - a) / (b - a)); return x * x * (3 - 2 * x); }
static inline float hyp(float a, float b) { return sqrtf(a * a + b * b); }
static inline float smin(float a, float b, float k) { float h = std::max(k - fabsf(a - b), 0.0f) / k; return std::min(a, b) - h * h * k * 0.25f; }
static inline float smax(float a, float b, float k) { return -smin(-a, -b, k); }
static V srgb(int r, int g, int b) { return {powf(r / 255.f, 2.2f), powf(g / 255.f, 2.2f), powf(b / 255.f, 2.2f)}; }

static inline float hash(int x, int y, int z) {
    unsigned h = (unsigned)x * 374761393u + (unsigned)y * 668265263u + (unsigned)z * 2147483647u;
    h = (h ^ (h >> 13)) * 1274126177u; h ^= h >> 16;
    return (h & 0xffffff) / 16777215.f;
}
static float noise(V p) {
    int x = (int)floorf(p.x), y = (int)floorf(p.y), z = (int)floorf(p.z);
    float a = p.x - x, b = p.y - y, c = p.z - z;
    a = a * a * (3 - 2 * a); b = b * b * (3 - 2 * b); c = c * c * (3 - 2 * c);
    float r = 0;
    for (int i = 0; i < 8; ++i)
        r += hash(x + (i & 1), y + (i >> 1 & 1), z + (i >> 2)) * (i & 1 ? a : 1 - a) * (i & 2 ? b : 1 - b) * (i & 4 ? c : 1 - c);
    return r;
}
static float fbm(V p, int octaves = 4) {
    float r = 0, k = 0.5f;
    for (int i = 0; i < octaves; ++i) { r += k * noise(p); p = p * 2.03f + v(7.1f, 3.7f, 1.9f); k *= 0.5f; }
    return r / (1 - k * 2 + k);
}

// ---- shapes -------------------------------------------------------------------------------------------------
static inline float ball(V p, V c, float r) { return len(p - c) - r; }
static inline float egg(V p, V c, V r) { p = p - c; V a = v(p.x / r.x, p.y / r.y, p.z / r.z), b = v(a.x / r.x, a.y / r.y, a.z / r.z); float k = len(a); return k * (k - 1) / std::max(len(b), 1e-6f); }
static inline float box(V p, V c, V h, float r = 0) {
    p = p - c; float x = fabsf(p.x) - h.x + r, y = fabsf(p.y) - h.y + r, z = fabsf(p.z) - h.z + r;
    return len(v(std::max(x, 0.f), std::max(y, 0.f), std::max(z, 0.f))) + std::min(std::max(x, std::max(y, z)), 0.f) - r;
}
static inline float rod(V p, V a, V b, float ra, float rb) { V q = p - a, d = b - a; float t = clamp(dot(q, d) / dot(d, d)); return len(q - d * t) - mix(ra, rb, t); }
static inline float rod(V p, V a, V b, float r) { return rod(p, a, b, r, r); }
static inline float can(V p, V c, float r, float h, float e = 0.01f) { p = p - c; float a = hyp(p.x, p.z) - r + e, b = fabsf(p.y) - h + e; return std::min(std::max(a, b), 0.f) + hyp(std::max(a, 0.f), std::max(b, 0.f)) - e; }
static inline float ring(V p, V c, float R, float r) { p = p - c; return hyp(hyp(p.x, p.z) - R, p.y) - r; }
static inline V rx(V p, float a) { float s = sinf(a), c = cosf(a); return {p.x, c * p.y - s * p.z, s * p.y + c * p.z}; }
static inline V ry(V p, float a) { float s = sinf(a), c = cosf(a); return {c * p.x + s * p.z, p.y, -s * p.x + c * p.z}; }
static inline V rz(V p, float a) { float s = sinf(a), c = cosf(a); return {c * p.x - s * p.y, s * p.x + c * p.y, p.z}; }
static inline float seg2(float x, float y, float ax, float ay, float bx, float by) { x -= ax; y -= ay; bx -= ax; by -= ay; float t = clamp((x * bx + y * by) / (bx * bx + by * by)); return hyp(x - bx * t, y - by * t); }

enum Mat { FLOOR, BACK, SIDE, ROOF, BEAM, SHADE, BULB, CORD, WOOD, ENGINE, STEEL, RUBBER, DRUM, TIN, CAGE, PBULB, CRATE, REDTIN, FRAME };
struct Hit { float d; int m; int i; };
static inline void put(Hit &h, float d, int m, int i = 0) { if (d < h.d) h = {d, m, i}; }

// ---- the camera and the bays; garage.c and garage_room.py use the same numbers -----------------------------------
static const float FOCAL = 450, HORIZON = 212, EYE_Y = 1.6f;
static const float WALL_Z = 7.6f, LEFT_X = -4.35f, RIGHT_X = 4.05f, ROOF_Y = 3.35f;
static const float BAY_X = -3.079f, BAY_STEP = 1.068f, BAY_Z = 4.9f, SLANT_X = 0.54f, SLANT_Z = 0.84f;
static V lamp_at(int i) { return v(BAY_X + BAY_STEP * i + 0.34f, 2.65f + 0.03f * (i % 2), 5.25f); }
static const V PETE_LAMP = {2.62f, 2.42f, 4.75f};
static const float WIN_X0 = 0.35f, WIN_X1 = 1.45f, WIN_Y0 = 1.55f, WIN_Y1 = 2.45f;

// ---- the garage ---------------------------------------------------------------------------------------------
static void tyre(V p, V c, float R, float r, Hit &h) {
    V q = p - c; float a = atan2f(q.z, q.x);
    put(h, ring(p, c, R, r) + .008f * step(.3f, .8f, sinf(a * 34 + q.y * 30)) * step(R * .9f, R + r * .7f, hyp(q.x, q.z)), RUBBER);
}

static Hit scene(V p) {
    Hit h = {1e9f, FLOOR, 0};
    put(h, p.y, FLOOR);
    put(h, WALL_Z - p.z, BACK);
    put(h, p.x - LEFT_X, SIDE); put(h, RIGHT_X - p.x, SIDE, 1);
    put(h, ROOF_Y - p.y, ROOF);
    // Rafters and posts.
    if (p.y > 2.6f) {
        for (int i = 0; i < 3; ++i) put(h, box(rz(p - v(0, 3.17f, 4.6f + 1.25f * i), .012f * (i - 1)), v(0, 0, 0), v(6, .10f, .075f), .012f), BEAM, i);
        for (int i = 0; i < 4; ++i) put(h, box(p, v(-3.3f + 2.2f * i, 3.30f, 5.5f), v(.055f, .09f, 5), .01f), BEAM, 4 + i);
    }
    if (p.z > 6.7f) {
        put(h, box(p, v(-2.05f, 1.7f, 7.52f), v(.085f, 1.8f, .10f), .012f), BEAM, 8);
        put(h, box(p, v(1.92f, 1.7f, 7.52f), v(.085f, 1.8f, .10f), .012f), BEAM, 9);
        // The window frame.
        float cx = (WIN_X0 + WIN_X1) / 2, cy = (WIN_Y0 + WIN_Y1) / 2, hx = (WIN_X1 - WIN_X0) / 2, hy = (WIN_Y1 - WIN_Y0) / 2;
        float f = std::max(box(p, v(cx, cy, 7.58f), v(hx + .07f, hy + .07f, .07f), .01f), -box(p, v(cx, cy, 7.5f), v(hx, hy, .5f)));
        f = std::min(f, std::min(box(p, v(cx, cy, 7.58f), v(.022f, hy, .03f)), box(p, v(cx, cy + .02f, 7.58f), v(hx, .022f, .03f))));
        put(h, f, FRAME);
        // Shelf with paint tins and jars.
        put(h, box(rz(p - v(-1.05f, 1.62f, 7.42f), -.02f), v(0, 0, 0), v(.86f, .022f, .17f), .006f), WOOD, 3);
        for (int i = 0; i < 9; ++i) {
            float r = .052f + .035f * hash(i, 3, 3), t = .07f + .07f * hash(i, 4, 3), x = -1.78f + .19f * i;
            put(h, can(p, v(x, 1.65f + t, 7.40f + .04f * hash(i, 1, 1)), r, t), hash(i, 9, 2) > .5f ? TIN : REDTIN, i);
        }
        // Junk along the back wall.
        tyre(p, v(-3.55f, .13f, 7.05f), .25f, .125f, h); tyre(p, v(-3.52f, .37f, 7.08f), .25f, .125f, h); tyre(p, v(-3.58f, .61f, 7.03f), .24f, .12f, h);
        tyre(p, v(-3.50f, .84f, 7.06f), .235f, .115f, h);
        for (int i = 0; i < 2; ++i) {
            V c = v(-.25f + .80f * i, .48f, 7.05f); float rib = .010f * cosf(clamp((p.y - .48f) / .16f, -1.5f, 1.5f) * 6.283f) ;
            put(h, can(p, c, .275f - rib, .48f, .02f), DRUM, i);
        }
        put(h, box(ry(p - v(-1.30f, .24f, 7.05f), .25f), v(0, 0, 0), v(.36f, .24f, .24f), .01f), CRATE);
        put(h, box(ry(p - v(-1.38f, .64f, 7.08f), -.15f), v(0, 0, 0), v(.25f, .16f, .20f), .01f), CRATE, 1);
        tyre(rx(p - v(1.45f, .40f, 7.28f), 1.35f), v(0, 0, 0), .27f, .12f, h);
        tyre(rx(p - v(2.55f, 2.55f, 7.47f), 1.57f), v(0, 0, 0), .26f, .09f, h);
        put(h, rod(p, v(-2.55f, 0, 6.95f), v(-2.42f, 1.75f, 7.5f), .02f), WOOD, 5);     // a broom
        put(h, box(rz(p - v(-2.56f, .09f, 6.93f), -.07f), v(0, 0, 0), v(.17f, .10f, .045f), .02f), CRATE, 3);
    }
    // Lamps over the bays.
    if (p.y > 2.4f)
        for (int i = 0; i < 5; ++i) {
            V c = lamp_at(i); if (fabsf(p.x - c.x) > .7f) continue;
            V q = rz(p - c, i == 3 ? .22f : i == 1 ? -.07f : 0);
            float r = hyp(q.x, q.z), y = q.y;
            float shell = std::max(fabsf(r - (.235f - .95f * std::max(y, 0.f))) * .72f - .010f, std::max(-y, y - .19f));
            put(h, std::min(shell, can(q, v(0, .20f, 0), .055f, .045f)), SHADE, i);
            put(h, ball(q, v(0, .045f, 0), .062f), BULB, i);
            put(h, rod(p, c + v(0, .22f, 0), v(c.x, ROOF_Y, c.z), .010f), CORD);
        }
    // Pete's caged work light on a hook.
    {
        V q = p - PETE_LAMP; float n = len(q);
        if (n < .6f) {
            put(h, egg(q, v(0, 0, 0), v(.055f, .075f, .055f)), PBULB);
            for (int i = 0; i < 3; ++i) { V r = ry(q, i * 1.047f); put(h, std::max(fabsf(hyp(r.x, r.y * .72f) - .093f) - .006f, fabsf(r.z) - .007f), CAGE); }
            put(h, ring(q, v(0, 0, 0), .093f, .007f), CAGE);
            put(h, rod(q, v(0, .12f, 0), v(.01f, .30f, 0), .036f, .030f), CAGE, 1);
        } else put(h, n - .45f, CAGE);
        put(h, rod(p, PETE_LAMP + v(.01f, .28f, 0), v(PETE_LAMP.x + .12f, ROOF_Y, PETE_LAMP.z), .012f), CORD);
    }
    // The bench: thick planks, a drawer front, an engine in bits, an oil can.
    V floor_p = p; p = p - v(-.30f, 0, 2.35f);
    float bench = box(p, v(3.35f, .6f, 4.55f), v(1.55f, 1.0f, .85f));
    if (bench < .3f) {
        for (int i = 0; i < 4; ++i) put(h, box(p, v(3.40f + .015f * (i % 2), .855f + .004f * i, 4.21f + .20f * i), v(1.30f, .038f, .095f), .010f), WOOD, 10 + i);
        put(h, box(p, v(3.42f, .70f, 4.20f), v(1.24f, .10f, .03f), .008f), WOOD, 20);
        put(h, box(p, v(2.20f, .41f, 4.20f), v(.062f, .41f, .062f), .008f), WOOD, 21);
        put(h, box(p, v(2.20f, .41f, 4.80f), v(.062f, .41f, .062f), .008f), WOOD, 22);
        put(h, box(p, v(3.40f, .20f, 4.52f), v(1.24f, .025f, .30f), .008f), WOOD, 23);
        put(h, box(ry(p - v(2.68f, .36f, 4.42f), .2f), v(0, 0, 0), v(.24f, .14f, .17f), .02f), REDTIN, 30);       // tool box
        put(h, rod(p, v(2.52f, .55f, 4.40f), v(2.84f, .55f, 4.46f), .018f), STEEL);
        V q = p - v(2.68f, .90f, 4.42f); q = ry(q, .35f);
        put(h, box(q, v(0, .085f, 0), v(.21f, .085f, .13f), .04f), ENGINE);
        put(h, rod(q, v(-.09f, .08f, -.10f), v(-.09f, .08f, -.165f), .072f), ENGINE, 1);
        put(h, rod(q, v(.10f, .07f, -.10f), v(.10f, .07f, -.155f), .050f), STEEL, 1);
        for (int s = -1; s <= 1; s += 2) {
            V c = rz(q - v(s * .075f, .13f, 0), s * .42f);
            float fin = .088f + .020f * step(-.2f, .4f, sinf(c.y * 210.f));
            put(h, std::max(hyp(c.x, c.z) - fin, fabsf(c.y - .10f) - .095f) * .7f, ENGINE, 2);
            put(h, can(c, v(0, .215f, 0), .070f, .028f, .015f), STEEL, 2);
        }
        put(h, smin(can(p, v(2.28f, .955f, 4.32f), .052f, .062f), rod(p, v(2.28f, 1.0f, 4.32f), v(2.20f, 1.17f, 4.30f), .016f, .005f), .03f), REDTIN, 31);
        put(h, can(p, v(3.02f, .955f, 4.18f), .044f, .066f), TIN, 32);
        put(h, box(ry(p - v(2.42f, .91f, 4.16f), .5f), v(0, 0, 0), v(.10f, .012f, .012f)), STEEL, 3);
        put(h, ring(p, v(2.95f, .905f, 4.45f), .06f, .012f), STEEL, 4);
    } else put(h, bench, WOOD);
    p = floor_p;
    // Odds and ends on the floor.
    put(h, can(p, v(-4.05f, .16f, 5.35f), .15f, .16f), TIN, 40);
    put(h, rod(p, v(-.62f, .02f, 3.72f), v(-.40f, .02f, 3.80f), .018f), STEEL, 5);          // dropped parts
    put(h, ring(p, v(.95f, .015f, 3.80f), .055f, .014f), STEEL, 6);
    put(h, box(ry(p - v(.62f, .012f, 3.66f), .7f), v(0, 0, 0), v(.10f, .010f, .014f)), STEEL, 7);
    if (p.x < -3.0f) {
        put(h, box(ry(p - v(-3.95f, .20f, 6.05f), .3f), v(0, 0, 0), v(.26f, .20f, .22f), .01f), CRATE, 4);
        put(h, can(p, v(-3.92f, .50f, 6.05f), .075f, .10f), REDTIN, 33);
    }
    return h;
}

// ---- pictures drawn by garage_room.py ---------------------------------------------------------------------------
struct Decal { int w = 0, h = 0; std::vector<unsigned char> px; };
static Decal wall_art, floor_art;
static bool read(Decal &d, const char *path) {
    FILE *f = fopen(path, "rb"); int size[2];
    if (!f || fread(size, 4, 2, f) != 2) return false;
    d.w = size[0]; d.h = size[1]; d.px.resize((size_t)d.w * d.h * 4);
    bool ok = fread(d.px.data(), 1, d.px.size(), f) == d.px.size(); fclose(f); return ok;
}
static float sample(const Decal &d, float x, float y, V &c) {
    x = x * d.w - .5f; y = y * d.h - .5f; int i = (int)floorf(x), j = (int)floorf(y);
    if (i < 0 || j < 0 || i >= d.w - 1 || j >= d.h - 1) return 0;
    x -= i; y -= j; float s[4] = {0, 0, 0, 0};
    for (int k = 0; k < 4; ++k) {
        const unsigned char *q = &d.px[((size_t)(j + k / 2) * d.w + i + k % 2) * 4];
        float w = (k % 2 ? x : 1 - x) * (k / 2 ? y : 1 - y) * q[3] / 255.f;
        for (int n = 0; n < 3; ++n) s[n] += w * powf(q[n] / 255.f, 2.2f);
        s[3] += w;
    }
    if (s[3] > 0) c = v(s[0] / s[3], s[1] / s[3], s[2] / s[3]);
    return s[3];
}

// ---- colours ------------------------------------------------------------------------------------------------
struct Look { V colour; float gloss, shine, bump, scale; };

static Look look(const Hit &h, V p, V &n) {
    Look l = {v(.2f, .2f, .2f), 0, 20, 0, 20};
    float big = fbm(p * 1.3f), mid = fbm(p * 5.f), fine = fbm(p * 23.f, 3);
    switch (h.m) {
    case FLOOR: {
        l.colour = mix(srgb(74, 64, 58), srgb(128, 112, 92), clamp(mid * 1.1f - .1f + .3f * (fine - .5f)));
        float crack = fabsf(fbm(p * 1.1f + v(9, 0, 4), 5) - .5f);
        l.colour = l.colour * mix(.35f, 1.f, step(.0f, .012f, crack));
        V c; float a = sample(floor_art, (p.x + 5) / 10, 1 - (p.z - 3) / 5, c);
        bool paint = c.x + c.y + c.z > .25f, number = paint && c.z > .22f;
        a *= paint ? step(number ? .20f : .30f, number ? .36f : .52f, fbm(p * 7.f + v(3, 1, 8), 5)) * .9f : 1.f;
        if (a > 0) l.colour = mix(l.colour, c * (.75f + .5f * fine), a);
        float oil = step(.56f, .68f, fbm(v(p.x * 1.5f + 4.3f, 2, p.z * 1.9f + 1.7f), 5));
        l.colour = mix(l.colour, srgb(20, 14, 16), oil * (number && a > .5f ? .35f : .86f));
        l.gloss = .10f + .9f * oil; l.shine = 26 + 60 * oil; l.bump = .010f * (1 - oil * .8f); l.scale = 14;
        break;
    }
    case BACK: case SIDE: {
        float u = h.m == BACK ? p.x : p.z, y = p.y;
        if (h.m == BACK && y < 1.38f + .05f * sinf(u * 3)) {
            // Bricks below.
            float row = floorf(y / .115f), x = u / .30f + .5f * ((int)row & 1), col = floorf(x);
            float ex = fabsf(x - col - .5f) * .30f, ey = fabsf(y / .115f - row - .5f) * .115f;
            float mortar = std::max(step(.135f, .147f, ex), step(.044f, .055f, ey));
            float tone = hash((int)col, (int)row, 3);
            V brick = mix(srgb(92, 44, 36), srgb(148, 82, 54), tone * .7f + .4f * (fine - .3f));
            if (tone > .9f) brick = srgb(50, 36, 38);
            l.colour = mix(brick, srgb(84, 76, 70), mortar * .8f);
            n = norm(n + v(step(.12f, .15f, ex) * (x - col > .5f ? .5f : -.5f), step(.04f, .057f, ey) * (y / .115f - row > .5f ? .6f : -.6f), 0));
            l.bump = .02f; l.scale = 20;
        } else {
            // Warped planks above and on the side walls.
            float x = u / .21f, col = floorf(x), ex = fabsf(x - col - .5f), tone = hash((int)col, 7, h.m);
            float grain = fbm(v(u * 34.f + col * 5, y * 1.9f, col), 4);
            l.colour = mix(srgb(70, 50, 38), srgb(136, 104, 72), clamp(tone * .55f + grain * .75f - .2f));
            l.colour = l.colour * mix(1.f, .12f, step(.455f, .485f, ex));
            float peel = step(.50f, .56f, fbm(v(u * 2.3f, y * 1.5f, 5), 5));
            l.colour = mix(l.colour, srgb(84, 104, 92) * (.6f + .7f * grain), peel * .7f * (h.m == BACK ? 1.f : .7f));
            n = norm(n + v(0, 0, 0) + (h.m == BACK ? v((tone - .5f) * .16f, 0, 0) : v(0, 0, (tone - .5f) * .16f)));
            l.bump = .012f; l.scale = 26;
        }
        if (h.m == BACK) {
            V c; float a = sample(wall_art, (p.x - LEFT_X) / (RIGHT_X - LEFT_X), 1 - p.y / ROOF_Y, c);
            if (a > 0) l.colour = mix(l.colour, c * (.6f + .6f * mid), a);
        }
        float drip = step(.52f, .72f, fbm(v(u * 7.f, y * .8f, 11), 4)) * step(.4f, 2.6f, y);
        l.colour = l.colour * (1 - .55f * drip) * mix(.45f, 1.f, step(0.f, .9f, y + .5f * big));
        l.gloss = .05f;
        break;
    }
    case ROOF: {
        float rib = sinf(p.x * 40);
        l.colour = mix(srgb(62, 58, 62), srgb(126, 66, 34), step(.42f, .62f, mid)) * .8f;
        n = norm(n + v(rib * .6f, 0, 0)); l.gloss = .12f; l.bump = .01f; break;
    }
    case BEAM: case FRAME: {
        float g = fbm(v(p.x * (h.i < 4 ? 2 : 24), p.y * (h.i > 7 ? 2 : 24), p.z * (h.i > 3 && h.i < 8 ? 2 : 24)), 4);
        l.colour = mix(srgb(46, 30, 24), srgb(122, 86, 56), g); l.gloss = .08f; l.bump = .012f; l.scale = 30; break;
    }
    case WOOD: {
        float g = fbm(v(p.x * 2.4f + h.i, p.y * 26, p.z * 30), 4);
        l.colour = mix(srgb(58, 34, 22), srgb(166, 112, 66), g);
        l.colour = mix(l.colour, srgb(24, 14, 14), step(.50f, .64f, fbm(p * 4.f + v(h.i, 0, 0))) * .8f);
        l.gloss = .25f; l.shine = 24; l.bump = .012f; l.scale = 28; break;
    }
    case CRATE: {
        float y = p.y / .105f, e = fabsf(y - floorf(y) - .5f);
        l.colour = mix(srgb(82, 56, 34), srgb(160, 118, 72), fbm(v(p.x * 3, p.y * 30, p.z * 3))) * mix(1.f, .15f, step(.42f, .48f, e)); l.bump = .01f; break;
    }
    case SHADE: { bool inside = false; l.colour = mix(srgb(44, 74, 58), srgb(120, 62, 34), step(.45f, .65f, mid)); (void)inside; l.gloss = .5f; l.shine = 34; break; }
    case CORD: case CAGE: l.colour = h.i ? srgb(150, 78, 24) : srgb(66, 60, 58); l.gloss = .5f; break;
    case ENGINE: l.colour = mix(srgb(84, 80, 84), srgb(46, 32, 30), step(.40f, .66f, mid)); l.gloss = .9f; l.shine = 26; l.bump = .010f; l.scale = 40; break;
    case STEEL: l.colour = mix(srgb(138, 134, 140), srgb(92, 54, 34), step(.5f, .7f, mid)); l.gloss = 1.4f; l.shine = 44; break;
    case RUBBER: l.colour = mix(srgb(28, 26, 30), srgb(66, 56, 52), mid * .8f); l.gloss = .22f; l.shine = 14; break;
    case DRUM: l.colour = mix(h.i ? srgb(38, 74, 88) : srgb(146, 66, 28), srgb(76, 40, 26), step(.44f, .60f, fbm(p * 3.4f, 5))); l.gloss = .4f; l.shine = 22; l.bump = .008f; break;
    case TIN: { float w = hash(h.i, 6, 6); l.colour = mix(mix(srgb(112, 106, 100), srgb(76, 98, 74), w), srgb(74, 40, 26), step(.48f, .64f, mid)); l.gloss = .6f; break; }
    case REDTIN: { float w = hash(h.i, 2, 6); l.colour = mix(h.i >= 30 ? srgb(158, 32, 24) : mix(srgb(162, 60, 30), srgb(164, 124, 40), w), srgb(56, 30, 24), step(.50f, .68f, mid)); l.gloss = .7f; break; }
    }
    // Decades of grease.
    if (h.m != FLOOR) l.colour = l.colour * mix(.55f, 1.1f, step(.25f, .65f, big));
    return l;
}

static V normal(V p, float e) {
    const V k[4] = {v(1, -1, -1), v(-1, -1, 1), v(-1, 1, -1), v(1, 1, 1)}; V n = v(0, 0, 0);
    for (int i = 0; i < 4; ++i) n = n + k[i] * scene(p + k[i] * e).d;
    return norm(n);
}
static float shadow(V p, V to, float soft) {
    V d = to - p; float far = len(d); d = d * (1 / far); float r = 1, t = .03f;
    for (int i = 0; i < 60 && t < far - .12f; ++i) {
        Hit h = scene(p + d * t);
        if (h.m == BULB || h.m == PBULB || h.m == CAGE) { t += .05f; continue; }
        if (h.d < .0008f) return 0;
        r = std::min(r, soft * h.d / t); t += clamp(h.d * .85f, .008f, .5f);
    }
    return r * r * (3 - 2 * r);
}
static float hollow(V p, V n) {
    float o = 0, k = 1;
    for (int i = 1; i <= 5; ++i) { float s = .035f * i * i * .55f; o += k * std::max(0.f, s - scene(p + n * s).d); k *= .72f; }
    return clamp(1 - 1.7f * o);
}

static const V MOON_AT = {2.35f, 4.35f, 10.6f};
static float moonlight(V p, V n) {
    V d = MOON_AT - p; float t = (WALL_Z - .02f - p.z) / d.z; if (t < 0) return 0;
    float x = p.x + d.x * t, y = p.y + d.y * t, e = .03f;
    float in = step(WIN_X0 - e, WIN_X0 + e, x) * step(WIN_X1 + e, WIN_X1 - e, x) * step(WIN_Y0 - e, WIN_Y0 + e, y) * step(WIN_Y1 + e, WIN_Y1 - e, y);
    if (in <= 0) return 0;
    return in * std::max(dot(n, norm(d)), 0.f) * shadow(p + n * .01f, p + d * (t * .97f), 14);
}
static const V WARM = {1.f, .60f, .25f}, YELLOW = {1.f, .66f, .28f}, MOON = {.26f, .42f, .62f};

static void trace(float sx, float sy, V *out) {
    V o = v(0, EYE_Y, 0), d = norm(v((sx - 320) / FOCAL, (HORIZON - sy) / FOCAL, 1));
    float t = 2.6f; Hit h = {0, FLOOR, 0};
    for (int i = 0; i < 220 && t < 14; ++i) { h = scene(o + d * t); if (h.d < .0006f * t) break; t += h.d * .72f; }
    V p = o + d * t, eye = d * -1.f;
    for (int i = 0; i < 6; ++i) out[i] = v(0, 0, 0);
    if (h.m == BULB) { out[h.i + 1] = v(3.2f, 2.3f, 1.2f); out[0] = v(.05f, .035f, .03f); }
    else if (h.m == PBULB) out[0] = v(3.2f, 2.2f, 1.1f);
    else {
        V n = normal(p, .002f);
        float occ = hollow(p, n);
        {
            Look l = look(h, p, n);
            if (l.bump > 0) {
                float e = .012f, b = fbm(p * l.scale, 3); V q = p * l.scale;
                V g = v(fbm(q + v(e * l.scale, 0, 0), 3) - b, fbm(q + v(0, e * l.scale, 0), 3) - b, fbm(q + v(0, 0, e * l.scale), 3) - b) * (l.bump / e);
                n = norm(n - (g - n * dot(g, n)) * 1.6f);
            }
            bool glass = h.m == BACK && p.x > WIN_X0 && p.x < WIN_X1 && p.y > WIN_Y0 && p.y < WIN_Y1;
            // The gloom: violet from above, a little rust from below.
            V gloom = mix(v(.050f, .030f, .034f), v(.046f, .040f, .066f), n.y * .5f + .5f);
            V c = l.colour * gloom * (occ * 1.6f);
            V a = PETE_LAMP + v(-.02f, -.02f, -.16f) - p; float far = len(a); a = a * (1 / far);
            float k = std::max(dot(n, a), 0.f); if (k > 0) k *= shadow(p + n * .012f, PETE_LAMP + v(-.02f, -.02f, -.16f), 10);
            float fall = 1.f / (.30f + far * far * .75f);
            float spec = powf(std::max(dot(n, norm(a + eye)), 0.f), l.shine) * l.gloss * (k > 0);
            c = c + (l.colour * (k * 2.7f) + v(1, 1, 1) * (spec * k * .9f)) * WARM * fall;
            float m = moonlight(p, n);
            c = c + (l.colour * 1.0f + v(1, 1, 1) * (l.gloss * .30f)) * MOON * (m * .85f);
            if (glass) {
                float dirt = fbm(p * 6.f, 5), y = (p.y - WIN_Y0) / (WIN_Y1 - WIN_Y0);
                c = mix(srgb(44, 62, 92), srgb(112, 140, 150), y * .8f) * mix(1.1f, .18f, step(.35f, .72f, dirt));
                float ang = atan2f(p.y - 2.18f, p.x - .72f), r = hyp(p.x - .72f, p.y - 2.18f);          // a cracked pane
                if (r < .30f && p.x < .88f && p.y > 1.98f && fabsf(sinf(ang * 3.5f + sinf(r * 20) * .3f)) < .045f / std::max(r * 6, .3f)) c = c + srgb(150, 170, 170) * .5f;
            }
            out[0] = c;
            for (int i = 0; i < 5; ++i) {
                V at = lamp_at(i) + v(0, .02f, 0), b = at - p; float r = len(b); b = b * (1 / r);
                float cone = step(.895f, .972f, b.y);                      // straight down, soft edge
                float spill = .045f * step(.0f, .6f, b.y);
                float f = std::max(dot(n, b), 0.f) * (cone + spill);
                if (h.m == SHADE && h.i == i && dot(n, v(p.x - at.x, .1f, p.z - at.z)) < 0) { out[i + 1] = v(1.3f, .82f, .36f); continue; }
                if (f <= .001f) continue;
                f *= shadow(p + n * .012f, at, 12) / (.35f + r * r * .22f);
                float g = powf(std::max(dot(n, norm(b + eye)), 0.f), l.shine) * l.gloss;
                out[i + 1] = (l.colour * 15.f + v(1, 1, 1) * (g * 2.6f)) * YELLOW * f;
            }
        }
    }
    // Dust in the light.
    for (int k = 0; k < 24; ++k) {
        float s = 2.6f + (std::min(t, 9.f) - 2.6f) * (k + .5f) / 24, w = (std::min(t, 9.f) - 2.6f) / 24; V q = o + d * s;
        float dust = .55f + .9f * fbm(q * 1.7f + v(0, 3, 0), 3);
        for (int i = 0; i < 5; ++i) {
            V b = lamp_at(i) - q; float r = len(b); if (b.y <= 0) continue;
            out[i + 1] = out[i + 1] + YELLOW * (step(.88f, .975f, b.y / r) / (.25f + r * r * .9f) * dust * w * .075f);
        }
        V b = PETE_LAMP - q; out[0] = out[0] + WARM * (w * .013f / (.05f + dot(b, b))) * dust;
        V m = MOON_AT - q; float u = (WALL_Z - q.z) / m.z;
        if (u > 0) { float x = q.x + m.x * u, y = q.y + m.y * u; if (x > WIN_X0 && x < WIN_X1 && y > WIN_Y0 && y < WIN_Y1) out[0] = out[0] + MOON * (w * .020f * dust); }
    }
}

int main(int argc, char **argv) {
    if (argc != 10 || !read(wall_art, argv[7]) || !read(floor_art, argv[8])) return 1;
    float x0 = atof(argv[1]), y0 = atof(argv[2]), x1 = atof(argv[3]), y1 = atof(argv[4]), k = atof(argv[5]); int n = atoi(argv[6]);
    int w = (int)lroundf((x1 - x0) * k), h = (int)lroundf((y1 - y0) * k);
    std::vector<float> all((size_t)w * h * 18);
#pragma omp parallel for schedule(dynamic, 2)
    for (int y = 0; y < h; ++y)
        for (int x = 0; x < w; ++x) {
            float *to = &all[((size_t)y * w + x) * 18];
            for (int s = 0; s < n * n; ++s) {
                V c[6]; trace(x0 + (x + (s % n + .5f) / n) / k, y0 + (y + (s / n + .5f) / n) / k, c);
                for (int i = 0; i < 6; ++i) { // keep single hot samples from making jagged edges
                    to[i * 3] += std::min(c[i].x, 1.6f) / (n * n); to[i * 3 + 1] += std::min(c[i].y, 1.6f) / (n * n); to[i * 3 + 2] += std::min(c[i].z, 1.6f) / (n * n);
                }
            }
        }
    FILE *f = fopen(argv[9], "wb"); if (!f) return 1;
    fwrite(all.data(), 4, all.size(), f); return fclose(f);
}
