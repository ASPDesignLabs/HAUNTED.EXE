/* Snow for the side passages (docs/PLAN-christmas.md, step 2): in December the moss on the blocks' tops becomes snow, with a few
 * icicles; and a falling-snow layer the World Editor can lay, in December or out of it, in one of two kinds: SNOWFALL, flakes
 * drifting down over whatever back wall is there, and OPEN SKY, the back wall broken away onto a night sky with snow coming
 * through. The flakes are drawn each frame at three depths, not baked. A draft for the owner's look; nothing of it is in the game.
 *
 *   make build/snowmock && build/snowmock out.png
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
static uint32_t hs(int a, int b, int c) { uint32_t h = (uint32_t)a * 374761393u + (uint32_t)b * 668265263u + (uint32_t)c * 2246822519u; h = (h ^ (h >> 13)) * 1274126177u; return h ^ (h >> 16); }
static uint8_t rc(int ramp, int k) { return (uint8_t)(ramp + (k < 0 ? 0 : k > 15 ? 15 : k)); }

/* ---- snow on a top edge, in place of the moss: a cap that lumps and wraps every 16, its underside in shadow, a few icicles ---- */
static uint8_t tile_snow[2][STS * STS];
static void snow_cap(uint8_t *t, const uint8_t *bare, int seed) {
    memcpy(t, bare, STS * STS);
    for (int x = 0; x < STS; x++) {
        float a = x * 6.2832f / STS;
        int d = 2 + (int)lroundf(1.0f + 0.9f * sinf(a * 2 + seed) + 0.6f * sinf(a * 3 + seed * 2.1f));   /* 1 to 4 deep, wrapping */
        if (d < 1) d = 1;
        for (int y = 0; y < d; y++) {
            int k = y == 0 ? 15 : y == d - 1 ? 11 : 13 + (int)(hs(x, y, seed) % 2);
            t[y * STS + x] = rc(y == 0 && hs(x, 0, seed) % 3 ? R_GHOST : R_STONE, k);   /* cool white, a blue glint on top */
        }
        t[d * STS + x] = rc(R_STONE, 5);                                  /* the shadow under its lip */
        if (hs(x, 9, seed) % 13 == 0 && x > 0 && x < STS - 1) {           /* an icicle, now and then */
            int n = 2 + (int)(hs(x, 10, seed) % 3);
            for (int i = 1; i <= n; i++) t[(d + i) * STS + x] = rc(R_GHOST, 13 - i * 2);
        }
    }
}

/* ---- the falling snow, at three depths: far (small, dim, slow), middle, near (a cross, quick, swaying); x, y in the world ---- */
typedef struct { float speed, sway; int count, big; } Depth;
static const Depth DEP[3] = { { 9.0f, 0.6f, 10, 0 }, { 16.0f, 1.2f, 6, 0 }, { 26.0f, 2.2f, 3, 1 } };   /* flakes a 16-pixel cell, at each */
typedef void (*Plot)(int x, int y, int depth, int core);
static void flakes(int x0, int y0, int x1, int y1, float t, Plot plot) {   /* every flake in a world box, at a time */
    for (int d = 0; d < 3; d++)
        for (int cx = (x0 / STS) - 1; cx <= x1 / STS + 1; cx++)
            for (int k = 0; k < DEP[d].count; k++) {
                uint32_t h = hs(cx, k, d * 31 + 7);
                float fx = cx * STS + (h % STS), ph = (h >> 8) % 1000 / 1000.0f, period = 96.0f;   /* each column of flakes loops every 96 */
                float fy = fmodf(ph * period + t * DEP[d].speed, period);
                for (int rep = (int)floorf((y0 - fy) / period) - 1; rep <= (int)ceilf((y1 - fy) / period) + 1; rep++) {
                    float y = fy + rep * period;
                    float x = fx + DEP[d].sway * sinf(y * 0.09f + h % 7 + t * 1.3f);
                    int ix = (int)lroundf(x), iy = (int)lroundf(y);
                    if (ix < x0 || iy < y0 || ix > x1 || iy > y1) continue;
                    plot(ix, iy, d, 1);
                    if (DEP[d].big) { plot(ix - 1, iy, d, 0); plot(ix + 1, iy, d, 0); plot(ix, iy - 1, d, 0); plot(ix, iy + 1, d, 0); }
                }
            }
}

/* ---- a passage's strip, as the side passages draw it: the far wall, the back wall, the tiles, and the snow's layers ---- */
#define PW 288
#define PH 112
static uint8_t scr[PH][PW];
static int lit[PH][PW];
static uint8_t zone[PH][PW];                                         /* 1 snowfall over the wall, 2 open sky */
static void spx(int x, int y, uint8_t c, int l) { if (x >= 0 && y >= 0 && x < PW && y < PH) { scr[y][x] = c; lit[y][x] = l; } }
static void plot_scene(int x, int y, int d, int core) {
    if (x < 0 || y < 0 || x >= PW || y >= PH || !zone[y][x]) return;
    if (zone[y][x] == 2) spx(x, y, d == 0 ? (uint8_t)(R_GLOW + 9) : core ? C_WHITE : (uint8_t)(R_GLOW + 12), -1);   /* under the sky: full bright */
    else spx(x, y, d == 0 ? rc(R_GHOST, 12) : core ? rc(R_GHOST, 15) : rc(R_GHOST, 13), d == 0 ? 20 : 26);
}
static const char *MAP[7] = {                                         /* # stone, = brick, , back wall, s snowfall, k open sky, L ledge */
    "##################",
    "#,,,,,kkkkk,,,,,,#",
    "#,,,,kkkkkkk,,ss,#",
    "#,,,,,kkkkk,,sss,#",
    "#,,LLL,,,,,,,ss=,#",
    "##############==##",
    "##################",
};
static void scene(float t, int snow, int layers) {                    /* layers: 0 the passage as it is, without them */
    memset(zone, 0, sizeof zone);
    for (int y = 0; y < PH; y++) for (int x = 0; x < PW; x++) { scr[y][x] = side_tile[ST_FAR][(y % STS) * STS + x % STS]; lit[y][x] = 7; }
    for (int ty = 0; ty < 7; ty++) for (int tx = 0; tx < 18; tx++) {
        char ch = MAP[ty][tx];
        if (!layers && (ch == 's' || ch == 'k')) ch = ',';
        int ox = tx * STS, oy = ty * STS;
        int topopen = ty > 0 && MAP[ty - 1][tx] != '#' && MAP[ty - 1][tx] != '=';
        const uint8_t *t = NULL; int light = 24;
        if (ch == '#') t = topopen ? (snow ? tile_snow[0] : side_tile[ST_STONE_TOP]) : side_tile[ST_STONE0 + (tx * 7 + ty * 3) % 3];
        else if (ch == '=') t = topopen ? (snow ? tile_snow[1] : side_tile[ST_BRICK_TOP]) : side_tile[ST_BRICK];
        else { t = side_tile[(tx + ty) % 3 ? ST_BACK0 : ST_BACK1]; light = 14; }
        for (int y = 0; y < STS; y++) for (int x = 0; x < STS; x++) {
            uint8_t c = t[y * STS + x];
            if (c != C_CLEAR) { scr[oy + y][ox + x] = c; lit[oy + y][ox + x] = light; }
            if (ch == 's' && layers) zone[oy + y][ox + x] = 1;
            if (ch == 'k') {                                          /* the open sky: the wall broken back, raggedly, from its edges */
                int wx = ox + x, wy = oy + y, edge = 99;
                for (int k = 0; k < 4; k++) {
                    int nx = tx + (k == 0) - (k == 1), ny = ty + (k == 2) - (k == 3);
                    if (MAP[ny][nx] == 'k') continue;
                    int dist = k == 0 ? STS - 1 - x : k == 1 ? x : k == 2 ? STS - 1 - y : y;
                    if (dist < edge) edge = dist;
                }
                int teeth = 1 + (int)(hs(wx / 3, wy / 3, 41) % 4);
                if (edge >= teeth) {
                    static const int BAYER[4][4] = { { 0, 8, 2, 10 }, { 12, 4, 14, 6 }, { 3, 11, 1, 9 }, { 15, 7, 13, 5 } };
                    float g = (float)(wy - STS) / (3 * STS);          /* night: near black above, a deep blue lower down, evenly mixed */
                    int b = BAYER[wy & 3][wx & 3];
                    uint8_t sky = b < (int)(g * 9.0f) ? (uint8_t)R_GLOW : b < 4 + (int)(g * 8.0f) ? (uint8_t)(R_STONE + 1) : (uint8_t)(R_CEIL + 1);
                    if (hs(wx, wy, 77) % 97 == 0) sky = (uint8_t)(R_GLOW + 11);   /* a star */
                    scr[wy][wx] = sky; lit[wy][wx] = -1; zone[wy][wx] = 2;
                } else if (edge == teeth - 1) { scr[wy][wx] = rc(R_STONE, 3); lit[wy][wx] = 14; }   /* the broken edge in shadow */
            }
        }
    }
    for (int x = 3 * STS; x < 6 * STS; x++) for (int y = 0; y < STS; y++) {   /* the ledge, its top snowed too */
        uint8_t c = side_tile[ST_LEDGE][y * STS + x % STS];
        if (c != C_CLEAR) { scr[4 * STS + y][x] = c; lit[4 * STS + y][x] = 24; }
    }
    if (snow) for (int x = 3 * STS; x < 6 * STS; x++) { int d = 1 + (int)(hs(x, 2, 5) % 2); for (int y = 0; y < d; y++) { scr[4 * STS + y][x] = rc(y ? R_STONE : R_GHOST, y ? 13 : 15); lit[4 * STS + y][x] = 24; } }
    if (layers) flakes(0, 0, PW - 1, PH - 1, t, plot_scene);
    for (int y = 0; y < SF_H; y++) for (int x = 0; x < SF_W; x++) { uint8_t c = side_fig[SF_IDLE0][y * SF_W + x]; if (c != C_CLEAR) { scr[5 * STS - SF_H + y][9 * STS + x] = c; lit[5 * STS - SF_H + y][9 * STS + x] = 20; } }
}

int main(int argc, char **argv) {
    const char *out = argc > 1 ? argv[1] : "build/snowmock.png";
    crawl_art_init(); crawl_art_level(1); crawl_art_run(1);
    side_art_init();
    snow_cap(tile_snow[0], side_tile[ST_STONE0], 4);
    snow_cap(tile_snow[1], side_tile[ST_BRICK], 6);
    const int PAD = 14;
    iw = PAD * 2 + PW * 3 + 140; ih = 3000;
    img = calloc((size_t)iw * ih, 3);
    rect(0, 0, iw, ih, 16, 14, 20);
    text(PAD, 14, "SNOW FOR THE SIDE PASSAGES: A DRAFT FOR THE OWNER'S LOOK", 2, 233, 194, 76);
    text(PAD, 46, "IN DECEMBER THE MOSS ON THE BLOCKS' TOPS BECOMES SNOW, WITH A FEW ICICLES. AND A FALLING SNOW LAYER FOR THE WORLD", 1, 216, 208, 189);
    text(PAD, 60, "EDITOR, IN DECEMBER OR OUT OF IT, IN TWO KINDS: SNOWFALL, FLAKES DRIFTING DOWN OVER WHATEVER BACK WALL IS THERE; AND OPEN", 1, 216, 208, 189);
    text(PAD, 74, "SKY, THE BACK WALL BROKEN AWAY ONTO A NIGHT SKY WITH SNOW COMING THROUGH. THE FLAKES FALL AT THREE DEPTHS, DRAWN EACH FRAME.", 1, 216, 208, 189);
    int y = 104;
    text(PAD, y, "THE TOPS, AT SIX TIMES: AS THEY ARE, AND IN DECEMBER", 1, 233, 194, 76);
    y += 16;
    const uint8_t *T[4] = { side_tile[ST_STONE_TOP], tile_snow[0], side_tile[ST_BRICK_TOP], tile_snow[1] };
    static const char *TL[4] = { "STONE TOP", "STONE, SNOWED", "BRICK TOP", "BRICK, SNOWED" };
    for (int i = 0; i < 4; i++) {
        int cx = PAD + 140 + i * (STS * 6 * 2 + 24);
        for (int rep = 0; rep < 2; rep++)
            for (int yy = 0; yy < STS; yy++) for (int xx = 0; xx < STS; xx++) pal_px(cx + rep * STS * 6 + xx * 6, y + yy * 6, 6, T[i][yy * STS + xx], 24);
        text(cx, y + STS * 6 + 6, TL[i], 1, 190, 180, 170);
    }
    y += STS * 6 + 30;
    for (int f = 0; f < 2; f++) {
        text(PAD, y, f ? "IN DECEMBER, AND THE SNOW'S TWO LAYERS: OPEN SKY (MIDDLE), SNOWFALL (RIGHT); AT THREE TIMES" : "A PASSAGE AS IT IS, AT THREE TIMES", 1, 233, 194, 76);
        y += 16;
        scene(0.0f, f, f);
        for (int yy = 0; yy < PH; yy++) for (int xx = 0; xx < PW; xx++) {
            int l = lit[yy][xx];
            pal_px(PAD + 140 + xx * 3, y + yy * 3, 3, scr[yy][xx], l < 0 ? 24 : l);
        }
        y += PH * 3 + 16;
    }
    text(PAD, y, "THE SNOW FALLING: FOUR MOMENTS A QUARTER OF A SECOND APART (THE TWO LAYERS, AT THREE TIMES)", 1, 233, 194, 76);
    y += 16;
    for (int f = 0; f < 4; f++) {
        scene(f * 0.25f, 1, 1);
        int cx = PAD + 140 + (f % 2) * (11 * STS * 3 / 2 + 24 + 150), cy = y + (f / 2) * (4 * STS * 3 / 2 + 20);
        for (int yy = 0; yy < 4 * STS; yy++) for (int xx = 5 * STS; xx < 17 * STS; xx++) {
            int l = lit[yy][xx];
            pal_px(cx + (xx - 5 * STS) * 3 / 2, cy + yy * 3 / 2, 2, scr[yy][xx], l < 0 ? 24 : l);
        }
    }
    y += 2 * (4 * STS * 3 / 2 + 20) + 10;
    ih = y;
    if (!write_png(out)) { fprintf(stderr, "can't write %s\n", out); return 1; }
    printf("%s %dx%d\n", out, iw, ih);
    return 0;
}
