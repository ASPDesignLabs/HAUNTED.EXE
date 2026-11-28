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

static uint8_t sp_get(int x, int y) { return (unsigned)x < TS && (unsigned)y < TS ? sp[y * TS + x] : C_CLEAR; }

/* the second try, more of the crypt: papers (damask's quatrefoils, bats, a cobweb, little skulls, mourning black), ties (ribbon,
 * an iron chain with a gold padlock, black lace), what sits on top (a bow, a wax seal with a skull, a dark rose, a bone skull
 * charm), and shapes (a box, a coffin stood on its foot, a reliquary casket under a pointed roof with a gold finial) */
enum { PT_PLAIN, PT_STRIPE, PT_DOTS, PT_SKULLS, PT_CHECK, PT_QUATRE, PT_BATS, PT_WEB };
enum { RB_RIBBON, RB_CHAIN, RB_LACE };
enum { TP_BOW, TP_SEAL, TP_ROSE, TP_CHARM, TP_NONE };
enum { SH_BOX, SH_COFFIN, SH_CASKET };
typedef struct { int x, yb, w, h, d, paper, ribbon, pat, rib, top, shape; } Box;   /* x left, yb its foot; w, h its front; d its depth */
#define SKEW 0.55f                                                    /* depth runs up and to the right */

static int glyph(const char *const *g, int gw, int gh, int fx, int fy, int cw, int ch, int stagger) {   /* a print repeated on a grid */
    int row = fy / ch, gx = (fx + (stagger && (row & 1) ? cw / 2 : 0)) % cw, gy = fy % ch;
    return gx < gw && gy < gh && g[gy][gx] == '#';
}
static float paper_v(const Box *b, int fx, int fy, float base) {      /* the paper's pattern, on a face's own grid */
    if (b->paper == R_GOLD) base += 0.2f;                             /* gold leaf: its middle is brown, so lifted */
    static const char *Q[5] = { "..#..", ".#.#.", "#.#.#", ".#.#.", "..#.." };   /* a quatrefoil's lozenge */
    static const char *BAT[3] = { "#.#.#", "#####", ".#.#." };
    switch (b->pat) {
    case PT_STRIPE: return base + (((fx + fy) / 2) % 3 == 0 ? 0.16f : 0);
    case PT_DOTS: return base + ((fx % 4 == 1 && fy % 4 == 1) || (fx % 4 == 3 && fy % 4 == 3) ? 0.2f : 0);
    case PT_CHECK: return base + (((fx / 2) + (fy / 2)) & 1 ? 0.1f : -0.04f);
    case PT_QUATRE: return base + (glyph(Q, 5, 5, fx, fy, 6, 6, 1) ? 0.18f : 0);
    case PT_BATS: return base + (glyph(BAT, 5, 3, fx, fy, 8, 6, 1) ? -0.3f : 0);
    case PT_WEB: {                                                    /* a web from the top left corner: spokes and rings */
        float r = sqrtf((float)(fx * fx + fy * fy)), a = atan2f((float)fy, (float)fx);
        int spoke = fabsf(fmodf(a + 0.001f, 0.39f)) < 0.07f, ringl = fabsf(fmodf(r, 4.0f) - 2.0f) < 0.45f;
        return base + (spoke || ringl ? 0.2f : 0);
    }
    default: return base;
    }
}
static int skull_print(const Box *b, int fx, int fy) {                /* the ivory paper's little skulls */
    static const char *K[3] = { "###", "#.#", ".#." };
    return b->pat == PT_SKULLS && glyph(K, 3, 3, fx, fy, 6, 6, 1);
}
static uint8_t paper_px(const Box *b, int fx, int fy, float base, float ink) {
    if (skull_print(b, fx, fy)) return shd(R_IRON, ink);
    return shd(b->paper, paper_v(b, fx, fy, base));
}
static uint8_t tie_px(const Box *b, int along, float v) {             /* the tie's colour, along its length */
    if (b->rib == RB_CHAIN) return shd(R_IRON, (along & 1) ? v + 0.05f : v - 0.35f);
    if (b->rib == RB_LACE) return (along % 3 == 1) ? shd(R_IRON, 0.05f) : shd(R_IRON, v * 0.45f);
    return shd(b->ribbon, v);
}
static float coffin_hw(const Box *b, int y) {                         /* a coffin's half width, row by row: shoulders a third down */
    float ys = b->h * 0.3f, hw = b->w * 0.5f;
    return y < ys ? hw * (0.68f + 0.32f * y / ys) : hw * (1.0f - 0.32f * (y - ys) / (b->h - ys));
}
static void box(const Box *b, int frame) {
    int rx = b->w / 2 - (b->w >= 8 ? 1 : 0), rw = b->w >= 10 ? 2 : 1;   /* the tie's band, down the middle */
    int ry = b->shape == SH_COFFIN ? (int)(b->h * 0.3f) : b->h / 2, rh = b->h >= 10 ? 2 : 1;
    float rz = b->d * 0.5f;
    float cxm = b->x + b->w * 0.5f;
    int roof = b->shape == SH_CASKET ? (b->w * 3 / 10 > 3 ? b->w * 3 / 10 : 3) : 0;   /* a low roof of dark lead */
    if (b->shape == SH_BOX) for (float z = b->d; z >= 0; z -= 0.25f)  /* the top, back to front */
        for (int x = 0; x < b->w; x++) {
            int sx = b->x + x + (int)floorf(z * SKEW + 0.5f), sy = b->yb - b->h - (int)floorf(z * SKEW + 0.5f);
            int rib = (x >= rx && x < rx + rw) || fabsf(z - rz) < rw * 0.5f;
            uint8_t c = rib ? tie_px(b, (int)(z * 2) + x, 0.86f) : paper_px(b, x, (int)z, 0.74f, 0.3f);
            if (z > b->d - 0.3f || x == 0) c = rib ? tie_px(b, x, 0.7f) : shd(b->paper, 0.6f + (b->paper == R_GOLD) * 0.2f);
            px(sx, sy, c);
        }
    if (b->shape == SH_CASKET) for (float z = b->d; z >= 0; z -= 0.25f) {   /* the roof: a pointed gable run back */
        int ox = (int)floorf(z * SKEW + 0.5f);
        for (int r = 0; r < roof; r++) {
            float hw = (b->w * 0.5f) * (1.0f - (float)r / roof);
            for (int x = (int)floorf(cxm - hw); x < (int)ceilf(cxm + hw); x++) {
                int edge = x == (int)floorf(cxm - hw) || x == (int)ceilf(cxm + hw) - 1;
                float v = z < 0.3f ? 0.42f : (x > cxm ? 0.28f : 0.55f);
                px(x + ox, b->yb - b->h - r - ox, edge && z < 0.3f ? shd(R_GOLD, 0.7f) : shd(R_IRON, v + ((x + r) % 3 == 0 ? 0.06f : 0)));
            }
        }
    }
    for (float z = 0; z <= b->d; z += 0.25f)                          /* the right side */
        for (int y = 0; y < b->h; y++) {
            float hw = b->shape == SH_COFFIN ? coffin_hw(b, y) : b->w * 0.5f;
            int sx = (int)floorf(cxm + hw - 0.01f) + (int)floorf(z * SKEW + 0.5f), sy = b->yb - b->h + 1 + y - (int)floorf(z * SKEW + 0.5f);
            int rib = y >= ry && y < ry + rh;
            px(sx, sy, rib ? tie_px(b, (int)(z * 2), 0.5f) : paper_px(b, (int)z, y, 0.36f + (b->paper == R_GOLD) * 0.1f, 0.18f));
            if (b->shape == SH_COFFIN && y == 0) px(sx - 1, sy - 1, shd(b->paper, 0.66f));   /* the head's edge */
        }
    for (int y = 0; y < b->h; y++) {                                  /* the front */
        float hw = b->shape == SH_COFFIN ? coffin_hw(b, y) : b->w * 0.5f;
        for (int x = (int)floorf(cxm - hw + 0.5f); x < (int)floorf(cxm + hw + 0.5f); x++) {
            int fx = x - b->x, rib = (fx >= rx && fx < rx + rw) || (y >= ry && y < ry + rh);
            float v = 0.56f - 0.10f * y / (b->h + 0.01f) + (x == (int)floorf(cxm - hw + 0.5f) ? 0.08f : 0) + ((hs(fx, y, b->paper) & 15) == 0 ? 0.04f : 0);
            uint8_t c = rib ? tie_px(b, fx + y, fx == rx || y == ry ? 0.74f : 0.6f) : paper_px(b, fx, y, v, 0.24f);
            if (y == b->h - 1) c = rib ? tie_px(b, fx, 0.42f) : shd(b->paper, 0.34f + (b->paper == R_GOLD) * 0.15f);
            px(x, b->yb - b->h + 1 + y, c);
        }
    }
    int big = b->w >= 10, lift = frame ? 1 : 0;
    int fxk = b->x + rx, fyk = b->yb - b->h + 1 + ry;                  /* where the tie crosses on the front */
    if (b->rib == RB_CHAIN) {                                         /* a gold padlock where the chain crosses */
        static const char *L[4] = { ".#.", "#.#", "###", "#o#" };
        for (int y = 0; y < 4; y++) for (int x = 0; x < 3; x++) if (L[y][x] != '.') px(fxk - 1 + x + (rw > 1), fyk - 2 + y, L[y][x] == 'o' ? shd(R_GOLD, 0.2f) : shd(R_GOLD, y < 2 ? 0.75f : 1.0f - x * 0.15f));
    }
    if (b->shape == SH_CASKET) {                                      /* the finial: a little gold cross at the peak */
        int fx = (int)floorf(cxm) - (b->w & 1 ? 0 : 1) + 1, fy = b->yb - b->h - roof;
        px(fx, fy, shd(R_GOLD, 1.0f)); px(fx, fy - 1, shd(R_GOLD, 0.85f)); px(fx - 1, fy - 1, shd(R_GOLD, 0.7f)); px(fx + 1, fy - 1, shd(R_GOLD, 0.7f)); px(fx, fy - 2, shd(R_GOLD, 0.85f));
        return;
    }
    int kx = b->x + rx + (b->shape == SH_BOX ? (int)floorf(rz * SKEW + 0.5f) : 0) + (rw > 1);
    int ky = b->shape == SH_BOX ? b->yb - b->h - (int)floorf(rz * SKEW + 0.5f) : b->yb - b->h;
    switch (b->top) {
    case TP_SEAL: {                                                   /* a disc of red wax on the front's crossing, a skull pressed in it */
        static const char *S[5] = { ".###.", "#ooo#", "#o.o#", "##o##", ".###." };
        for (int y = 0; y < 5; y++) for (int x = 0; x < 5; x++) { char ch = S[y][x]; if (ch == '.') continue;
            px(fxk - 2 + x + (rw > 1), fyk - 2 + y, ch == 'o' ? shd(R_BLOOD, 0.95f) : shd(R_BLOOD, 0.62f - (x + y) * 0.03f)); }
        px(fxk + (rw > 1), fyk - 4, (uint8_t)(R_GOLD + NGOLD - 1));       /* a gold thread under it, for the twinkle */
        break;
    }
    case TP_ROSE: {                                                   /* a dark rose on its leaf */
        static const char *R[4] = { ".##.", "#oo#", "#o##", ".##." };
        for (int y = 0; y < 4; y++) for (int x = 0; x < 4; x++) { char ch = R[y][x]; if (ch == '.') continue;
            px(kx - 2 + x, ky - 3 + y - lift, ch == 'o' ? shd(R_BLOOD, 0.42f) : shd(R_BLOOD, 0.75f - y * 0.08f)); }
        px(kx - 3, ky, shd(R_MOSS, 0.4f)); px(kx + 2, ky, shd(R_MOSS, 0.3f)); px(kx - 3, ky - 1, shd(R_MOSS, 0.55f));
        px(kx, ky + 1, (uint8_t)(R_GOLD + NGOLD - 1));
        break;
    }
    case TP_NONE: break;
    default: {                                                        /* a bow; its knot gold, or a little bone skull hung on it */
        if (big) {
            static const char *B[5] = { ".##...##.", "#..#.#..#", "#...o...#", ".###.###.", "...#.#..." };
            for (int y = 0; y < 5; y++) for (int x = 0; x < 9; x++) {
                char ch = B[y][x]; if (ch == '.') continue;
                uint8_t c = ch == 'o' ? (uint8_t)(R_GOLD + NGOLD - 1) : b->rib == RB_LACE ? (((x + y) & 1) ? shd(R_IRON, 0.08f) : shd(R_IRON, 0.32f)) : shd(b->ribbon, 0.92f - y * 0.08f - (x > 4) * 0.12f);
                px(kx - 4 + x, ky - 3 + y - (y < 3 ? lift : 0), c);
            }
        } else {
            uint8_t c1 = b->rib == RB_LACE ? shd(R_IRON, 0.32f) : shd(b->ribbon, 0.9f), c2 = b->rib == RB_LACE ? shd(R_IRON, 0.12f) : shd(b->ribbon, 0.7f);
            px(kx - 1, ky - 1 - lift, c1); px(kx + 1, ky - 1 - lift, c2); px(kx, ky - 1, (uint8_t)(R_GOLD + NGOLD - 1));
            px(kx - 2, ky - lift, c2); px(kx + 2, ky - lift, c2);
        }
        if (b->top == TP_CHARM) {                                     /* a bone skull charm, hung from the knot over the front */
            static const char *K[4] = { "###", "#o#", "###", ".#." };
            int cx = kx, cy = b->shape == SH_BOX ? b->yb - b->h + 2 : ky + 2;
            for (int y = 0; y < 4; y++) for (int x = 0; x < 3; x++) { char ch = K[y][x]; if (ch == '.') continue;
                px(cx - 1 + x, cy + y, ch == 'o' ? (uint8_t)(R_BONE + 2) : shd(R_BONE, 0.9f - y * 0.1f - (x == 2) * 0.12f)); }
            if (K[1][1] == 'o') { px(cx - 1, cy + 1, (uint8_t)(R_BONE + 2)); px(cx + 1, cy + 1, (uint8_t)(R_BONE + 2)); px(cx, cy + 1, shd(R_BONE, 0.8f)); }
        }
    }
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
static void cobweb(int x0, int y0, int x1, int y1) {                  /* threads strung across a corner of the heap */
    for (int k = 0; k < 3; k++) {
        float sag = 1.5f + k * 1.5f;
        int n = abs(x1 - x0) + abs(y1 - y0);
        for (int i = 0; i <= n; i++) {
            float t = i / (float)n; int x = (int)lroundf(x0 + (x1 - x0) * t), y = (int)lroundf(y0 + (y1 - y0) * t + sag * 4 * t * (1 - t) - k * 2);
            if (sp_get(x, y) == C_CLEAR && (hs(x, y, 5 + k) & 3)) px(x, y, shd(R_STONE, 0.7f));
        }
    }
    for (int i = 0; i < 6; i++) { int x = x0 + (x1 - x0) * i / 8, y = y0 + (y1 - y0) * i / 8; if (sp_get(x, y - i / 2) == C_CLEAR) px(x, y - i / 2, shd(R_STONE, 0.6f)); }
}

/* papers and ties: red in gold, green in red, mourning black in bone, ivory with skulls in violet, violet in bone, gold in red */
#define RED_GOLD     R_BLOOD, R_GOLD
#define GREEN_RED    R_MOSS, R_BLOOD
#define BLACK_BONE   R_IRON, R_BONE
#define IVORY_VIOLET R_BONE, R_PURPLE
#define VIOLET_BONE  R_PURPLE, R_BONE
#define GOLD_RED     R_GOLD, R_BLOOD
/*                    x  yb  w   h  d  paper, tie colour    print      tie        on top     shape */
static const Box P1[] = { { 26, 63, 11, 9, 6, RED_GOLD,     PT_QUATRE, RB_RIBBON, TP_CHARM,  SH_BOX } };
static const Box P2[] = { { 18, 63, 12, 10, 6, GREEN_RED,   PT_BATS,   RB_RIBBON, TP_BOW,    SH_BOX },
                          { 33, 63, 10, 16, 4, BLACK_BONE,  PT_PLAIN,  RB_RIBBON, TP_BOW,    SH_COFFIN } };
static const Box P3[] = { { 31, 57, 10, 8, 5, VIOLET_BONE, PT_WEB,    RB_LACE,   TP_BOW,    SH_BOX },
                          { 14, 63, 15, 11, 7, RED_GOLD,    PT_QUATRE, RB_CHAIN,  TP_NONE,   SH_BOX },
                          { 34, 63, 13, 9, 6, IVORY_VIOLET, PT_SKULLS, RB_RIBBON, TP_ROSE,   SH_BOX } };
static const Box P4[] = { { 24, 52, 11, 8, 5, GOLD_RED,    PT_PLAIN,  RB_RIBBON, TP_NONE,   SH_CASKET },
                          { 10, 63, 11, 18, 4, BLACK_BONE,  PT_PLAIN,  RB_RIBBON, TP_SEAL,   SH_COFFIN },
                          { 23, 63, 17, 11, 8, GREEN_RED,   PT_BATS,   RB_RIBBON, TP_BOW,    SH_BOX },
                          { 42, 63, 10, 8, 5, RED_GOLD,     PT_DOTS,   RB_LACE,   TP_BOW,    SH_BOX } };
static const Box P5[] = { { 26, 40, 13, 8, 6, GOLD_RED,    PT_PLAIN,  RB_RIBBON, TP_NONE,   SH_CASKET },
                          { 12, 52, 13, 10, 6, IVORY_VIOLET, PT_SKULLS, RB_RIBBON, TP_CHARM, SH_BOX },
                          { 35, 52, 13, 11, 6, VIOLET_BONE, PT_WEB,    RB_LACE,   TP_BOW,    SH_BOX },
                          { 5, 63, 10, 19, 4, BLACK_BONE,   PT_PLAIN,  RB_RIBBON, TP_SEAL,   SH_COFFIN },
                          { 17, 63, 22, 14, 9, RED_GOLD,    PT_QUATRE, RB_CHAIN,  TP_NONE,   SH_BOX },
                          { 41, 63, 12, 9, 5, GREEN_RED,    PT_BATS,   RB_RIBBON, TP_ROSE,   SH_BOX } };
static const struct { const Box *b; int n; const char *name; int was; } PILE[5] = {
    { P1, 1, "COINS (10)", SP_COINS_A }, { P2, 2, "CHALICE (25)", SP_CHALICE }, { P3, 3, "GEMS (50)", SP_GEMS },
    { P4, 4, "CROWN (100)", SP_CROWN }, { P5, 6, "CHEST (250)", SP_CHEST } };
static void pile(int k, int frame) {
    memset(sp, C_CLEAR, sizeof sp);
    for (int i = 0; i < PILE[k].n; i++) box(&PILE[k].b[i], frame);
    rim();
    if (k == 4) cobweb(51, 37, 61, 55);                                /* after the rim, so its threads stay fine */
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
