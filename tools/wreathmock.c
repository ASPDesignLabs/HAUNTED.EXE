/* Wreaths for the wall torches (docs/PLAN-christmas.md, step 2): every wall torch a wreath with a candle in its middle, giving the
 * same light. Four wreaths for variety, each with its own accent from the crypt: A holly, B bone and yew, C iron and pine, D frosted.
 * Drawn as a wall's overlay (64 by 64, the wall showing round it) on each run's stone, lit, and as an event leaves a torch:
 * guttering, just snuffed, cold; and as a side passage's 16-pixel tile. A draft for the owner's look; nothing of it is in the game.
 *
 *   make build/wreathmock && build/wreathmock out.png
 */
#include "crawl.h"
#include "side_art.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <zlib.h>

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

/* ---- a canvas, row-major, C_CLEAR clear; drawn in a design of the 64 texture, the wreath's middle at (32, 30) ---- */
static uint8_t *tb;
static int tw, th;
static float tsc, tcx, tcy;                                         /* scale, and where the design's middle falls */
static void tpx(int x, int y, uint8_t c) { if ((unsigned)x < (unsigned)tw && (unsigned)y < (unsigned)th) tb[y * tw + x] = c; }
static float dX(int px) { return 32.0f + (px + 0.5f - tcx) / tsc; }
static float dY(int py) { return 30.0f + (py + 0.5f - tcy) / tsc; }
static int bX(float X) { return (int)floorf(tcx + (X - 32.0f) * tsc); }
static int bY(float Y) { return (int)floorf(tcy + (Y - 30.0f) * tsc); }
static int big(void) { return tsc > 0.9f; }
static uint32_t hs(int x, int y, uint32_t s) { uint32_t h = (uint32_t)x * 374761393u + (uint32_t)y * 668265263u + s * 2246822519u; h = (h ^ (h >> 13)) * 1274126177u; return h ^ (h >> 16); }
static float hf(int x, int y, uint32_t s) { return (hs(x, y, s) & 0xFFFF) / 65535.0f; }
static float vn1(float x, uint32_t s) { int i = (int)floorf(x); float f = x - i; f = f * f * (3 - 2 * f); return hf(i, 7, s) + (hf(i + 1, 7, s) - hf(i, 7, s)) * f; }
static float vn2(float x, float y, uint32_t s) {
    int i = (int)floorf(x), j = (int)floorf(y); float fx = x - i, fy = y - j; fx = fx * fx * (3 - 2 * fx); fy = fy * fy * (3 - 2 * fy);
    float a = hf(i, j, s), b = hf(i + 1, j, s), c = hf(i, j + 1, s), d = hf(i + 1, j + 1, s);
    return a + (b - a) * fx + (c - a) * fy + (a - b - c + d) * fx * fy;
}
static uint8_t shd(int ramp, float v) { int i = (int)(v * 15.0f + 0.5f); return (uint8_t)(ramp + (i < 0 ? 0 : i > 15 ? 15 : i)); }
static void outline(uint8_t c) {
    uint8_t *cp = malloc((size_t)tw * th); memcpy(cp, tb, (size_t)tw * th);
    for (int y = 0; y < th; y++) for (int x = 0; x < tw; x++) {
        if (cp[y * tw + x] != C_CLEAR) continue;
        for (int k = 0; k < 4; k++) { int xx = x + (k == 0) - (k == 1), yy = y + (k == 2) - (k == 3); uint8_t n = (unsigned)xx < (unsigned)tw && (unsigned)yy < (unsigned)th ? cp[yy * tw + xx] : C_CLEAR;
            if (n != C_CLEAR && !IS_FULLBRIGHT(n)) { tb[y * tw + x] = c; break; } }
    }
    free(cp);
}

/* the ring: needles in clumps, ragged in and out, lit from above and the left and from the candle within */
#define RO 14.0f
#define RI 7.5f
/* the ring: sprigs laid round it one over the next, each tapering to a lighter tip, its edges bristling with needles; their tips
 * poke out unevenly and the wall shows between them, so it is never a hoop. spike: how far the needles bristle (pine more, yew
 * less); thin: the sprigs' width */
static int8_t ringmap[TS * TS];                                       /* which sprig each pixel is, for the frost */
static void ring_k(uint32_t seed, float dark, float frost, float spike, float thin) {
    memset(ringmap, -1, sizeof ringmap);
    int n = big() ? 24 : 14;
    for (int i = 0; i < n; i++) {
        float a = i * 6.2832f / n + (hf(i, 1, seed) - 0.5f) * 0.18f;
        float r = (RO + RI) * 0.5f + 1.0f + (hf(i, 2, seed) - 0.5f) * 2.0f;
        float L = 8.5f + hf(i, 3, seed) * 3.5f, w = (2.6f + hf(i, 4, seed) * 1.0f) * thin;
        float tilt = -0.1f + hf(i, 5, seed) * 0.8f;                         /* tips out of the round, the eye kept open */                      /* in or out of the round */
        float dx = -sinf(a) * cosf(tilt) + cosf(a) * sinf(tilt), dy = cosf(a) * cosf(tilt) + sinf(a) * sinf(tilt);
        float px0 = 32 + cosf(a) * r - dx * L * 0.45f, py0 = 30 + sinf(a) * r - dy * L * 0.45f;
        int bx0 = bX(fminf(px0, px0 + dx * L) - w - spike - 1), bx1 = bX(fmaxf(px0, px0 + dx * L) + w + spike + 1);
        int by0 = bY(fminf(py0, py0 + dy * L) - w - spike - 1), by1 = bY(fmaxf(py0, py0 + dy * L) + w + spike + 1);
        for (int y = by0; y <= by1; y++) for (int x = bx0; x <= bx1; x++) {
            if ((unsigned)x >= (unsigned)tw || (unsigned)y >= (unsigned)th) continue;
            float X = dX(x), Y = dY(y), qx = X - px0, qy = Y - py0, t = (qx * dx + qy * dy) / L;
            if (t < -0.05f || t > 1.08f) continue;
            float side = qx * -dy + qy * dx, wt = w * (t < 0.15f ? 0.55f + 3.0f * t : 1.0f - 0.75f * (t - 0.15f) / 0.93f);
            float bristle = spike * (hf(x, y, seed + i) - 0.35f);           /* needles past the edge */
            if (fabsf(side) > wt + bristle) continue;
            if (t > 1.0f && hf(x, y, seed + 70 + i) < 0.5f) continue;      /* a ragged tip */
            float rx = X - 32, ry = Y - 30, rd = sqrtf(rx * rx + ry * ry) + 0.01f;
            float v = 0.24f + 0.26f * t - 0.12f * fabsf(side) / (wt + 0.01f);   /* lighter to the tip, dark down its spine's edges */
            v += 0.14f * (-rx - ry) / rd * fminf(1.0f, rd / RO);                  /* the outside lit from up and left */
            v += 0.16f * fmaxf(0, 1.0f - (rd - RI) / 4.0f);                       /* the inside by the candle */
            v += 0.16f * (vn2(X * 0.5f, Y * 0.5f, seed + 7) - 0.5f);
            if (side * (i & 1 ? 1 : -1) > wt * 0.3f) v -= 0.06f;                  /* each sprig's shaded flank */
            float nz = hf(x, y, seed + 3);
            if (nz > 0.82f) v += 0.08f; else if (nz < 0.16f) v -= 0.10f;
            tpx(x, y, shd(R_MOSS, v * dark));
            ringmap[y * tw + x] = (int8_t)i;
        }
    }
    if (frost <= 0) return;
    for (int y = 1; y < th; y++) for (int x = 0; x < tw; x++) {          /* rime where a sprig's upper edge meets the air or the next */
        int k = ringmap[y * tw + x];
        if (k < 0 || ringmap[(y - 1) * tw + x] == k || dY(y) > 31.0f) continue;     /* only where it would settle: the upper side */
        float r = hf(x, y, seed + 99);
        if (r < frost * (ringmap[(y - 1) * tw + x] < 0 ? 1.0f : 0.45f)) tb[y * tw + x] = shd(r < frost * 0.6f ? R_GHOST : R_STONE, r < frost * 0.6f ? 0.6f + r * 0.4f : 0.62f);
    }
}
static void ring(uint32_t seed, float dark, float frost) { ring_k(seed, dark, frost, 1.2f, 1.0f); }
static void at(float a, float r, float *X, float *Y) { *X = 32.0f + cosf(a) * r; *Y = 30.0f + sinf(a) * r; }

/* the candle: on an iron dish in the ring's eye; st 0 lit, 1 guttering, 2 just snuffed, 3 cold */
static void candle(int frame, int st, uint8_t wax, int drips) {
    int cx = bX(32), base = bY(36.5f), wid = big() ? 4 : 2, hgt = big() ? 9 : 4;
    if (st >= 1) hgt -= big() ? 2 : 1;                                 /* burnt low */
    int x0 = cx - wid / 2;
    for (int x = x0 - (big() ? 3 : 1); x <= x0 + wid - 1 + (big() ? 3 : 1); x++) tpx(x, base + 1, shd(R_IRON, 0.62f - (x > cx) * 0.25f));   /* the dish */
    if (big()) { tpx(cx - 1, base + 2, shd(R_IRON, 0.35f)); tpx(cx, base + 2, shd(R_IRON, 0.3f)); }
    for (int y = 0; y < hgt; y++) for (int x = 0; x < wid; x++) {
        uint8_t c = (uint8_t)(wax - (x == wid - 1 ? 4 : x == 0 ? 0 : 1) - (y == 0 ? 2 : 0));
        if (y == hgt - 1 && x > 0 && x < wid - 1 && big()) c = (uint8_t)(wax - 3);                      /* the cup round the wick */
        tpx(x0 + x, base - y, c);
    }
    if (drips && big()) { tpx(x0 - 0, base - hgt + 2, (uint8_t)(wax - 1)); tpx(x0 + wid - 1, base - hgt + 4, (uint8_t)(wax - 4)); tpx(x0 + wid, base - hgt + 3, (uint8_t)(wax - 3)); tpx(x0 + wid, base, (uint8_t)(wax - 5)); }
    int top = base - hgt, wx = cx - (big() ? 0 : 1) + (big() ? 0 : 1) - (wid == 4 ? 0 : 0);
    if (wid == 4) wx = cx - 1 + (frame & 1);
    if (st == 3) { tpx(wx, top, shd(R_IRON, 0.08f)); return; }                                 /* cold: a black wick */
    if (st == 2) {                                                                             /* snuffed: an ember, a thread of smoke */
        tpx(wx, top, R_FLAME + 7);
        int n = big() ? 9 : 4;
        for (int i = 1; i <= n; i++) { int sx = wx + (int)lroundf(sinf(i * 0.8f + frame) * (big() ? 1.3f : 0.6f)); tpx(sx, top - i, shd(R_GHOST, 0.62f - i * 0.035f)); }
        return;
    }
    if (st == 1) {                                                                             /* guttering: low and blue at the root */
        tpx(wx, top, R_GLOW + 6);
        tpx(wx + (frame ? 1 : 0), top - 1, R_FLAME + 9);
        return;
    }
    int sway = frame == 1 ? -1 : frame == 2 ? 1 : 0, tall = big() ? (frame == 2 ? 7 : 6) : 3;  /* lit: a teardrop, three frames */
    for (int i = 0; i < tall; i++) {
        float t = i / (float)(tall - 1);
        int w2 = big() ? (t < 0.55f ? 1 : 0) : 0, sx = wx + (t > 0.5f ? sway : 0);
        uint8_t c = (uint8_t)(R_FLAME + (int)(15 - t * 9));
        for (int x = -w2; x <= w2 + (big() && t < 0.55f && wid == 4 ? 0 : 0); x++) tpx(sx + x, top - 1 - i, x == 0 ? c : (uint8_t)(c - 4));
    }
    tpx(wx, top - 1, R_FLAME + 15); if (big()) tpx(wx, top - 2, C_WHITE);
}
static void bow(float X, float Y, int ramp) {                        /* a bow: two loops, two tails */
    int x = bX(X), y = bY(Y);
    if (!big()) { tpx(x - 1, y, shd(ramp, 0.7f)); tpx(x, y, shd(ramp, 0.5f)); tpx(x + 1, y, shd(ramp, 0.7f)); tpx(x - 1, y + 1, shd(ramp, 0.45f)); tpx(x + 1, y + 1, shd(ramp, 0.45f)); return; }
    static const char *B[7] = { "##.....##", "###...###", "####o####", "###ooo###", "##.#o#.##", "...#.#...", "..#...#.." };
    for (int yy = 0; yy < 7; yy++) for (int xx = 0; xx < 9; xx++) { char c = B[yy][xx]; if (c == '.') continue; tpx(x - 4 + xx, y - 2 + yy, shd(ramp, c == 'o' ? 0.42f : 0.78f - (xx > 4) * 0.2f - yy * 0.03f)); }
}
static void ribbon_up(float X0, float Y0, int ramp, int chain) {      /* from the ring's top to the nail above it */
    int x = bX(X0), y0 = bY(Y0), ny = bY(12);
    for (int y = ny + 1; y <= y0; y++) {
        if (chain) tpx(x, y, shd(R_IRON, (y & 1) ? 0.65f : 0.3f));
        else { tpx(x - 1 + (y < (ny + y0) / 2), y, shd(ramp, 0.72f)); if (big()) tpx(x + (y < (ny + y0) / 2), y, shd(ramp, 0.45f)); }
    }
    tpx(x, ny, shd(R_IRON, 0.75f)); if (big()) { tpx(x + 1, ny, shd(R_IRON, 0.4f)); tpx(x, ny - 1, shd(R_IRON, 0.55f)); }   /* the nail */
}
static void skull5(int x, int y) {
    static const char *S[5] = { ".###.", "#####", "#o#o#", "##.##", ".#.#." };
    for (int yy = 0; yy < 5; yy++) for (int xx = 0; xx < 5; xx++) { char c = S[yy][xx]; if (c == '.') continue; tpx(x - 2 + xx, y + yy, c == 'o' ? (uint8_t)(R_BONE + 1) : shd(R_BONE, 0.85f - yy * 0.06f - (xx > 2) * 0.1f)); }
}

/* the four, each st 0..3 and frame 0..2 */
static void wreath(int kind, int st, int frame) {
    float X, Y;
    switch (kind) {
    case 0:                                                           /* A, holly: berries, a red bow, a tallow candle */
        ribbon_up(32, 30 - RO + 1.5f, R_BLOOD, 0);
        ring(11, 1.0f, 0);
        outline(R_MOSS);
        for (int i = 0; i < 7; i++) {
            at(-1.9f + i * 0.85f, (RO + RI) * 0.5f + ((i & 1) ? 2.5f : -1.0f), &X, &Y);
            int x = bX(X), y = bY(Y);
            if (big()) { tpx(x - 2, y + 1, shd(R_MOSS, 0.12f)); tpx(x - 1, y + 1, shd(R_MOSS, 0.2f)); tpx(x + 2, y, shd(R_MOSS, 0.12f)); tpx(x + 1, y + 1, shd(R_MOSS, 0.18f)); }
            tpx(x, y, shd(R_BLOOD, 0.9f)); if (big()) { tpx(x + 1, y, shd(R_BLOOD, 0.62f)); tpx(x, y - 1, shd(R_BLOOD, 0.7f)); }
        }
        bow(32, 30 + RO - 1, R_BLOOD);
        candle(frame, st, R_BONE + 15, 0);
        break;
    case 1:                                                           /* B, bone and yew: finger bones, a little skull, mourning violet */
        ribbon_up(32, 30 - RO + 1.5f, R_PURPLE, 0);
        ring_k(23, 0.66f, 0, 0.7f, 0.85f);                            /* yew: flat, dark, close */
        outline(R_MOSS);
        for (int i = 0; i < 8; i++) {
            float a = i * 0.785f + 0.3f; at(a, (RO + RI) * 0.5f + 0.5f, &X, &Y);
            if (i == 2) continue;                                     /* the skull's place, at the foot */
            float tx = -sinf(a), ty = cosf(a); int n = big() ? 4 : 1;
            for (int k = -n / 2; k <= n / 2; k++) tpx(bX(X + tx * k / tsc * 0.9f), bY(Y + ty * k / tsc * 0.9f), shd(R_BONE, 0.8f - (k > 0) * 0.15f));
        }
        if (big()) skull5(bX(32), bY(30 + RO - 4)); else tpx(bX(32), bY(30 + RO - 2), shd(R_BONE, 0.85f));
        bow(32, 30 - RO + 2, R_PURPLE);
        candle(frame, st, R_BONE + 14, 1);
        break;
    case 2:                                                           /* C, iron and pine: a wrought hoop, cones, a chain, honey wax */
        ribbon_up(32, 30 - RO + 1.0f, R_IRON, 1);
        for (int py = 0; py < th; py++) for (int px = 0; px < tw; px++) {   /* the hoop under the sprigs */
            float dx = dX(px) - 32, dy = dY(py) - 30, d = sqrtf(dx * dx + dy * dy);
            if (fabsf(d - (RO + RI) * 0.5f) < (big() ? 1.3f : 0.7f)) tpx(px, py, shd(R_IRON, 0.5f + 0.25f * (-dx - dy) / (d + 0.01f)));
        }
        ring_k(37, 0.9f, 0, 2.0f, 0.9f);                              /* pine: long needles */
        for (int py = 0; py < th; py++) for (int px = 0; px < tw; px++) {   /* the hoop showing between them */
            float dx = dX(px) - 32, dy = dY(py) - 30, d = sqrtf(dx * dx + dy * dy);
            if (fabsf(d - (RO + RI) * 0.5f) < (big() ? 1.0f : 0.6f) && vn1(atan2f(dy, dx) * 5.0f, 41) > 0.55f) tpx(px, py, shd(R_IRON, 0.55f + 0.25f * (-dx - dy) / (d + 0.01f)));
        }
        outline(R_MOSS);
        for (int i = 0; i < 5; i++) {                                 /* pine cones */
            at(0.6f + i * 1.25f, (RO + RI) * 0.5f + 1.5f, &X, &Y);
            int x = bX(X), y = bY(Y);
            if (big()) { static const char *C[5] = { ".#.", "###", "#o#", "###", ".#." };
                for (int yy = 0; yy < 5; yy++) for (int xx = 0; xx < 3; xx++) if (C[yy][xx] != '.') tpx(x - 1 + xx, y - 2 + yy, shd(R_WOOD, C[yy][xx] == 'o' ? 0.25f : 0.62f - yy * 0.06f - (xx == 2) * 0.12f)); }
            else tpx(x, y, shd(R_WOOD, 0.55f));
        }
        candle(frame, st, R_WARM + 15, 0);
        break;
    default:                                                          /* D, frosted: rime, bone beads, a red bow, a red candle weeping */
        ribbon_up(32, 30 - RO + 1.5f, R_BLOOD, 0);
        ring(53, 0.8f, 0.55f);
        outline(R_MOSS);
        for (int i = 0; i < (big() ? 26 : 8); i++) {                  /* bone beads, wound round */
            float a = i * (6.2832f / (big() ? 26 : 8)), r = (RO + RI) * 0.5f + 2.2f * sinf(a * 3.0f);
            at(a, r, &X, &Y); tpx(bX(X), bY(Y), shd(R_BONE, 0.85f));
        }
        bow(32, 30 - RO + 2, R_BLOOD);
        candle(frame, st, R_BLOOD + 13, 1);
        break;
    }
}
static void make(uint8_t *buf, int w, int h, float s, float cx, float cy, int kind, int st, int frame) {
    tb = buf; tw = w; th = h; tsc = s; tcx = cx; tcy = cy; memset(buf, C_CLEAR, (size_t)w * h);
    wreath(kind, st, frame);
}

/* ---- the sheet ---- */
static void wall_cell(int ox, int oy, int sc, const uint8_t *over, int overcol, int light, int glow) {
    const uint8_t *wall = crawl_tex[T_MATV(0, 0)];
    for (int y = 0; y < TS; y++) for (int x = 0; x < TS; x++) {
        uint8_t c = overcol ? over[x * TS + y] : over[y * TS + x];
        float g = glow ? fmaxf(0, 1 - hypotf(x - 32.0f, y - 26.0f) / 34.0f) : 0;
        int L = light + (int)(g * glow);
        pal_px(ox + x * sc, oy + y * sc, sc, c != C_CLEAR ? c : wall[x * TS + y], L);
    }
}
int main(int argc, char **argv) {
    const char *out = argc > 1 ? argv[1] : "build/wreathmock.png";
    crawl_art_init();
    static const int LEVELS[4] = { 1, 11, 21, 31 };
    static const char *RUN[4] = { "I  THE CRYPTS", "II  THE CATACOMBS", "III  THE HOLLOWS", "IV  THE DEEP" };
    static const char *COL[8] = { "THE TORCH", "A HOLLY", "B BONE", "C IRON", "D FROST", "GUTTER", "SNUFFED", "COLD" };
    const int PAD = 14, SC = 3, CW = TS * SC + 10, LAB = 150;
    iw = LAB + 8 * CW + PAD; ih = 3000;
    img = calloc((size_t)iw * ih, 3);
    rect(0, 0, iw, ih, 16, 14, 20);
    text(PAD, 14, "WREATHS FOR THE WALL TORCHES: A DRAFT FOR THE OWNER'S LOOK", 2, 233, 194, 76);
    text(PAD, 46, "EVERY WALL TORCH A WREATH WITH A CANDLE IN ITS MIDDLE, GIVING THE SAME LIGHT; FOUR FOR VARIETY, EACH WITH ITS OWN ACCENT", 1, 216, 208, 189);
    text(PAD, 60, "FROM THE CRYPT. A HOLLY: BERRIES, A RED BOW, TALLOW.  B BONE AND YEW: FINGER BONES, A LITTLE SKULL, MOURNING VIOLET, DRIPS.", 1, 216, 208, 189);
    text(PAD, 74, "C IRON AND PINE: A WROUGHT HOOP, CONES, HUNG ON A CHAIN, HONEY WAX.  D FROSTED: RIME, BONE BEADS, A RED BOW, A RED CANDLE.", 1, 216, 208, 189);
    text(PAD, 92, "THE LAST THREE ARE AS AN EVENT LEAVES A TORCH (EACH ROW'S WREATH IN TURN). THE FLAMES ARE FULL-BRIGHT; THE GLOW IS THE SHEET'S.", 1, 160, 150, 140);
    int y = 122;
    for (int c = 0; c < 8; c++) text(LAB + c * CW, y, COL[c], 1, c < 5 ? 199 : 160, c < 5 ? 155 : 150, c < 5 ? 240 : 140);
    y += 14;
    uint8_t b[TS * TS];
    for (int r = 0; r < 4; r++) {
        crawl_art_level(LEVELS[r]); crawl_art_run(LEVELS[r]);
        text(PAD, y + TS * SC / 2 - 4, RUN[r], 1, 216, 208, 189);
        wall_cell(LAB, y, SC, crawl_tex[T_FEAT + F1_TORCH], 1, 12, 14);
        for (int k = 0; k < 4; k++) { make(b, TS, TS, 1.0f, 32, 30, k, 0, r % 3); wall_cell(LAB + (1 + k) * CW, y, SC, b, 0, 12, 14); }
        for (int s = 1; s <= 3; s++) { make(b, TS, TS, 1.0f, 32, 30, r, s, s == 2 ? r & 1 : 0); wall_cell(LAB + (4 + s) * CW, y, SC, b, 0, s == 1 ? 11 : 8, s == 1 ? 6 : 0); }
        y += TS * SC + 12;
    }
    y += 10;
    text(PAD, y, "THE FLAME'S THREE FRAMES (A, AT SIX TIMES), AND THE GUTTER'S TWO", 1, 233, 194, 76);
    y += 16;
    crawl_art_level(1); crawl_art_run(1);
    for (int f = 0; f < 5; f++) {
        make(b, TS, TS, 1.0f, 32, 30, 0, f < 3 ? 0 : 1, f < 3 ? f : f - 3);
        const uint8_t *wall = crawl_tex[T_MATV(0, 0)];
        for (int yy = 14; yy < 44; yy++) for (int xx = 22; xx < 42; xx++) { uint8_t c = b[yy * TS + xx]; pal_px(LAB + f * 140 + (xx - 22) * 6, y + (yy - 14) * 6, 6, c != C_CLEAR ? c : wall[xx * TS + yy], 22); }
    }
    y += 30 * 6 + 24;
    text(PAD, y, "IN A SIDE PASSAGE: THE 16-PIXEL TILE, AT SIX TIMES, ON THE BACK WALL; A, B, C, D, THEN A'S THREE FRAMES AND ITS STATES", 1, 233, 194, 76);
    y += 16;
    side_art_init();
    uint8_t s16[STS * STS];
    static const int SK[9][3] = { { 0, 0, 0 }, { 1, 0, 0 }, { 2, 0, 0 }, { 3, 0, 0 }, { 0, 0, 1 }, { 0, 0, 2 }, { 0, 1, 0 }, { 0, 2, 0 }, { 0, 3, 0 } };   /* kind, state, frame */
    for (int i = 0; i < 9; i++) {
        int kind = SK[i][0], st = SK[i][1], fr = SK[i][2];
        make(s16, STS, STS, 0.42f, 8.0f, 8.5f, kind, st, fr);
        int cx = LAB + i * (STS * 6 + 14);
        for (int yy = 0; yy < STS; yy++) for (int xx = 0; xx < STS; xx++) {
            pal_px(cx + xx * 6, y + yy * 6, 6, side_tile[ST_BACK0][yy * STS + xx], 14);
            pal_px(cx + xx * 6, y + yy * 6, 6, s16[yy * STS + xx], 24);
        }
    }
    static const char *SL[9] = { "A", "B", "C", "D", "A 2", "A 3", "GUTTER", "SNUFFED", "COLD" };
    for (int i = 0; i < 9; i++) text(LAB + i * (STS * 6 + 14), y + STS * 6 + 6, SL[i], 1, 190, 180, 170);
    y += STS * 6 + 30;
    ih = y + 10;
    if (!write_png(out)) { fprintf(stderr, "can't write %s\n", out); return 1; }
    printf("%s %dx%d\n", out, iw, ih);
    return 0;
}
