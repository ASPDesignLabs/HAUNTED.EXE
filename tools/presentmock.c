/* Presents for the gold (docs/PLAN-christmas.md, step 2): each rank of treasure a pile of presents tied with bows, bigger and more
 * of them each rank up: the coins one (with the coins' second frame), the chalice two, the gems three, the crown four, the chest a
 * heap. Papers from the crypt's palette, some with its own accents: mourning black tied in bone, ivory printed with little skulls.
 * Every bow has a gold knot, for the twinkle the gold has. A draft for the owner's look; nothing of it is in the game.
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
static uint32_t hs(int x, int y, uint32_t s) { uint32_t h = (uint32_t)x * 374761393u + (uint32_t)y * 668265263u + s * 2246822519u; h = (h ^ (h >> 13)) * 1274126177u; return h ^ (h >> 16); }
static uint8_t shd(int ramp, float v) {
    if (ramp == R_GOLD) { int i = (int)(v * (NGOLD - 1) + 0.5f); return (uint8_t)(R_GOLD + (i < 0 ? 0 : i > NGOLD - 1 ? NGOLD - 1 : i)); }
    int i = (int)(v * 15.0f + 0.5f); return (uint8_t)(ramp + (i < 0 ? 0 : i > 15 ? 15 : i));
}

/* ---- a sprite's canvas, 64 by 64 row-major, the floor at its foot ---- */
static uint8_t sp[TS * TS];
static void px(int x, int y, uint8_t c) { if ((unsigned)x < TS && (unsigned)y < TS) sp[y * TS + x] = c; }

enum { PT_PLAIN, PT_STRIPE, PT_DOTS, PT_SKULLS, PT_CHECK };
typedef struct { int x, yb, w, h, d, paper, ribbon, pat; float tilt; } Box;   /* x left, yb its foot; w, h its front; d its depth */
#define SKEW 0.55f                                                    /* depth runs up and to the right */

static float paper_v(const Box *b, int fx, int fy, float base) {      /* the paper's pattern, on a face's own grid */
    if (b->paper == R_GOLD) base += 0.2f;                             /* gold leaf: its middle is brown, so lifted */
    switch (b->pat) {
    case PT_STRIPE: return base + (((fx + fy) / 2) % 3 == 0 ? 0.16f : 0);
    case PT_DOTS: return base + ((fx % 4 == 1 && fy % 4 == 1) || (fx % 4 == 3 && fy % 4 == 3) ? 0.2f : 0);
    case PT_CHECK: return base + (((fx / 2) + (fy / 2)) & 1 ? 0.1f : -0.04f);
    default: return base;
    }
}
static int skull_print(const Box *b, int fx, int fy) {                /* the ivory paper's little skulls: 3 by 3 on a 6 grid */
    if (b->pat != PT_SKULLS) return 0;
    int gx = (fx + 6 * ((fy / 6) & 1) / 2) % 6, gy = fy % 6;
    static const char *K[3] = { "###", "#.#", ".#." };
    return gx < 3 && gy < 3 && K[gy][gx] == '#';
}
static void box(const Box *b, int frame) {
    int rx = b->w / 2 - (b->w >= 8 ? 1 : 0), rw = b->w >= 10 ? 2 : 1;   /* the ribbon's band, down the middle */
    int ry = b->h / 2, rh = b->h >= 10 ? 2 : 1;
    float rz = b->d * 0.5f;
    for (float z = b->d; z >= 0; z -= 0.25f)                          /* the top, back to front */
        for (int x = 0; x < b->w; x++) {
            int sx = b->x + x + (int)floorf(z * SKEW + 0.5f), sy = b->yb - b->h - (int)floorf(z * SKEW + 0.5f);
            int fz = (int)z;
            int rib = (x >= rx && x < rx + rw) || fabsf(z - rz) < rw * 0.5f;
            uint8_t c = rib ? shd(b->ribbon, 0.86f) : shd(b->paper, paper_v(b, x, fz, 0.74f));
            if (!rib && skull_print(b, x, fz)) c = shd(R_IRON, 0.3f);
            if (z > b->d - 0.3f || x == 0) c = rib ? shd(b->ribbon, 0.7f) : shd(b->paper, 0.6f);   /* the far and left edges */
            px(sx, sy, c);
        }
    for (float z = 0; z <= b->d; z += 0.25f)                          /* the right side */
        for (int y = 0; y < b->h; y++) {
            int sx = b->x + b->w + (int)floorf(z * SKEW + 0.5f) - 1 + 1, sy = b->yb - b->h + 1 + y - (int)floorf(z * SKEW + 0.5f);
            int rib = (y >= ry && y < ry + rh) || fabsf(z - rz) < 0.01f * 0;
            uint8_t c = rib ? shd(b->ribbon, 0.5f) : shd(b->paper, paper_v(b, (int)z, y, 0.36f));
            if (!rib && skull_print(b, (int)z, y)) c = shd(R_IRON, 0.18f);
            px(sx, sy, c);
        }
    for (int y = 0; y < b->h; y++) for (int x = 0; x < b->w; x++) {   /* the front */
        int rib = (x >= rx && x < rx + rw) || (y >= ry && y < ry + rh);
        float v = 0.56f - 0.10f * y / (b->h + 0.01f) + (x == 0 ? 0.08f : 0) + ((hs(x, y, b->paper) & 15) == 0 ? 0.04f : 0);
        uint8_t c = rib ? shd(b->ribbon, x == rx || y == ry ? 0.74f : 0.6f) : shd(b->paper, paper_v(b, x, y, v));
        if (!rib && skull_print(b, x, y)) c = shd(R_IRON, 0.24f);
        if (y == b->h - 1) c = rib ? shd(b->ribbon, 0.42f) : shd(b->paper, 0.34f);   /* where it meets the floor */
        px(b->x + x, b->yb - b->h + 1 + y, c);
    }
    /* the bow on the top's middle: two loops, a gold knot (the twinkle's), two tails falling over the front */
    int kx = b->x + rx + (int)floorf(rz * SKEW + 0.5f) + (rw > 1 ? 0 : 0), ky = b->yb - b->h - (int)floorf(rz * SKEW + 0.5f);
    int big = b->w >= 10;
    if (big) {
        static const char *B[5] = { ".##...##.", "#..#.#..#", "#...o...#", ".###.###.", "...#.#..." };
        int lift = frame ? 1 : 0;                                     /* the coins' second frame: the bow lifts a little */
        for (int y = 0; y < 5; y++) for (int x = 0; x < 9; x++) {
            char ch = B[y][x]; if (ch == '.') continue;
            px(kx - 4 + x + (rw > 1), ky - 3 + y - (y < 3 ? lift : 0), ch == 'o' ? (uint8_t)(R_GOLD + NGOLD - 1) : shd(b->ribbon, 0.92f - y * 0.08f - (x > 4) * 0.12f));
        }
    } else {
        int lift = frame ? 1 : 0;
        px(kx - 1, ky - 1 - lift, shd(b->ribbon, 0.9f)); px(kx + 1, ky - 1 - lift, shd(b->ribbon, 0.75f));
        px(kx, ky - 1, (uint8_t)(R_GOLD + NGOLD - 1));
        px(kx - 2, ky - lift, shd(b->ribbon, 0.7f)); px(kx + 2, ky - lift, shd(b->ribbon, 0.6f));
    }
}
static void rim(void) {                                               /* a dark rim round the pile, as the crypt's sprites have */
    uint8_t cp[TS * TS]; memcpy(cp, sp, sizeof cp);
    for (int y = 0; y < TS; y++) for (int x = 0; x < TS; x++) {
        if (cp[y * TS + x] != C_CLEAR) continue;
        for (int k = 0; k < 4; k++) { int xx = x + (k == 0) - (k == 1), yy = y + (k == 2) - (k == 3);
            if ((unsigned)xx < TS && (unsigned)yy < TS && cp[yy * TS + xx] != C_CLEAR) { sp[y * TS + x] = R_IRON + 1; break; } }
    }
}

/* the papers: red tied in gold, green in red, mourning black in bone, ivory with skulls in violet, violet in bone, gold in red */
#define RED_GOLD     R_BLOOD, R_GOLD
#define GREEN_RED    R_MOSS, R_BLOOD
#define BLACK_BONE   R_IRON, R_BONE
#define IVORY_VIOLET R_BONE, R_PURPLE
#define VIOLET_BONE  R_PURPLE, R_BONE
#define GOLD_RED     R_GOLD, R_BLOOD
static const Box P1[] = { { 26, 63, 11, 9, 6, RED_GOLD, PT_PLAIN, 0 } };
static const Box P2[] = { { 18, 63, 12, 10, 6, GREEN_RED, PT_STRIPE, 0 }, { 33, 63, 10, 13, 5, BLACK_BONE, PT_PLAIN, 0 } };
static const Box P3[] = { { 30, 58, 10, 8, 5, VIOLET_BONE, PT_DOTS, 0 }, { 15, 63, 14, 11, 7, RED_GOLD, PT_PLAIN, 0 }, { 34, 63, 13, 9, 6, IVORY_VIOLET, PT_SKULLS, 0 } };
static const Box P4[] = { { 23, 52, 11, 9, 5, GOLD_RED, PT_CHECK, 0 }, { 11, 63, 12, 15, 6, BLACK_BONE, PT_PLAIN, 0 }, { 24, 63, 17, 11, 8, GREEN_RED, PT_STRIPE, 0 },
                          { 42, 63, 10, 8, 5, RED_GOLD, PT_DOTS, 0 } };
static const Box P5[] = { { 27, 41, 12, 9, 6, VIOLET_BONE, PT_DOTS, 0 }, { 13, 52, 13, 10, 6, IVORY_VIOLET, PT_SKULLS, 0 }, { 35, 52, 13, 11, 6, GOLD_RED, PT_CHECK, 0 },
                          { 7, 63, 12, 11, 6, GREEN_RED, PT_STRIPE, 0 }, { 19, 63, 20, 14, 9, RED_GOLD, PT_PLAIN, 0 }, { 41, 63, 12, 9, 5, BLACK_BONE, PT_PLAIN, 0 } };
static const struct { const Box *b; int n; const char *name; int was; } PILE[5] = {
    { P1, 1, "COINS (10)", SP_COINS_A }, { P2, 2, "CHALICE (25)", SP_CHALICE }, { P3, 3, "GEMS (50)", SP_GEMS },
    { P4, 4, "CROWN (100)", SP_CROWN }, { P5, 6, "CHEST (250)", SP_CHEST } };
static void pile(int k, int frame) {
    memset(sp, C_CLEAR, sizeof sp);
    for (int i = 0; i < PILE[k].n; i++) box(&PILE[k].b[i], frame);
    rim();
}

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
    text(PAD, 46, "EACH RANK OF TREASURE A PILE OF PRESENTS, BIGGER AND MORE OF THEM EACH RANK UP. PAPERS FROM THE CRYPT'S PALETTE: RED TIED", 1, 216, 208, 189);
    text(PAD, 60, "IN GOLD, GREEN IN RED, MOURNING BLACK IN BONE, IVORY PRINTED WITH LITTLE SKULLS, VIOLET IN BONE, GOLD IN RED. EVERY BOW HAS", 1, 216, 208, 189);
    text(PAD, 74, "A GOLD KNOT, FOR THE TWINKLE THE GOLD HAS. THE COINS' SECOND FRAME (THEIR SHIMMER) LIFTS THE BOW A LITTLE.", 1, 216, 208, 189);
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
