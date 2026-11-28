/* Christmas trees for the owner's look (a Christmas mode, not yet planned): two trees, lit by candles, in CATACOMB's palette.
 * The approved sheet's trees (III and IV) are the game's own art since part 2 of step 3 (src/art/parts/christmas.c); I and II the first sheet's. Each tree is drawn twice from one design: as a crypt sprite (64 by 64,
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

/* the trees themselves are the game's art now (src/art/parts/christmas.c, crawl_xmas_tree); this draws its sheets from there */
/* ---- drawing them ---- */
static uint8_t spr_c[2][2][TS * TS];                                    /* [tree][frame], crypt sprites */
#define SW 32
#define SH 40
static uint8_t spr_s[2][2][SW * SH];                                    /* and in a side passage */
static void make(uint8_t *buf, int w, int h, float s, int tree, int frame) { crawl_xmas_tree(buf, w, h, s, tree, frame); }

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
