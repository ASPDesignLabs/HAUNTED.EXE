/* A part of crawl_art.c (docs/PLAN-tidy.md): it is #included there in its place and never compiled on its own.
 * Christmas (docs/PLAN-christmas.md): the wreaths that stand for the wall torches while it is on, four kinds, each with a candle
 * in its eye, lit (three frames) and as an event leaves a torch (guttering, snuffed, cold); drawn from the owner's approved sheet
 * (media/sheets/christmas/wreaths_draft2.png, tools/wreathmock.c draws it from here). crawl_xmas_wreath draws one into any
 * row-major canvas at any scale, for the side passages' tiles too; crawl_art_xmas keeps the crypt's as textures. */

/* ---- a canvas, row-major, C_CLEAR clear; drawn in a design of the 64 texture, the xw_wreath's middle xw_at (32, 30) ---- */
static uint8_t *xw_tb;
static int xw_tw, xw_th;
static float xw_tsc, xw_tcx, xw_tcy;                                         /* scale, and where the design's middle falls */
static void xw_tpx(int x, int y, uint8_t c) { if ((unsigned)x < (unsigned)xw_tw && (unsigned)y < (unsigned)xw_th) xw_tb[y * xw_tw + x] = c; }
static float xw_dX(int px) { return 32.0f + (px + 0.5f - xw_tcx) / xw_tsc; }
static float xw_dY(int py) { return 30.0f + (py + 0.5f - xw_tcy) / xw_tsc; }
static int xw_bX(float X) { return (int)floorf(xw_tcx + (X - 32.0f) * xw_tsc); }
static int xw_bY(float Y) { return (int)floorf(xw_tcy + (Y - 30.0f) * xw_tsc); }
static int xw_big(void) { return xw_tsc > 0.9f; }
static uint32_t xw_hs(int x, int y, uint32_t s) { uint32_t h = (uint32_t)x * 374761393u + (uint32_t)y * 668265263u + s * 2246822519u; h = (h ^ (h >> 13)) * 1274126177u; return h ^ (h >> 16); }
static float xw_hf(int x, int y, uint32_t s) { return (xw_hs(x, y, s) & 0xFFFF) / 65535.0f; }
static float xw_vn1(float x, uint32_t s) { int i = (int)floorf(x); float f = x - i; f = f * f * (3 - 2 * f); return xw_hf(i, 7, s) + (xw_hf(i + 1, 7, s) - xw_hf(i, 7, s)) * f; }
static float xw_vn2(float x, float y, uint32_t s) {
    int i = (int)floorf(x), j = (int)floorf(y); float fx = x - i, fy = y - j; fx = fx * fx * (3 - 2 * fx); fy = fy * fy * (3 - 2 * fy);
    float a = xw_hf(i, j, s), b = xw_hf(i + 1, j, s), c = xw_hf(i, j + 1, s), d = xw_hf(i + 1, j + 1, s);
    return a + (b - a) * fx + (c - a) * fy + (a - b - c + d) * fx * fy;
}
static uint8_t xw_shd(int ramp, float v) { int i = (int)(v * 15.0f + 0.5f); return (uint8_t)(ramp + (i < 0 ? 0 : i > 15 ? 15 : i)); }
static void xw_outline(uint8_t c) {
    uint8_t *cp = malloc((size_t)xw_tw * xw_th); memcpy(cp, xw_tb, (size_t)xw_tw * xw_th);
    for (int y = 0; y < xw_th; y++) for (int x = 0; x < xw_tw; x++) {
        if (cp[y * xw_tw + x] != C_CLEAR) continue;
        for (int k = 0; k < 4; k++) { int xx = x + (k == 0) - (k == 1), yy = y + (k == 2) - (k == 3); uint8_t n = (unsigned)xx < (unsigned)xw_tw && (unsigned)yy < (unsigned)xw_th ? cp[yy * xw_tw + xx] : C_CLEAR;
            if (n != C_CLEAR && !IS_FULLBRIGHT(n)) { xw_tb[y * xw_tw + x] = c; break; } }
    }
    free(cp);
}

/* the xw_ring: needles in clumps, ragged in and out, lit from above and the left and from the xw_candle within */
#define xw_RO 14.0f
#define xw_RI 7.5f
/* the xw_ring: sprigs laid round it one over the next, each tapering to a lighter tip, its edges bristling with needles; their tips
 * poke out unevenly and the wall shows between them, so it is never a hoop. spike: how far the needles bristle (pine more, yew
 * less); thin: the sprigs' width */
static int8_t xw_ringmap[TS * TS];                                       /* which sprig each pixel is, for the frost */
static void xw_ring_k(uint32_t seed, float dark, float frost, float spike, float thin) {
    memset(xw_ringmap, -1, sizeof xw_ringmap);
    int n = xw_big() ? 24 : 14;
    for (int i = 0; i < n; i++) {
        float a = i * 6.2832f / n + (xw_hf(i, 1, seed) - 0.5f) * 0.18f;
        float r = (xw_RO + xw_RI) * 0.5f + 1.0f + (xw_hf(i, 2, seed) - 0.5f) * 2.0f;
        float L = 8.5f + xw_hf(i, 3, seed) * 3.5f, w = (2.6f + xw_hf(i, 4, seed) * 1.0f) * thin;
        float tilt = -0.1f + xw_hf(i, 5, seed) * 0.8f;                         /* tips out of the round, the eye kept open */                      /* in or out of the round */
        float dx = -sinf(a) * cosf(tilt) + cosf(a) * sinf(tilt), dy = cosf(a) * cosf(tilt) + sinf(a) * sinf(tilt);
        float px0 = 32 + cosf(a) * r - dx * L * 0.45f, py0 = 30 + sinf(a) * r - dy * L * 0.45f;
        int bx0 = xw_bX(fminf(px0, px0 + dx * L) - w - spike - 1), bx1 = xw_bX(fmaxf(px0, px0 + dx * L) + w + spike + 1);
        int by0 = xw_bY(fminf(py0, py0 + dy * L) - w - spike - 1), by1 = xw_bY(fmaxf(py0, py0 + dy * L) + w + spike + 1);
        for (int y = by0; y <= by1; y++) for (int x = bx0; x <= bx1; x++) {
            if ((unsigned)x >= (unsigned)xw_tw || (unsigned)y >= (unsigned)xw_th) continue;
            float X = xw_dX(x), Y = xw_dY(y), qx = X - px0, qy = Y - py0, t = (qx * dx + qy * dy) / L;
            if (t < -0.05f || t > 1.08f) continue;
            float side = qx * -dy + qy * dx, wt = w * (t < 0.15f ? 0.55f + 3.0f * t : 1.0f - 0.75f * (t - 0.15f) / 0.93f);
            float bristle = spike * (xw_hf(x, y, seed + i) - 0.35f);           /* needles past the edge */
            if (fabsf(side) > wt + bristle) continue;
            if (t > 1.0f && xw_hf(x, y, seed + 70 + i) < 0.5f) continue;      /* a ragged tip */
            float rx = X - 32, ry = Y - 30, rd = sqrtf(rx * rx + ry * ry) + 0.01f;
            float v = 0.24f + 0.26f * t - 0.12f * fabsf(side) / (wt + 0.01f);   /* lighter to the tip, dark down its spine's edges */
            v += 0.14f * (-rx - ry) / rd * fminf(1.0f, rd / xw_RO);                  /* the outside lit from up and left */
            v += 0.16f * fmaxf(0, 1.0f - (rd - xw_RI) / 4.0f);                       /* the inside by the xw_candle */
            v += 0.16f * (xw_vn2(X * 0.5f, Y * 0.5f, seed + 7) - 0.5f);
            if (side * (i & 1 ? 1 : -1) > wt * 0.3f) v -= 0.06f;                  /* each sprig's shaded flank */
            float nz = xw_hf(x, y, seed + 3);
            if (nz > 0.82f) v += 0.08f; else if (nz < 0.16f) v -= 0.10f;
            xw_tpx(x, y, xw_shd(R_MOSS, v * dark));
            xw_ringmap[y * xw_tw + x] = (int8_t)i;
        }
    }
    if (frost <= 0) return;
    for (int y = 1; y < xw_th; y++) for (int x = 0; x < xw_tw; x++) {          /* rime where a sprig's upper edge meets the air or the next */
        int k = xw_ringmap[y * xw_tw + x];
        if (k < 0 || xw_ringmap[(y - 1) * xw_tw + x] == k || xw_dY(y) > 31.0f) continue;     /* only where it would settle: the upper side */
        float r = xw_hf(x, y, seed + 99);
        if (r < frost * (xw_ringmap[(y - 1) * xw_tw + x] < 0 ? 1.0f : 0.45f)) xw_tb[y * xw_tw + x] = xw_shd(r < frost * 0.6f ? R_GHOST : R_STONE, r < frost * 0.6f ? 0.6f + r * 0.4f : 0.62f);
    }
}
static void xw_ring(uint32_t seed, float dark, float frost) { xw_ring_k(seed, dark, frost, 1.2f, 1.0f); }
static void xw_at(float a, float r, float *X, float *Y) { *X = 32.0f + cosf(a) * r; *Y = 30.0f + sinf(a) * r; }

/* the xw_candle: on an iron dish in the xw_ring's eye; st 0 lit, 1 guttering, 2 just snuffed, 3 cold */
static void xw_candle(int frame, int st, uint8_t wax, int drips) {
    int cx = xw_bX(32), base = xw_bY(36.5f), wid = xw_big() ? 4 : 2, hgt = xw_big() ? 9 : 4;
    if (st >= 1) hgt -= xw_big() ? 2 : 1;                                 /* burnt low */
    int x0 = cx - wid / 2;
    for (int x = x0 - (xw_big() ? 3 : 1); x <= x0 + wid - 1 + (xw_big() ? 3 : 1); x++) xw_tpx(x, base + 1, xw_shd(R_IRON, 0.62f - (x > cx) * 0.25f));   /* the dish */
    if (xw_big()) { xw_tpx(cx - 1, base + 2, xw_shd(R_IRON, 0.35f)); xw_tpx(cx, base + 2, xw_shd(R_IRON, 0.3f)); }
    for (int y = 0; y < hgt; y++) for (int x = 0; x < wid; x++) {
        uint8_t c = (uint8_t)(wax - (x == wid - 1 ? 4 : x == 0 ? 0 : 1) - (y == 0 ? 2 : 0));
        if (y == hgt - 1 && x > 0 && x < wid - 1 && xw_big()) c = (uint8_t)(wax - 3);                      /* the cup round the wick */
        xw_tpx(x0 + x, base - y, c);
    }
    if (drips && xw_big()) { xw_tpx(x0 - 0, base - hgt + 2, (uint8_t)(wax - 1)); xw_tpx(x0 + wid - 1, base - hgt + 4, (uint8_t)(wax - 4)); xw_tpx(x0 + wid, base - hgt + 3, (uint8_t)(wax - 3)); xw_tpx(x0 + wid, base, (uint8_t)(wax - 5)); }
    int top = base - hgt, wx = cx - (xw_big() ? 0 : 1) + (xw_big() ? 0 : 1) - (wid == 4 ? 0 : 0);
    if (wid == 4) wx = cx - 1 + (frame & 1);
    if (st == 3) { xw_tpx(wx, top, xw_shd(R_IRON, 0.08f)); return; }                                 /* cold: a black wick */
    if (st == 2) {                                                                             /* snuffed: an ember, a thread of smoke */
        xw_tpx(wx, top, R_FLAME + 7);
        int n = xw_big() ? 9 : 4;
        for (int i = 1; i <= n; i++) { int sx = wx + (int)lroundf(sinf(i * 0.8f + frame) * (xw_big() ? 1.3f : 0.6f)); xw_tpx(sx, top - i, xw_shd(R_GHOST, 0.62f - i * 0.035f)); }
        return;
    }
    if (st == 1) {                                                                             /* guttering: low and blue xw_at the root */
        xw_tpx(wx, top, R_GLOW + 6);
        xw_tpx(wx + (frame ? 1 : 0), top - 1, R_FLAME + 9);
        return;
    }
    int sway = frame == 1 ? -1 : frame == 2 ? 1 : 0, tall = xw_big() ? (frame == 2 ? 7 : 6) : 3;  /* lit: a teardrop, three frames */
    for (int i = 0; i < tall; i++) {
        float t = i / (float)(tall - 1);
        int w2 = xw_big() ? (t < 0.55f ? 1 : 0) : 0, sx = wx + (t > 0.5f ? sway : 0);
        uint8_t c = (uint8_t)(R_FLAME + (int)(15 - t * 9));
        for (int x = -w2; x <= w2 + (xw_big() && t < 0.55f && wid == 4 ? 0 : 0); x++) xw_tpx(sx + x, top - 1 - i, x == 0 ? c : (uint8_t)(c - 4));
    }
    xw_tpx(wx, top - 1, R_FLAME + 15); if (xw_big()) xw_tpx(wx, top - 2, C_WHITE);
}
static void xw_bow(float X, float Y, int ramp) {                        /* a xw_bow: two loops, two tails */
    int x = xw_bX(X), y = xw_bY(Y);
    if (!xw_big()) { xw_tpx(x - 1, y, xw_shd(ramp, 0.7f)); xw_tpx(x, y, xw_shd(ramp, 0.5f)); xw_tpx(x + 1, y, xw_shd(ramp, 0.7f)); xw_tpx(x - 1, y + 1, xw_shd(ramp, 0.45f)); xw_tpx(x + 1, y + 1, xw_shd(ramp, 0.45f)); return; }
    static const char *B[7] = { "##.....##", "###...###", "####o####", "###ooo###", "##.#o#.##", "...#.#...", "..#...#.." };
    for (int yy = 0; yy < 7; yy++) for (int xx = 0; xx < 9; xx++) { char c = B[yy][xx]; if (c == '.') continue; xw_tpx(x - 4 + xx, y - 2 + yy, xw_shd(ramp, c == 'o' ? 0.42f : 0.78f - (xx > 4) * 0.2f - yy * 0.03f)); }
}
static void xw_ribbon_up(float X0, float Y0, int ramp, int chain) {      /* from the xw_ring's top to the nail above it */
    int x = xw_bX(X0), y0 = xw_bY(Y0), ny = xw_bY(12);
    for (int y = ny + 1; y <= y0; y++) {
        if (chain) xw_tpx(x, y, xw_shd(R_IRON, (y & 1) ? 0.65f : 0.3f));
        else { xw_tpx(x - 1 + (y < (ny + y0) / 2), y, xw_shd(ramp, 0.72f)); if (xw_big()) xw_tpx(x + (y < (ny + y0) / 2), y, xw_shd(ramp, 0.45f)); }
    }
    xw_tpx(x, ny, xw_shd(R_IRON, 0.75f)); if (xw_big()) { xw_tpx(x + 1, ny, xw_shd(R_IRON, 0.4f)); xw_tpx(x, ny - 1, xw_shd(R_IRON, 0.55f)); }   /* the nail */
}
static void xw_skull5(int x, int y) {
    static const char *S[5] = { ".###.", "#####", "#o#o#", "##.##", ".#.#." };
    for (int yy = 0; yy < 5; yy++) for (int xx = 0; xx < 5; xx++) { char c = S[yy][xx]; if (c == '.') continue; xw_tpx(x - 2 + xx, y + yy, c == 'o' ? (uint8_t)(R_BONE + 1) : xw_shd(R_BONE, 0.85f - yy * 0.06f - (xx > 2) * 0.1f)); }
}

/* the four, each st 0..3 and frame 0..2 */
static void xw_wreath(int kind, int st, int frame) {
    float X, Y;
    switch (kind) {
    case 0:                                                           /* A, holly: berries, a red xw_bow, a tallow xw_candle */
        xw_ribbon_up(32, 30 - xw_RO + 1.5f, R_BLOOD, 0);
        xw_ring(11, 1.0f, 0);
        xw_outline(R_MOSS);
        for (int i = 0; i < 7; i++) {
            xw_at(-1.9f + i * 0.85f, (xw_RO + xw_RI) * 0.5f + ((i & 1) ? 2.5f : -1.0f), &X, &Y);
            int x = xw_bX(X), y = xw_bY(Y);
            if (xw_big()) { xw_tpx(x - 2, y + 1, xw_shd(R_MOSS, 0.12f)); xw_tpx(x - 1, y + 1, xw_shd(R_MOSS, 0.2f)); xw_tpx(x + 2, y, xw_shd(R_MOSS, 0.12f)); xw_tpx(x + 1, y + 1, xw_shd(R_MOSS, 0.18f)); }
            xw_tpx(x, y, xw_shd(R_BLOOD, 0.9f)); if (xw_big()) { xw_tpx(x + 1, y, xw_shd(R_BLOOD, 0.62f)); xw_tpx(x, y - 1, xw_shd(R_BLOOD, 0.7f)); }
        }
        xw_bow(32, 30 + xw_RO - 1, R_BLOOD);
        xw_candle(frame, st, R_BONE + 15, 0);
        break;
    case 1:                                                           /* B, bone and yew: finger bones, a little skull, mourning violet */
        xw_ribbon_up(32, 30 - xw_RO + 1.5f, R_PURPLE, 0);
        xw_ring_k(23, 0.66f, 0, 0.7f, 0.85f);                            /* yew: flat, dark, close */
        xw_outline(R_MOSS);
        for (int i = 0; i < 8; i++) {
            float a = i * 0.785f + 0.3f; xw_at(a, (xw_RO + xw_RI) * 0.5f + 0.5f, &X, &Y);
            if (i == 2) continue;                                     /* the skull's place, xw_at the foot */
            float tx = -sinf(a), ty = cosf(a); int n = xw_big() ? 4 : 1;
            for (int k = -n / 2; k <= n / 2; k++) xw_tpx(xw_bX(X + tx * k / xw_tsc * 0.9f), xw_bY(Y + ty * k / xw_tsc * 0.9f), xw_shd(R_BONE, 0.8f - (k > 0) * 0.15f));
        }
        if (xw_big()) xw_skull5(xw_bX(32), xw_bY(30 + xw_RO - 4)); else xw_tpx(xw_bX(32), xw_bY(30 + xw_RO - 2), xw_shd(R_BONE, 0.85f));
        xw_bow(32, 30 - xw_RO + 2, R_PURPLE);
        xw_candle(frame, st, R_BONE + 14, 1);
        break;
    case 2:                                                           /* C, iron and pine: a wrought hoop, cones, a chain, honey wax */
        xw_ribbon_up(32, 30 - xw_RO + 1.0f, R_IRON, 1);
        for (int py = 0; py < xw_th; py++) for (int px = 0; px < xw_tw; px++) {   /* the hoop under the sprigs */
            float dx = xw_dX(px) - 32, dy = xw_dY(py) - 30, d = sqrtf(dx * dx + dy * dy);
            if (fabsf(d - (xw_RO + xw_RI) * 0.5f) < (xw_big() ? 1.3f : 0.7f)) xw_tpx(px, py, xw_shd(R_IRON, 0.5f + 0.25f * (-dx - dy) / (d + 0.01f)));
        }
        xw_ring_k(37, 0.9f, 0, 2.0f, 0.9f);                              /* pine: long needles */
        for (int py = 0; py < xw_th; py++) for (int px = 0; px < xw_tw; px++) {   /* the hoop showing between them */
            float dx = xw_dX(px) - 32, dy = xw_dY(py) - 30, d = sqrtf(dx * dx + dy * dy);
            if (fabsf(d - (xw_RO + xw_RI) * 0.5f) < (xw_big() ? 1.0f : 0.6f) && xw_vn1(atan2f(dy, dx) * 5.0f, 41) > 0.55f) xw_tpx(px, py, xw_shd(R_IRON, 0.55f + 0.25f * (-dx - dy) / (d + 0.01f)));
        }
        xw_outline(R_MOSS);
        for (int i = 0; i < 5; i++) {                                 /* pine cones */
            xw_at(0.6f + i * 1.25f, (xw_RO + xw_RI) * 0.5f + 1.5f, &X, &Y);
            int x = xw_bX(X), y = xw_bY(Y);
            if (xw_big()) { static const char *C[5] = { ".#.", "###", "#o#", "###", ".#." };
                for (int yy = 0; yy < 5; yy++) for (int xx = 0; xx < 3; xx++) if (C[yy][xx] != '.') xw_tpx(x - 1 + xx, y - 2 + yy, xw_shd(R_WOOD, C[yy][xx] == 'o' ? 0.25f : 0.62f - yy * 0.06f - (xx == 2) * 0.12f)); }
            else xw_tpx(x, y, xw_shd(R_WOOD, 0.55f));
        }
        xw_candle(frame, st, R_WARM + 15, 0);
        break;
    default:                                                          /* D, frosted: rime, bone beads, a red xw_bow, a red xw_candle weeping */
        xw_ribbon_up(32, 30 - xw_RO + 1.5f, R_BLOOD, 0);
        xw_ring(53, 0.8f, 0.55f);
        xw_outline(R_MOSS);
        for (int i = 0; i < (xw_big() ? 26 : 8); i++) {                  /* bone beads, wound round */
            float a = i * (6.2832f / (xw_big() ? 26 : 8)), r = (xw_RO + xw_RI) * 0.5f + 2.2f * sinf(a * 3.0f);
            xw_at(a, r, &X, &Y); xw_tpx(xw_bX(X), xw_bY(Y), xw_shd(R_BONE, 0.85f));
        }
        xw_bow(32, 30 - xw_RO + 2, R_BLOOD);
        xw_candle(frame, st, R_BLOOD + 13, 1);
        break;
    }
}
void crawl_xmas_wreath(uint8_t *buf, int w, int h, float s, float cx, float cy, int kind, int st, int frame) {
    xw_tb = buf; xw_tw = w; xw_th = h; xw_tsc = s; xw_tcx = cx; xw_tcy = cy; memset(buf, C_CLEAR, (size_t)w * h);
    xw_wreath(kind, st, frame);
}

/* the wreaths as the crypt's wall overlays (T_WREATH, T_WREATH_UL), column-major, the wall showing round them; and the bare stone
 * a plain torch wall's wreath hangs on (T_XSTONE: crawl_art_level makes it, as it makes the torch's) */
static void crawl_art_xmas(void) {
    static uint8_t b[TS * TS];
    for (int k = 0; k < 4; k++)
        for (int i = 0; i < 7; i++) {
            int lit = i < 3, t = lit ? T_WREATH + k * 3 + i : T_WREATH_UL + k * 4 + (i - 3);
            crawl_xmas_wreath(b, TS, TS, 1.0f, 32.0f, 30.0f, k, lit ? 0 : i - 3, lit ? i : 0);
            for (int x = 0; x < TS; x++) for (int y = 0; y < TS; y++) crawl_tex[t][x * TS + y] = b[y * TS + x];
        }
}


/* ---- the presents that stand for the gold (the owner's approved sheet, media/sheets/christmas/presents_draft2.png; tools/presentmock.c
 * draws it from here): a pile for each rank, the coins' second frame lifting its bow; seen from a little above, the papers from the crypt's
 * palette, every pile with some gold for the twinkle ---- */
static uint32_t xp_hs(int x, int y, uint32_t s) { uint32_t h = (uint32_t)x * 374761393u + (uint32_t)y * 668265263u + s * 2246822519u; h = (h ^ (h >> 13)) * 1274126177u; return h ^ (h >> 16); }
static uint8_t xp_shd(int ramp, float v) {
    if (ramp == R_GOLD) { int i = (int)(v * (NGOLD - 1) + 0.5f); return (uint8_t)(R_GOLD + (i < 0 ? 0 : i > NGOLD - 1 ? NGOLD - 1 : i)); }
    int i = (int)(v * 15.0f + 0.5f); return (uint8_t)(ramp + (i < 0 ? 0 : i > 15 ? 15 : i));
}

/* ---- a sprite's canvas, 64 by 64 row-major, the floor at its foot ---- */
static uint8_t xp_sp[TS * TS];
static void xp_px(int x, int y, uint8_t c) { if ((unsigned)x < TS && (unsigned)y < TS) xp_sp[y * TS + x] = c; }

static uint8_t xp_sp_get(int x, int y) { return (unsigned)x < TS && (unsigned)y < TS ? xp_sp[y * TS + x] : C_CLEAR; }

/* the second try, more of the crypt: papers (damask's quatrefoils, bats, a xp_cobweb, little skulls, mourning black), ties (ribbon,
 * an iron chain with a gold padlock, black lace), what sits on top (a bow, a wax seal with a skull, a dark rose, a bone skull
 * charm), and shapes (a xp_box, a coffin stood on its foot, a reliquary casket under a pointed roof with a gold finial) */
enum { xp_PT_PLAIN, xp_PT_STRIPE, xp_PT_DOTS, xp_PT_SKULLS, xp_PT_CHECK, xp_PT_QUATRE, xp_PT_BATS, xp_PT_WEB };
enum { xp_RB_RIBBON, xp_RB_CHAIN, xp_RB_LACE };
enum { xp_TP_BOW, xp_TP_SEAL, xp_TP_ROSE, xp_TP_CHARM, xp_TP_NONE };
enum { xp_SH_BOX, xp_SH_COFFIN, xp_SH_CASKET };
typedef struct { int x, yb, w, h, d, paper, ribbon, pat, rib, top, shape; } xp_Box;   /* x left, yb its foot; w, h its front; d its depth */
#define xp_SKEW 0.55f                                                    /* depth runs up and to the right */

static int xp_glyph(const char *const *g, int gw, int gh, int fx, int fy, int cw, int ch, int stagger) {   /* a print repeated on a grid */
    int row = fy / ch, gx = (fx + (stagger && (row & 1) ? cw / 2 : 0)) % cw, gy = fy % ch;
    return gx < gw && gy < gh && g[gy][gx] == '#';
}
static float xp_paper_v(const xp_Box *b, int fx, int fy, float base) {      /* the paper's pattern, on a face's own grid */
    if (b->paper == R_GOLD) base += 0.2f;                             /* gold leaf: its middle is brown, so lifted */
    static const char *Q[5] = { "..#..", ".#.#.", "#.#.#", ".#.#.", "..#.." };   /* a quatrefoil's lozenge */
    static const char *BAT[3] = { "#.#.#", "#####", ".#.#." };
    switch (b->pat) {
    case xp_PT_STRIPE: return base + (((fx + fy) / 2) % 3 == 0 ? 0.16f : 0);
    case xp_PT_DOTS: return base + ((fx % 4 == 1 && fy % 4 == 1) || (fx % 4 == 3 && fy % 4 == 3) ? 0.2f : 0);
    case xp_PT_CHECK: return base + (((fx / 2) + (fy / 2)) & 1 ? 0.1f : -0.04f);
    case xp_PT_QUATRE: return base + (xp_glyph(Q, 5, 5, fx, fy, 6, 6, 1) ? 0.18f : 0);
    case xp_PT_BATS: return base + (xp_glyph(BAT, 5, 3, fx, fy, 8, 6, 1) ? -0.3f : 0);
    case xp_PT_WEB: {                                                    /* a web from the top left corner: spokes and rings */
        float r = sqrtf((float)(fx * fx + fy * fy)), a = atan2f((float)fy, (float)fx);
        int spoke = fabsf(fmodf(a + 0.001f, 0.39f)) < 0.07f, ringl = fabsf(fmodf(r, 4.0f) - 2.0f) < 0.45f;
        return base + (spoke || ringl ? 0.2f : 0);
    }
    default: return base;
    }
}
static int xp_skull_print(const xp_Box *b, int fx, int fy) {                /* the ivory paper's little skulls */
    static const char *K[3] = { "###", "#.#", ".#." };
    return b->pat == xp_PT_SKULLS && xp_glyph(K, 3, 3, fx, fy, 6, 6, 1);
}
static uint8_t xp_paper_px(const xp_Box *b, int fx, int fy, float base, float ink) {
    if (xp_skull_print(b, fx, fy)) return xp_shd(R_IRON, ink);
    return xp_shd(b->paper, xp_paper_v(b, fx, fy, base));
}
static uint8_t xp_tie_px(const xp_Box *b, int along, float v) {             /* the tie's colour, along its length */
    if (b->rib == xp_RB_CHAIN) return xp_shd(R_IRON, (along & 1) ? v + 0.05f : v - 0.35f);
    if (b->rib == xp_RB_LACE) return (along % 3 == 1) ? xp_shd(R_IRON, 0.05f) : xp_shd(R_IRON, v * 0.45f);
    return xp_shd(b->ribbon, v);
}
static float xp_coffin_hw(const xp_Box *b, int y) {                         /* a coffin's half width, row by row: shoulders a third down */
    float ys = b->h * 0.3f, hw = b->w * 0.5f;
    return y < ys ? hw * (0.68f + 0.32f * y / ys) : hw * (1.0f - 0.32f * (y - ys) / (b->h - ys));
}
static void xp_box(const xp_Box *b, int frame) {
    int rx = b->w / 2 - (b->w >= 8 ? 1 : 0), rw = b->w >= 10 ? 2 : 1;   /* the tie's band, down the middle */
    int ry = b->shape == xp_SH_COFFIN ? (int)(b->h * 0.3f) : b->h / 2, rh = b->h >= 10 ? 2 : 1;
    float rz = b->d * 0.5f;
    float cxm = b->x + b->w * 0.5f;
    int roof = b->shape == xp_SH_CASKET ? (b->w * 3 / 10 > 3 ? b->w * 3 / 10 : 3) : 0;   /* a low roof of dark lead */
    if (b->shape == xp_SH_BOX) for (float z = b->d; z >= 0; z -= 0.25f)  /* the top, back to front */
        for (int x = 0; x < b->w; x++) {
            int sx = b->x + x + (int)floorf(z * xp_SKEW + 0.5f), sy = b->yb - b->h - (int)floorf(z * xp_SKEW + 0.5f);
            int rib = (x >= rx && x < rx + rw) || fabsf(z - rz) < rw * 0.5f;
            uint8_t c = rib ? xp_tie_px(b, (int)(z * 2) + x, 0.86f) : xp_paper_px(b, x, (int)z, 0.74f, 0.3f);
            if (z > b->d - 0.3f || x == 0) c = rib ? xp_tie_px(b, x, 0.7f) : xp_shd(b->paper, 0.6f + (b->paper == R_GOLD) * 0.2f);
            xp_px(sx, sy, c);
        }
    if (b->shape == xp_SH_CASKET) for (float z = b->d; z >= 0; z -= 0.25f) {   /* the roof: a pointed gable run back */
        int ox = (int)floorf(z * xp_SKEW + 0.5f);
        for (int r = 0; r < roof; r++) {
            float hw = (b->w * 0.5f) * (1.0f - (float)r / roof);
            for (int x = (int)floorf(cxm - hw); x < (int)ceilf(cxm + hw); x++) {
                int edge = x == (int)floorf(cxm - hw) || x == (int)ceilf(cxm + hw) - 1;
                float v = z < 0.3f ? 0.42f : (x > cxm ? 0.28f : 0.55f);
                xp_px(x + ox, b->yb - b->h - r - ox, edge && z < 0.3f ? xp_shd(R_GOLD, 0.7f) : xp_shd(R_IRON, v + ((x + r) % 3 == 0 ? 0.06f : 0)));
            }
        }
    }
    for (float z = 0; z <= b->d; z += 0.25f)                          /* the right side */
        for (int y = 0; y < b->h; y++) {
            float hw = b->shape == xp_SH_COFFIN ? xp_coffin_hw(b, y) : b->w * 0.5f;
            int sx = (int)floorf(cxm + hw - 0.01f) + (int)floorf(z * xp_SKEW + 0.5f), sy = b->yb - b->h + 1 + y - (int)floorf(z * xp_SKEW + 0.5f);
            int rib = y >= ry && y < ry + rh;
            xp_px(sx, sy, rib ? xp_tie_px(b, (int)(z * 2), 0.5f) : xp_paper_px(b, (int)z, y, 0.36f + (b->paper == R_GOLD) * 0.1f, 0.18f));
            if (b->shape == xp_SH_COFFIN && y == 0) xp_px(sx - 1, sy - 1, xp_shd(b->paper, 0.66f));   /* the head's edge */
        }
    for (int y = 0; y < b->h; y++) {                                  /* the front */
        float hw = b->shape == xp_SH_COFFIN ? xp_coffin_hw(b, y) : b->w * 0.5f;
        for (int x = (int)floorf(cxm - hw + 0.5f); x < (int)floorf(cxm + hw + 0.5f); x++) {
            int fx = x - b->x, rib = (fx >= rx && fx < rx + rw) || (y >= ry && y < ry + rh);
            float v = 0.56f - 0.10f * y / (b->h + 0.01f) + (x == (int)floorf(cxm - hw + 0.5f) ? 0.08f : 0) + ((xp_hs(fx, y, b->paper) & 15) == 0 ? 0.04f : 0);
            uint8_t c = rib ? xp_tie_px(b, fx + y, fx == rx || y == ry ? 0.74f : 0.6f) : xp_paper_px(b, fx, y, v, 0.24f);
            if (y == b->h - 1) c = rib ? xp_tie_px(b, fx, 0.42f) : xp_shd(b->paper, 0.34f + (b->paper == R_GOLD) * 0.15f);
            xp_px(x, b->yb - b->h + 1 + y, c);
        }
    }
    int big = b->w >= 10, lift = frame ? 1 : 0;
    int fxk = b->x + rx, fyk = b->yb - b->h + 1 + ry;                  /* where the tie crosses on the front */
    if (b->rib == xp_RB_CHAIN) {                                         /* a gold padlock where the chain crosses */
        static const char *L[4] = { ".#.", "#.#", "###", "#o#" };
        for (int y = 0; y < 4; y++) for (int x = 0; x < 3; x++) if (L[y][x] != '.') xp_px(fxk - 1 + x + (rw > 1), fyk - 2 + y, L[y][x] == 'o' ? xp_shd(R_GOLD, 0.2f) : xp_shd(R_GOLD, y < 2 ? 0.75f : 1.0f - x * 0.15f));
    }
    if (b->shape == xp_SH_CASKET) {                                      /* the finial: a little gold cross at the peak */
        int fx = (int)floorf(cxm) - (b->w & 1 ? 0 : 1) + 1, fy = b->yb - b->h - roof;
        xp_px(fx, fy, xp_shd(R_GOLD, 1.0f)); xp_px(fx, fy - 1, xp_shd(R_GOLD, 0.85f)); xp_px(fx - 1, fy - 1, xp_shd(R_GOLD, 0.7f)); xp_px(fx + 1, fy - 1, xp_shd(R_GOLD, 0.7f)); xp_px(fx, fy - 2, xp_shd(R_GOLD, 0.85f));
        return;
    }
    int kx = b->x + rx + (b->shape == xp_SH_BOX ? (int)floorf(rz * xp_SKEW + 0.5f) : 0) + (rw > 1);
    int ky = b->shape == xp_SH_BOX ? b->yb - b->h - (int)floorf(rz * xp_SKEW + 0.5f) : b->yb - b->h;
    switch (b->top) {
    case xp_TP_SEAL: {                                                   /* a disc of red wax on the front's crossing, a skull pressed in it */
        static const char *S[5] = { ".###.", "#ooo#", "#o.o#", "##o##", ".###." };
        for (int y = 0; y < 5; y++) for (int x = 0; x < 5; x++) { char ch = S[y][x]; if (ch == '.') continue;
            xp_px(fxk - 2 + x + (rw > 1), fyk - 2 + y, ch == 'o' ? xp_shd(R_BLOOD, 0.95f) : xp_shd(R_BLOOD, 0.62f - (x + y) * 0.03f)); }
        xp_px(fxk + (rw > 1), fyk - 4, (uint8_t)(R_GOLD + NGOLD - 1));       /* a gold thread under it, for the twinkle */
        break;
    }
    case xp_TP_ROSE: {                                                   /* a dark rose on its leaf */
        static const char *R[4] = { ".##.", "#oo#", "#o##", ".##." };
        for (int y = 0; y < 4; y++) for (int x = 0; x < 4; x++) { char ch = R[y][x]; if (ch == '.') continue;
            xp_px(kx - 2 + x, ky - 3 + y - lift, ch == 'o' ? xp_shd(R_BLOOD, 0.42f) : xp_shd(R_BLOOD, 0.75f - y * 0.08f)); }
        xp_px(kx - 3, ky, xp_shd(R_MOSS, 0.4f)); xp_px(kx + 2, ky, xp_shd(R_MOSS, 0.3f)); xp_px(kx - 3, ky - 1, xp_shd(R_MOSS, 0.55f));
        xp_px(kx, ky + 1, (uint8_t)(R_GOLD + NGOLD - 1));
        break;
    }
    case xp_TP_NONE: break;
    default: {                                                        /* a bow; its knot gold, or a little bone skull hung on it */
        if (big) {
            static const char *B[5] = { ".##...##.", "#..#.#..#", "#...o...#", ".###.###.", "...#.#..." };
            for (int y = 0; y < 5; y++) for (int x = 0; x < 9; x++) {
                char ch = B[y][x]; if (ch == '.') continue;
                uint8_t c = ch == 'o' ? (uint8_t)(R_GOLD + NGOLD - 1) : b->rib == xp_RB_LACE ? (((x + y) & 1) ? xp_shd(R_IRON, 0.08f) : xp_shd(R_IRON, 0.32f)) : xp_shd(b->ribbon, 0.92f - y * 0.08f - (x > 4) * 0.12f);
                xp_px(kx - 4 + x, ky - 3 + y - (y < 3 ? lift : 0), c);
            }
        } else {
            uint8_t c1 = b->rib == xp_RB_LACE ? xp_shd(R_IRON, 0.32f) : xp_shd(b->ribbon, 0.9f), c2 = b->rib == xp_RB_LACE ? xp_shd(R_IRON, 0.12f) : xp_shd(b->ribbon, 0.7f);
            xp_px(kx - 1, ky - 1 - lift, c1); xp_px(kx + 1, ky - 1 - lift, c2); xp_px(kx, ky - 1, (uint8_t)(R_GOLD + NGOLD - 1));
            xp_px(kx - 2, ky - lift, c2); xp_px(kx + 2, ky - lift, c2);
        }
        if (b->top == xp_TP_CHARM) {                                     /* a bone skull charm, hung from the knot over the front */
            static const char *K[4] = { "###", "#o#", "###", ".#." };
            int cx = kx, cy = b->shape == xp_SH_BOX ? b->yb - b->h + 2 : ky + 2;
            for (int y = 0; y < 4; y++) for (int x = 0; x < 3; x++) { char ch = K[y][x]; if (ch == '.') continue;
                xp_px(cx - 1 + x, cy + y, ch == 'o' ? (uint8_t)(R_BONE + 2) : xp_shd(R_BONE, 0.9f - y * 0.1f - (x == 2) * 0.12f)); }
            if (K[1][1] == 'o') { xp_px(cx - 1, cy + 1, (uint8_t)(R_BONE + 2)); xp_px(cx + 1, cy + 1, (uint8_t)(R_BONE + 2)); xp_px(cx, cy + 1, xp_shd(R_BONE, 0.8f)); }
        }
    }
    }
}
static void xp_rim(void) {                                               /* a dark xp_rim round the xp_pile, as the crypt's sprites have */
    uint8_t cp[TS * TS]; memcpy(cp, xp_sp, sizeof cp);
    for (int y = 0; y < TS; y++) for (int x = 0; x < TS; x++) {
        if (cp[y * TS + x] != C_CLEAR) continue;
        for (int k = 0; k < 4; k++) { int xx = x + (k == 0) - (k == 1), yy = y + (k == 2) - (k == 3);
            if ((unsigned)xx < TS && (unsigned)yy < TS && cp[yy * TS + xx] != C_CLEAR) { xp_sp[y * TS + x] = R_IRON + 1; break; } }
    }
}
static void xp_cobweb(int x0, int y0, int x1, int y1) {                  /* threads strung across a corner of the heap */
    for (int k = 0; k < 3; k++) {
        float sag = 1.5f + k * 1.5f;
        int n = abs(x1 - x0) + abs(y1 - y0);
        for (int i = 0; i <= n; i++) {
            float t = i / (float)n; int x = (int)lroundf(x0 + (x1 - x0) * t), y = (int)lroundf(y0 + (y1 - y0) * t + sag * 4 * t * (1 - t) - k * 2);
            if (xp_sp_get(x, y) == C_CLEAR && (xp_hs(x, y, 5 + k) & 3)) xp_px(x, y, xp_shd(R_STONE, 0.7f));
        }
    }
    for (int i = 0; i < 6; i++) { int x = x0 + (x1 - x0) * i / 8, y = y0 + (y1 - y0) * i / 8; if (xp_sp_get(x, y - i / 2) == C_CLEAR) xp_px(x, y - i / 2, xp_shd(R_STONE, 0.6f)); }
}

/* papers and ties: red in gold, green in red, mourning black in bone, ivory with skulls in violet, violet in bone, gold in red */
#define xp_RED_GOLD     R_BLOOD, R_GOLD
#define xp_GREEN_RED    R_MOSS, R_BLOOD
#define xp_BLACK_BONE   R_IRON, R_BONE
#define xp_IVORY_VIOLET R_BONE, R_PURPLE
#define xp_VIOLET_BONE  R_PURPLE, R_BONE
#define xp_GOLD_RED     R_GOLD, R_BLOOD
/*                    x  yb  w   h  d  paper, tie colour    print      tie        on top     shape */
static const xp_Box xp_P1[] = { { 26, 63, 11, 9, 6, xp_RED_GOLD,     xp_PT_QUATRE, xp_RB_RIBBON, xp_TP_CHARM,  xp_SH_BOX } };
static const xp_Box xp_P2[] = { { 18, 63, 12, 10, 6, xp_GREEN_RED,   xp_PT_BATS,   xp_RB_RIBBON, xp_TP_BOW,    xp_SH_BOX },
                          { 33, 63, 10, 16, 4, xp_BLACK_BONE,  xp_PT_PLAIN,  xp_RB_RIBBON, xp_TP_BOW,    xp_SH_COFFIN } };
static const xp_Box xp_P3[] = { { 31, 57, 10, 8, 5, xp_VIOLET_BONE, xp_PT_WEB,    xp_RB_LACE,   xp_TP_BOW,    xp_SH_BOX },
                          { 14, 63, 15, 11, 7, xp_RED_GOLD,    xp_PT_QUATRE, xp_RB_CHAIN,  xp_TP_NONE,   xp_SH_BOX },
                          { 34, 63, 13, 9, 6, xp_IVORY_VIOLET, xp_PT_SKULLS, xp_RB_RIBBON, xp_TP_ROSE,   xp_SH_BOX } };
static const xp_Box xp_P4[] = { { 24, 52, 11, 8, 5, xp_GOLD_RED,    xp_PT_PLAIN,  xp_RB_RIBBON, xp_TP_NONE,   xp_SH_CASKET },
                          { 10, 63, 11, 18, 4, xp_BLACK_BONE,  xp_PT_PLAIN,  xp_RB_RIBBON, xp_TP_SEAL,   xp_SH_COFFIN },
                          { 23, 63, 17, 11, 8, xp_GREEN_RED,   xp_PT_BATS,   xp_RB_RIBBON, xp_TP_BOW,    xp_SH_BOX },
                          { 42, 63, 10, 8, 5, xp_RED_GOLD,     xp_PT_DOTS,   xp_RB_LACE,   xp_TP_BOW,    xp_SH_BOX } };
static const xp_Box xp_P5[] = { { 26, 40, 13, 8, 6, xp_GOLD_RED,    xp_PT_PLAIN,  xp_RB_RIBBON, xp_TP_NONE,   xp_SH_CASKET },
                          { 12, 52, 13, 10, 6, xp_IVORY_VIOLET, xp_PT_SKULLS, xp_RB_RIBBON, xp_TP_CHARM, xp_SH_BOX },
                          { 35, 52, 13, 11, 6, xp_VIOLET_BONE, xp_PT_WEB,    xp_RB_LACE,   xp_TP_BOW,    xp_SH_BOX },
                          { 5, 63, 10, 19, 4, xp_BLACK_BONE,   xp_PT_PLAIN,  xp_RB_RIBBON, xp_TP_SEAL,   xp_SH_COFFIN },
                          { 17, 63, 22, 14, 9, xp_RED_GOLD,    xp_PT_QUATRE, xp_RB_CHAIN,  xp_TP_NONE,   xp_SH_BOX },
                          { 41, 63, 12, 9, 5, xp_GREEN_RED,    xp_PT_BATS,   xp_RB_RIBBON, xp_TP_ROSE,   xp_SH_BOX } };
static const struct { const xp_Box *b; int n; const char *name; int was; } xp_PILE[5] = {   /* name, was: for the sheet */
    { xp_P1, 1, "COINS (10)", SP_COINS_A }, { xp_P2, 2, "CHALICE (25)", SP_CHALICE }, { xp_P3, 3, "GEMS (50)", SP_GEMS },
    { xp_P4, 4, "CROWN (100)", SP_CROWN }, { xp_P5, 6, "CHEST (250)", SP_CHEST } };
void crawl_xmas_pile(uint8_t *out, int k, int frame) {   /* a pile into a 64-by-64 row-major canvas */
    memset(xp_sp, C_CLEAR, sizeof xp_sp);
    for (int i = 0; i < xp_PILE[k].n; i++) xp_box(&xp_PILE[k].b[i], frame);
    xp_rim();
    if (k == 4) xp_cobweb(51, 37, 61, 55);                                /* after the rim, so its threads stay fine */
    memcpy(out, xp_sp, sizeof xp_sp);
}

/* the piles as sprites (SP_PRESENT0 the coins' .. SP_PRESENT4 the chest's, SP_PRESENT0B the coins' second frame), column-major */
static void crawl_art_presents(void) {
    static uint8_t b[TS * TS];
    for (int k = 0; k < 6; k++) {
        int id = k < 5 ? SP_PRESENT0 + k : SP_PRESENT0B;
        crawl_xmas_pile(b, k < 5 ? k : 0, k == 5);
        for (int x = 0; x < TS; x++) for (int y = 0; y < TS; y++) crawl_spr[id][x * TS + y] = b[y * TS + x];
    }
}


/* ---- the Santa hat (the owner's approved sheet, media/sheets/christmas/hats_draft4.png; tools/hatmock.c draws it from here): a
 * cuff of fur round the head, no brim, the red bag slumping over to one side, its tail hanging by the head with the pompom; the
 * tail bounces; falling, the bag drawn taut up after the pompom. Pinned on a head from where its eyes are recorded ---- */
static uint32_t xh_hs(int x, int y, uint32_t s) { uint32_t h = (uint32_t)x * 374761393u + (uint32_t)y * 668265263u + s * 2246822519u; h = (h ^ (h >> 13)) * 1274126177u; return h ^ (h >> 16); }
static uint8_t xh_shd(int ramp, float v) { int i = (int)(v * 15.0f + 0.5f); return (uint8_t)(ramp + (i < 0 ? 0 : i > 15 ? 15 : i)); }
static uint8_t xh_fur(float v) {                                          /* white xh_fur: a cool white, so it never reads as bone */
    return v > 0.84f ? (uint8_t)(R_GHOST + 15) : v > 0.72f ? (uint8_t)(R_GHOST + 14) : v > 0.60f ? (uint8_t)(R_STONE + 15) : (uint8_t)(R_STONE + 12);
}
static float xh_g_bounce, xh_g_lift;                                       /* xh_g_lift: 1 while it falls, the tail blown up by the air */                                                  /* the tail's swing: -1 to 1, from the frame */
static void xh_hat(uint8_t *b, int W, int H, float cx, float by, float w, float h, int flop, const EyeAt *keep) {
    uint8_t *hb = malloc((size_t)W * H); memset(hb, C_CLEAR, (size_t)W * H);
    float bt = w < 4 ? 2.0f : w < 7 ? 3.0f : 5.0f;                       /* the cuff's depth */
    float sag = w < 4 ? 0.6f : w * 0.16f;                                /* its edges fall away round the head */
    float top = by - bt + 1;                                             /* the cuff's top edge at the middle */
    /* the bag: discs along a bent line, puffed where it leaves the cuff, thinning to a tail that hangs */
    float x0 = cx, y0 = top + 0.5f, x1 = cx - flop * w * 0.35f, y1 = top - h * 1.35f;
    float x2 = cx + flop * (w + 2.5f + 1.2f * xh_g_bounce * flop + 1.5f * xh_g_lift), y2 = by + 0.5f + 0.8f * fabsf(xh_g_bounce);
    float xm = cx + flop * w * 0.9f, ym = top - h * 0.55f;               /* where it folds over */
    if (xh_g_lift > 0) {                                                   /* falling: the pompom pulled high, the bag drawn taut after it */
        float tx = cx + flop * (w * 0.7f + 1.2f * xh_g_bounce * flop), ty = top - h * 2.3f;
        x2 += (tx - x2) * xh_g_lift; y2 += (ty - y2) * xh_g_lift;
        xm += (x0 + (x2 - x0) * 0.55f - xm) * xh_g_lift; ym += (y0 + (y2 - y0) * 0.55f - ym) * xh_g_lift;
        x1 += (x0 + (xm - x0) * 0.5f - x1) * xh_g_lift; y1 += (y0 + (ym - y0) * 0.5f - y1) * xh_g_lift;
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
            float v = 0.58f - 0.30f * (dx * -flop + dy * 0.6f) / (r + 0.01f) - 0.18f * (t > 0.55f) + ((xh_hs(x, y, 3) & 7) == 0) * 0.05f;
            hb[y * W + x] = xh_shd(R_BLOOD, v);
        }
    }
    for (int i = 0; i < 40; i++) {                                       /* a fold in the velvet, where it bends over */
        float s = i / 40.0f, u = 1 - s, ax = u * u * (cx + flop * w * 0.2f) + 2 * u * s * (cx - flop * w * 0.05f) + s * s * xm;
        float ay = u * u * (top - 1) + 2 * u * s * (top - h * 0.9f) + s * s * (ym + 1);
        int x = (int)ax, y = (int)ay;
        if (x >= 0 && y >= 0 && x < W && y < H && hb[y * W + x] != C_CLEAR && w >= 4) hb[y * W + x] = xh_shd(R_BLOOD, 0.22f);
    }
    float pr = w < 4 ? 1.0f : w * 0.36f + 0.5f;                          /* the pompom, fluffy */
    for (int y = (int)floorf(y2 - pr - 1); y <= (int)ceilf(y2 + pr + 1); y++) for (int x = (int)floorf(x2 - pr - 1); x <= (int)ceilf(x2 + pr + 1); x++) {
        float dx = x + 0.5f - x2, dy = y + 0.5f - y2, d = sqrtf(dx * dx + dy * dy), fz = pr + (w >= 4 ? ((xh_hs(x, y, 11) & 3) == 0) * 0.9f - 0.3f : 0);
        if (d <= fz && x >= 0 && y >= 0 && x < W && y < H) hb[y * W + x] = xh_fur(0.95f - 0.28f * (dx * flop + dy) / (pr + 0.01f) - ((xh_hs(x, y, 9) & 3) == 0) * 0.1f);
    }
    float cw = w + (w < 4 ? 0.5f : 1.0f);                                /* the cuff: as wide as the head, its edges curved and frayed */
    for (int x = (int)floorf(cx - cw); x <= (int)ceilf(cx + cw); x++) {
        float u = (x + 0.5f - cx) / cw; if (fabsf(u) > 1) continue;
        float drop = sag * u * u * 1.6f;
        float yt = top + drop - (w >= 4 && (xh_hs(x, 1, 21) & 3) == 0 ? 1 : 0), yb = by + drop + (w >= 4 && (xh_hs(x, 2, 22) & 3) == 0 ? 1 : 0);
        if (fabsf(u) > 0.82f) { yt += 1; if (w >= 4) yb -= (fabsf(u) > 0.93f); }   /* its ends rounded */
        for (int y = (int)floorf(yt); y <= (int)floorf(yb); y++) {
            if (x < 0 || y < 0 || x >= W || y >= H) continue;
            float v = 0.86f - 0.20f * (y - yt) / (yb - yt + 0.01f) - 0.14f * (u * flop > 0.4f) + ((xh_hs(x, y, 5) % 5) == 0) * 0.08f - ((xh_hs(x + y, y, 6) % 7) == 0) * 0.1f;
            hb[y * W + x] = xh_fur(v);
        }
        if (w >= 4 && (xh_hs(x, 3, 23) & 3) == 0 && (int)floorf(yt) - 1 >= 0) hb[((int)floorf(yt) - 1) * W + x] = xh_fur(0.75f);   /* tufts into the red */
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
void crawl_xmas_hat(uint8_t *b, int W, int H, float cx, float by, float w, float h, int flop, float bounce, float lift, const EyeAt *keep) {
    xh_g_bounce = bounce; xh_g_lift = lift;
    xh_hat(b, W, H, cx, by, w, h, flop, keep);
    xh_g_bounce = xh_g_lift = 0;
}


/* ---- the Christmas trees (the owner's approved sheet, media/sheets/christmas/trees_draft3.png; tools/treemock.c draws it from here):
 * four drawn, the first pair the sheets before it; the game's are the third and fourth, the Ossuary Fir and the Mourning Yew, as
 * crawl sprites (SP_XTREE) and as the side passages' 32 by 40 (side_tree). Candlelit, two frames of flicker ---- */
/* ---- a tree's canvas: row-major, C_CLEAR clear; drawn in the design's 64-pixel space and mapped to the buffer ---- */
static uint8_t *xt_tb;
static int xt_tw, xt_th;
static float xt_tsc;                                              /* buffer pixels per design pixel */
static int8_t xt_tier_of[TS * TS];                                /* which bough each pixel is, for the frost */
static void xt_tpx(int x, int y, uint8_t c) { if ((unsigned)x < (unsigned)xt_tw && (unsigned)y < (unsigned)xt_th) xt_tb[y * xt_tw + x] = c; }
static uint8_t xt_tget(int x, int y) { return (unsigned)x < (unsigned)xt_tw && (unsigned)y < (unsigned)xt_th ? xt_tb[y * xt_tw + x] : C_CLEAR; }
static float xt_dX(int px) { return 32.0f + (px + 0.5f - xt_tw * 0.5f) / xt_tsc; }   /* a buffer pixel's place in the design */
static float xt_dY(int py) { return 64.0f - (xt_th - py - 0.5f) / xt_tsc; }
static int xt_bX(float X) { return (int)floorf(xt_tw * 0.5f + (X - 32.0f) * xt_tsc); }   /* and back */
static int xt_bY(float Y) { return (int)floorf(xt_th - (64.0f - Y) * xt_tsc); }
static uint32_t xt_hs(int x, int y, uint32_t s) { uint32_t h = (uint32_t)x * 374761393u + (uint32_t)y * 668265263u + s * 2246822519u; h = (h ^ (h >> 13)) * 1274126177u; return h ^ (h >> 16); }
static float xt_hf(int x, int y, uint32_t s) { return (xt_hs(x, y, s) & 0xFFFF) / 65535.0f; }
static uint8_t xt_shd(int ramp, float v) {
    if (ramp == R_GOLD) { int i = (int)(v * (NGOLD - 1) + 0.5f); return (uint8_t)(R_GOLD + (i < 0 ? 0 : i > NGOLD - 1 ? NGOLD - 1 : i)); }
    int i = (int)(v * 15.0f + 0.5f); return (uint8_t)(ramp + (i < 0 ? 0 : i > 15 ? 15 : i));
}
static void xt_outline(uint8_t c) {                               /* a dark rim round what is drawn, as the crypt's sprites have */
    uint8_t *cp = malloc((size_t)xt_tw * xt_th); memcpy(cp, xt_tb, (size_t)xt_tw * xt_th);
    for (int y = 0; y < xt_th; y++) for (int x = 0; x < xt_tw; x++) {
        if (cp[y * xt_tw + x] != C_CLEAR) continue;
        int n = 0;
        for (int k = 0; k < 4; k++) { int xx = x + (k == 0) - (k == 1), yy = y + (k == 2) - (k == 3); if ((unsigned)xx < (unsigned)xt_tw && (unsigned)yy < (unsigned)xt_th && cp[yy * xt_tw + xx] != C_CLEAR && !IS_FULLBRIGHT(cp[yy * xt_tw + xx])) n++; }
        if (n) xt_tb[y * xt_tw + x] = c;
    }
    free(cp);
}

/* A bough: a drooping skirt of xt_needles from Y0 to Y1, its half-width growing from w0 to w1, its hem ragged. */
typedef struct { float y0, y1, w0, w1; } xt_Tier;
static float xt_g_jag, xt_g_dark = 1.0f;                            /* the second pair's boughs: hems cut in points, xt_needles darker */
static float xt_vn1(float x, uint32_t s) { int i = (int)floorf(x); float f = x - i; f = f * f * (3 - 2 * f); return xt_hf(i, 7, s) + (xt_hf(i + 1, 7, s) - xt_hf(i, 7, s)) * f; }
static float xt_vn2(float x, float y, uint32_t s) {
    int i = (int)floorf(x), j = (int)floorf(y); float fx = x - i, fy = y - j; fx = fx * fx * (3 - 2 * fx); fy = fy * fy * (3 - 2 * fy);
    float a = xt_hf(i, j, s), b = xt_hf(i + 1, j, s), c = xt_hf(i, j + 1, s), d = xt_hf(i + 1, j + 1, s);
    return a + (b - a) * fx + (c - a) * fy + (a - b - c + d) * fx * fy;
}
static float xt_leader(float Y, uint32_t seed) { return 32.0f + (xt_g_jag > 0 ? 0.8f * sinf(Y * 0.11f + seed * 0.3f) : 0); }   /* the trunk's lean */
static int xt_in_tier_organic(const xt_Tier *t, float X, float Y, uint32_t seed, float *u, float *edge) {   /* the third try: no straight line */
    if (Y < t->y0 - 1.0f || Y > t->y1 + 4.5f) return 0;
    float cx = xt_leader(Y, seed), dx = X - cx, adx = fabsf(dx);
    int side = dx > 0;
    float f = (Y - t->y0) / (t->y1 - t->y0); if (f > 1) f = 1; if (f < 0) f = 0;
    float hw = t->w0 + (t->w1 - t->w0) * powf(f, 1.7f);
    hw *= 0.80f + 0.40f * xt_vn1(Y * 0.55f + side * 17.3f, seed + side * 5);          /* each side ragged on its own */
    float top = t->y0 + 1.6f * xt_vn1(X * 0.6f, seed + 21) - 0.8f;                     /* a crown of xt_needles, not a point */
    if (Y < top || adx > hw + 1.5f) return 0;
    float lobe = xt_vn1(X * 0.45f, seed + 40), uu = fminf(1.0f, adx / (t->w1 + 0.01f));
    float hem = t->y1 - 0.2f + 3.2f * lobe * lobe * (0.35f + 0.65f * uu) + (uu > 0.75f ? 2.6f * (uu - 0.75f) / 0.25f : 0);   /* clumps, the tips drooping */
    if (Y > hem) return 0;
    float wide = hw + (Y > t->y1 - 2.0f ? 1.5f * xt_vn1(Y * 1.3f + side * 9, seed + 60) : 0);   /* branch ends poking out at the hem */
    if (adx > wide) return 0;
    *u = adx / (wide + 0.01f); *edge = hem - Y;
    return 1;
}
static int xt_in_tier(const xt_Tier *t, float X, float Y, int px, uint32_t seed, float *u, float *edge) {
    if (xt_g_jag > 0) return xt_in_tier_organic(t, X, Y, seed, u, edge);
    if (Y < t->y0 || Y > t->y1 + 2.5f) return 0;
    float f = (Y - t->y0) / (t->y1 - t->y0); if (f > 1) f = 1;
    float hw = t->w0 + (t->w1 - t->w0) * powf(f, xt_g_jag > 0 ? 1.9f : 0.85f);   /* the second pair's skirts flare at the hem */
    float dx = fabsf(X - 32.0f);
    if (dx > hw) return 0;
    float hem = t->y1 + 0.6f + 1.9f * (0.5f + 0.5f * sinf(X * 1.7f + seed)) * (0.4f + 0.6f * dx / (hw + 0.01f)) + (xt_hf(px, 0, seed) - 0.5f) * 1.2f;
    if (xt_g_jag > 0) { float ph = X * 0.55f + seed * 0.37f, tri = fabsf(ph - floorf(ph) - 0.5f) * 2.0f; hem += xt_g_jag * (1.0f - tri) * (0.3f + 0.7f * dx / (hw + 0.01f)); }
    if (Y > hem) return 0;
    *u = dx / (hw + 0.01f); *edge = hem - Y;
    return 1;
}

static void xt_needles(const xt_Tier *T, int n, uint32_t seed, int deep, float frost) {
    memset(xt_tier_of, -1, sizeof xt_tier_of);
    for (int py = 0; py < xt_th; py++) for (int px = 0; px < xt_tw; px++) {
        float X = xt_dX(px), Y = xt_dY(py), u = 0, edge = 0;
        int k = -1;
        for (int i = 0; i < n; i++) if (xt_in_tier(&T[i], X, Y, px, seed + i, &u, &edge)) k = i;   /* the lower tier lies over */
        if (k < 0) continue;
        if (xt_g_jag > 0 && u > 0.62f && xt_vn2(X * 0.55f, Y * 0.55f, seed + 90) < 0.16f + 0.25f * (u - 0.62f)) continue;   /* gaps the wall shows through */
        xt_tier_of[py * xt_tw + px] = (int8_t)k;
        const xt_Tier *t = &T[k];
        float f = (Y - t->y0) / (t->y1 - t->y0 + 0.01f);
        float side = (X < 32.0f ? 0.12f : -0.08f);                                    /* lit a little from the left */
        float v = 0.20f + 0.26f * (1.0f - u * u) + side * u + 0.10f * (1.0f - f);
        if (edge < 1.6f) v -= xt_g_jag > 0 ? 0.20f : 0.12f;                                                  /* the hem in its own shade */
        if (Y < t->y0 + 2.2f && k > 0) v -= 0.10f;                                    /* tucked under the bough above */
        float nz = xt_hf(px, py, seed * 7 + 3);
        if (nz > 0.78f) v += 0.10f; else if (nz < 0.20f) v -= 0.09f;                  /* xt_needles */
        if (((px + py * 2 + (int)(seed)) % 5) == 0 && nz > 0.5f) v += 0.06f;          /* their grain, down and out */
        if (xt_g_jag > 0) {                                                               /* xt_needles in clumps, sprays lit on top */
            float cl = xt_vn2(X * 0.42f, Y * 0.42f, seed + 7);
            v += 0.22f * (cl - 0.5f);
            if (xt_vn2(X * 0.42f, (Y - 1.2f) * 0.42f, seed + 7) < cl - 0.06f) v += 0.07f;
            if (u < 0.25f && xt_hf(px, py, seed + 5) < 0.25f) v -= 0.1f;                  /* the dark at the heart of it */
        }
        uint8_t c = xt_shd(R_MOSS, v * (deep ? 0.78f : 1.0f) * xt_g_dark);
        xt_tpx(px, py, c);
    }
    if (frost <= 0) {                                                  /* no frost: the boughs' shoulders catch the light instead */
        if (xt_g_jag <= 0) return;
        for (int py = 1; py < xt_th; py++) for (int px = 0; px < xt_tw; px++) {
            int k = xt_tier_of[py * xt_tw + px];
            if (k >= 0 && xt_tier_of[(py - 1) * xt_tw + px] != k && xt_tb[py * xt_tw + px] >= R_MOSS && xt_tb[py * xt_tw + px] < R_MOSS + 13) xt_tb[py * xt_tw + px] += 3;
        }
        return;
    }
    for (int py = 1; py < xt_th; py++) for (int px = 0; px < xt_tw; px++) {  /* rime on the boughs' shoulders: where the one above leaves off */
        int k = xt_tier_of[py * xt_tw + px];
        if (k < 0) continue;
        int a1 = xt_tier_of[(py - 1) * xt_tw + px], a2 = py > 1 ? xt_tier_of[(py - 2) * xt_tw + px] : -1;
        float r = xt_hf(px, py, seed + 99);
        if (a1 != k && r < frost * 1.2f) xt_tpx(px, py, xt_shd(r < frost * 0.5f ? R_GHOST : R_STONE, r < frost * 0.5f ? 0.50f + r * 0.4f : 0.62f));
        else if (a1 == k && a2 != k && r < frost * 0.35f) xt_tpx(px, py, xt_shd(R_STONE, 0.48f));
    }
}

/* the small things, in buffer pixels, the same size at any scale */
static void xt_candle(float X, float Y, int frame, uint8_t wax, int hgt) {  /* standing on (X, Y): wax, a wick, the flame */
    int x = xt_bX(X), y = xt_bY(Y);
    if (xt_tsc < 0.9f && hgt > 2) hgt = 2;
    for (int i = 0; i < hgt; i++) xt_tpx(x, y - i, i == hgt - 1 ? wax : (uint8_t)(wax - 2 - (i == 0)));
    int sway = (int)(xt_hs(x, y, (uint32_t)frame) % 3) - 1;
    int tall = 1 + (int)(xt_hs(x, y, (uint32_t)frame + 11) & 1);
    xt_tpx(x, y - hgt, R_FLAME + 15);                                         /* the heart of it, white */
    xt_tpx(x + (tall == 2 ? sway : 0), y - hgt - 1, R_FLAME + 11);
    if (tall == 2) xt_tpx(x + sway, y - hgt - 2, R_FLAME + 6);
}
static void xt_clip(float X, float Y) { xt_tpx(xt_bX(X), xt_bY(Y) + 1, R_IRON + 5); xt_tpx(xt_bX(X) - 1, xt_bY(Y) + 1, R_IRON + 3); }
static void xt_bauble(float X, float Y, int ramp, int big) {
    int x = xt_bX(X), y = xt_bY(Y);
    if (big) { xt_tpx(x, y, xt_shd(ramp, 0.85f)); xt_tpx(x + 1, y, xt_shd(ramp, 0.55f)); xt_tpx(x, y + 1, xt_shd(ramp, 0.55f)); xt_tpx(x + 1, y + 1, xt_shd(ramp, 0.30f)); xt_tpx(x, y - 1, R_IRON + 6); }
    else xt_tpx(x, y, xt_shd(ramp, 0.80f));
}
static void xt_swag(float x0, float y0, float x1, float y1, float sag, int ramp, int beads) {   /* a garland hung between two points */
    int n = (int)(fabsf(x1 - x0) * xt_tsc * 2) + 2, last = -99;
    for (int i = 0; i <= n; i++) {
        float t = i / (float)n, X = x0 + (x1 - x0) * t, Y = y0 + (y1 - y0) * t + sag * 4 * t * (1 - t);
        int px = xt_bX(X), py = xt_bY(Y);
        if (beads) { if (px - last >= 2) { xt_tpx(px, py, xt_shd(ramp, 0.85f)); last = px; } }
        else { uint8_t c = xt_tget(px, py); if (c == C_CLEAR) continue; xt_tpx(px, py, xt_shd(ramp, 0.62f + 0.2f * (px & 1))); xt_tpx(px, py + 1, xt_shd(ramp, 0.38f)); }
    }
}

/* ---- Tree I: the Watch Fir. Tall and narrow, five boughs, in a coopered tub bound with iron; tallow candles on the tips, a red
 * ribbon wound down it, a few gilt baubles, a star of bone. ---- */
static void xt_tree_fir(int frame) {
    static const xt_Tier T[5] = { { 6, 15, 0.5f, 6 }, { 12, 24, 2, 10 }, { 20, 33, 3, 13.5f }, { 29, 42, 4, 17 }, { 38, 51, 5, 20 } };
    for (int py = 0; py < xt_th; py++) for (int px = 0; px < xt_tw; px++) {     /* the trunk, then the tub */
        float X = xt_dX(px), Y = xt_dY(py), dx = X - 32.0f;
        if (Y >= 50 && Y < 55 && fabsf(dx) < 2.0f) xt_tpx(px, py, xt_shd(R_WOOD, 0.22f + 0.1f * (dx < 0)));
        float hw = 9.5f - (Y - 54) * 0.25f;
        if (Y >= 54 && Y < 64 && fabsf(dx) < hw) {
            int stave = (int)floorf((dx + hw) / (hw * 2) * 7);
            float v = 0.42f + 0.22f * (1 - fabsf(dx) / hw) - (dx > 0) * 0.1f + (xt_hf(stave, 0, 5) - 0.5f) * 0.12f + (xt_hf(px, py, 6) - 0.5f) * 0.06f;
            uint8_t c = xt_shd(R_WOOD, v);
            float sx = (dx + hw) / (hw * 2) * 7; if (sx - floorf(sx) < 0.12f) c = xt_shd(R_WOOD, 0.18f);
            if ((Y >= 55.5f && Y < 57) || (Y >= 61 && Y < 62.5f)) c = xt_shd(R_IRON, 0.35f + 0.25f * (1 - fabsf(dx) / hw) + (dx < 0) * 0.1f);
            if (Y < 55) c = xt_shd(R_WOOD, 0.62f);                            /* its rim */
            xt_tpx(px, py, c);
        }
    }
    xt_needles(T, 5, 17, 0, 0);
    for (int i = 0; i < 5; i++) {                                         /* the ribbon, wound down: a xt_swag across each bough */
        const xt_Tier *t = &T[i]; float y = t->y0 + (t->y1 - t->y0) * 0.55f, w = (t->w0 + (t->w1 - t->w0) * 0.6f) * 0.9f;
        if (i) xt_swag(32 - w, y + (i & 1 ? 2 : 0), 32 + w, y + (i & 1 ? 0 : 2), 1.4f, R_BLOOD, 0);
    }
    xt_outline(R_MOSS + 0);
    static const float BB[][2] = { { 28, 21 }, { 36.5f, 29 }, { 26, 38 }, { 37, 46 }, { 30, 47 } };
    for (int i = 0; i < 5; i++) xt_bauble(BB[i][0], BB[i][1], R_GOLD, xt_tsc > 0.9f);
    for (int i = 1; i < 5; i++) {                                         /* the candles, at each bough's tips */
        const xt_Tier *t = &T[i]; float y = t->y1 - 0.5f, w = t->w1 - 1.5f;
        xt_candle(32 - w, y, frame, R_BONE + 14, 3); xt_candle(32 + w, y, frame, R_BONE + 14, 3);
        if (i >= 3) xt_candle(32 + (i == 3 ? -4 : 5), t->y0 + 6, frame, R_BONE + 14, 3);
    }
    int sx = xt_bX(32), sy = xt_bY(5);                                          /* the star, cut from bone */
    static const char *STAR[5] = { "..#..", ".###.", "#####", ".#.#.", "#...#" };
    for (int y = 0; y < 5; y++) for (int x = 0; x < 5; x++) if (STAR[y][x] == '#') xt_tpx(sx - 2 + x, sy - 4 + y, xt_shd(R_BONE, y < 2 ? 0.95f : 0.7f - (x > 2) * 0.15f));
}

/* ---- Tree II: the Grave Yew. Low and broad, three ragged boughs rimed with frost, planted in a cracked stone urn with a skull
 * on its belly; beeswax candles in iron clips, strings of bone beads, holly berries, and an iron crown of three candles. ---- */
static void xt_tree_yew(int frame) {
    static const xt_Tier T[4] = { { 13, 22, 0.5f, 8 }, { 18, 32, 3, 15 }, { 26, 41, 4, 20 }, { 34, 49, 5, 23 } };
    for (int py = 0; py < xt_th; py++) for (int px = 0; px < xt_tw; px++) {     /* the urn: a bowl on a foot */
        float X = xt_dX(px), Y = xt_dY(py), dx = X - 32.0f, hw = -1;
        if (Y >= 48 && Y < 58) { float t = (Y - 48) / 10.0f; hw = 11.0f - t * t * 5.0f; }
        else if (Y >= 58 && Y < 61) hw = 3.5f;
        else if (Y >= 61 && Y < 64) hw = 7.0f;
        if (hw < 0 || fabsf(dx) >= hw) continue;
        float v = 0.38f + 0.30f * (1 - fabsf(dx) / hw) + (dx < 0) * 0.08f + (xt_hf(px, py, 41) - 0.5f) * 0.10f;
        if (Y < 49.5f) v = 0.78f;                                          /* its lip */
        if (Y >= 61 && Y < 62) v += 0.12f;
        xt_tpx(px, py, xt_shd(R_STONE, v));
    }
    int ux = xt_bX(32), uy = xt_bY(53);                                         /* the skull on its belly, worn */
    static const char *SK[5] = { ".###.", "#o#o#", "##.##", ".#.#.", "" };
    for (int y = 0; y < 4; y++) for (int x = 0; x < 5; x++) if (SK[y][x] == '#') xt_tpx(ux - 2 + x, uy - 2 + y, xt_shd(R_STONE, 0.82f)); else if (SK[y][x] == 'o') xt_tpx(ux - 2 + x, uy - 2 + y, xt_shd(R_STONE, 0.12f));
    for (int i = 0; i < 4; i++) xt_tpx(xt_bX(37) + (i > 1), xt_bY(50) + i, xt_shd(R_STONE, 0.15f));   /* the crack */
    xt_needles(T, 4, 61, 1, 0.45f);
    for (int i = 1; i < 4; i++) {                                         /* bone beads, hung in swags */
        const xt_Tier *t = &T[i]; float y = t->y0 + (t->y1 - t->y0) * 0.5f, w = (t->w0 + (t->w1 - t->w0) * 0.55f) * 0.85f;
        xt_swag(32 - w, y, 32 + 2, y + 2, 2.0f, R_BONE, 1); xt_swag(32 + 2, y + 2, 32 + w, y - 1, 1.8f, R_BONE, 1);
    }
    xt_outline(R_MOSS + 0);
    static const float HB[][2] = { { 25, 27 }, { 39, 36 }, { 28, 45 }, { 41, 47 }, { 33, 23 } };
    for (int i = 0; i < 5; i++) {                                         /* holly: three berries on a dark leaf */
        int x = xt_bX(HB[i][0]), y = xt_bY(HB[i][1]);
        xt_tpx(x - 1, y + 1, xt_shd(R_MOSS, 0.12f)); xt_tpx(x + 1, y + 1, xt_shd(R_MOSS, 0.12f));
        xt_tpx(x, y, xt_shd(R_BLOOD, 0.85f)); if (xt_tsc > 0.9f) { xt_tpx(x + 1, y, xt_shd(R_BLOOD, 0.65f)); xt_tpx(x, y + 1, xt_shd(R_BLOOD, 0.55f)); }
    }
    for (int i = 1; i < 4; i++) {                                         /* the candles, honey-coloured, clipped on */
        const xt_Tier *t = &T[i]; float y = t->y1 - 0.5f, w = t->w1 - 2.0f;
        xt_candle(32 - w, y, frame, R_WARM + 14, 3); xt_clip(32 - w, y);
        xt_candle(32 + w, y, frame, R_WARM + 14, 3); xt_clip(32 + w, y);
        if (i == 2) { xt_candle(32 - 6, t->y0 + 7, frame, R_WARM + 14, 3); xt_candle(32 + 7, t->y0 + 8, frame, R_WARM + 14, 3); }
    }
    int cx = xt_bX(32), cy = xt_bY(12);                                         /* the crown: an iron band, three prongs, a xt_candle on each */
    for (int x = -3; x <= 3; x++) xt_tpx(cx + x, cy, xt_shd(R_IRON, 0.5f + (x < 0) * 0.15f));
    for (int k = -1; k <= 1; k++) { xt_tpx(cx + k * 3, cy - 1, xt_shd(R_IRON, 0.45f)); xt_candle((float)(32 + k * 3 / xt_tsc), 12 - 1.0f / xt_tsc, frame, R_WARM + 14, k ? 2 : 3); }
}

/* ---- the second pair, more of the crypt in them ---- */
static void xt_skull_px(int x, int y, int big, float lo) {                /* a little skull, its sockets dark; (x, y) its crown's middle */
    static const char *BIG[5] = { ".###.", "#####", "#o#o#", "##.##", ".#.#." };
    static const char *SMALL[3] = { "###", "o#o", ".#." };
    const char *const *g = big ? BIG : SMALL; int n = big ? 5 : 3, h = big ? 5 : 3;
    for (int yy = 0; yy < h; yy++) for (int xx = 0; xx < n; xx++) {
        char ch = g[yy][xx]; if (ch == '.') continue;
        xt_tpx(x - n / 2 + xx, y + yy, ch == 'o' ? (uint8_t)(R_BONE + 1) : xt_shd(R_BONE, lo + 0.35f * (1.0f - yy / (float)h) - (xx > n / 2) * 0.1f));
    }
}
static void xt_bone_line(float x0, float y0, float x1, float y1, float lo) {   /* a long bone, knuckled at each end */
    int n = (int)(hypotf(x1 - x0, y1 - y0) * xt_tsc) + 1;
    for (int i = 0; i <= n; i++) { float t = i / (float)n; xt_tpx(xt_bX(x0 + (x1 - x0) * t), xt_bY(y0 + (y1 - y0) * t), xt_shd(R_BONE, lo + 0.15f * (t < 0.5f))); }
    if (xt_tsc > 0.9f) for (int e = 0; e < 2; e++) { int x = xt_bX(e ? x1 : x0), y = xt_bY(e ? y1 : y0); xt_tpx(x, y - 1, xt_shd(R_BONE, lo + 0.2f)); xt_tpx(x, y + 1, xt_shd(R_BONE, lo)); }
}
static void xt_drip_candle(float X, float Y, int frame, uint8_t wax, int hgt) {   /* a xt_candle gone long, its wax run down */
    for (int i = 0; i < 6 && xt_tget(xt_bX(X), xt_bY(Y) + 1) == C_CLEAR; i++) X += (X < 32 ? 1.0f : -1.0f) / xt_tsc;   /* seated on a bough, not in the air */
    if (xt_tget(xt_bX(X), xt_bY(Y) + 1) == C_CLEAR) Y += 1.0f / xt_tsc;
    xt_candle(X, Y, frame, wax, hgt);
    int x = xt_bX(X), y = xt_bY(Y);
    if (xt_tsc < 0.9f && hgt > 2) hgt = 2;
    xt_tpx(x + 1, y - hgt + 1 + (int)(xt_hs(x, y, 3) & 1), (uint8_t)(wax - 3));
    xt_tpx(x, y + 1, (uint8_t)(wax - 5));
}
static void xt_chain(float x0, float y0, float x1, float y1, float sag) {     /* an iron xt_chain swagged across the boughs */
    int n = (int)(fabsf(x1 - x0) * xt_tsc * 2) + 2;
    for (int i = 0; i <= n; i++) {
        float t = i / (float)n, X = x0 + (x1 - x0) * t, Y = y0 + (y1 - y0) * t + sag * 4 * t * (1 - t);
        int px = xt_bX(X), py = xt_bY(Y);
        if (xt_tget(px, py) == C_CLEAR) continue;
        xt_tpx(px, py, xt_shd(R_IRON, (px & 1) ? 0.72f : 0.38f));
        if (!(px & 1) && xt_tsc > 0.9f) xt_tpx(px, py - 1, xt_shd(R_IRON, 0.25f));
    }
}
static void xt_web(float x0, float y0, float x1, float y1, float sag) {       /* a cobweb's thread, pale and broken */
    int n = (int)(fabsf(x1 - x0) * xt_tsc * 2) + 2;
    for (int i = 0; i <= n; i++) {
        float t = i / (float)n, X = x0 + (x1 - x0) * t, Y = y0 + (y1 - y0) * t + sag * 4 * t * (1 - t);
        int px = xt_bX(X), py = xt_bY(Y);
        if (xt_hf(px, py, 77) < 0.22f) continue;
        xt_tpx(px, py, xt_shd(R_STONE, 0.62f + 0.2f * xt_hf(px, py, 78)));
    }
}
static void xt_lantern(float X, float Y, int frame) {                       /* a little iron cage hung on a thread, a flame in it */
    int x = xt_bX(X), y = xt_bY(Y), big = xt_tsc > 0.9f;
    xt_tpx(x, y - 1, xt_shd(R_IRON, 0.4f));
    int h = big ? 4 : 3;
    for (int yy = 0; yy < h; yy++) { xt_tpx(x - 1, y + yy, xt_shd(R_IRON, 0.80f)); xt_tpx(x + 1, y + yy, xt_shd(R_IRON, 0.5f)); }
    xt_tpx(x, y, xt_shd(R_IRON, 0.5f)); xt_tpx(x, y + h - 1, xt_shd(R_IRON, 0.35f));
    for (int yy = 1; yy < h - 1; yy++) xt_tpx(x, y + yy, (uint8_t)(R_FLAME + (yy == h - 2 ? 15 : 10 - (int)(xt_hs(x, y, (uint32_t)frame) % 3))));
}

/* ---- Tree III: the Ossuary Fir. A dark fir, its boughs cut in points, rising out of a heap of skulls and long bones; an iron
 * xt_chain swagged round it, little skulls hung for baubles, tallow candles in drips, and a lancet of iron at the top with a xt_candle
 * in its window. ---- */
static void xt_tree_ossuary(int frame) {
    static const xt_Tier T[5] = { { 8, 17, 0.5f, 5.5f }, { 14, 26, 1.0f, 10 }, { 21, 34, 1.5f, 13.5f }, { 29, 42, 2, 17 }, { 37, 49, 2.5f, 20 } };
    for (int py = 0; py < xt_th; py++) for (int px = 0; px < xt_tw; px++) {     /* the trunk, black and twisted */
        float X = xt_dX(px), Y = xt_dY(py), dx = X - 32.0f - sinf(Y * 0.7f) * 0.6f;
        if (Y >= 47 && Y < 56 && fabsf(dx) < 2.2f) xt_tpx(px, py, xt_shd(R_WOOD, 0.12f + 0.12f * (dx < 0) + xt_hf(px, py, 9) * 0.06f));
    }
    xt_g_jag = 1.0f; xt_g_dark = 0.82f;
    xt_needles(T, 5, 23, 1, 0);
    xt_g_jag = 0; xt_g_dark = 1.0f;
    for (int i = 1; i < 5; i++) {                                         /* the xt_chain, wound down */
        const xt_Tier *t = &T[i]; float y = t->y0 + (t->y1 - t->y0) * 0.5f, w = (t->w0 + (t->w1 - t->w0) * 0.55f) * 0.95f;
        xt_chain(32 - w, y + (i & 1 ? 2.5f : 0), 32 + w, y + (i & 1 ? 0 : 2.5f), 1.6f);
    }
    xt_outline(R_MOSS + 0);
    /* the heap: two rows of skulls, femurs crossed through them, the trunk going in at the top */
    xt_bone_line(21, 58, 43, 54, 0.5f); xt_bone_line(20, 54, 44, 59, 0.55f);
    if (xt_tsc > 0.9f) {
        static const float S1[4] = { 23, 29, 35, 41 }, S2[3] = { 26, 32, 38 };
        for (int i = 0; i < 4; i++) xt_skull_px(xt_bX(S1[i]), xt_bY(58.5f), 1, 0.45f + 0.08f * (i == 1));
        for (int i = 0; i < 3; i++) xt_skull_px(xt_bX(S2[i]), xt_bY(53.5f), 1, 0.52f);
        xt_skull_px(xt_bX(32), xt_bY(49.5f), 1, 0.6f);
    } else {
        int cx = xt_bX(32), by = xt_th - 5;                                     /* at this size: three skulls, one atop them */
        for (int i = -1; i <= 1; i++) xt_skull_px(cx + i * 6, by, 1, 0.45f + 0.08f * (i == 0));
        xt_skull_px(cx, by - 5, 1, 0.58f);
    }
    for (int px = xt_bX(19); px <= xt_bX(45); px++) for (int py = xt_bY(62); py < xt_th; py++)   /* bones spilled at its foot */
        if (xt_hf(px, py, 31) < 0.55f) xt_tpx(px, py, xt_shd(R_BONE, 0.22f + xt_hf(px, py, 32) * 0.3f));
    static const float SB[][2] = { { 28, 22 }, { 37, 30 }, { 25, 38 }, { 38.5f, 45 } };
    for (int i = 0; i < 4; i++) {                                         /* little skulls hung for baubles */
        int x = xt_bX(SB[i][0]), y = xt_bY(SB[i][1]);
        xt_tpx(x, y - 1, xt_shd(R_IRON, 0.35f));
        if (xt_tsc > 0.9f) xt_skull_px(x, y, 0, 0.55f); else xt_tpx(x, y, xt_shd(R_BONE, 0.85f));
    }
    for (int i = 1; i < 5; i++) {                                         /* the candles, at the boughs' points */
        const xt_Tier *t = &T[i]; float y = t->y1 + 0.5f, w = t->w1 - 1.0f;
        xt_drip_candle(32 - w, y, frame, R_BONE + 14, 3); xt_drip_candle(32 + w, y, frame, R_BONE + 14, 3);
        if (i == 2 || i == 4) xt_drip_candle(32 + (i == 2 ? 4.5f : -5.5f), t->y0 + 7, frame, R_BONE + 14, 3);
    }
    int x = xt_bX(32), y = xt_bY(8);                                            /* the lancet: an iron arch, cusped, a flame in it */
    static const char *L[9] = { "...#...", "..#.#..", ".#...#.", ".#...#.", "#.....#", "#.....#", "#.....#", "#######", "..###.." };
    static const char *Ls[6] = { "..#..", ".#.#.", "#...#", "#...#", "#####", ".###." };
    int big = xt_tsc > 0.9f, lh = big ? 9 : 6, lw = big ? 7 : 5;
    for (int yy = 0; yy < lh; yy++) for (int xx = 0; xx < lw; xx++) if ((big ? L : Ls)[yy][xx] == '#') xt_tpx(x - lw / 2 + xx, y - lh + 1 + yy, xt_shd(R_IRON, 0.86f - (xx > lw / 2) * 0.25f - yy * 0.02f));
    int fy = y - (big ? 3 : 2);
    xt_tpx(x, fy, R_FLAME + 15); xt_tpx(x, fy - 1, R_FLAME + 11); if (big) xt_tpx(x + (int)(xt_hs(x, fy, (uint32_t)frame) % 3) - 1, fy - 2, R_FLAME + 7);
    xt_tpx(x, fy + 1, R_BONE + 13);
}

/* ---- Tree IV: the Mourning Yew. Near black and hung with cobwebs, in a reliquary of carved stone (two lancet niches, a
 * pinnacle at each corner); red candles weeping wax, iron cage lanterns, swags of dark red velvet, and on top a skull crowned
 * in iron with three candles burning on the crown. ---- */
static void xt_tree_mourning(int frame) {
    static const xt_Tier T[4] = { { 14, 24, 0.5f, 7.5f }, { 20, 33, 1.5f, 14 }, { 27, 41, 2, 18.5f }, { 35, 49, 2.5f, 22 } };
    for (int py = 0; py < xt_th; py++) for (int px = 0; px < xt_tw; px++) {     /* the reliquary */
        float X = xt_dX(px), Y = xt_dY(py), dx = X - 32.0f, adx = fabsf(dx);
        int in = 0; float v = 0;
        if (Y >= 49 && Y < 51 && adx < 12.5f) { in = 1; v = 0.80f; }                          /* its cornice */
        else if (Y >= 51 && Y < 61 && adx < 11.0f) { in = 1; v = 0.42f + 0.22f * (1 - adx / 11) + (dx < 0) * 0.08f; }
        else if (Y >= 61 && Y < 64 && adx < 12.5f) { in = 1; v = 0.55f + (Y < 62) * 0.15f; }   /* its plinth */
        else if (Y >= 45 && Y < 49 && adx > 9.5f && adx < 12.0f && (adx - 9.5f) * 1.6f > (49 - Y) * 0.6f) { in = 1; v = 0.66f; }  /* the pinnacles */
        if (!in) continue;
        for (int k = -1; k <= 1; k += 2) {                                 /* two lancet niches, dark within */
            float nx = dx - k * 5.0f, top = 53.0f + fabsf(nx) * 1.1f;
            if (fabsf(nx) < 2.6f && Y > top && Y < 59.5f) v = 0.10f + (Y > 58.5f) * 0.12f;
            else if (fabsf(nx) < 3.4f && Y > top - 1 && Y < 60.2f) v = fminf(v, 0.30f);
        }
        if (adx > 10.0f && Y >= 51 && Y < 61) v -= 0.12f;                                   /* the buttresses' shade */
        xt_tpx(px, py, xt_shd(R_STONE, v + (xt_hf(px, py, 51) - 0.5f) * 0.08f));
    }
    for (int k = -1; k <= 1; k += 2) { int px = xt_bX(32 + k * 5.0f), py = xt_bY(58); xt_tpx(px, py, R_FLAME + 9); xt_tpx(px, py - 1, R_FLAME + 13); }  /* a votive in each niche */
    xt_g_jag = 1.0f; xt_g_dark = 0.62f;
    xt_needles(T, 4, 67, 1, 0);
    xt_g_jag = 0; xt_g_dark = 1.0f;
    for (int i = 1; i < 4; i++) {                                         /* velvet swags, dark red */
        const xt_Tier *t = &T[i]; float y = t->y0 + (t->y1 - t->y0) * 0.55f, w = (t->w0 + (t->w1 - t->w0) * 0.6f) * 0.9f;
        xt_swag(32 - w, y, 32 + w, y + (i & 1 ? 1.5f : -1.0f), 2.2f, R_BLOOD, 0);
    }
    xt_outline(R_MOSS + 0);
    for (int i = 0; i < 3; i++) {                                         /* cobwebs, from tip to tip, and down to the stone */
        const xt_Tier *a = &T[i], *b = &T[i + 1];
        for (int s = -1; s <= 1; s += 2) { xt_web(32 + s * (a->w1 - 0.5f), a->y1 + 1.0f, 32 + s * (a->w1 * 0.35f), b->y0 + (b->y1 - b->y0) * 0.6f, 2.2f); }
    }
    xt_web(32 + T[3].w1 - 1.0f, T[3].y1 + 0.5f, 43.0f, 50.0f, 0.5f); xt_web(32 - T[3].w1 + 1.0f, T[3].y1 + 0.5f, 21.0f, 50.0f, 0.4f);
    static const float LN[][2] = { { 27, 29 }, { 38, 37 }, { 30.5f, 44 } };
    for (int i = 0; i < 3; i++) xt_lantern(LN[i][0], LN[i][1], frame);
    for (int i = 1; i < 4; i++) {                                         /* red candles, weeping */
        const xt_Tier *t = &T[i]; float y = t->y1 + 0.5f, w = t->w1 - 1.5f;
        xt_drip_candle(32 - w, y, frame, R_BLOOD + 13, 3); xt_drip_candle(32 + w, y, frame, R_BLOOD + 13, 3);
    }
    xt_drip_candle(32 + 6.5f, T[2].y0 + 8, frame, R_BLOOD + 13, 3);
    int x = xt_bX(32), y = xt_bY(14);                                           /* the crowned skull */
    if (xt_tsc > 0.9f) {
        xt_skull_px(x, y - 4, 1, 0.55f);
        for (int xx = -3; xx <= 3; xx++) xt_tpx(x + xx, y - 5, xt_shd(R_IRON, 0.55f + (xx < 0) * 0.12f));
        for (int k = -1; k <= 1; k++) { xt_tpx(x + k * 3, y - 6, xt_shd(R_IRON, 0.45f)); }
        for (int k = -1; k <= 1; k++) xt_candle((float)(32 + k * 3), 14 - 7.0f, frame, R_BLOOD + 13, k ? 2 : 3);
        xt_tpx(x - 2, y - 4, R_BLOOD + 11); xt_tpx(x + 3, y - 3, R_BLOOD + 10);   /* the wax run over it */
    } else {
        xt_skull_px(x, y - 4, 1, 0.6f);
        for (int xx = -2; xx <= 2; xx++) xt_tpx(x + xx, y - 5, xt_shd(R_IRON, 0.6f));
        for (int k = -1; k <= 1; k++) { int cx = x + k * 2; xt_tpx(cx, y - 6, R_BLOOD + 13); xt_tpx(cx, y - 7, R_FLAME + 15); if (!k) xt_tpx(cx, y - 8, R_FLAME + 10); }
    }
}

void crawl_xmas_tree(uint8_t *buf, int w, int h, float s, int tree, int frame) {   /* tree 0 to 3; the game's are 2 and 3 */
    xt_tb = buf; xt_tw = w; xt_th = h; xt_tsc = s; memset(buf, C_CLEAR, (size_t)w * h);
    switch (tree) { case 0: xt_tree_fir(frame); break; case 1: xt_tree_yew(frame); break; case 2: xt_tree_ossuary(frame); break; default: xt_tree_mourning(frame); }
}
static void crawl_art_trees(void) {                                /* SP_XTREE + kind * 2 + frame: 0 the Ossuary Fir, 1 the Mourning Yew */
    static uint8_t b[TS * TS];
    for (int k = 0; k < 2; k++) for (int f = 0; f < 2; f++) {
        crawl_xmas_tree(b, TS, TS, 1.0f, 2 + k, f);
        for (int x = 0; x < TS; x++) for (int y = 0; y < TS; y++) crawl_spr[SP_XTREE + k * 2 + f][x * TS + y] = b[y * TS + x];
    }
}
