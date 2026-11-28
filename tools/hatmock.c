/* Santa hats, pinned (docs/PLAN-christmas.md): one hat drawn by code at three sizes and set on a creature's head from where its
 * eyes are recorded (crawl_eyes, the same record that keeps eyes bright), so no creature is drawn again. A back view has no eyes:
 * it takes its front's place. The hat never covers an eye. A draft for the owner's look; nothing of it is in the game.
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
static uint32_t hs(int x, int y, uint32_t s) { uint32_t h = (uint32_t)x * 374761393u + (uint32_t)y * 668265263u + s * 2246822519u; h = (h ^ (h >> 13)) * 1274126177u; return h ^ (h >> 16); }
static uint8_t shd(int ramp, float v) { int i = (int)(v * 15.0f + 0.5f); return (uint8_t)(ramp + (i < 0 ? 0 : i > 15 ? 15 : i)); }

/* ---- the hat, after the owner's photograph: a thick cuff of fur wrapped round the head (no brim), a soft red bag slumping over
 * to one side, its long tail hanging down beside the head with a pompom at about the cuff's height; the tail bounces (g_bounce)
 * ---- */
static uint8_t fur(float v) {                                          /* white fur: a cool white, so it never reads as bone */
    return v > 0.84f ? (uint8_t)(R_GHOST + 15) : v > 0.72f ? (uint8_t)(R_GHOST + 14) : v > 0.60f ? (uint8_t)(R_STONE + 15) : (uint8_t)(R_STONE + 12);
}
static float g_bounce, g_lift;                                       /* g_lift: 1 while it falls, the tail blown up by the air */                                                  /* the tail's swing: -1 to 1, from the frame */
static void hat(uint8_t *b, int W, int H, float cx, float by, float w, float h, int flop, const EyeAt *keep) {
    uint8_t *hb = malloc((size_t)W * H); memset(hb, C_CLEAR, (size_t)W * H);
    float bt = w < 4 ? 2.0f : w < 7 ? 3.0f : 5.0f;                       /* the cuff's depth */
    float sag = w < 4 ? 0.6f : w * 0.16f;                                /* its edges fall away round the head */
    float top = by - bt + 1;                                             /* the cuff's top edge at the middle */
    /* the bag: discs along a bent line, puffed where it leaves the cuff, thinning to a tail that hangs */
    float x0 = cx, y0 = top + 0.5f, x1 = cx - flop * w * 0.35f, y1 = top - h * 1.35f;
    float x2 = cx + flop * (w + 2.5f + 1.2f * g_bounce * flop + 1.5f * g_lift), y2 = by + 0.5f + 0.8f * fabsf(g_bounce);
    float xm = cx + flop * w * 0.9f, ym = top - h * 0.55f;               /* where it folds over */
    if (g_lift > 0) {                                                   /* falling: the pompom pulled high, the bag drawn taut after it */
        float tx = cx + flop * (w * 0.7f + 1.2f * g_bounce * flop), ty = top - h * 2.3f;
        x2 += (tx - x2) * g_lift; y2 += (ty - y2) * g_lift;
        xm += (x0 + (x2 - x0) * 0.55f - xm) * g_lift; ym += (y0 + (y2 - y0) * 0.55f - ym) * g_lift;
        x1 += (x0 + (xm - x0) * 0.5f - x1) * g_lift; y1 += (y0 + (ym - y0) * 0.5f - y1) * g_lift;
    }
    for (int i = 0; i <= 300; i++) {
        float t = i / 300.0f, ax, ay;
        if (t < 0.55f) { float s = t / 0.55f, u = 1 - s; ax = u * u * x0 + 2 * u * s * x1 + s * s * xm; ay = u * u * y0 + 2 * u * s * y1 + s * s * ym; }
        else { float s = (t - 0.55f) / 0.45f; ax = xm + (x2 - xm) * s; ay = ym + (y2 - ym) * s * s * 0.6f + (y2 - ym) * s * 0.4f; }
        float r = t < 0.55f ? w * (1.0f - 0.55f * t / 0.55f) : (w * 0.45f) * (1.0f - (t - 0.55f) / 0.45f) + 0.55f;
        for (int y = (int)floorf(ay - r); y <= (int)ceilf(ay + r); y++) for (int x = (int)floorf(ax - r); x <= (int)ceilf(ax + r); x++) {
            float dx = x + 0.5f - ax, dy = y + 0.5f - ay;
            if (dx * dx + dy * dy > r * r || x < 0 || y < 0 || x >= W || y >= H) continue;
            if (t < 0.55f && y > top + 1) continue;                     /* the bag goes into the cuff, not past it */
            float v = 0.58f - 0.30f * (dx * -flop + dy * 0.6f) / (r + 0.01f) - 0.18f * (t > 0.55f) + ((hs(x, y, 3) & 7) == 0) * 0.05f;
            hb[y * W + x] = shd(R_BLOOD, v);
        }
    }
    for (int i = 0; i < 40; i++) {                                       /* a fold in the velvet, where it bends over */
        float s = i / 40.0f, u = 1 - s, ax = u * u * (cx + flop * w * 0.2f) + 2 * u * s * (cx - flop * w * 0.05f) + s * s * xm;
        float ay = u * u * (top - 1) + 2 * u * s * (top - h * 0.9f) + s * s * (ym + 1);
        int x = (int)ax, y = (int)ay;
        if (x >= 0 && y >= 0 && x < W && y < H && hb[y * W + x] != C_CLEAR && w >= 4) hb[y * W + x] = shd(R_BLOOD, 0.22f);
    }
    float pr = w < 4 ? 1.0f : w * 0.36f + 0.5f;                          /* the pompom, fluffy */
    for (int y = (int)floorf(y2 - pr - 1); y <= (int)ceilf(y2 + pr + 1); y++) for (int x = (int)floorf(x2 - pr - 1); x <= (int)ceilf(x2 + pr + 1); x++) {
        float dx = x + 0.5f - x2, dy = y + 0.5f - y2, d = sqrtf(dx * dx + dy * dy), fz = pr + (w >= 4 ? ((hs(x, y, 11) & 3) == 0) * 0.9f - 0.3f : 0);
        if (d <= fz && x >= 0 && y >= 0 && x < W && y < H) hb[y * W + x] = fur(0.95f - 0.28f * (dx * flop + dy) / (pr + 0.01f) - ((hs(x, y, 9) & 3) == 0) * 0.1f);
    }
    float cw = w + (w < 4 ? 0.5f : 1.0f);                                /* the cuff: as wide as the head, its edges curved and frayed */
    for (int x = (int)floorf(cx - cw); x <= (int)ceilf(cx + cw); x++) {
        float u = (x + 0.5f - cx) / cw; if (fabsf(u) > 1) continue;
        float drop = sag * u * u * 1.6f;
        float yt = top + drop - (w >= 4 && (hs(x, 1, 21) & 3) == 0 ? 1 : 0), yb = by + drop + (w >= 4 && (hs(x, 2, 22) & 3) == 0 ? 1 : 0);
        if (fabsf(u) > 0.82f) { yt += 1; if (w >= 4) yb -= (fabsf(u) > 0.93f); }   /* its ends rounded */
        for (int y = (int)floorf(yt); y <= (int)floorf(yb); y++) {
            if (x < 0 || y < 0 || x >= W || y >= H) continue;
            float v = 0.86f - 0.20f * (y - yt) / (yb - yt + 0.01f) - 0.14f * (u * flop > 0.4f) + ((hs(x, y, 5) % 5) == 0) * 0.08f - ((hs(x + y, y, 6) % 7) == 0) * 0.1f;
            hb[y * W + x] = fur(v);
        }
        if (w >= 4 && (hs(x, 3, 23) & 3) == 0 && (int)floorf(yt) - 1 >= 0) hb[((int)floorf(yt) - 1) * W + x] = fur(0.75f);   /* tufts into the red */
    }
    for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) {           /* a dark rim where it meets the air */
        if (hb[y * W + x] != C_CLEAR || b[y * W + x] != C_CLEAR) continue;
        int n = 0;
        for (int k = 0; k < 4; k++) { int xx = x + (k == 0) - (k == 1), yy = y + (k == 2) - (k == 3); if (xx >= 0 && yy >= 0 && xx < W && yy < H && hb[yy * W + xx] != C_CLEAR && hb[yy * W + xx] != C_CLEAR - 1) n++; }
        if (n) hb[y * W + x] = C_CLEAR - 1;                            /* marked, so the rim does not spread */
    }
    for (int i = 0; i < W * H; i++) if (hb[i] == C_CLEAR - 1) hb[i] = R_BLOOD + 1;
    for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) {
        if (hb[y * W + x] == C_CLEAR) continue;
        int eye = 0;                                                    /* never over an eye */
        for (int e = 0; keep && e < keep->n; e++) if (abs(x - keep->x[e]) <= 1 && abs(y - keep->y[e]) <= 1) eye = 1;
        if (!eye) b[y * W + x] = hb[y * W + x];
    }
    free(hb);
}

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
