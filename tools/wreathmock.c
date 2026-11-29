/* Wreaths for the wall torches (docs/PLAN-christmas.md, step 2): every wall torch a wreath with a candle in its middle, giving the
 * same light. Four wreaths for variety, each with its own accent from the crypt: A holly, B bone and yew, C iron and pine, D frosted.
 * The approved sheet (media/sheets/christmas/wreaths_draft2.png), drawn from the game's art (src/art/parts/christmas.c).
 * Drawn as a wall's overlay (64 by 64, the wall showing round it) on each run's stone, lit, and as an event leaves a torch:
 * guttering, just snuffed, cold; and as a side passage's 16-pixel tile. Approved; in the game since part 1 of step 3.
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

/* the wreaths themselves are the game's art now (src/art/parts/christmas.c, crawl_xmas_wreath); this draws its sheet from there */
static void make(uint8_t *buf, int w, int h, float s, float cx, float cy, int kind, int st, int frame) { crawl_xmas_wreath(buf, w, h, s, cx, cy, kind, st, frame); }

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
