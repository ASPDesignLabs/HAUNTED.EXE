/* Presents for the gold (docs/PLAN-christmas.md, step 2): each rank of treasure a pile of presents tied with bows, bigger and more
 * of them each rank up: the coins one (with the coins' second frame), the chalice two, the gems three, the crown four, the chest a
 * heap. Papers from the crypt's palette, some with its own accents: mourning black tied in bone, ivory printed with little skulls.
 * Every pile keeps some gold, for the twinkle the gold has. Approved; the game's own art since part 1 of step 3 (src/art/parts/christmas.c).
 *
 *   make build/presentmock && build/presentmock out.png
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
/* the piles themselves are the game's art now (src/art/parts/christmas.c, crawl_xmas_pile); this draws its sheet from there */
static uint8_t sp[TS * TS];
static void pile(int k, int frame) { crawl_xmas_pile(sp, k, frame); }

static void floor_cell(int ox, int oy, int sc, int light, const uint8_t *s, int colmaj) {   /* the run's wall, its floor, the thing on it */
    const uint8_t *wall = crawl_tex[T_MATV(0, 0)], *floor = crawl_tex[T_FLOORS];
    for (int y = 0; y < TS; y++) for (int x = 0; x < TS; x++) {
        uint8_t c = y < 40 ? wall[x * TS + y + 20] : floor[x * TS + ((y - 40) * 3) % TS];
        uint8_t t = colmaj ? s[x * TS + y] : s[y * TS + x];
        pal_px(ox + x * sc, oy + y * sc, sc, t != C_CLEAR ? t : c, t != C_CLEAR ? light : light - (y < 40 ? 4 : 2));
    }
}

int main(int argc, char **argv) {
    const char *out = argc > 1 ? argv[1] : "build/presentmock.png";
    crawl_art_init(); crawl_art_level(1); crawl_art_run(1);
    const int PAD = 14, SC = 3, CW = TS * SC + 12, LAB = 130;
    iw = LAB + 6 * CW + PAD; ih = 3000;
    img = calloc((size_t)iw * ih, 3);
    rect(0, 0, iw, ih, 16, 14, 20);
    text(PAD, 14, "PRESENTS FOR THE GOLD: A DRAFT FOR THE OWNER'S LOOK", 2, 233, 194, 76);
    text(PAD, 46, "THE SECOND TRY, MORE OF THE CRYPT: COFFINS AND A RELIQUARY UNDER A POINTED ROOF; CHAINS WITH A GOLD PADLOCK, BLACK LACE;", 1, 216, 208, 189);
    text(PAD, 60, "WAX SEALS PRESSED WITH A SKULL, DARK ROSES, BONE SKULL CHARMS; DAMASK'S QUATREFOILS, BATS, A COBWEB, LITTLE SKULLS. EVERY PILE", 1, 216, 208, 189);
    text(PAD, 74, "KEEPS SOME GOLD FOR THE TWINKLE THE GOLD HAS. THE COINS' SECOND FRAME (THEIR SHIMMER) LIFTS THE BOW A LITTLE.", 1, 216, 208, 189);
    int y = 104;
    static const char *COL[6] = { "COINS (10)", "COINS, FRAME 2", "CHALICE (25)", "GEMS (50)", "CROWN (100)", "CHEST (250)" };
    for (int c = 0; c < 6; c++) text(LAB + c * CW, y, COL[c], 1, 199, 155, 240);
    y += 14;
    text(PAD, y + TS * SC / 2 - 4, "AS IT IS", 1, 216, 208, 189);
    static const int WAS[6] = { SP_COINS_A, SP_COINS_B, SP_CHALICE, SP_GEMS, SP_CROWN, SP_CHEST };
    for (int c = 0; c < 6; c++) floor_cell(LAB + c * CW, y, SC, 24, crawl_spr[WAS[c]], 1);
    y += TS * SC + 12;
    static const int LEVELS[4] = { 1, 11, 21, 31 };
    static const char *RUN[4] = { "I  CRYPTS", "II  CATACOMBS", "III  HOLLOWS", "IV  THE DEEP" };
    for (int r = 0; r < 4; r++) {
        crawl_art_level(LEVELS[r]); crawl_art_run(LEVELS[r]);
        text(PAD, y + TS * SC / 2 - 4, RUN[r], 1, 216, 208, 189);
        for (int c = 0; c < 6; c++) { int k = c == 0 ? 0 : c == 1 ? 0 : c - 1; pile(k, c == 1); floor_cell(LAB + c * CW, y, SC, r ? 20 : 24, sp, 0); }
        y += TS * SC + 12;
    }
    y += 6;
    text(PAD, y, "THE CHEST'S HEAP AT SIX TIMES; IN A SIDE PASSAGE THE PILES AT HALF SIZE, AS THE GOLD IS SHOWN THERE (AT FOUR TIMES)", 1, 233, 194, 76);
    y += 16;
    crawl_art_level(1); crawl_art_run(1);
    pile(4, 0);
    for (int yy = 24; yy < TS; yy++) for (int xx = 2; xx < 58; xx++) pal_px(LAB + (xx - 2) * 6, y + (yy - 24) * 6, 6, sp[yy * TS + xx], 24);
    side_art_init();
    int sx0 = LAB + 56 * 6 + 30;
    for (int k = 0; k < 5; k++) {
        pile(k, 0);
        int cx = sx0 + k * (32 * 4 + 10);
        for (int yy = 0; yy < 32; yy++) for (int xx = 0; xx < 32; xx++) {
            pal_px(cx + xx * 4, y + yy * 4, 4, side_tile[(xx / 16 + yy / 16) & 1 ? ST_BACK0 : ST_BACK1][(yy % 16) * 16 + xx % 16], 14);
            int n = 0; uint8_t c = C_CLEAR;
            for (int q = 0; q < 4; q++) { uint8_t v = sp[(yy * 2 + (q >> 1)) * TS + xx * 2 + (q & 1)]; if (v != C_CLEAR) { n++; c = v; } }
            if (n >= 2) pal_px(cx + xx * 4, y + yy * 4, 4, c, 24);
        }
    }
    y += 40 * 6 + 20;
    ih = y;
    if (!write_png(out)) { fprintf(stderr, "can't write %s\n", out); return 1; }
    printf("%s %dx%d\n", out, iw, ih);
    return 0;
}
