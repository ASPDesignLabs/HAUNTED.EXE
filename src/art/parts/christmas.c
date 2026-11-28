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
