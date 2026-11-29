/* A part of scene_crawl.c (docs/PLAN-tidy.md): it is #included there in its place and never compiled on its own.
 * What is behind a side passage (the owner, 29 November 2026; docs/PLAN-side.md 2n): the far layer seen through the dark (BACK) and the
 * layers of pieces between it and the back wall (LAYER). Drafts for the owner's sheet, a second pass at their word: weathered, damaged,
 * decaying. The far crypt wall is drawn as it always was. Each layer's pieces are drawn once, four ways damaged, into a store when the
 * layers change (ly_build), and copied after; mist alone is drawn as it drifts. */

static int bk_mod(int a, int m) { return ((a % m) + m) % m; }
static float bk_noise(int x, int y, int cell, int per, int seed) {   /* value noise, smooth, tiling every per cells */
    int cx = (int)floorf((float)x / (float)cell), cy = (int)floorf((float)y / (float)cell);
    float fx = (float)(x - cx * cell) / (float)cell, fy = (float)(y - cy * cell) / (float)cell;
    float v[4];
    for (int k = 0; k < 4; k++) v[k] = (float)(sd_hash(bk_mod(cx + (k & 1), per), bk_mod(cy + (k >> 1), per), seed) % 1000u) / 1000.0f;
    float ux = fx * fx * (3.0f - 2.0f * fx), uy = fy * fy * (3.0f - 2.0f * fy);
    return (v[0] * (1.0f - ux) + v[1] * ux) * (1.0f - uy) + (v[2] * (1.0f - ux) + v[3] * ux) * uy;
}
static uint8_t bk_tone(int ramp, int t) { return (uint8_t)(ramp + clampi(t, 0, 15)); }
static int bk_ramp(uint8_t c) { return c >= 1 && c < C_WHITE ? ((c - 1) / 16) * 16 + 1 : -1; }
static uint8_t bk_dark(uint8_t c, int d) { int r = bk_ramp(c); return r < 0 ? c : bk_tone(r, c - r - d); }

/* ---- the far layers ---- */
static uint8_t bk_skull(int dx, int dy, int kind) {             /* a skull 9 across, its middle at (0, 0): kind 0 whole, 1 jawless, 2 split, 3 tipped */
    if (kind == 3) { int t = dx; dx = dx + dy / 3; dy = dy - t / 3; }
    int cr = dx * dx * 4 + (dy + 1) * (dy + 1) * 5;               /* the cranium */
    int in = cr <= 80, jaw = kind != 1 && dy >= 2 && dy <= 4 && dx >= -2 && dx <= 2;
    if (kind == 2 && dx + dy > 2 && dx - dy < 4) return C_CLEAR;   /* split away */
    if (!in && !jaw) return C_CLEAR;
    if ((dy == 0 || dy == -1) && (dx == -2 || dx == -1 || dx == 2 || dx == 1) && !(dx == 1 && dy == -1) && !(dx == -1 && dy == -1)) return (uint8_t)(R_STONE + 1);   /* sockets */
    if (dy == 1 && dx == 0) return (uint8_t)(R_STONE + 2);           /* the nose */
    if (jaw && dy == 3) return (dx & 1) ? (uint8_t)(R_BONE + 6) : (uint8_t)(R_STONE + 2);   /* teeth */
    int t = 9 - (dy > 1 ? 2 : 0) + (dx < 0 && dy < 0 ? 2 : 0) - (dx > 2 ? 1 : 0);
    return bk_tone(R_BONE, t);
}
static uint8_t bk_ossuary(int x, int y) {                       /* niches of skulls and long bones, framed in worn stone, some fallen in */
    int cx = bk_mod(x, 32), cy = bk_mod(y, 24), col = (int)floorf((float)x / 32.0f), row = (int)floorf((float)y / 24.0f);
    uint32_t nh = sd_hash(col, row, 5);
    if (cx < 3 || cx > 28 || cy < 2 || cy > 21) {                 /* the frame: dressed stone, joints, chips, cracks, grime run down */
        int joint = cy == 0 || (cx == 0 && (bk_mod(y, 48) < 24)) || (cx == 16 && cy < 2) || (cy == 12 && (cx < 3 || cx > 28));
        if (joint) return (uint8_t)(R_STONE + 2);
        float n = bk_noise(x, y, 4, 4096, 12), cr = bk_noise(x, y, 7, 4096, 13);
        if (fabsf(cr - 0.5f) < 0.03f) return (uint8_t)(R_STONE + 1);
        if (sd_hash(x / 2, y / 2, 14) % 37u == 0) return (uint8_t)(R_STONE + 2);   /* a chip */
        int t = 5 + (int)(n * 3.0f) - (cy > 21 ? 2 : 0) + (cy == 1 || cx == 1 ? 1 : 0) - (int)(bk_noise(x, y / 4, 3, 4096, 15) * 2.0f);
        if (cy < 2 && cx > 2 && cx < 29 && (sd_hash(x, row, 16) % 5u) == 0) return (uint8_t)(R_MOSS + 3);   /* damp on a ledge */
        return bk_tone(R_STONE, t);
    }
    int kind = (int)(nh % 6u);
    if (cx >= 3 && cx <= 9 && cy >= 2 && cy <= 8 && (nh >> 4) % 3u == 0) {   /* a web in its corner */
        int d = cx - 3 + cy - 2;
        if (cx - 3 == cy - 2 || d == 5 || (cx == 3 + (cy - 2) / 2 && cy < 8)) return (uint8_t)(R_BONE + 4);
    }
    uint8_t back = (uint8_t)(R_STONE + 1 + ((sd_hash(x, y, 17) % 9u) == 0 ? 1 : 0));
    if (kind <= 1) {                                               /* skulls three abreast, each its own way, bones under */
        for (int k = 0; k < 3; k++) {
            int sk = (int)((nh >> (6 + k * 3)) % 7u);
            if (sk == 6) continue;                                 /* one gone */
            uint8_t c = bk_skull(cx - (8 + k * 8), cy - 11 - (sk == 5 ? 1 : 0), sk > 3 ? sk - 3 : sk);
            if (c != C_CLEAR) return c;
        }
        if (cy >= 17 && cy <= 20) { int bone = (cx + cy * 3) % 9; return bone == 0 ? back : bk_tone(R_BONE, (cy == 17 ? 7 : 5) - (cy == 20 ? 2 : 0)); }
        return back;
    }
    if (kind <= 3) {                                               /* long bones stacked, knobbed, some snapped short */
        int b = (cy - 4) % 4, bi = (cy - 4) / 4;
        if (cy >= 4 && cy < 20 && b < 3) {
            uint32_t bh = sd_hash(col, row * 8 + bi, 9);
            int l = 5 + (int)(bh % 4u), r = 26 - (int)((bh >> 3) % 6u), knob = (cx <= l + 1 || cx >= r - 1);
            if (cx < l || cx > r) return back;
            if ((bh >> 7) % 4u == 0 && cx > 14 && cx < 17) return back;   /* snapped */
            if (b == 1 || knob) return bk_tone(R_BONE, 6 + (b == 0 ? 2 : 0) - (knob && b == 2 ? 1 : 0) + (int)((bh >> 9) % 2u));
        }
        return back;
    }
    if (kind == 4) {                                               /* fallen in: rubble, and a skull among it */
        float n = bk_noise(x, y, 3, 4096, 18);
        int top = 12 + (int)(bk_noise(x, row, 4, 4096, 19) * 6.0f);
        uint8_t c = bk_skull(cx - 15, cy - 15, 3);
        if (c != C_CLEAR && cy < 18) return c;
        if (cy >= top) return n > 0.55f ? bk_tone(R_STONE, 4 + (int)(n * 4.0f)) : n > 0.35f ? bk_tone(R_BONE, 4) : (uint8_t)(R_STONE + 2);
        return back;
    }
    int pile = cy - 21 + (cx < 16 ? cx - 3 : 28 - cx) / 2;            /* a heap: bones every way, skulls on it */
    if (pile < 0) return back;
    uint8_t c = bk_skull(cx - 15, cy - 13, (int)(nh >> 10) % 3);
    if (c != C_CLEAR) return c;
    uint32_t h = sd_hash(x / 2, y, 20);
    return (h % 3u) ? bk_tone(R_BONE, 4 + (int)(h % 4u)) : back;
}
static uint8_t bk_cavern(int x, int y) {                        /* wet rock in beds, veins of salts, cracks, drips catching the light */
    float warp = bk_noise(x, y, 24, 4096, 25) * 10.0f;
    float bed = sinf(((float)y + warp) * 0.33f) * 0.5f + 0.5f;    /* the beds */
    float n = bk_noise(x, y, 16, 8, 21) * 0.5f + bk_noise(x, y, 5, 26, 22) * 0.3f + bed * 0.2f, c = bk_noise(x, y, 9, 14, 23), v = bk_noise(x * 2, y, 11, 4096, 26);
    if (fabsf(c - 0.5f) < 0.022f) return (uint8_t)(R_FLOOR + 1);
    if (fabsf(v - 0.5f) < 0.012f) return (uint8_t)(R_BONE + 5);   /* a vein of salts */
    int t = 5 + (int)(n * 8.0f) - (bed < 0.15f ? 2 : 0) + (bed > 0.85f ? 1 : 0);
    uint32_t dh = sd_hash(x, 0, 27);
    if (dh % 13u == 0 && bk_noise(x, y, 6, 4096, 28) > 0.55f) t += (y & 1) ? 3 : -1;   /* a wet streak, glinting */
    if (sd_hash(x / 2, y / 3, 24) % 211u == 0) t += 4;
    return bk_tone(R_FLOOR, clampi(t, 2, 13));
}
/* the ossuary and the cavern never move but with the view: what was drawn is kept, slid as the view moves, and only what comes into
 * view is drawn (BKS, its corner in the far layer at bks_x, bks_y) */
static uint8_t BKS[SD_VIEW_H][W], BKT[SD_VIEW_H][W];
static int bks_x, bks_y, bks_kind = -1;
static void bk_store(int kind, int ox, int oy) {
    int dx = ox - bks_x, dy = oy - bks_y, keep = bks_kind == kind && abs(dx) < W && abs(dy) < SD_VIEW_H;
    for (int y = 0; y < SD_VIEW_H; y++)
        for (int x = 0; x < W; x++) {
            int sx = x + dx, sy = y + dy;
            BKT[y][x] = keep && sx >= 0 && sy >= 0 && sx < W && sy < SD_VIEW_H ? BKS[sy][sx]
                      : kind == SBK_OSSUARY ? bk_ossuary(x + ox, y + oy) : bk_cavern(x + ox, y + oy);
        }
    memcpy(BKS, BKT, sizeof BKS);
    bks_x = ox; bks_y = oy; bks_kind = kind;
}
/* the far wall's eyes (the owner): a few pairs, red, in the dark between the stones, each blinking in its own time, now and then
 * gone a while and back */
static void bk_eyes(Frame *f, int ox, int oy) {
    for (int gy = (int)floorf((float)oy / 56.0f) - 1; gy <= (int)floorf((float)(oy + SD_VIEW_H) / 56.0f) + 1; gy++)
        for (int gx = (int)floorf((float)ox / 72.0f) - 1; gx <= (int)floorf((float)(ox + W) / 72.0f) + 1; gx++) {
            uint32_t h = sd_hash(gx, gy, 81);
            if (h % 9u) continue;                                  /* sparse: one cell in nine */
            float per = 9.0f + (float)(h >> 4 & 7u), seen = 0.55f + (float)(h >> 7 & 3u) * 0.08f, ph = (float)(h >> 9 & 255u) / 255.0f * per;
            float t = fmodf(SD.t + ph, per);
            if (t > per * seen) continue;                          /* away a while */
            float bp = 2.5f + (float)(h >> 17 & 3u), bt = fmodf(t, bp);
            int shut = bt < 0.14f || (bt > 0.3f && bt < 0.4f && (h >> 19 & 1u));   /* a blink, sometimes two */
            int open = t < 0.5f || t > per * seen - 0.5f;              /* opening, closing: narrowed */
            int ex = gx * 72 + 8 + (int)(h >> 20 & 55u) - ox, ey = gy * 56 + 8 + (int)(h >> 26 & 39u) - oy, gap = 3 + (int)(h >> 3 & 1u);
            for (int e = 0; e < 2; e++) {
                int x = ex + e * (gap + 2);
                if (x < 0 || x + 1 >= W || ey < 0 || ey >= SD_VIEW_H) continue;
                if (shut) { f->pix[ey * W + x] = (uint8_t)(R_FLAME + 0); continue; }
                if (x > 0) f->pix[ey * W + x - 1] = (uint8_t)(R_BLOOD + 4);   /* their glow */
                if (x + 2 < W) f->pix[ey * W + x + 2] = (uint8_t)(R_BLOOD + 3);
                f->pix[ey * W + x] = (uint8_t)(R_FLAME + (open ? 2 : 5)); f->pix[ey * W + x + 1] = (uint8_t)(R_FLAME + (open ? 3 : 7));
                if (!open && ey > 0) { f->pix[(ey - 1) * W + x] = (uint8_t)(R_FLAME + 0); f->pix[(ey - 1) * W + x + 1] = (uint8_t)(R_FLAME + 1); }
            }
        }
}
static void sd_draw_back(Frame *f, int camx, int camy) {
    static const int BAYER4[4][4] = { { 0, 8, 2, 10 }, { 12, 4, 14, 6 }, { 3, 11, 1, 9 }, { 15, 7, 13, 5 } };
    int bk = SD.L->back;
    if (bk == SBK_SKY) {                                           /* the crypt broken open: the night, clouds torn across it, a moon */
        float mx = 252.0f - (float)camx * 0.03f, my = 42.0f, clrow[W / 2];
        static int ruin[W][5];                                     /* each column's ruins: a tower here, its crown, the land, a window, a spire's top */
        for (int xx = 0; xx < W; xx++) {
            int rx = xx + camx / 8, cell = (int)floorf((float)rx / 46.0f), lx = bk_mod(rx, 46);
            uint32_t rh = sd_hash(cell, 0, 38);
            int base = SD_VIEW_H - 22 - (int)(rh % 10u), tw = 10 + (int)(rh >> 4 & 15u), th = 20 + (int)(rh >> 8 & 31u);
            int crown = base - th + (int)(bk_noise(rx, 0, 3, 4096, 39) * 7.0f), spire = (rh >> 13 & 3u) == 0;
            ruin[xx][0] = lx < tw; ruin[xx][1] = crown; ruin[xx][2] = base - (int)(bk_noise(rx, 0, 9, 4096, 40) * 5.0f);
            ruin[xx][3] = lx == 2 && (rh >> 15 & 1u);
            ruin[xx][4] = spire && lx >= tw / 2 - 2 && lx <= tw / 2 + 1 ? imax(1, crown - 12 + abs(lx - tw / 2) * 4) : 0;
        }
        for (int yy = 0; yy < SD_VIEW_H; yy++)
            for (int xx = 0; xx < W; xx++) {
                float g = (float)yy / (float)SD_VIEW_H, dx = (float)xx - mx, dy = (float)yy - my, d2 = dx * dx + dy * dy;
                int b = BAYER4[yy & 3][xx & 3];
                uint8_t c = b < (int)(g * g * 7.0f) ? (uint8_t)(R_GLOW + 1) : b < 3 + (int)(g * 6.0f) ? (uint8_t)(R_STONE + 1) : (uint8_t)(R_CEIL + 1);
                int sx = xx + camx / 10, sy = yy + camy / 10;
                if (sd_hash(sx, sy, 31) % 211u == 0) c = (uint8_t)(sd_hash(sx, sy, 32) & 1 ? R_GLOW + 11 : C_WHITE);
                if (d2 < 14.0f * 14.0f) {                          /* the moon: its seas and craters */
                    c = (uint8_t)(R_BONE + 14 - (d2 > 12.5f * 12.5f ? 2 : 0) - (dx + dy > 10.0f ? 1 : 0));
                    if (bk_noise((int)dx + 64, (int)dy + 64, 6, 64, 33) > 0.66f) c = (uint8_t)(R_BONE + 11);
                    for (int k = 0; k < 4; k++) {
                        float ex = (float)((int)(sd_hash(k, 7, 34) % 18u) - 9), ey = (float)((int)(sd_hash(k, 8, 34) % 18u) - 9), rr = 1.5f + (float)(k & 1);
                        float e2 = (dx - ex) * (dx - ex) + (dy - ey) * (dy - ey);
                        if (e2 < rr * rr) c = (uint8_t)(R_BONE + 10); else if (e2 < (rr + 1.0f) * (rr + 1.0f) && dx - ex < 0.0f) c = (uint8_t)(R_BONE + 15);
                    }
                } else if (d2 < 22.0f * 22.0f && b < (int)((22.0f - sqrtf(d2)) * 0.6f)) c = (uint8_t)(R_GLOW + 3);
                if (!(xx & 1)) {                                   /* the clouds: torn rags, slower than the play, lit near the moon; worked out a pixel in two */
                    int cx = xx + camx / 6 + (int)(SD.t * 2.0f), cyy = (yy & ~1) * 2 + camy / 12;
                    if (!(yy & 1)) clrow[xx >> 1] = bk_noise(cx, cyy, 52, 4096, 35) * 0.55f + bk_noise(cx, cyy, 18, 4096, 36) * 0.3f + bk_noise(cx, cyy, 6, 4096, 37) * 0.15f;
                }
                float cl = clrow[xx >> 1] - g * 0.3f;
                if (cl > 0.5f) {
                    float a = (cl - 0.5f) * 14.0f;               /* thin at the edge, thick within */
                    int lit = d2 < 70.0f * 70.0f && cl < 0.56f;
                    if ((float)b < a * 16.0f) c = lit ? (uint8_t)(R_GHOST + 4 + (cl < 0.53f ? 1 : 0)) : cl > 0.6f ? (uint8_t)(R_CEIL + 1) : (uint8_t)(R_STONE + 2 + (cl > 0.56f ? 0 : 1));
                }
                {                                                  /* ruins against the sky, far off: towers, broken spires, a window */
                    const int *r = ruin[xx];
                    if (r[0] && yy >= r[1]) c = (uint8_t)(r[3] && yy > r[1] + 6 && yy < r[1] + 10 ? R_STONE + 3 : R_CEIL + 0);
                    else if (r[4] && yy >= r[4]) c = (uint8_t)(R_CEIL + 0);
                    else if (yy >= r[2]) c = (uint8_t)(R_CEIL + ((yy + xx) & 1));
                }
                f->pix[yy * W + xx] = c;
            }
        return;
    }
    if (bk != SBK_FAR) bk_store(bk, camx / 2, camy / 2);       /* the ossuary and the cavern: drawn once, kept as the view moves */
    for (int y = 0; y < SD_VIEW_H; y += 4)
        for (int x = 0; x < W; x += 4) {
            int light = 4 + (int)fminf(4.0f, sd_glow(SD.camx + (float)x, SD.camy + (float)y) * 0.4f);
            for (int yy = y; yy < y + 4 && yy < SD_VIEW_H; yy++)
                for (int xx = x; xx < x + 4; xx++) {
                    int px = xx + camx / 2, py = yy + camy / 2;
                    uint8_t c = bk != SBK_FAR ? BKS[yy][xx] : side_tile[ST_FAR][bk_mod(py, STS) * STS + bk_mod(px, STS)];
                    f->pix[yy * W + xx] = crawl_cmap[light][c];
                }
        }
    if (bk == SBK_FAR) bk_eyes(f, camx / 2, camy / 2);
}

/* ---- the layers' pieces, drawn once each way into the store ---- */
#define LYV 6                                                       /* ways each piece is damaged */
#define LYW 160
#define LYH 208
static uint8_t LYC[SD_LAYERS][LYV][LYH][LYW];
static int LYCW[SD_LAYERS];                                         /* each layer's pieces' width in the store */
static SdLayer LYKEY[SD_LAYERS];
static int LYKEYN = -1;
static uint8_t (*lc)[LYW];
static int lcw;
static uint32_t lrs;
static uint32_t lr(void) { lrs = lrs * 1664525u + 1013904223u; return lrs >> 8; }
static float lrf(void) { return (float)(lr() % 10000u) / 10000.0f; }
static int lri(int a, int b) { return a + (int)(lr() % (uint32_t)imax(1, b - a + 1)); }
static void lp(int x, int y, uint8_t c) { if (x >= 0 && y >= 0 && x < lcw && y < LYH) lc[y][x] = c; }
static uint8_t lg(int x, int y) { return x >= 0 && y >= 0 && x < lcw && y < LYH ? lc[y][x] : C_CLEAR; }
static int ls(int x, int y) { uint8_t c = lg(x, y); return c != C_CLEAR && bk_ramp(c) == R_STONE; }
static int lopen(int x, int y) { return lg(x, y) == C_CLEAR; }

/* stone worn by the years: its edges chipped, cracks, water stains run down, moss on what faces up, grime */
static void ly_weather(int sh, float chips, int cracks, int stains, int moss) {
    static uint8_t gone[LYH][LYW];
    for (int pass = 0; pass < 2; pass++) {
        memset(gone, 0, sizeof gone);
        for (int y = 0; y < LYH; y++) for (int x = 0; x < lcw; x++)
            if (ls(x, y) && (lopen(x - 1, y) || lopen(x + 1, y) || lopen(x, y - 1)) && lrf() < chips * (pass ? 0.5f : 1.0f)) gone[y][x] = 1;
        for (int y = 0; y < LYH; y++) for (int x = 0; x < lcw; x++) if (gone[y][x]) lc[y][x] = C_CLEAR;
    }
    for (int k = 0; k < cracks; k++) {                             /* cracks: a crooked run, now and then a fork */
        int x = lri(0, lcw - 1), y = lri(0, LYH - 1), tries = 0;
        while (!ls(x, y) && tries++ < 60) { x = lri(0, lcw - 1); y = lri(0, LYH - 1); }
        int dx = lri(-1, 1), len = lri(8, 36);
        for (int i = 0; i < len && ls(x, y); i++) {
            lc[y][x] = bk_tone(R_STONE, sh - 4);
            if (ls(x + 1, y) && lrf() < 0.3f) lc[y][x + 1] = bk_dark(lc[y][x + 1], 1);
            y++; if (lrf() < 0.45f) x += dx ? dx : lri(-1, 1); if (lrf() < 0.08f) dx = -dx;
        }
    }
    for (int k = 0; k < stains; k++) {                             /* water stains, from a ledge down */
        int x = lri(0, lcw - 1), y = lri(0, LYH / 2), len = lri(10, 60);
        for (int i = 0; i < len; i++, y++) if (ls(x, y) && ((i + x) % 5 != 0 || i < 4)) lc[y][x] = bk_dark(lc[y][x], i < len / 2 ? 2 : 1);
    }
    for (int y = 1; y < LYH; y++) for (int x = 0; x < lcw; x++) {   /* moss where stone faces up, and a little down from it */
        if (!ls(x, y) || !lopen(x, y - 1) || bk_noise(x, y, 5, 4096, 61) < 1.0f - (float)moss * 0.1f) continue;
        int run = lri(1, 3);
        for (int i = 0; i < run && ls(x, y + i); i++) lc[y + i][x] = bk_tone(R_MOSS, sh - 1 - i);
    }
    for (int y = 0; y < LYH; y++) for (int x = 0; x < lcw; x++)   /* grime and pits */
        if (ls(x, y) && lrf() < 0.04f) lc[y][x] = bk_dark(lc[y][x], 2);
}
static void ly_rubble(int x0, int x1, int foot, int n, int sh) {   /* stones fallen at the foot: broken blocks, their faces lit, grit */
    for (int k = 0; k < n; k++) {
        int cx = lri(x0, x1), w = lri(2, 6), h = lri(2, 4), seed = (int)lr();
        float tilt = (lrf() - 0.5f) * 0.6f;
        for (int y = -h * 2; y <= 0; y++)
            for (int x = -w; x <= w; x++) {
                float fx = (float)x / (float)w, fy = ((float)y + (float)h) / (float)h + fx * tilt;
                float edge = 1.0f - 0.35f * bk_noise(x + 40, y + 40, 2, 4096, seed);
                if (fx * fx + fy * fy > edge) continue;
                int py = foot + y;
                if (lg(cx + x, py) != C_CLEAR && bk_ramp(lg(cx + x, py)) != R_STONE) continue;
                int t = sh + (fy < -0.4f ? 2 : fy > 0.5f ? -2 : 0) + (fx < -0.3f ? 1 : fx > 0.5f ? -1 : 0) - lri(0, 1);
                lp(cx + x, py, bk_tone(R_STONE, t));
            }
        if (lrf() < 0.4f) { int y = foot - lri(1, h); lp(cx + lri(-w, w), y, bk_tone(R_STONE, sh - 3)); }   /* a crack in it */
    }
    for (int k = 0; k < n * 4; k++) lp(lri(x0, x1), foot - lri(0, 1), bk_tone(R_STONE, sh - lri(0, 3)));   /* grit */
}
/* rubble masonry: irregular stones, their mortar where two cells meet */
static uint8_t ly_masonry(int x, int y, int sh, int seed) {
    int gx = (int)floorf((float)x / 9.0f), gy = (int)floorf((float)y / 6.0f);
    float d1 = 1e9f, d2 = 1e9f; uint32_t best = 0;
    for (int j = -1; j <= 1; j++) for (int i = -1; i <= 1; i++) {
        uint32_t h = sd_hash(gx + i, gy + j, seed);
        float px = ((float)(gx + i) + (float)(h % 100u) / 100.0f) * 9.0f, py = ((float)(gy + j) + (float)((h >> 8) % 100u) / 100.0f) * 6.0f;
        float d = (px - (float)x) * (px - (float)x) * 0.6f + (py - (float)y) * (py - (float)y);
        if (d < d1) { d2 = d1; d1 = d; best = h; } else if (d < d2) d2 = d;
    }
    if (sqrtf(d2) - sqrtf(d1) < 1.0f) return bk_tone(R_STONE, sh - 3);
    return bk_tone(R_STONE, sh + (int)(best % 3u) - 1 + (int)(bk_noise(x, y, 3, 4096, seed + 1) * 2.0f));
}
static void ly_arches(int var, int aw, int sh) {                   /* an arcade: piers of ashlar, an arch of voussoirs, the wall over it */
    int foot = LYH - 1, pw = 14, top = foot - 104;
    float r = (float)(aw - pw) * 0.5f, cxa = (float)pw + r, sy = (float)(foot - 56), ring = 9.0f;
    int sag = var == 2 ? 2 : 0;
    float brk = var == 1 ? cxa - r * 0.15f : 1e9f;                  /* the arch fallen past here */
    for (int y = top - 8; y <= foot; y++)
        for (int x = 0; x < aw; x++) {
            int topy = top + (int)(bk_noise(x, var, 7, 4096, 51) * 9.0f) + (var == 2 && fabsf((float)x - cxa) < r * 0.6f ? 16 : 0);   /* its ruined crown */
            if (x < pw || (x < pw + 2 && y > foot - 6)) {          /* the pier, its plinth */
                if (y < topy) continue;
                int course = (foot - y) / 8, cy = (foot - y) % 8, plinth = y > foot - 6;
                if (cy == 0 && !plinth) { lp(x, y, bk_tone(R_STONE, sh - 3)); continue; }
                if (!plinth && ((course & 1) ? x == 7 : 0)) { lp(x, y, bk_tone(R_STONE, sh - 3)); continue; }
                int t = sh + (x < 2 ? 2 : x > 11 ? -2 : 0) + (cy == 7 ? 1 : 0) + (int)(bk_noise(x, y, 3, 4096, 52) * 2.0f) - 1 + (plinth && y == foot - 5 ? 2 : 0);
                lp(x, y, bk_tone(R_STONE, t));
                continue;
            }
            float dx = (float)x - cxa, dy = (float)y - sy + (fabsf(dx) < 4.0f ? (float)sag : 0.0f), d = sqrtf(dx * dx + dy * dy);
            if (var == 4) {                                        /* a voussoir slipped from its ring, a dark gap over it */
                float a0 = atan2f(-dy, dx);
                if (a0 > 0.95f && a0 < 1.22f && d < r + ring + 4.0f) {
                    float d2 = sqrtf(dx * dx + (dy - 3.0f) * (dy - 3.0f));
                    if (d2 >= r && d2 < r + ring) { dy -= 3.0f; d = d2; }
                    else if (d >= r) { lp(x, y, bk_tone(R_STONE, sh - 5)); continue; }
                }
            }
            if ((float)y >= sy || d < r) continue;                  /* the opening */
            if ((float)x > brk + bk_noise(x, y, 4, 4096, 53) * 6.0f) {   /* fallen away: the stumps of voussoirs hang a little further */
                if (!(d < r + ring && (float)x < brk + 9.0f && lrf() < 0.6f)) continue;
            }
            if (y < topy) continue;
            if (d < r + ring) {                                    /* a voussoir */
                float a = atan2f(-dy, dx), seg = a / ((float)M_PI / 13.0f);
                if (fabsf(seg - roundf(seg)) < 0.07f * 13.0f / fmaxf(d, 1.0f) * 2.0f) { lp(x, y, bk_tone(R_STONE, sh - 3)); continue; }
                int t = sh + 1 + (int)lroundf(sinf(a) * 1.5f) + (d < r + 1.3f ? 1 : 0) - (d > r + ring - 1.5f ? 2 : 0) + (int)(bk_noise(x, y, 3, 4096, 54) * 2.0f) - 1;
                if (fabsf(a - (float)M_PI * 0.5f) < 0.12f) t += 1;     /* the keystone, proud of the rest */
                lp(x, y, bk_tone(R_STONE, t));
            } else lp(x, y, ly_masonry(x, y, sh - 1, 55 + var));
        }
    {                                                              /* the keystone carved: a skull on some, worn to a boss on the rest */
        int kx = (int)cxa, ky = (int)(sy - r - ring * 0.5f) + sag;
        if (lg(kx, ky) != C_CLEAR) {
            for (int j = -4; j <= 4; j++) for (int i = -3; i <= 3; i++) if (i * i * 2 + j * j < 20) lp(kx + i, ky + j, bk_tone(R_STONE, sh + 2 - (i > 0 ? 2 : 0) - (j > 2 ? 1 : 0)));
            if (var % 3 != 1) { lp(kx - 1, ky - 1, bk_tone(R_STONE, sh - 4)); lp(kx + 1, ky - 1, bk_tone(R_STONE, sh - 4)); lp(kx, ky + 1, bk_tone(R_STONE, sh - 3));
                for (int i = -1; i <= 1; i++) lp(kx + i, ky + 3, (i & 1) ? bk_tone(R_STONE, sh - 3) : bk_tone(R_STONE, sh + 1)); }
        }
    }
    int cor = (int)(sy - r - ring) - 6;                            /* a cornice over the arches, its dentils under it */
    for (int x = 0; x < aw; x++) {
        int topy = top + (int)(bk_noise(x, var, 7, 4096, 51) * 9.0f) + (var == 2 && fabsf((float)x - cxa) < r * 0.6f ? 16 : 0);
        if (cor < topy || ((float)x > brk + 4.0f)) continue;
        for (int j = 0; j < 3; j++) lp(x, cor + j, bk_tone(R_STONE, sh + (j == 0 ? 3 : j == 1 ? 1 : -2)));
        if (x % 4 < 2) lp(x, cor + 3, bk_tone(R_STONE, sh)); else lp(x, cor + 3, bk_tone(R_STONE, sh - 4));
    }
    if (var == 3 || var == 5)                                      /* stones gone from the wall, the core behind dark */
        for (int k = 0; k < 3; k++) {
            int hx = lri(pw + 4, aw - 6), hy = lri(top + 6, (int)sy - (int)r - 4), hw = lri(3, 5), hh = lri(2, 4);
            if (!ls(hx, hy)) continue;
            for (int j = -hh; j <= hh; j++) for (int i = -hw; i <= hw; i++) if (ls(hx + i, hy + j)) lp(hx + i, hy + j, bk_tone(R_STONE, sh - 5 + (j == hh ? 1 : 0)));
        }
    ly_weather(sh, var == 3 ? 0.35f : 0.18f, var == 3 ? 7 : 3, 8, 5);
    if (var == 5) {                                                /* an iron tie across the arch, sagging, rust run from it */
        int y0 = (int)sy - 2;
        for (int x = pw - 2; x < aw + 1; x++) {
            float u = ((float)x - (float)pw) / (float)(aw - pw);
            int y = y0 + (int)lroundf(sinf(u * (float)M_PI) * 3.0f);
            lp(x, y, bk_tone(R_IRON, sh + 3)); lp(x, y + 1, bk_tone(R_IRON, sh));
            if (lrf() < 0.12f) for (int i = 2; i < lri(3, 7); i++) if (ls(x, y + i)) lp(x, y + i, bk_tone(R_BRICK, sh - 2));
        }
    }
    ly_rubble(pw, aw - 4, foot, var == 1 ? 18 : 6, sh);
    if (var == 3 || var == 1 || var == 5)                          /* ivy hanging from the crown, its leaves in clumps */
        for (int k = 0; k < 7; k++) {
            int x = lri(pw, aw - 1), y = top + lri(4, 20), len = lri(12, 46);
            for (int i = 0; i < len; i++) {
                lp(x, y + i, bk_tone(R_MOSS, sh - 1 + (i & 1)));
                if (lrf() < 0.22f) { int s2 = lri(0, 1) ? 1 : -1; lp(x + s2, y + i, bk_tone(R_MOSS, sh + 1)); lp(x + s2 * 2, y + i, bk_tone(R_MOSS, sh)); lp(x + s2, y + i + 1, bk_tone(R_MOSS, sh - 2)); }
                if (lrf() < 0.3f) x += lri(-1, 1);
            }
        }
}
static void ly_capital(int x0, int y0, int sh, float tilt) {      /* a capital fallen on its side: abacus, the bell of leaves, a volute */
    for (int j = 0; j < 11; j++)
        for (int i = 0; i < 18; i++) {
            int yy = y0 + j + (int)lroundf((float)i * tilt), on = j < 3 ? 1 : j < 9 ? (i > 1 && i < 16) : (i > 3 && i < 14);
            if (!on) continue;
            int t = sh + (j == 0 ? 3 : j < 3 ? 1 : 0) + (i < 3 ? 1 : i > 14 ? -2 : 0) + ((j > 3 && j < 9 && ((i + j) % 4 == 0)) ? -3 : 0);
            lp(x0 + i, yy, bk_tone(R_STONE, t));
        }
    lp(x0 + 2, y0 + 5, bk_tone(R_STONE, sh - 3)); lp(x0 + 3, y0 + 4, bk_tone(R_STONE, sh + 2)); lp(x0 + 15, y0 + 5, bk_tone(R_STONE, sh - 3));
}
static void ly_pillars(int var, int sh) {                          /* a fluted column on its base, in drums, broken or bitten */
    int foot = LYH - 1, cx = 13, top = var == 1 || var == 4 ? foot - lri(95, 140) : var == 2 ? foot - lri(40, 70) : 0;
    int drum = 0, shift = 0, dlen = lri(22, 30);
    for (int y = foot; y >= top - 6; y--) {
        int h = foot - y;
        if (h < 5) { for (int x = 1; x < 27; x++) lp(x, y, bk_tone(R_STONE, sh + (h == 4 ? 2 : 0) + (x < 3 ? 1 : x > 24 ? -2 : 0))); continue; }   /* the plinth */
        if (h < 9) {                                               /* the torus */
            int half = 11 - (h == 5 || h == 8 ? 1 : 0);
            for (int x = cx - half; x <= cx + half + 1; x++) lp(x, y, bk_tone(R_STONE, sh + (h == 7 ? 2 : 0) - (x > cx + 6 ? 2 : 0)));
            continue;
        }
        if (++drum >= dlen) { drum = 0; dlen = lri(22, 30); shift = lri(-1, 1); }
        int jag = y < top + 6 ? (int)(sd_hash(0, var, 56) % 6u) : 0;
        for (int x = cx - 8 + shift; x <= cx + 8 + shift; x++) {
            if (y < top + 6 && (bk_noise(x, var, 2, 4096, 57) * 12.0f) > (float)(y - top + jag)) continue;   /* the break: jagged */
            float t0 = ((float)(x - shift) - (float)cx) / 8.0f;
            int fl = bk_mod(x - shift - cx + 8, 4);
            int t = sh + 1 + (int)lroundf(-t0 * 2.6f) + (fl == 0 ? -2 : fl == 1 ? 1 : 0) + (drum == 0 ? -3 : 0) + (drum == 1 ? 1 : 0);
            if (h > 60 && h < 64) t = sh + 2 + (int)lroundf(-t0 * 2.6f) - (h == 63 ? 3 : 0);   /* a carved band */
            lp(x, y, bk_tone(R_STONE, t));
        }
        if (h > 60 && h < 64) { lp(cx - 9 + shift, y, bk_tone(R_STONE, sh + 2)); lp(cx + 9 + shift, y, bk_tone(R_STONE, sh - 2)); }
    }
    if (var == 3) {                                                /* a bite out of its side */
        int by = foot - lri(40, 120), bx = lri(0, 1) ? cx + 8 : cx - 8;
        for (int y = -10; y <= 10; y++) for (int x = -6; x <= 6; x++) if (x * x * 3 + y * y < 80 + lri(0, 20)) lp(bx + x, by + y, C_CLEAR);
    }
    ly_weather(sh, var == 3 ? 0.3f : 0.15f, var == 0 ? 3 : 5, 6, 4);
    if (var == 4 || var == 5)                                      /* ivy wound up it, leaves on the near turns */
        for (int y = foot - 10; y > imax(top + 4, foot - 170); y--) {
            float a = (float)y * 0.13f;
            int x = cx + (int)lroundf(sinf(a) * 8.5f);
            if (cosf(a) > -0.2f && lg(x, y) != C_CLEAR) { lp(x, y, bk_tone(R_MOSS, sh)); if ((y & 3) == 0) { lp(x + 1, y, bk_tone(R_MOSS, sh + 2)); lp(x, y - 1, bk_tone(R_MOSS, sh + 1)); } }
        }
    if (var == 1 || var == 2 || var == 4) { ly_capital(24, foot - 11, sh, var == 4 ? -0.12f : 0.08f); ly_rubble(0, 40, foot, 9, sh); }
}
static void ly_link(int x, int y, int face, int sh, int rusty) {   /* a link of chain, 5 by 8: flat on, its hole dark; or edge on */
    for (int j = 0; j < 8; j++) for (int i = -2; i <= 2; i++) {
        int rim = face ? (abs(i) == 2 && j > 0 && j < 7) || ((j == 0 || j == 7) && abs(i) < 2) : (i >= 0 && i <= 1 && j > 0 && j < 7) || (i == 0);
        if (!rim) continue;
        uint8_t c = bk_tone(R_IRON, sh + 4 + (i < 0 ? 2 : i > 0 ? -2 : 0) - (j == 7 ? 2 : 0) + (j == 1 && i < 0 ? 2 : 0));
        if (rusty && lrf() < 0.35f) c = bk_tone(lrf() < 0.5f ? R_BRICK : R_WOOD, sh + 3 - lri(0, 2));
        lp(x + i, y + j, c);
    }
    if (rusty && lrf() < 0.25f) for (int k = 8; k < lri(9, 12); k++) lp(x + lri(-1, 1), y + k, bk_tone(R_BRICK, sh));   /* rust run down */
}
static void ly_chains(int var, int sh) {                           /* hanging chains, rusted: a hook and what is left on it, manacles, a split
                                                                      end, a gibbet, a broken lantern, a weight */
    int x = 16, len = var == 0 ? lri(50, 80) : var == 1 ? lri(50, 80) : var == 2 ? lri(90, 130) : var == 3 ? lri(30, 50) : var == 4 ? lri(40, 70) : lri(100, 140);
    int rust = lri(30, 70);
    for (int y = 0, k = 0; y < len; y += 6, k++) ly_link(x, y, k & 1, sh, y > rust || lrf() < 0.15f);
    int e = len + 2;
    switch (var) {
    case 0: {                                                      /* a hook, and a ribcage on it, long picked clean */
        for (int j = 0; j < 12; j++) { lp(x, e + j, bk_tone(R_IRON, sh + 4)); lp(x + 1, e + j, bk_tone(R_IRON, sh + 1)); }
        for (int i = -6; i <= 0; i++) { lp(x + i, e + 12 + (i * i) / 6, bk_tone(R_IRON, sh + 3)); lp(x + i, e + 13 + (i * i) / 6, bk_tone(R_IRON, sh)); }
        lp(x - 6, e + 10, bk_tone(R_IRON, sh + 4)); lp(x - 6, e + 9, bk_tone(R_IRON, sh + 5));
        int ry = e + 14;
        for (int j = 0; j < 16; j++) lp(x - 3, ry + j, bk_tone(R_BONE, sh + 6 - (j > 12 ? 2 : 0)));   /* the spine */
        for (int k = 0; k < 5; k++) for (int i = 1; i <= 7 - k / 2; i++) {   /* the ribs, curving */
            int yy = ry + 2 + k * 3 + (i * i) / 12;
            lp(x - 3 - i, yy, bk_tone(R_BONE, sh + 5 - i / 3)); lp(x - 3 + i, yy, bk_tone(R_BONE, sh + 3 - i / 3));
        }
        break;
    }
    case 1:                                                        /* manacles, one open */
        for (int s2 = -1; s2 <= 1; s2 += 2)
            for (int a = 0; a < 30; a++) {
                if (s2 > 0 && a > 19) continue;
                float an = (float)a / 30.0f * 2.0f * (float)M_PI;
                int px = x + s2 * 6 + (int)lroundf(cosf(an) * 5.0f), py = e + 7 + (int)lroundf(sinf(an) * 4.0f);
                lp(px, py, bk_tone(lrf() < 0.3f ? R_BRICK : R_IRON, sh + 4 - (an > (float)M_PI ? 0 : 2)));
                lp(px, py + 1, bk_tone(R_IRON, sh));
            }
        for (int j = 0; j < 4; j++) lp(x + (j & 1), e + j, bk_tone(R_IRON, sh + 3));
        break;
    case 2:                                                        /* split: its last link open, a shorter chain beside it */
        lp(x - 2, e, bk_tone(R_IRON, sh + 3)); lp(x - 2, e + 1, bk_tone(R_IRON, sh + 3)); lp(x + 2, e + 2, bk_tone(R_BRICK, sh + 2)); lp(x + 3, e + 3, bk_tone(R_BRICK, sh + 1));
        for (int y = 0, k = 0; y < len / 3; y += 6, k++) ly_link(x + 9, y, (k + 1) & 1, sh - 1, 1);
        break;
    case 3: {                                                      /* a gibbet: bands, bars, what is left of who was in it */
        int cw = 9, ch = 30, cy = e + 3;
        for (int y = 0; y < ch; y++)
            for (int i = -cw; i <= cw; i++) {
                float rr = (float)cw * (y < 6 ? sqrtf((float)y / 6.0f) : 1.0f);
                int edge = abs(i) == (int)lroundf(rr), bar = (i + cw) % 4 == 0 && abs(i) <= (int)rr, band = (y == 6 || y == 16 || y == ch - 1) && abs(i) <= (int)rr;
                if (edge || bar || band) lp(x + i, cy + y, bk_tone(lrf() < 0.3f ? R_BRICK : R_IRON, sh + 3 + (i < 0 ? 1 : -1)));
            }
        for (int j = 0; j < 3; j++) lp(x, e + j, bk_tone(R_IRON, sh + 4));
        for (int y = 0; y < 8; y++) for (int i = -3; i <= 3; i++)
            if (i * i * 4 + (y - 3) * (y - 3) * 5 <= 40 && lg(x + i - 1, cy + 9 + y) == C_CLEAR)
                lp(x + i - 1, cy + 9 + y, (y == 3 && (i == -1 || i == 1)) ? (uint8_t)(R_STONE + 1) : bk_tone(R_BONE, sh + 5 - (y > 4 ? 2 : 0) + (i < 0 ? 1 : 0)));
        for (int k = 0; k < 4; k++) for (int i = -4; i <= 3; i++) if (lg(x + i, cy + 19 + k * 2) == C_CLEAR && ((i + k) & 3)) lp(x + i, cy + 19 + k * 2, bk_tone(R_BONE, sh + 3));
        for (int j = 0; j < 4; j++) lp(x + 2 + (j & 1), cy + ch + j, bk_tone(R_BONE, sh + 3));   /* a bone through its floor */
        break;
    }
    case 4: {                                                      /* a lantern, cold: its cage, a pane gone, the stub of a candle */
        int ly = e + 2;
        for (int j = 0; j < 18; j++) for (int i = -6; i <= 6; i++) {
            int top = j < 3 && abs(i) <= 2 + j * 2, frame = (abs(i) == 6 || j == 3 || j == 17 || i == 0) && j >= 3;
            if (top) lp(x + i, ly + j, bk_tone(R_IRON, sh + 4 - (i > 0 ? 2 : 0)));
            else if (frame) lp(x + i, ly + j, bk_tone(lrf() < 0.25f ? R_BRICK : R_IRON, sh + 3 + (i < 0 ? 1 : -1)));
            else if (j > 3 && j < 17 && i < 0 && !(j > 8 && i < -2)) lp(x + i, ly + j, (j + i) % 5 == 0 ? bk_tone(R_GHOST, sh + 3) : bk_tone(R_GHOST, sh - 1));   /* a pane, grimed; one corner out */
        }
        for (int j = 12; j < 16; j++) { lp(x + 2, ly + j, bk_tone(R_BONE, sh + 5)); lp(x + 3, ly + j, bk_tone(R_BONE, sh + 3)); }
        lp(x + 2, ly + 16, bk_tone(R_BONE, sh + 4)); lp(x + 4, ly + 16, bk_tone(R_BONE, sh + 3));
        break;
    }
    default:                                                       /* a weight, iron, a ring cast in it */
        for (int j = 0; j < 12; j++) for (int i = -5; i <= 5; i++) {
            if (j < 4 && abs(i) > 1 + j) continue;
            if (j >= 4 && abs(i) > 5 - (j > 9 ? j - 9 : 0)) continue;
            lp(x + i, e + j, bk_tone(lrf() < 0.2f ? R_BRICK : R_IRON, sh + 3 + (i < -1 ? 2 : i > 2 ? -2 : 0) - (j > 9 ? 1 : 0)));
        }
        break;
    }
}
static void ly_line(float x0, float y0, float x1, float y1, int sh, float keep) {   /* a strand, thinned where keep says */
    int n = (int)fmaxf(fabsf(x1 - x0), fabsf(y1 - y0)) + 1;
    for (int i = 0; i <= n; i++) {
        float t = (float)i / (float)n;
        if (lrf() > keep) continue;
        lp((int)lroundf(x0 + (x1 - x0) * t), (int)lroundf(y0 + (y1 - y0) * t), bk_tone(R_BONE, sh + 1 - (lrf() < 0.3f ? 1 : 0)));
    }
}
static void ly_webs(int var, int sh) {                             /* old webs: torn, sagging, grey with dust, something wrapped in one */
    int hx = lri(14, 30), hy = lri(10, 22), nsp = lri(9, 13);
    float ang[16], len[16];
    for (int k = 0; k < nsp; k++) { ang[k] = (float)M_PI * (-0.15f + 1.25f * (float)k / (float)(nsp - 1)) + (lrf() - 0.5f) * 0.2f; len[k] = 22.0f + lrf() * 30.0f; }
    for (int k = 0; k < nsp; k++) {                                /* the spokes, to the roof and out */
        float ex = (float)hx + cosf(ang[k]) * len[k], ey = (float)hy - sinf(ang[k]) * len[k];
        if (ey < 0.0f) { float t = (float)hy / ((float)hy - ey); ex = (float)hx + (ex - (float)hx) * t; ey = 0.0f; }
        if (var == 1 && k % 3 == 1) continue;                       /* torn spokes */
        ly_line((float)hx, (float)hy, ex, ey, sh, 0.9f);
        ang[k] = atan2f((float)hy - ey, ex - (float)hx); len[k] = hypotf(ex - (float)hx, ey - (float)hy);
    }
    for (float rr = 4.0f; rr < 50.0f; rr += 3.0f + rr * 0.12f)    /* the spiral, torn where the dust is thick */
        for (int k = 0; k + 1 < nsp; k++) {
            if (rr > len[k] || rr > len[k + 1] || lrf() < (var == 1 ? 0.45f : 0.18f)) continue;
            float s0 = rr * 1.08f, sg = 1.5f + rr * 0.05f;           /* each thread sags between its spokes */
            float x0 = (float)hx + cosf(ang[k]) * s0, y0 = (float)hy - sinf(ang[k]) * s0, x1 = (float)hx + cosf(ang[k + 1]) * s0, y1 = (float)hy - sinf(ang[k + 1]) * s0;
            int n = 6;
            for (int i = 0; i < n; i++) {
                float t0 = (float)i / (float)n, t1 = (float)(i + 1) / (float)n;
                ly_line(x0 + (x1 - x0) * t0, y0 + (y1 - y0) * t0 + sinf(t0 * (float)M_PI) * sg, x0 + (x1 - x0) * t1, y0 + (y1 - y0) * t1 + sinf(t1 * (float)M_PI) * sg, sh - 1, 0.85f);
            }
        }
    for (int k = 0; k < (var == 2 ? 6 : 3); k++) {                /* loose strands hanging, swagged with dust */
        float x = (float)lri(4, lcw - 4), y = (float)lri(2, 20), l = (float)lri(10, 40);
        for (float i = 0; i < l; i += 1.0f) { lp((int)lroundf(x + sinf(i * 0.15f) * 1.2f), (int)(y + i), bk_tone(R_BONE, sh - (i > l * 0.7f ? 1 : 0))); }
        lp((int)x, (int)(y + l), bk_tone(R_BONE, sh + 2)); lp((int)x + 1, (int)(y + l), bk_tone(R_BONE, sh + 1));
    }
    for (int k = 0; k < 14; k++) {                                 /* clots of dust caught in it */
        int x = lri(0, lcw - 1), y = lri(0, 50);
        if (lg(x, y) == C_CLEAR) continue;
        lp(x + 1, y, bk_tone(R_BONE, sh)); lp(x, y + 1, bk_tone(R_STONE, sh + 2));
    }
    for (int y = 0; y < 60; y++) for (int x = 0; x < lcw; x++) {    /* the silk filled in about the hub, grey with dust, a sheet torn */
        float d = hypotf((float)(x - hx), (float)(y - hy) * 1.3f);
        if (d > 15.0f + bk_noise(x, y, 4, 4096, 64) * 8.0f || lg(x, y) != C_CLEAR) continue;
        if (bk_noise(x, y, 3, 4096, 65) < (var == 1 ? 0.5f : 0.35f)) continue;
        if (((x + y * 2) & 3) == 0 || (((x ^ y) & 1) == 0 && d < 7.0f)) lp(x, y, bk_tone(R_BONE, sh - 2 + (d < 6.0f ? 1 : 0)));
    }
    for (int k = 0; k < 3 + var % 3; k++) {                        /* flies caught in it */
        int x = lri(4, lcw - 4), y = lri(4, 40);
        if (lg(x, y) == C_CLEAR && lg(x + 1, y) == C_CLEAR) continue;
        lp(x, y, bk_tone(R_STONE, sh - 2)); lp(x + 1, y, bk_tone(R_STONE, sh - 1)); lp(x, y - 1, bk_tone(R_GHOST, sh + 2));
    }
    if (var == 2 || var == 5) {                                    /* the spider, dead in its own web, legs drawn in */
        int x = hx + lri(4, 10), y = hy + lri(2, 8);
        for (int j = -1; j <= 1; j++) for (int i = -2; i <= 2; i++) if (abs(i) + abs(j) < 3) lp(x + i, y + j, bk_tone(R_STONE, sh + (i < 0 ? 1 : -1)));
        lp(x + 3, y - 1, bk_tone(R_STONE, sh)); lp(x - 3, y - 1, bk_tone(R_STONE, sh));
        for (int s2 = -1; s2 <= 1; s2 += 2) for (int k = 0; k < 4; k++) { lp(x + s2 * (2 + k / 2), y + 1 + k % 2, bk_tone(R_STONE, sh - 1)); lp(x + s2 * (3 + k / 2), y + 2, bk_tone(R_STONE, sh - 2)); }
    }
    if (var == 3) {                                                /* something wrapped and hung, long dead */
        int x = hx + lri(-4, 6), y = hy + lri(10, 18);
        ly_line((float)x, (float)hy, (float)x, (float)y, sh, 1.0f);
        for (int j = 0; j < 14; j++) for (int i = -3; i <= 3; i++) {
            int w = j < 3 ? j : j > 10 ? 14 - j : 3;
            if (abs(i) > w) continue;
            lp(x + i, y + j, bk_tone(R_BONE, sh + 2 - abs(i) + (((j + i) & 3) == 0 ? -2 : 0)));
        }
    }
}
static void ly_root(float x, float y, float w, float len, int sh, int depth) {   /* a root: tapering, wandering, forking, its hairs */
    float dx = (lrf() - 0.5f) * 0.6f;
    for (float i = 0.0f; i < len; i += 1.0f) {
        float ww = fmaxf(0.6f, w * (1.0f - i / len));
        int x0 = (int)lroundf(x - ww * 0.5f), x1 = (int)lroundf(x + ww * 0.5f);
        for (int px = x0; px <= x1; px++) {
            int t = sh + (px == x0 ? 1 : px == x1 ? -1 : 0) + (((int)i % 9) == 0 ? -1 : 0) + ((ww > 2.0f && ((px + (int)i / 2) % 3 == 0)) ? -1 : 0);   /* bark */
            lp(px, (int)y, bk_tone(R_WOOD, t));
        }
        if (lrf() < 0.08f) { int s = lrf() < 0.5f ? -1 : 1; for (int h = 1; h <= lri(1, 3); h++) lp((int)x + s * (h + (int)ww / 2), (int)y + h, bk_tone(R_WOOD, sh - 1)); }   /* hairs */
        if (depth < 2 && i > 6.0f && lrf() < 0.035f) ly_root(x, y, ww * 0.7f, (len - i) * (0.4f + lrf() * 0.4f), sh - 1, depth + 1);
        if (lrf() < 0.025f) { int mx = (int)x + lri(-1, 1); for (int m = 1; m < lri(4, 14); m++) lp(mx + (m % 5 == 0 ? lri(-1, 1) : 0), (int)y + m, bk_tone(R_MOSS, sh - 1 - (m & 1))); }   /* moss hanging */
        x += dx + sinf(i * 0.2f + w) * 0.35f; y += 1.0f;
        if (lrf() < 0.1f) dx = (lrf() - 0.5f) * 0.8f;
    }
}
static void ly_roots(int var, int sh) {                            /* roots through the roof, earth clinging at the top, some dead and grey */
    int n = 2 + var % 3;
    for (int k = 0; k < n; k++) {
        int x = lri(6, lcw - 6), r = lri(3, 6);
        ly_root((float)x, 3.0f, 3.0f + lrf() * 2.5f, 40.0f + lrf() * 70.0f, sh, 0);
        for (int y = 0; y <= r; y++) for (int i = -r - 2; i <= r + 2; i++)   /* the earth it brought through, crumbling */
            if (i * i + y * y * 3 <= r * r + 2 + (int)(bk_noise(x + i, y, 2, 4096, 62) * 8.0f) && lg(x + i, y) == C_CLEAR)
                lp(x + i, y, bk_tone(R_FLOOR, sh + 1 - y / 2 + (int)(bk_noise(x + i, y, 2, 4096, 63) * 3.0f) - 1 - (i > 0 ? 1 : 0)));
    }
    for (int k = 0; k < 6; k++) { int x = lri(2, lcw - 2), y = lri(4, 9); lp(x, y, bk_tone(R_FLOOR, sh)); lp(x, y + 1, bk_tone(R_FLOOR, sh - 1)); }   /* clods */
    if (var == 3) for (int y = 0; y < LYH; y++) for (int x = 0; x < lcw; x++) if (bk_ramp(lc[y][x]) == R_WOOD && lrf() < 0.3f) lc[y][x] = bk_tone(R_STONE, lc[y][x] - R_WOOD + 1);   /* dead roots, greyed */
}
static const float LY_EVERY[NSLY] = { 5.0f, 7.0f, 3.0f, 6.0f, 20.0f, 4.0f };
static const int LY_W[NSLY] = { LYW, 44, 32, 72, 0, 64 };
static int ly_sh(const SdLayer *y) {
    int sh = y->shade >= 0 ? 9 - y->shade : clampi((int)(7.0f - y->depth * 5.0f), 1, 8);
    return clampi(sh + 1, 1, 10);
}
static void ly_build(void) {                                       /* each layer's pieces, four ways, when the layers change */
    const SdLevel *L = SD.L;
    if (LYKEYN == L->nlay && !memcmp(LYKEY, L->lay, sizeof(SdLayer) * (size_t)L->nlay)) return;
    LYKEYN = L->nlay; memcpy(LYKEY, L->lay, sizeof(SdLayer) * (size_t)L->nlay);
    for (int i = 0; i < L->nlay; i++) {
        const SdLayer *y = &L->lay[i];
        int per = (int)((y->every > 0.0f ? y->every : LY_EVERY[y->piece]) * SD_TILE), sh = ly_sh(y);
        LYCW[i] = y->piece == SLY_ARCHES ? imin(per, LYW) : LY_W[y->piece];
        if (y->piece == SLY_MIST) continue;
        for (int v = 0; v < LYV; v++) {
            lc = LYC[i][v]; lcw = LYCW[i]; lrs = sd_hash(i, v, 70 + y->piece);
            memset(LYC[i][v], C_CLEAR, sizeof LYC[i][v]);
            switch (y->piece) {
            case SLY_ARCHES: ly_arches(v, LYCW[i], sh - 1); break;
            case SLY_PILLARS: ly_pillars(v, sh - 1); break;
            case SLY_CHAINS: ly_chains(v, sh - 1); break;
            case SLY_WEBS: ly_webs(v, sh - 1); break;
            case SLY_ROOTS: ly_roots(v, sh - 1); break;
            default: break;
            }
        }
    }
}
static void ly_draw(Frame *f, int camx, int camy, int front);
static int ly_see(int x, int y, int cx, int cy) {                  /* a silhouette's pixel, thinned near the caster so it shows through */
    int d2 = (x - cx) * (x - cx) + (y - cy) * (y - cy);
    if (d2 < 11 * 11) return (x & 1) && (y & 1);
    if (d2 < 18 * 18) return ((x + y) & 1) == 0;
    return 1;
}
static void sd_draw_layers(Frame *f, int camx, int camy) { ly_draw(f, camx, camy, 0); }
static void sd_draw_front(Frame *f, int camx, int camy) { ly_draw(f, camx, camy, 1); }
/* the layers behind (front 0), or before the play (front 1): those drawn black, quicker than the play, thinned about the caster so that
 * it is never lost behind one */
static void ly_draw(Frame *f, int camx, int camy, int front) {
    static const int BAYER4[4][4] = { { 0, 8, 2, 10 }, { 12, 4, 14, 6 }, { 3, 11, 1, 9 }, { 15, 7, 13, 5 } };
    const SdLevel *L = SD.L;
    int ord[SD_LAYERS], n = 0;
    for (int i = 0; i < L->nlay; i++) if (L->lay[i].front == front) ord[n++] = i;
    if (!n) return;
    ly_build();
    int csx = (int)floorf(SD.x) - camx, csy = (int)floorf(SD.y) - camy - 7;   /* the caster, on the screen */
    for (int i = 1; i < n; i++) for (int j = i; j > 0 && L->lay[ord[j]].depth < L->lay[ord[j - 1]].depth; j--) { int t = ord[j]; ord[j] = ord[j - 1]; ord[j - 1] = t; }
    for (int q = 0; q < n; q++) {                                  /* the farthest first */
        const SdLayer *y = &L->lay[ord[q]];
        int li = ord[q], pc = y->piece, hang = pc == SLY_CHAINS || pc == SLY_WEBS || pc == SLY_ROOTS;
        float d = y->depth, cyc = (float)camy + SD_VIEW_H * 0.5f;
        int per = (int)((y->every > 0.0f ? y->every : LY_EVERY[pc]) * SD_TILE), sh = ly_sh(y);
        int foot = (int)lroundf(((float)(y->row * SD_TILE) - cyc) * d + SD_VIEW_H * 0.5f), ox = (int)lroundf((float)camx * d) + li * 37;
        if (pc == SLY_MIST) {                                      /* mist: drifting, in tendrils, two tones */
            ox -= (int)(SD.t * 6.0f);
            float mrow = 0.0f;
            for (int yy = imax(0, foot - 34); yy < imin(SD_VIEW_H, foot + 6); yy++) {
                int v = yy - foot;
                for (int xx = 0; xx < W; xx++) {
                    int lx = xx + ox;
                    if (!(xx & 1)) {                               /* worked out a pixel in two */
                        float env = 1.0f - fabsf((float)v + 12.0f + bk_noise(lx, 0, 30, 4096, 46) * 10.0f - 5.0f) / 18.0f;
                        mrow = (bk_noise(lx, yy * 3, 28, 4096, 44) * 0.65f + bk_noise(lx + (int)(SD.t * 3.0f), yy * 4, 9, 4096, 45) * 0.35f) * env;
                    }
                    float m = mrow;
                    int b = BAYER4[yy & 3][xx & 3];
                    if (m * 18.0f > (float)b + 5.0f && (!front || ly_see(xx, yy, csx, csy))) f->pix[yy * W + xx] = front ? (uint8_t)0 : (uint8_t)(R_GHOST + clampi(sh - 1 + (m > 0.6f ? 1 : 0), 1, 8));
                }
            }
            continue;
        }
        int cw = LYCW[li], off = hang || pc == SLY_PILLARS ? imax(0, (per - cw) / 2) : 0;
        for (int yy = 0; yy < SD_VIEW_H; yy++) {
            int v = yy - foot, cy = hang ? v : LYH - 1 + v;
            if (cy < 0 || cy >= LYH) continue;
            for (int xx = 0; xx < W; xx++) {
                int lx = xx + ox, u = bk_mod(lx, per) - off, k = (int)floorf((float)lx / (float)per);
                if (u < 0 || u >= cw) continue;
                uint8_t c = LYC[li][sd_hash(k, li, 71) % LYV][cy][u];
                if (c != C_CLEAR && (!front || ly_see(xx, yy, csx, csy))) f->pix[yy * W + xx] = front ? (uint8_t)0 : c;
            }
        }
    }
}
