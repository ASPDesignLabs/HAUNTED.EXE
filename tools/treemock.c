/* Christmas trees for the owner's look (a Christmas mode, not yet planned): two trees, lit by candles, in CATACOMB's palette.
 * A draft drawn here only; nothing of it is in the game. Each tree is drawn twice from one design: as a crypt sprite (64 by 64,
 * standing in its cell like a pillar) and as a side passage's dressing (32 by 40, on the back wall). The candles' flames are
 * full-bright, so they show in any dark; the light they throw is shown as the mock-up's own pool, not the game's lightmap.
 *
 *   make build/treemock && build/treemock out.png [first]     (the second pair, III and IV; "first" the first, I and II)
 */
#include "crawl.h"
#include "side_art.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <zlib.h>

/* ---- the sheet ---- */
static int iw, ih;
static uint8_t *img;
static void put(int x, int y, int r, int g, int b) { if (x < 0 || y < 0 || x >= iw || y >= ih) return; uint8_t *p = img + ((size_t)y * iw + x) * 3; p[0] = r; p[1] = g; p[2] = b; }
static void rect(int x, int y, int w, int h, int r, int g, int b) { for (int yy = y; yy < y + h; yy++) for (int xx = x; xx < x + w; xx++) put(xx, yy, r, g, b); }
static void text(int x, int y, const char *s, int sc, int r, int g, int b) {
    for (; *s; s++, x += 8 * sc)
        for (int row = 0; row < 8; row++)
            for (int col = 0; col < 8; col++)
                if (font_bios8[(uint8_t)*s][row] >> (7 - col) & 1) rect(x + col * sc, y + row * sc, sc, sc, r, g, b);
}
static void pal_px(int x, int y, int sc, uint8_t c, int light) {
    if (c == C_CLEAR) return;
    if (light < 0) light = 0;
    if (light > NLIGHT - 1) light = NLIGHT - 1;
    c = crawl_cmap[light][c];
    rect(x, y, sc, sc, crawl_pal[c][0] * 255 / 63, crawl_pal[c][1] * 255 / 63, crawl_pal[c][2] * 255 / 63);
}
static void put32(FILE *f, uint32_t v) { uint8_t b[4] = { v >> 24, v >> 16, v >> 8, v }; fwrite(b, 1, 4, f); }
static void chunk(FILE *f, const char *type, const uint8_t *data, uint32_t len) {
    put32(f, len); fwrite(type, 1, 4, f); if (len) fwrite(data, 1, len, f);
    uint32_t crc = crc32(0, (const Bytef *)type, 4); if (len) crc = crc32(crc, data, len); put32(f, crc);
}
static int write_png(const char *path) {
    size_t rowlen = 1 + (size_t)iw * 3;
    uint8_t *raw = malloc(rowlen * ih);
    for (int y = 0; y < ih; y++) { raw[rowlen * y] = 0; memcpy(raw + rowlen * y + 1, img + (size_t)y * iw * 3, (size_t)iw * 3); }
    uLongf clen = compressBound((uLong)(rowlen * ih)); uint8_t *comp = malloc(clen);
    compress2(comp, &clen, raw, (uLong)(rowlen * ih), 9);
    FILE *f = fopen(path, "wb"); if (!f) { free(raw); free(comp); return 0; }
    static const uint8_t sig[8] = { 0x89, 'P', 'N', 'G', 13, 10, 26, 10 }; fwrite(sig, 1, 8, f);
    uint8_t ihdr[13] = { iw >> 24, iw >> 16, iw >> 8, iw, ih >> 24, ih >> 16, ih >> 8, ih, 8, 2, 0, 0, 0 };
    chunk(f, "IHDR", ihdr, 13); chunk(f, "IDAT", comp, (uint32_t)clen); chunk(f, "IEND", NULL, 0);
    fclose(f); free(raw); free(comp); return 1;
}

/* ---- a tree's canvas: row-major, C_CLEAR clear; drawn in the design's 64-pixel space and mapped to the buffer ---- */
static uint8_t *tb;
static int tw, th;
static float tsc;                                              /* buffer pixels per design pixel */
static int8_t tier_of[TS * TS];                                /* which bough each pixel is, for the frost */
static void tpx(int x, int y, uint8_t c) { if ((unsigned)x < (unsigned)tw && (unsigned)y < (unsigned)th) tb[y * tw + x] = c; }
static uint8_t tget(int x, int y) { return (unsigned)x < (unsigned)tw && (unsigned)y < (unsigned)th ? tb[y * tw + x] : C_CLEAR; }
static float dX(int px) { return 32.0f + (px + 0.5f - tw * 0.5f) / tsc; }   /* a buffer pixel's place in the design */
static float dY(int py) { return 64.0f - (th - py - 0.5f) / tsc; }
static int bX(float X) { return (int)floorf(tw * 0.5f + (X - 32.0f) * tsc); }   /* and back */
static int bY(float Y) { return (int)floorf(th - (64.0f - Y) * tsc); }
static uint32_t hs(int x, int y, uint32_t s) { uint32_t h = (uint32_t)x * 374761393u + (uint32_t)y * 668265263u + s * 2246822519u; h = (h ^ (h >> 13)) * 1274126177u; return h ^ (h >> 16); }
static float hf(int x, int y, uint32_t s) { return (hs(x, y, s) & 0xFFFF) / 65535.0f; }
static uint8_t shd(int ramp, float v) {
    if (ramp == R_GOLD) { int i = (int)(v * (NGOLD - 1) + 0.5f); return (uint8_t)(R_GOLD + (i < 0 ? 0 : i > NGOLD - 1 ? NGOLD - 1 : i)); }
    int i = (int)(v * 15.0f + 0.5f); return (uint8_t)(ramp + (i < 0 ? 0 : i > 15 ? 15 : i));
}
static void outline(uint8_t c) {                               /* a dark rim round what is drawn, as the crypt's sprites have */
    uint8_t *cp = malloc((size_t)tw * th); memcpy(cp, tb, (size_t)tw * th);
    for (int y = 0; y < th; y++) for (int x = 0; x < tw; x++) {
        if (cp[y * tw + x] != C_CLEAR) continue;
        int n = 0;
        for (int k = 0; k < 4; k++) { int xx = x + (k == 0) - (k == 1), yy = y + (k == 2) - (k == 3); if ((unsigned)xx < (unsigned)tw && (unsigned)yy < (unsigned)th && cp[yy * tw + xx] != C_CLEAR && !IS_FULLBRIGHT(cp[yy * tw + xx])) n++; }
        if (n) tb[y * tw + x] = c;
    }
    free(cp);
}

/* A bough: a drooping skirt of needles from Y0 to Y1, its half-width growing from w0 to w1, its hem ragged. */
typedef struct { float y0, y1, w0, w1; } Tier;
static float g_jag, g_dark = 1.0f;                            /* the second pair's boughs: hems cut in points, needles darker */
static float vn1(float x, uint32_t s) { int i = (int)floorf(x); float f = x - i; f = f * f * (3 - 2 * f); return hf(i, 7, s) + (hf(i + 1, 7, s) - hf(i, 7, s)) * f; }
static float vn2(float x, float y, uint32_t s) {
    int i = (int)floorf(x), j = (int)floorf(y); float fx = x - i, fy = y - j; fx = fx * fx * (3 - 2 * fx); fy = fy * fy * (3 - 2 * fy);
    float a = hf(i, j, s), b = hf(i + 1, j, s), c = hf(i, j + 1, s), d = hf(i + 1, j + 1, s);
    return a + (b - a) * fx + (c - a) * fy + (a - b - c + d) * fx * fy;
}
static float leader(float Y, uint32_t seed) { return 32.0f + (g_jag > 0 ? 0.8f * sinf(Y * 0.11f + seed * 0.3f) : 0); }   /* the trunk's lean */
static int in_tier_organic(const Tier *t, float X, float Y, uint32_t seed, float *u, float *edge) {   /* the third try: no straight line */
    if (Y < t->y0 - 1.0f || Y > t->y1 + 4.5f) return 0;
    float cx = leader(Y, seed), dx = X - cx, adx = fabsf(dx);
    int side = dx > 0;
    float f = (Y - t->y0) / (t->y1 - t->y0); if (f > 1) f = 1; if (f < 0) f = 0;
    float hw = t->w0 + (t->w1 - t->w0) * powf(f, 1.7f);
    hw *= 0.80f + 0.40f * vn1(Y * 0.55f + side * 17.3f, seed + side * 5);          /* each side ragged on its own */
    float top = t->y0 + 1.6f * vn1(X * 0.6f, seed + 21) - 0.8f;                     /* a crown of needles, not a point */
    if (Y < top || adx > hw + 1.5f) return 0;
    float lobe = vn1(X * 0.45f, seed + 40), uu = fminf(1.0f, adx / (t->w1 + 0.01f));
    float hem = t->y1 - 0.2f + 3.2f * lobe * lobe * (0.35f + 0.65f * uu) + (uu > 0.75f ? 2.6f * (uu - 0.75f) / 0.25f : 0);   /* clumps, the tips drooping */
    if (Y > hem) return 0;
    float wide = hw + (Y > t->y1 - 2.0f ? 1.5f * vn1(Y * 1.3f + side * 9, seed + 60) : 0);   /* branch ends poking out at the hem */
    if (adx > wide) return 0;
    *u = adx / (wide + 0.01f); *edge = hem - Y;
    return 1;
}
static int in_tier(const Tier *t, float X, float Y, int px, uint32_t seed, float *u, float *edge) {
    if (g_jag > 0) return in_tier_organic(t, X, Y, seed, u, edge);
    if (Y < t->y0 || Y > t->y1 + 2.5f) return 0;
    float f = (Y - t->y0) / (t->y1 - t->y0); if (f > 1) f = 1;
    float hw = t->w0 + (t->w1 - t->w0) * powf(f, g_jag > 0 ? 1.9f : 0.85f);   /* the second pair's skirts flare at the hem */
    float dx = fabsf(X - 32.0f);
    if (dx > hw) return 0;
    float hem = t->y1 + 0.6f + 1.9f * (0.5f + 0.5f * sinf(X * 1.7f + seed)) * (0.4f + 0.6f * dx / (hw + 0.01f)) + (hf(px, 0, seed) - 0.5f) * 1.2f;
    if (g_jag > 0) { float ph = X * 0.55f + seed * 0.37f, tri = fabsf(ph - floorf(ph) - 0.5f) * 2.0f; hem += g_jag * (1.0f - tri) * (0.3f + 0.7f * dx / (hw + 0.01f)); }
    if (Y > hem) return 0;
    *u = dx / (hw + 0.01f); *edge = hem - Y;
    return 1;
}

static void needles(const Tier *T, int n, uint32_t seed, int deep, float frost) {
    memset(tier_of, -1, sizeof tier_of);
    for (int py = 0; py < th; py++) for (int px = 0; px < tw; px++) {
        float X = dX(px), Y = dY(py), u = 0, edge = 0;
        int k = -1;
        for (int i = 0; i < n; i++) if (in_tier(&T[i], X, Y, px, seed + i, &u, &edge)) k = i;   /* the lower tier lies over */
        if (k < 0) continue;
        if (g_jag > 0 && u > 0.62f && vn2(X * 0.55f, Y * 0.55f, seed + 90) < 0.16f + 0.25f * (u - 0.62f)) continue;   /* gaps the wall shows through */
        tier_of[py * tw + px] = (int8_t)k;
        const Tier *t = &T[k];
        float f = (Y - t->y0) / (t->y1 - t->y0 + 0.01f);
        float side = (X < 32.0f ? 0.12f : -0.08f);                                    /* lit a little from the left */
        float v = 0.20f + 0.26f * (1.0f - u * u) + side * u + 0.10f * (1.0f - f);
        if (edge < 1.6f) v -= g_jag > 0 ? 0.20f : 0.12f;                                                  /* the hem in its own shade */
        if (Y < t->y0 + 2.2f && k > 0) v -= 0.10f;                                    /* tucked under the bough above */
        float nz = hf(px, py, seed * 7 + 3);
        if (nz > 0.78f) v += 0.10f; else if (nz < 0.20f) v -= 0.09f;                  /* needles */
        if (((px + py * 2 + (int)(seed)) % 5) == 0 && nz > 0.5f) v += 0.06f;          /* their grain, down and out */
        if (g_jag > 0) {                                                               /* needles in clumps, sprays lit on top */
            float cl = vn2(X * 0.42f, Y * 0.42f, seed + 7);
            v += 0.22f * (cl - 0.5f);
            if (vn2(X * 0.42f, (Y - 1.2f) * 0.42f, seed + 7) < cl - 0.06f) v += 0.07f;
            if (u < 0.25f && hf(px, py, seed + 5) < 0.25f) v -= 0.1f;                  /* the dark at the heart of it */
        }
        uint8_t c = shd(R_MOSS, v * (deep ? 0.78f : 1.0f) * g_dark);
        tpx(px, py, c);
    }
    if (frost <= 0) {                                                  /* no frost: the boughs' shoulders catch the light instead */
        if (g_jag <= 0) return;
        for (int py = 1; py < th; py++) for (int px = 0; px < tw; px++) {
            int k = tier_of[py * tw + px];
            if (k >= 0 && tier_of[(py - 1) * tw + px] != k && tb[py * tw + px] >= R_MOSS && tb[py * tw + px] < R_MOSS + 13) tb[py * tw + px] += 3;
        }
        return;
    }
    for (int py = 1; py < th; py++) for (int px = 0; px < tw; px++) {  /* rime on the boughs' shoulders: where the one above leaves off */
        int k = tier_of[py * tw + px];
        if (k < 0) continue;
        int a1 = tier_of[(py - 1) * tw + px], a2 = py > 1 ? tier_of[(py - 2) * tw + px] : -1;
        float r = hf(px, py, seed + 99);
        if (a1 != k && r < frost * 1.2f) tpx(px, py, shd(r < frost * 0.5f ? R_GHOST : R_STONE, r < frost * 0.5f ? 0.50f + r * 0.4f : 0.62f));
        else if (a1 == k && a2 != k && r < frost * 0.35f) tpx(px, py, shd(R_STONE, 0.48f));
    }
}

/* the small things, in buffer pixels, the same size at any scale */
static void candle(float X, float Y, int frame, uint8_t wax, int hgt) {  /* standing on (X, Y): wax, a wick, the flame */
    int x = bX(X), y = bY(Y);
    if (tsc < 0.9f && hgt > 2) hgt = 2;
    for (int i = 0; i < hgt; i++) tpx(x, y - i, i == hgt - 1 ? wax : (uint8_t)(wax - 2 - (i == 0)));
    int sway = (int)(hs(x, y, (uint32_t)frame) % 3) - 1;
    int tall = 1 + (int)(hs(x, y, (uint32_t)frame + 11) & 1);
    tpx(x, y - hgt, R_FLAME + 15);                                         /* the heart of it, white */
    tpx(x + (tall == 2 ? sway : 0), y - hgt - 1, R_FLAME + 11);
    if (tall == 2) tpx(x + sway, y - hgt - 2, R_FLAME + 6);
}
static void clip(float X, float Y) { tpx(bX(X), bY(Y) + 1, R_IRON + 5); tpx(bX(X) - 1, bY(Y) + 1, R_IRON + 3); }
static void bauble(float X, float Y, int ramp, int big) {
    int x = bX(X), y = bY(Y);
    if (big) { tpx(x, y, shd(ramp, 0.85f)); tpx(x + 1, y, shd(ramp, 0.55f)); tpx(x, y + 1, shd(ramp, 0.55f)); tpx(x + 1, y + 1, shd(ramp, 0.30f)); tpx(x, y - 1, R_IRON + 6); }
    else tpx(x, y, shd(ramp, 0.80f));
}
static void swag(float x0, float y0, float x1, float y1, float sag, int ramp, int beads) {   /* a garland hung between two points */
    int n = (int)(fabsf(x1 - x0) * tsc * 2) + 2, last = -99;
    for (int i = 0; i <= n; i++) {
        float t = i / (float)n, X = x0 + (x1 - x0) * t, Y = y0 + (y1 - y0) * t + sag * 4 * t * (1 - t);
        int px = bX(X), py = bY(Y);
        if (beads) { if (px - last >= 2) { tpx(px, py, shd(ramp, 0.85f)); last = px; } }
        else { uint8_t c = tget(px, py); if (c == C_CLEAR) continue; tpx(px, py, shd(ramp, 0.62f + 0.2f * (px & 1))); tpx(px, py + 1, shd(ramp, 0.38f)); }
    }
}

/* ---- Tree I: the Watch Fir. Tall and narrow, five boughs, in a coopered tub bound with iron; tallow candles on the tips, a red
 * ribbon wound down it, a few gilt baubles, a star of bone. ---- */
static void tree_fir(int frame) {
    static const Tier T[5] = { { 6, 15, 0.5f, 6 }, { 12, 24, 2, 10 }, { 20, 33, 3, 13.5f }, { 29, 42, 4, 17 }, { 38, 51, 5, 20 } };
    for (int py = 0; py < th; py++) for (int px = 0; px < tw; px++) {     /* the trunk, then the tub */
        float X = dX(px), Y = dY(py), dx = X - 32.0f;
        if (Y >= 50 && Y < 55 && fabsf(dx) < 2.0f) tpx(px, py, shd(R_WOOD, 0.22f + 0.1f * (dx < 0)));
        float hw = 9.5f - (Y - 54) * 0.25f;
        if (Y >= 54 && Y < 64 && fabsf(dx) < hw) {
            int stave = (int)floorf((dx + hw) / (hw * 2) * 7);
            float v = 0.42f + 0.22f * (1 - fabsf(dx) / hw) - (dx > 0) * 0.1f + (hf(stave, 0, 5) - 0.5f) * 0.12f + (hf(px, py, 6) - 0.5f) * 0.06f;
            uint8_t c = shd(R_WOOD, v);
            float sx = (dx + hw) / (hw * 2) * 7; if (sx - floorf(sx) < 0.12f) c = shd(R_WOOD, 0.18f);
            if ((Y >= 55.5f && Y < 57) || (Y >= 61 && Y < 62.5f)) c = shd(R_IRON, 0.35f + 0.25f * (1 - fabsf(dx) / hw) + (dx < 0) * 0.1f);
            if (Y < 55) c = shd(R_WOOD, 0.62f);                            /* its rim */
            tpx(px, py, c);
        }
    }
    needles(T, 5, 17, 0, 0);
    for (int i = 0; i < 5; i++) {                                         /* the ribbon, wound down: a swag across each bough */
        const Tier *t = &T[i]; float y = t->y0 + (t->y1 - t->y0) * 0.55f, w = (t->w0 + (t->w1 - t->w0) * 0.6f) * 0.9f;
        if (i) swag(32 - w, y + (i & 1 ? 2 : 0), 32 + w, y + (i & 1 ? 0 : 2), 1.4f, R_BLOOD, 0);
    }
    outline(R_MOSS + 0);
    static const float BB[][2] = { { 28, 21 }, { 36.5f, 29 }, { 26, 38 }, { 37, 46 }, { 30, 47 } };
    for (int i = 0; i < 5; i++) bauble(BB[i][0], BB[i][1], R_GOLD, tsc > 0.9f);
    for (int i = 1; i < 5; i++) {                                         /* the candles, at each bough's tips */
        const Tier *t = &T[i]; float y = t->y1 - 0.5f, w = t->w1 - 1.5f;
        candle(32 - w, y, frame, R_BONE + 14, 3); candle(32 + w, y, frame, R_BONE + 14, 3);
        if (i >= 3) candle(32 + (i == 3 ? -4 : 5), t->y0 + 6, frame, R_BONE + 14, 3);
    }
    int sx = bX(32), sy = bY(5);                                          /* the star, cut from bone */
    static const char *STAR[5] = { "..#..", ".###.", "#####", ".#.#.", "#...#" };
    for (int y = 0; y < 5; y++) for (int x = 0; x < 5; x++) if (STAR[y][x] == '#') tpx(sx - 2 + x, sy - 4 + y, shd(R_BONE, y < 2 ? 0.95f : 0.7f - (x > 2) * 0.15f));
}

/* ---- Tree II: the Grave Yew. Low and broad, three ragged boughs rimed with frost, planted in a cracked stone urn with a skull
 * on its belly; beeswax candles in iron clips, strings of bone beads, holly berries, and an iron crown of three candles. ---- */
static void tree_yew(int frame) {
    static const Tier T[4] = { { 13, 22, 0.5f, 8 }, { 18, 32, 3, 15 }, { 26, 41, 4, 20 }, { 34, 49, 5, 23 } };
    for (int py = 0; py < th; py++) for (int px = 0; px < tw; px++) {     /* the urn: a bowl on a foot */
        float X = dX(px), Y = dY(py), dx = X - 32.0f, hw = -1;
        if (Y >= 48 && Y < 58) { float t = (Y - 48) / 10.0f; hw = 11.0f - t * t * 5.0f; }
        else if (Y >= 58 && Y < 61) hw = 3.5f;
        else if (Y >= 61 && Y < 64) hw = 7.0f;
        if (hw < 0 || fabsf(dx) >= hw) continue;
        float v = 0.38f + 0.30f * (1 - fabsf(dx) / hw) + (dx < 0) * 0.08f + (hf(px, py, 41) - 0.5f) * 0.10f;
        if (Y < 49.5f) v = 0.78f;                                          /* its lip */
        if (Y >= 61 && Y < 62) v += 0.12f;
        tpx(px, py, shd(R_STONE, v));
    }
    int ux = bX(32), uy = bY(53);                                         /* the skull on its belly, worn */
    static const char *SK[5] = { ".###.", "#o#o#", "##.##", ".#.#.", "" };
    for (int y = 0; y < 4; y++) for (int x = 0; x < 5; x++) if (SK[y][x] == '#') tpx(ux - 2 + x, uy - 2 + y, shd(R_STONE, 0.82f)); else if (SK[y][x] == 'o') tpx(ux - 2 + x, uy - 2 + y, shd(R_STONE, 0.12f));
    for (int i = 0; i < 4; i++) tpx(bX(37) + (i > 1), bY(50) + i, shd(R_STONE, 0.15f));   /* the crack */
    needles(T, 4, 61, 1, 0.45f);
    for (int i = 1; i < 4; i++) {                                         /* bone beads, hung in swags */
        const Tier *t = &T[i]; float y = t->y0 + (t->y1 - t->y0) * 0.5f, w = (t->w0 + (t->w1 - t->w0) * 0.55f) * 0.85f;
        swag(32 - w, y, 32 + 2, y + 2, 2.0f, R_BONE, 1); swag(32 + 2, y + 2, 32 + w, y - 1, 1.8f, R_BONE, 1);
    }
    outline(R_MOSS + 0);
    static const float HB[][2] = { { 25, 27 }, { 39, 36 }, { 28, 45 }, { 41, 47 }, { 33, 23 } };
    for (int i = 0; i < 5; i++) {                                         /* holly: three berries on a dark leaf */
        int x = bX(HB[i][0]), y = bY(HB[i][1]);
        tpx(x - 1, y + 1, shd(R_MOSS, 0.12f)); tpx(x + 1, y + 1, shd(R_MOSS, 0.12f));
        tpx(x, y, shd(R_BLOOD, 0.85f)); if (tsc > 0.9f) { tpx(x + 1, y, shd(R_BLOOD, 0.65f)); tpx(x, y + 1, shd(R_BLOOD, 0.55f)); }
    }
    for (int i = 1; i < 4; i++) {                                         /* the candles, honey-coloured, clipped on */
        const Tier *t = &T[i]; float y = t->y1 - 0.5f, w = t->w1 - 2.0f;
        candle(32 - w, y, frame, R_WARM + 14, 3); clip(32 - w, y);
        candle(32 + w, y, frame, R_WARM + 14, 3); clip(32 + w, y);
        if (i == 2) { candle(32 - 6, t->y0 + 7, frame, R_WARM + 14, 3); candle(32 + 7, t->y0 + 8, frame, R_WARM + 14, 3); }
    }
    int cx = bX(32), cy = bY(12);                                         /* the crown: an iron band, three prongs, a candle on each */
    for (int x = -3; x <= 3; x++) tpx(cx + x, cy, shd(R_IRON, 0.5f + (x < 0) * 0.15f));
    for (int k = -1; k <= 1; k++) { tpx(cx + k * 3, cy - 1, shd(R_IRON, 0.45f)); candle((float)(32 + k * 3 / tsc), 12 - 1.0f / tsc, frame, R_WARM + 14, k ? 2 : 3); }
}

/* ---- the second pair, more of the crypt in them ---- */
static void skull_px(int x, int y, int big, float lo) {                /* a little skull, its sockets dark; (x, y) its crown's middle */
    static const char *BIG[5] = { ".###.", "#####", "#o#o#", "##.##", ".#.#." };
    static const char *SMALL[3] = { "###", "o#o", ".#." };
    const char *const *g = big ? BIG : SMALL; int n = big ? 5 : 3, h = big ? 5 : 3;
    for (int yy = 0; yy < h; yy++) for (int xx = 0; xx < n; xx++) {
        char ch = g[yy][xx]; if (ch == '.') continue;
        tpx(x - n / 2 + xx, y + yy, ch == 'o' ? (uint8_t)(R_BONE + 1) : shd(R_BONE, lo + 0.35f * (1.0f - yy / (float)h) - (xx > n / 2) * 0.1f));
    }
}
static void bone_line(float x0, float y0, float x1, float y1, float lo) {   /* a long bone, knuckled at each end */
    int n = (int)(hypotf(x1 - x0, y1 - y0) * tsc) + 1;
    for (int i = 0; i <= n; i++) { float t = i / (float)n; tpx(bX(x0 + (x1 - x0) * t), bY(y0 + (y1 - y0) * t), shd(R_BONE, lo + 0.15f * (t < 0.5f))); }
    if (tsc > 0.9f) for (int e = 0; e < 2; e++) { int x = bX(e ? x1 : x0), y = bY(e ? y1 : y0); tpx(x, y - 1, shd(R_BONE, lo + 0.2f)); tpx(x, y + 1, shd(R_BONE, lo)); }
}
static void drip_candle(float X, float Y, int frame, uint8_t wax, int hgt) {   /* a candle gone long, its wax run down */
    for (int i = 0; i < 6 && tget(bX(X), bY(Y) + 1) == C_CLEAR; i++) X += (X < 32 ? 1.0f : -1.0f) / tsc;   /* seated on a bough, not in the air */
    if (tget(bX(X), bY(Y) + 1) == C_CLEAR) Y += 1.0f / tsc;
    candle(X, Y, frame, wax, hgt);
    int x = bX(X), y = bY(Y);
    if (tsc < 0.9f && hgt > 2) hgt = 2;
    tpx(x + 1, y - hgt + 1 + (int)(hs(x, y, 3) & 1), (uint8_t)(wax - 3));
    tpx(x, y + 1, (uint8_t)(wax - 5));
}
static void chain(float x0, float y0, float x1, float y1, float sag) {     /* an iron chain swagged across the boughs */
    int n = (int)(fabsf(x1 - x0) * tsc * 2) + 2;
    for (int i = 0; i <= n; i++) {
        float t = i / (float)n, X = x0 + (x1 - x0) * t, Y = y0 + (y1 - y0) * t + sag * 4 * t * (1 - t);
        int px = bX(X), py = bY(Y);
        if (tget(px, py) == C_CLEAR) continue;
        tpx(px, py, shd(R_IRON, (px & 1) ? 0.72f : 0.38f));
        if (!(px & 1) && tsc > 0.9f) tpx(px, py - 1, shd(R_IRON, 0.25f));
    }
}
static void web(float x0, float y0, float x1, float y1, float sag) {       /* a cobweb's thread, pale and broken */
    int n = (int)(fabsf(x1 - x0) * tsc * 2) + 2;
    for (int i = 0; i <= n; i++) {
        float t = i / (float)n, X = x0 + (x1 - x0) * t, Y = y0 + (y1 - y0) * t + sag * 4 * t * (1 - t);
        int px = bX(X), py = bY(Y);
        if (hf(px, py, 77) < 0.22f) continue;
        tpx(px, py, shd(R_STONE, 0.62f + 0.2f * hf(px, py, 78)));
    }
}
static void lantern(float X, float Y, int frame) {                       /* a little iron cage hung on a thread, a flame in it */
    int x = bX(X), y = bY(Y), big = tsc > 0.9f;
    tpx(x, y - 1, shd(R_IRON, 0.4f));
    int h = big ? 4 : 3;
    for (int yy = 0; yy < h; yy++) { tpx(x - 1, y + yy, shd(R_IRON, 0.80f)); tpx(x + 1, y + yy, shd(R_IRON, 0.5f)); }
    tpx(x, y, shd(R_IRON, 0.5f)); tpx(x, y + h - 1, shd(R_IRON, 0.35f));
    for (int yy = 1; yy < h - 1; yy++) tpx(x, y + yy, (uint8_t)(R_FLAME + (yy == h - 2 ? 15 : 10 - (int)(hs(x, y, (uint32_t)frame) % 3))));
}

/* ---- Tree III: the Ossuary Fir. A dark fir, its boughs cut in points, rising out of a heap of skulls and long bones; an iron
 * chain swagged round it, little skulls hung for baubles, tallow candles in drips, and a lancet of iron at the top with a candle
 * in its window. ---- */
static void tree_ossuary(int frame) {
    static const Tier T[5] = { { 8, 17, 0.5f, 5.5f }, { 14, 26, 1.0f, 10 }, { 21, 34, 1.5f, 13.5f }, { 29, 42, 2, 17 }, { 37, 49, 2.5f, 20 } };
    for (int py = 0; py < th; py++) for (int px = 0; px < tw; px++) {     /* the trunk, black and twisted */
        float X = dX(px), Y = dY(py), dx = X - 32.0f - sinf(Y * 0.7f) * 0.6f;
        if (Y >= 47 && Y < 56 && fabsf(dx) < 2.2f) tpx(px, py, shd(R_WOOD, 0.12f + 0.12f * (dx < 0) + hf(px, py, 9) * 0.06f));
    }
    g_jag = 1.0f; g_dark = 0.82f;
    needles(T, 5, 23, 1, 0);
    g_jag = 0; g_dark = 1.0f;
    for (int i = 1; i < 5; i++) {                                         /* the chain, wound down */
        const Tier *t = &T[i]; float y = t->y0 + (t->y1 - t->y0) * 0.5f, w = (t->w0 + (t->w1 - t->w0) * 0.55f) * 0.95f;
        chain(32 - w, y + (i & 1 ? 2.5f : 0), 32 + w, y + (i & 1 ? 0 : 2.5f), 1.6f);
    }
    outline(R_MOSS + 0);
    /* the heap: two rows of skulls, femurs crossed through them, the trunk going in at the top */
    bone_line(21, 58, 43, 54, 0.5f); bone_line(20, 54, 44, 59, 0.55f);
    if (tsc > 0.9f) {
        static const float S1[4] = { 23, 29, 35, 41 }, S2[3] = { 26, 32, 38 };
        for (int i = 0; i < 4; i++) skull_px(bX(S1[i]), bY(58.5f), 1, 0.45f + 0.08f * (i == 1));
        for (int i = 0; i < 3; i++) skull_px(bX(S2[i]), bY(53.5f), 1, 0.52f);
        skull_px(bX(32), bY(49.5f), 1, 0.6f);
    } else {
        int cx = bX(32), by = th - 5;                                     /* at this size: three skulls, one atop them */
        for (int i = -1; i <= 1; i++) skull_px(cx + i * 6, by, 1, 0.45f + 0.08f * (i == 0));
        skull_px(cx, by - 5, 1, 0.58f);
    }
    for (int px = bX(19); px <= bX(45); px++) for (int py = bY(62); py < th; py++)   /* bones spilled at its foot */
        if (hf(px, py, 31) < 0.55f) tpx(px, py, shd(R_BONE, 0.22f + hf(px, py, 32) * 0.3f));
    static const float SB[][2] = { { 28, 22 }, { 37, 30 }, { 25, 38 }, { 38.5f, 45 } };
    for (int i = 0; i < 4; i++) {                                         /* little skulls hung for baubles */
        int x = bX(SB[i][0]), y = bY(SB[i][1]);
        tpx(x, y - 1, shd(R_IRON, 0.35f));
        if (tsc > 0.9f) skull_px(x, y, 0, 0.55f); else tpx(x, y, shd(R_BONE, 0.85f));
    }
    for (int i = 1; i < 5; i++) {                                         /* the candles, at the boughs' points */
        const Tier *t = &T[i]; float y = t->y1 + 0.5f, w = t->w1 - 1.0f;
        drip_candle(32 - w, y, frame, R_BONE + 14, 3); drip_candle(32 + w, y, frame, R_BONE + 14, 3);
        if (i == 2 || i == 4) drip_candle(32 + (i == 2 ? 4.5f : -5.5f), t->y0 + 7, frame, R_BONE + 14, 3);
    }
    int x = bX(32), y = bY(8);                                            /* the lancet: an iron arch, cusped, a flame in it */
    static const char *L[9] = { "...#...", "..#.#..", ".#...#.", ".#...#.", "#.....#", "#.....#", "#.....#", "#######", "..###.." };
    static const char *Ls[6] = { "..#..", ".#.#.", "#...#", "#...#", "#####", ".###." };
    int big = tsc > 0.9f, lh = big ? 9 : 6, lw = big ? 7 : 5;
    for (int yy = 0; yy < lh; yy++) for (int xx = 0; xx < lw; xx++) if ((big ? L : Ls)[yy][xx] == '#') tpx(x - lw / 2 + xx, y - lh + 1 + yy, shd(R_IRON, 0.86f - (xx > lw / 2) * 0.25f - yy * 0.02f));
    int fy = y - (big ? 3 : 2);
    tpx(x, fy, R_FLAME + 15); tpx(x, fy - 1, R_FLAME + 11); if (big) tpx(x + (int)(hs(x, fy, (uint32_t)frame) % 3) - 1, fy - 2, R_FLAME + 7);
    tpx(x, fy + 1, R_BONE + 13);
}

/* ---- Tree IV: the Mourning Yew. Near black and hung with cobwebs, in a reliquary of carved stone (two lancet niches, a
 * pinnacle at each corner); red candles weeping wax, iron cage lanterns, swags of dark red velvet, and on top a skull crowned
 * in iron with three candles burning on the crown. ---- */
static void tree_mourning(int frame) {
    static const Tier T[4] = { { 14, 24, 0.5f, 7.5f }, { 20, 33, 1.5f, 14 }, { 27, 41, 2, 18.5f }, { 35, 49, 2.5f, 22 } };
    for (int py = 0; py < th; py++) for (int px = 0; px < tw; px++) {     /* the reliquary */
        float X = dX(px), Y = dY(py), dx = X - 32.0f, adx = fabsf(dx);
        int in = 0; float v = 0;
        if (Y >= 49 && Y < 51 && adx < 12.5f) { in = 1; v = 0.80f; }                          /* its cornice */
        else if (Y >= 51 && Y < 61 && adx < 11.0f) { in = 1; v = 0.42f + 0.22f * (1 - adx / 11) + (dx < 0) * 0.08f; }
        else if (Y >= 61 && Y < 64 && adx < 12.5f) { in = 1; v = 0.55f + (Y < 62) * 0.15f; }   /* its plinth */
        else if (Y >= 45 && Y < 49 && adx > 9.5f && adx < 12.0f && (adx - 9.5f) * 1.6f > (49 - Y) * 0.6f) { in = 1; v = 0.66f; }  /* the pinnacles */
        if (!in) continue;
        for (int k = -1; k <= 1; k += 2) {                                 /* two lancet niches, dark within */
            float nx = dx - k * 5.0f, top = 53.0f + fabsf(nx) * 1.1f;
            if (fabsf(nx) < 2.6f && Y > top && Y < 59.5f) v = 0.10f + (Y > 58.5f) * 0.12f;
            else if (fabsf(nx) < 3.4f && Y > top - 1 && Y < 60.2f) v = fminf(v, 0.30f);
        }
        if (adx > 10.0f && Y >= 51 && Y < 61) v -= 0.12f;                                   /* the buttresses' shade */
        tpx(px, py, shd(R_STONE, v + (hf(px, py, 51) - 0.5f) * 0.08f));
    }
    for (int k = -1; k <= 1; k += 2) { int px = bX(32 + k * 5.0f), py = bY(58); tpx(px, py, R_FLAME + 9); tpx(px, py - 1, R_FLAME + 13); }  /* a votive in each niche */
    g_jag = 1.0f; g_dark = 0.62f;
    needles(T, 4, 67, 1, 0);
    g_jag = 0; g_dark = 1.0f;
    for (int i = 1; i < 4; i++) {                                         /* velvet swags, dark red */
        const Tier *t = &T[i]; float y = t->y0 + (t->y1 - t->y0) * 0.55f, w = (t->w0 + (t->w1 - t->w0) * 0.6f) * 0.9f;
        swag(32 - w, y, 32 + w, y + (i & 1 ? 1.5f : -1.0f), 2.2f, R_BLOOD, 0);
    }
    outline(R_MOSS + 0);
    for (int i = 0; i < 3; i++) {                                         /* cobwebs, from tip to tip, and down to the stone */
        const Tier *a = &T[i], *b = &T[i + 1];
        for (int s = -1; s <= 1; s += 2) { web(32 + s * (a->w1 - 0.5f), a->y1 + 1.0f, 32 + s * (a->w1 * 0.35f), b->y0 + (b->y1 - b->y0) * 0.6f, 2.2f); }
    }
    web(32 + T[3].w1 - 1.0f, T[3].y1 + 0.5f, 43.0f, 50.0f, 0.5f); web(32 - T[3].w1 + 1.0f, T[3].y1 + 0.5f, 21.0f, 50.0f, 0.4f);
    static const float LN[][2] = { { 27, 29 }, { 38, 37 }, { 30.5f, 44 } };
    for (int i = 0; i < 3; i++) lantern(LN[i][0], LN[i][1], frame);
    for (int i = 1; i < 4; i++) {                                         /* red candles, weeping */
        const Tier *t = &T[i]; float y = t->y1 + 0.5f, w = t->w1 - 1.5f;
        drip_candle(32 - w, y, frame, R_BLOOD + 13, 3); drip_candle(32 + w, y, frame, R_BLOOD + 13, 3);
    }
    drip_candle(32 + 6.5f, T[2].y0 + 8, frame, R_BLOOD + 13, 3);
    int x = bX(32), y = bY(14);                                           /* the crowned skull */
    if (tsc > 0.9f) {
        skull_px(x, y - 4, 1, 0.55f);
        for (int xx = -3; xx <= 3; xx++) tpx(x + xx, y - 5, shd(R_IRON, 0.55f + (xx < 0) * 0.12f));
        for (int k = -1; k <= 1; k++) { tpx(x + k * 3, y - 6, shd(R_IRON, 0.45f)); }
        for (int k = -1; k <= 1; k++) candle((float)(32 + k * 3), 14 - 7.0f, frame, R_BLOOD + 13, k ? 2 : 3);
        tpx(x - 2, y - 4, R_BLOOD + 11); tpx(x + 3, y - 3, R_BLOOD + 10);   /* the wax run over it */
    } else {
        skull_px(x, y - 4, 1, 0.6f);
        for (int xx = -2; xx <= 2; xx++) tpx(x + xx, y - 5, shd(R_IRON, 0.6f));
        for (int k = -1; k <= 1; k++) { int cx = x + k * 2; tpx(cx, y - 6, R_BLOOD + 13); tpx(cx, y - 7, R_FLAME + 15); if (!k) tpx(cx, y - 8, R_FLAME + 10); }
    }
}

/* ---- drawing them ---- */
static uint8_t spr_c[2][2][TS * TS];                                    /* [tree][frame], crypt sprites */
#define SW 32
#define SH 40
static uint8_t spr_s[2][2][SW * SH];                                    /* and in a side passage */
static void make(uint8_t *buf, int w, int h, float s, int tree, int frame) {
    tb = buf; tw = w; th = h; tsc = s; memset(buf, C_CLEAR, (size_t)w * h);
    switch (tree) { case 0: tree_fir(frame); break; case 1: tree_yew(frame); break; case 2: tree_ossuary(frame); break; default: tree_mourning(frame); }
}

/* the crypt: the run's wall over its floor, the tree before it, lit by its own candles */
static void crypt_cell(int ox, int oy, int sc, int tree, int frame, int base) {
    const uint8_t *wall = crawl_tex[T_MATV(0, 0)], *floor = crawl_tex[T_FLOORS];
    const int H = 96;                                                   /* the cell: wall above, floor running away below */
    for (int y = 0; y < H; y++) for (int x = 0; x < TS; x++) {
        uint8_t c; float lx = x - 32.0f, ly = y - 34.0f;
        if (y < 64) c = wall[x * TS + y];
        else { int fy = (y - 64) * 2 % TS; c = floor[x * TS + fy]; }
        float g = fmaxf(0, 1 - sqrtf(lx * lx + ly * ly * 1.4f) / 44.0f);
        int L = base + (int)(g * 16.0f) - (y >= 64 ? 2 : 0);
        pal_px(ox + x * sc, oy + y * sc, sc, c, L);
    }
    const uint8_t *t = spr_c[tree][frame];
    for (int y = 0; y < TS; y++) for (int x = 0; x < TS; x++) {
        uint8_t c = t[y * TS + x];
        float lx = x - 32.0f, ly = y - 30.0f, g = fmaxf(0, 1 - sqrtf(lx * lx + ly * ly) / 40.0f);
        pal_px(ox + x * sc, oy + (y + 12) * sc, sc, c, base + 6 + (int)(g * 12.0f));
    }
}

/* the side passage: a strip of back wall and floor, the caster, both trees, no torch: their candles light it */
#define PW 240
#define PH 96
static uint8_t scr[PH][PW];
static int lit[PH][PW];
static void stile(int t, int ox, int oy, int light) {
    for (int y = 0; y < STS; y++) for (int x = 0; x < STS; x++) {
        uint8_t c = side_tile[t][y * STS + x]; int sx = ox + x, sy = oy + y;
        if (c == C_CLEAR || sx < 0 || sy < 0 || sx >= PW || sy >= PH) continue;
        scr[sy][sx] = c; lit[sy][sx] = light;
    }
}
static void sblit(const uint8_t *t, int w, int h, int ox, int oy, int light) {
    for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) {
        uint8_t c = t[y * w + x]; int sx = ox + x, sy = oy + y;
        if (c == C_CLEAR || sx < 0 || sy < 0 || sx >= PW || sy >= PH) continue;
        scr[sy][sx] = c; lit[sy][sx] = light;
    }
}
static void side_scene(int frame) {
    for (int y = 0; y < PH; y++) for (int x = 0; x < PW; x++) { scr[y][x] = side_tile[ST_FAR][(y % STS) * STS + x % STS]; lit[y][x] = 7; }
    for (int ty = 0; ty < PH / STS; ty++) for (int tx = 0; tx < PW / STS; tx++) {
        int t;
        if (ty == 0) t = ST_STONE0 + (tx * 7) % 3;
        else if (ty < 4) t = (tx == 7 && ty == 2) ? ST_BACK_NICHE : (tx + ty) % 3 ? ST_BACK0 : ST_BACK1;
        else if (ty == 4) t = ST_STONE_TOP;
        else t = ST_STONE0 + (tx * 7 + ty * 3) % 3;
        if (ty >= 1 && ty < 4 && (tx < 2 || tx > 12)) continue;         /* the far wall shows at the ends */
        stile(t, tx * STS, ty * STS, ty >= 1 && ty < 4 ? 14 : 24);
    }
    const int floor_y = 4 * STS;
    sblit(spr_s[0][frame], SW, SH, 36, floor_y - SH, -1);
    sblit(spr_s[1][frame], SW, SH, 170, floor_y - SH, -1);
    sblit(side_fig[SF_IDLE0], SF_W, SF_H, 110, floor_y - SF_H, -1);
    const float LX[2] = { 52, 186 }, LY[2] = { floor_y - 22.0f, floor_y - 20.0f };
    for (int y = 0; y < PH; y++) for (int x = 0; x < PW; x++) {
        float g = 0;
        for (int k = 0; k < 2; k++) { float d = hypotf(x - LX[k], (y - LY[k]) * 1.2f); g += fmaxf(0, 1 - d / 70.0f); }
        int base = lit[y][x] < 0 ? 18 : lit[y][x];
        if (lit[y][x] == 7) lit[y][x] = (int)fminf(11, 4 + g * 4);
        else lit[y][x] = (int)fminf(NLIGHT - 1, base - 9 + g * 14);
    }
}

int main(int argc, char **argv) {
    const char *out = argc > 1 ? argv[1] : "build/treemock.png";
    int pair = argc > 2 && !strcmp(argv[2], "first") ? 0 : 1;      /* the first pair (I and II), or the second (III and IV) */
    static const char *NUM[2][2] = { { "I", "II" }, { "III", "IV" } };
    crawl_art_init();
    crawl_art_level(1); crawl_art_run(1);
    side_art_init();
    for (int t = 0; t < 2; t++) for (int f = 0; f < 2; f++) { make(spr_c[t][f], TS, TS, 1.0f, pair * 2 + t, f); make(spr_s[t][f], SW, SH, 40.0f / 61.0f, pair * 2 + t, f); }

    const int PAD = 16, CS = 3, CW = TS * CS, CH = 96 * CS;
    static const int LEVELS[4] = { 1, 11, 21, 31 };
    static const char *RUN[4] = { "I  THE CRYPTS", "II  THE CATACOMBS", "III  THE HOLLOWS", "IV  THE DEEP" };
    int y_c = 150, rowh = CH + 40, y_s = y_c + 30 + 4 * rowh + 30;
    iw = 1160;
    ih = y_s + 36 + 2 * (SH * 5 + 30) + 20 + 18 + 2 * (PH * 3 + 30) + 20;
    img = calloc((size_t)iw * ih, 3);
    rect(0, 0, iw, ih, 16, 14, 20);
    text(PAD, 14, "CHRISTMAS TREES FOR THE CRYPT: A DRAFT FOR THE OWNER'S LOOK", 2, 233, 194, 76);
    static const char *DESC[2][4] = {
        { "TWO TREES, LIT BY CANDLES, IN CATACOMB'S PALETTE. NOTHING HERE IS IN THE GAME YET.",
          "I  THE WATCH FIR: TALL, FIVE BOUGHS, A COOPERED TUB; TALLOW CANDLES, A RED RIBBON, GILT BAUBLES, A STAR OF BONE.",
          "II THE GRAVE YEW: LOW AND BROAD, RIMED WITH FROST, A CRACKED STONE URN; BEESWAX IN IRON CLIPS, BONE BEADS, HOLLY,",
          "   AND AN IRON CROWN OF THREE CANDLES." },
        { "THE THIRD TRY: THE SAME DRESSING, THE BOUGHS RAGGED AND CLUMPED, NOT TRIANGLES. NOTHING HERE IS IN THE GAME YET.",
          "III THE OSSUARY FIR: DARK, ITS BOUGHS CUT IN POINTS, RISING FROM A HEAP OF SKULLS; AN IRON CHAIN, LITTLE SKULLS FOR BAUBLES,",
          "    TALLOW CANDLES IN DRIPS, AND AN IRON LANCET AT THE TOP WITH A CANDLE IN ITS WINDOW.",
          "IV  THE MOURNING YEW: NEAR BLACK, COBWEBBED, IN A CARVED RELIQUARY; RED CANDLES WEEPING, CAGE LANTERNS, A CROWNED SKULL." } };
    for (int i = 0; i < 4; i++) text(PAD, 46 + i * 15 + (i > 0) * 2, DESC[pair][i], 1, 216, 208, 189);
    text(PAD, 110, "THE FLAMES ARE FULL-BRIGHT (THEY SHOW IN ANY DARK); THE POOL OF LIGHT ROUND EACH TREE IS THE MOCK-UP'S, NOT THE LIGHTMAP'S.", 1, 160, 150, 140);
    text(PAD, 126, "TWO FRAMES OF EACH, SO THE CANDLES' FLICKER CAN BE SEEN.", 1, 160, 150, 140);

    text(PAD, y_c, "IN THE CRYPT: A SPRITE OF 64 BY 64, STANDING IN ITS CELL AS A PILLAR DOES (SOLID), AT THREE TIMES, ON EACH RUN'S STONE", 1, 233, 194, 76);
    for (int c = 0; c < 4; c++) { char lab[24]; snprintf(lab, sizeof lab, "%-4sFRAME %d", NUM[pair][c / 2], (c & 1) + 1); text(PAD + 60 + c * (CW + PAD), y_c + 18, lab, 1, 199, 155, 240); }
    for (int r = 0; r < 4; r++) {
        crawl_art_level(LEVELS[r]); crawl_art_run(LEVELS[r]);
        int oy = y_c + 30 + r * rowh;
        text(PAD, oy + CH + 8, RUN[r], 1, 216, 208, 189);
        for (int c = 0; c < 4; c++) crypt_cell(PAD + 60 + c * (CW + PAD), oy, CS, c / 2, c & 1, 8);
    }

    crawl_art_level(1); crawl_art_run(1); side_art_init();
    text(PAD, y_s, "IN A SIDE PASSAGE: 32 BY 40, ON THE BACK WALL (DECORATION ONLY, NOT SOLID), AT FIVE TIMES; LIT AND IN THE DARK", 1, 233, 194, 76);
    for (int t = 0; t < 2; t++) for (int f = 0; f < 2; f++) for (int d = 0; d < 2; d++) {
        int cx = PAD + 60 + (f * 2 + d) * (SW * 5 + 40), cy = y_s + 36 + t * (SH * 5 + 30);
        for (int y = 0; y < SH; y++) for (int x = 0; x < SW; x++) {
            pal_px(cx + x * 5, cy + y * 5, 5, side_tile[(x / STS + y / STS) % 2 ? ST_BACK0 : ST_BACK1][(y % STS) * STS + x % STS], d ? 6 : 12);
            pal_px(cx + x * 5, cy + y * 5, 5, spr_s[t][f][y * SW + x], d ? 12 : 24);
        }
        if (t == 1) text(cx, cy + SH * 5 + 6, d ? "DARK" : "LIT", 1, 190, 180, 170);
        if (d == 0) text(cx, cy - 12, f ? "FRAME 2" : "FRAME 1", 1, 199, 155, 240);
    }
    text(PAD, y_s + 36 + SH * 5 / 2, NUM[pair][0], 2, 216, 208, 189);
    text(PAD, y_s + 66 + SH * 5 + SH * 5 / 2, NUM[pair][1], 2, 216, 208, 189);

    int y_p = y_s + 36 + 2 * (SH * 5 + 30) + 20;
    text(PAD, y_p, "A PASSAGE AS IT MIGHT BE, AT THREE TIMES: NO TORCH, ONLY THE TREES' CANDLES; THE CASTER BETWEEN THEM FOR SIZE", 1, 233, 194, 76);
    for (int f = 0; f < 2; f++) {
        side_scene(f);
        int mx = PAD + 60, my = y_p + 18 + f * (PH * 3 + 30);
        for (int y = 0; y < PH; y++) for (int x = 0; x < PW; x++) pal_px(mx + x * 3, my + y * 3, 3, scr[y][x], lit[y][x]);
        text(mx + PW * 3 + 10, my + 8, f ? "FRAME 2" : "FRAME 1", 1, 199, 155, 240);
    }
    if (!write_png(out)) { fprintf(stderr, "can't write %s\n", out); return 1; }
    printf("%s %dx%d\n", out, iw, ih);
    return 0;
}
