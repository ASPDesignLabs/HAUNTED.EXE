/* Santa hats, pinned (docs/PLAN-christmas.md): one hat drawn by code at three sizes and set on a creature's head from where its
 * eyes are recorded (crawl_eyes, the same record that keeps eyes bright), so no creature is drawn again. A back view has no eyes:
 * it takes its front's place. The hat never covers an eye. Approved; the game's own art since part 1 of step 3 (src/art/parts/christmas.c).
 *
 *   make build/hatmock && build/hatmock out.png
 */
#include "crawl.h"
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

/* ---- the hat, after the owner's photograph: a thick cuff of fur wrapped round the head (no brim), a soft red bag slumping over
 * to one side, its long tail hanging down beside the head with a pompom at about the cuff's height; the tail bounces (g_bounce)
 * ---- */
/* the hat itself is the game's art now (src/art/parts/christmas.c, crawl_xmas_hat); this draws its sheet from there */
static float g_bounce, g_lift;
static void hat(uint8_t *b, int W, int H, float cx, float by, float w, float h, int flop, const EyeAt *keep) { crawl_xmas_hat(b, W, H, cx, by, w, h, flop, g_bounce, g_lift, keep); }

/* where the hat goes on a crypt sprite: over the eyes, or the front's place for a back view */
#define OY 20                                                           /* the hat is its own overlay in the game: room above the picture */
#define HT (TS + OY)
typedef struct { int spr, front, rat; const char *name; } Pin;
static void pinned(uint8_t *out, int spr, int front, int rat, int dress) {
    memset(out, C_CLEAR, TS * HT);
    for (int x = 0; x < TS; x++) for (int y = 0; y < TS; y++) {
        uint8_t c = crawl_spr[spr][x * TS + y];
        if (dress >= 0 && crawl_dress[dress][x * TS + y] != C_CLEAR) c = crawl_dress[dress][x * TS + y];
        out[(y + OY) * TS + x] = c;
    }
    EyeAt es = crawl_eyes[spr], fs = crawl_eyes[front];
    for (int k = 0; k < 2; k++) { es.y[k] += OY; fs.y[k] += OY; }
    const EyeAt *e = &es, *f = &fs;
    float cx, ey; int flop = 1;
    if (e->n == 2) { cx = (e->x[0] + e->x[1]) * 0.5f + 0.5f; ey = e->y[0]; }
    else if (e->n == 1) { cx = e->x[0] - (rat ? 4.0f : 3.5f); ey = e->y[0]; flop = -1; }   /* side views face right: the tip falls behind */
    else { cx = (f->x[0] + f->x[1]) * 0.5f + 0.5f; ey = f->y[0]; flop = -1; }              /* from behind, the tip falls the other way */
    if (rat) hat(out, TS, HT, cx, ey - 4, 3.5f, 4, flop, e);
    else hat(out, TS, HT, cx, ey - 3, 5.5f, 7, flop, e);
}

static void cell(int ox, int oy, int sc, const uint8_t *b, int w, int h, int light) {
    rect(ox - 1, oy - 1, w * sc + 2, h * sc + 2, 34, 30, 40);
    for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) pal_px(ox + x * sc, oy + y * sc, sc, b[y * w + x], light);
}
static void half(int ox, int oy, int sc, const uint8_t *b, int light) {   /* at half size, as a side passage shows the crypt's sprites */
    uint8_t t[32 * (HT / 2)];
    for (int y = 0; y < HT / 2; y++) for (int x = 0; x < 32; x++) {
        int n = 0; uint8_t c = C_CLEAR;
        for (int k = 0; k < 4; k++) { uint8_t v = b[(y * 2 + (k >> 1)) * TS + x * 2 + (k & 1)]; if (v != C_CLEAR) { n++; c = v; } }
        t[y * 32 + x] = n >= 2 ? c : C_CLEAR;
    }
    cell(ox, oy, sc, t, 32, HT / 2, light);
}

int main(int argc, char **argv) {
    const char *out = argc > 1 ? argv[1] : "build/hatmock.png";
    crawl_art_init(); crawl_art_level(1); crawl_art_run(1);
    static const Pin SK[] = {
        { SP_SKEL_A, SP_SKEL_A, 0, "WALK" }, { SP_SKEL_B, SP_SKEL_A, 0, "WALK" }, { SP_SKEL_T, SP_SKEL_A, 0, "THROW" },
        { SP_SKEL_SA, SP_SKEL_A, 0, "SIDE" }, { SP_SKEL_BKA, SP_SKEL_A, 0, "BACK" },
        { SP_SHIELD_A, SP_SHIELD_A, 0, "SHIELD" }, { SP_SHIELD_S, SP_SHIELD_A, 0, "SWING" }, { SP_SHIELD_SA, SP_SHIELD_A, 0, "SIDE" },
    };
    static const Pin RT[] = { { SP_RAT_A, SP_RAT_A, 1, "RAT" }, { SP_RAT_SA, SP_RAT_A, 1, "SIDE" }, { SP_RAT_BKA, SP_RAT_A, 1, "BACK" }, { SP_RAT_BITE, SP_RAT_A, 1, "BITE" } };
    static const char *RANK[NRANK] = { "I", "II", "III", "IV", "V", "GILDED" };
    const int PAD = 16, SC = 3, CW = TS * SC + 12;
    iw = PAD * 2 + 8 * CW; ih = 2000;
    img = calloc((size_t)iw * ih, 3);
    rect(0, 0, iw, ih, 16, 14, 20);
    text(PAD, 14, "SANTA HATS, PINNED: A DRAFT FOR THE OWNER'S LOOK", 2, 233, 194, 76);
    text(PAD, 46, "ONE HAT, DRAWN BY CODE AT THREE SIZES, SET ON EACH HEAD FROM WHERE ITS EYES ARE RECORDED (THE RECORD THAT KEEPS", 1, 216, 208, 189);
    text(PAD, 60, "EYES BRIGHT). NO CREATURE IS DRAWN AGAIN; A BACK VIEW TAKES ITS FRONT'S PLACE; THE HAT NEVER COVERS AN EYE.", 1, 216, 208, 189);
    uint8_t b[TS * HT];
    int y = 92;
    text(PAD, y, "THE SKELETONS, EVERY FRAME THAT SHOWS A HEAD, AT THREE TIMES", 1, 233, 194, 76);
    for (int i = 0; i < 8; i++) { g_bounce = SK[i].spr == SP_SKEL_B ? 1.0f : SK[i].spr == SP_SKEL_A ? -0.6f : 0; pinned(b, SK[i].spr, SK[i].front, 0, -1); cell(PAD + i * CW, y + 16, SC, b, TS, HT, 24); text(PAD + i * CW, y + 22 + HT * SC, SK[i].name, 1, 190, 180, 170); }
    y += 50 + HT * SC;
    text(PAD, y, "OVER EACH RANK'S DRESSING (THE WALKING SKELETON)", 1, 233, 194, 76);
    g_bounce = 0;
    for (int r = 0; r < NRANK; r++) {
        int d = crawl_dress_ix[SP_SKEL_A][r];
        pinned(b, SP_SKEL_A, SP_SKEL_A, 0, d); cell(PAD + r * CW, y + 16, SC, b, TS, HT, 24);
        text(PAD + r * CW, y + 22 + HT * SC, RANK[r], 1, 190, 180, 170);
    }
    y += 50 + HT * SC;
    text(PAD, y, "THE RATS: THE SMALL HAT, AT THREE TIMES; THEN A SIDE PASSAGE'S SIZE (HALF), AT SIX TIMES", 1, 233, 194, 76);
    for (int i = 0; i < 4; i++) { pinned(b, RT[i].spr, RT[i].front, 1, -1); cell(PAD + i * CW, y + 16, SC, b, TS, HT, 24); text(PAD + i * CW, y + 22 + HT * SC, RT[i].name, 1, 190, 180, 170); }
    pinned(b, SP_RAT_SA, SP_RAT_A, 1, -1); half(PAD + 4 * CW, y + 16, 6, b, 24); text(PAD + 4 * CW, y + 22 + HT * SC, "RAT, HALF", 1, 190, 180, 170);
    pinned(b, SP_SKEL_SA, SP_SKEL_A, 0, -1); half(PAD + 5 * CW + 30, y + 16, 6, b, 24); text(PAD + 5 * CW + 30, y + 22 + HT * SC, "SKELETON, HALF", 1, 190, 180, 170);
    y += 50 + HT * SC;
    text(PAD, y, "A SKELETON FALLS: ITS HAT FLOATS DOWN, SWAYING, ITS TAIL BLOWN UP; LANDED ON THE BONES IT LIES AS WORN (AT THREE TIMES)", 1, 233, 194, 76);
    {
        static const int FR[7] = { SP_SKEL_A, SP_SKEL_D1, SP_SKEL_D2, SP_SKEL_D3, SP_SKEL_D3, SP_SKEL_D3, SP_SKEL_D3 };
        int top = TS - 1, lx = 0, rx = 0, n = 0;                          /* where the bones come to rest: the heap's top, its middle */
        for (int x = 0; x < TS; x++) for (int yy = 0; yy < TS; yy++) if (crawl_spr[SP_SKEL_D3][x * TS + yy] != C_CLEAR) { if (yy < top) top = yy; break; }
        for (int x = 0; x < TS; x++) if (crawl_spr[SP_SKEL_D3][x * TS + top + 1] != C_CLEAR) { if (!n) lx = x; rx = x; n++; }
        const EyeAt *e = &crawl_eyes[SP_SKEL_A];
        float hx0 = (e->x[0] + e->x[1]) * 0.5f + 0.5f, hy0 = e->y[0] - 3.0f, hx1 = (lx + rx) * 0.5f + 0.5f, hy1 = top + 2.0f;
        for (int k = 0; k < 7; k++) {
            float t = k / 6.0f, ease = t * t * (3 - 2 * t);
            float hx = hx0 + (hx1 - hx0) * ease + 5.0f * sinf(t * 7.0f) * (1 - t), hy = hy0 + (hy1 - hy0) * ease;
            memset(b, C_CLEAR, sizeof b);
            for (int xx = 0; xx < TS; xx++) for (int yy = 0; yy < TS; yy++) b[(yy + OY) * TS + xx] = crawl_spr[FR[k]][xx * TS + yy];
            if (k == 0) pinned(b, SP_SKEL_A, SP_SKEL_A, 0, -1);
            else { g_bounce = (k < 6) ? sinf(k * 1.9f) * 0.6f : 0; g_lift = k < 6 ? 1.0f : 0; hat(b, TS, HT, hx, hy + OY, 5.5f, 7, (k & 1) ? -1 : 1, NULL); g_lift = 0; }   /* it rocks as it falls, its tail blown up; landed, it lies as worn */
            cell(PAD + k * CW, y + 16, SC, b, TS, HT, 24);
        }
        static const char *LAB[7] = { "STRUCK", "FALLING", "", "", "", "", "AT REST" };
        for (int k = 0; k < 7; k++) text(PAD + k * CW, y + 22 + HT * SC, LAB[k], 1, 190, 180, 170);
        y += 50 + HT * SC;
    }
    text(PAD, y, "THE MERCHANT: THE LARGE HAT BETWEEN HER EARS, PINNED FROM HER EYES; AT TWO TIMES, WITHOUT AND WITH", 1, 233, 194, 76);
    static uint8_t cat[CAT_W * CAT_H];
    memcpy(cat, crawl_cat_img, sizeof cat);
    cell(PAD, y + 16, 2, cat, CAT_W, CAT_H, 24);
    EyeAt ce = { 2, { (int8_t)(crawl_cat_eye[0][0] + 1), (int8_t)(crawl_cat_eye[1][0] + 1) }, { (int8_t)crawl_cat_eye[0][1], (int8_t)crawl_cat_eye[1][1] } };
    float ccx = (crawl_cat_ear[0][2] + crawl_cat_ear[1][0]) * 0.5f;      /* between the ears */
    g_bounce = 0;
    hat(cat, CAT_W, CAT_H, ccx, crawl_cat_eye[0][1] - 11.0f, 9, 12, 1, &ce);
    cell(PAD + CAT_W * 2 + 30, y + 16, 2, cat, CAT_W, CAT_H, 24);
    y += 40 + CAT_H * 2;
    ih = y + 10;
    if (!write_png(out)) { fprintf(stderr, "can't write %s\n", out); return 1; }
    printf("%s %dx%d\n", out, iw, ih);
    return 0;
}
