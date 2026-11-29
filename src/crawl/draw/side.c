/* A part of scene_crawl.c (docs/PLAN-tidy.md): it is #included there in its place and never compiled on its own.
 * A side passage drawn (docs/PLAN-side.md): the far wall slower behind, the back wall darker, the tiles, what stands in it, the
 * dead, the spells, the caster; lit by its torches, its doorways and the caster's own glow, through the crypt's colour map. */

#define SDL_LIGHTS 24
static struct { float x, y, r, k; } SDLT[SDL_LIGHTS];
static int sdl_n;
static void sd_light(float x, float y, float r, float k) { if (sdl_n < SDL_LIGHTS) SDLT[sdl_n++] = (typeof(SDLT[0])){ x, y, r, k }; }
static float sd_glow(float wx, float wy) {
    float g = 0.0f;
    for (int i = 0; i < sdl_n; i++) {
        float dx = wx - SDLT[i].x, dy = wy - SDLT[i].y, d2 = dx * dx + dy * dy, r2 = SDLT[i].r * SDLT[i].r;
        if (d2 < r2) g += SDLT[i].k * (1.0f - d2 / r2);
    }
    return g;
}
static void sd_px(Frame *f, int x, int y, uint8_t c, int light) {
    if (c == C_CLEAR || x < 0 || y < 0 || x >= W || y >= SD_VIEW_H) return;
    f->pix[y * W + x] = IS_FULLBRIGHT(c) ? c : crawl_cmap[clampi(light, 0, NLIGHT - 1)][c];
}
static int sd_lit(float wx, float wy, int base, float gk) { return base + (int)(fminf(9.0f, sd_glow(wx, wy) * gk)); }
static void sd_draw_tile(Frame *f, const uint8_t *t, int sx, int sy, int base, float gk, int flip) {
    if (sx <= -STS || sy <= -STS || sx >= W || sy >= SD_VIEW_H) return;
    int lq[2][2];                                                  /* the light at the tile's quarters, for speed */
    for (int qy = 0; qy < 2; qy++) for (int qx = 0; qx < 2; qx++) lq[qy][qx] = sd_lit(SD.camx + (float)(sx + 4 + qx * 8), SD.camy + (float)(sy + 4 + qy * 8), base, gk);
    for (int y = 0; y < STS; y++)
        for (int x = 0; x < STS; x++) {
            uint8_t c = t[y * STS + (flip ? STS - 1 - x : x)];
            if (c != C_CLEAR) sd_px(f, sx + x, sy + y, c, lq[y >> 3][x >> 3]);
        }
}
static void sd_draw_spr(Frame *f, int spr, int sx, int sy, int flip, int light, int flash) {   /* a crawl sprite at half its size, its feet at sy */
    for (int y = 0; y < TS / 2; y++)
        for (int x = 0; x < TS / 2; x++) {
            int n = 0; uint8_t c = C_CLEAR;
            for (int k = 0; k < 4; k++) {
                int px = x * 2 + (k & 1), py = y * 2 + (k >> 1);
                uint8_t v = crawl_spr[spr][(flip ? TS - 1 - px : px) * TS + py];
                if (v != C_CLEAR) { n++; c = v; }
            }
            if (n >= 2) sd_px(f, sx - TS / 4 + x, sy - TS / 2 + y, flash ? (uint8_t)C_WHITE : c, light);
        }
}
/* Christmas (docs/PLAN-christmas.md): a Santa hat on a skeleton or a charnel rat in a passage, pinned from its picture's eyes as in the
 * crypt (render_hat), halved as the picture is; the small hat for the rat; the tail bouncing with its step */
static void sd_draw_hat(Frame *f, int spr, int kind, int sx, int sy, int flip, int light, float bounce) {
    enum { ROOM = 24, CH = TS + ROOM };
    static uint8_t cv[TS * CH];
    const EyeAt *e = &crawl_eyes[spr];
    if (!e->n) return;
    memset(cv, C_CLEAR, sizeof cv);
    int rat = kind == MOB_RAT, flop = e->n == 2 ? 1 : -1;
    float cx = e->n == 2 ? (e->x[0] + e->x[1]) * 0.5f + 0.5f : e->x[0] - (rat ? 4.0f : 3.5f);
    if (rat) crawl_xmas_hat(cv, TS, CH, cx, e->y[0] - 4.0f + ROOM, 3.5f, 4.0f, flop, bounce, 0.0f, e);
    else crawl_xmas_hat(cv, TS, CH, cx, e->y[0] - 3.0f + ROOM, kind == MOB_KNIGHT ? 5.0f : 5.5f, kind == MOB_KNIGHT ? 6.5f : 7.0f, flop, bounce, 0.0f, e);
    for (int y = 0; y < CH / 2; y++)
        for (int x = 0; x < TS / 2; x++) {
            int n = 0; uint8_t c = C_CLEAR;
            for (int k = 0; k < 4; k++) {
                int px = x * 2 + (k & 1), py = y * 2 + (k >> 1);
                uint8_t v = cv[py * TS + (flip ? TS - 1 - px : px)];
                if (v != C_CLEAR) { n++; c = v; }
            }
            if (n >= 2) sd_px(f, sx - TS / 4 + x, sy - TS / 2 - ROOM / 2 + y, c, light);
        }
}
static void sd_blob(Frame *f, float wx, float wy, float r, int ramp, int top) {
    int cx = (int)floorf(wx - SD.camx), cy = (int)floorf(wy - SD.camy), ri = (int)ceilf(r);
    for (int y = -ri; y <= ri; y++) for (int x = -ri; x <= ri; x++) {
        float d = sqrtf((float)(x * x + y * y));
        if (d <= r) sd_px(f, cx + x, cy + y, ramp_at(ramp, top - (int)(d / r * 6.0f)), 24);
    }
}
/* a slope's tile (2k): its stone only within the wedge. A floor's face carries the stone's top, its moss and dust, along the slope; a
 * hanging one's underside is shadowed. The back wall behind what is cut away, as its open neighbours have it */
static int sd_back_tile(int tx, int ty);
static int sd_cut_back(int tx, int ty) {
    static const int D[4][2] = { { -1, 0 }, { 1, 0 }, { 0, -1 }, { 0, 1 } };
    for (int k = 0; k < 4; k++) {
        int c = sd_tile(tx + D[k][0], ty + D[k][1]);
        if (c == ',') { uint32_t h = (uint32_t)tx * 73856093u ^ (uint32_t)ty * 19349663u; return (h & 1) ? ST_BACK1 : ST_BACK0; }
    }
    return -1;
}
static void sd_draw_cut(Frame *f, const SdCut *cu, int ch, int tx, int ty, int sx, int sy) {
    static uint8_t mt[STS * STS];
    uint32_t hh = (uint32_t)(tx * 2654435761u) ^ (uint32_t)(ty * 40503u);
    int top = ch == '%' ? ST_BRICK_TOP : ch == 'S' ? ST_SLATE_TOP : ST_STONE_TOP;
    int body = ch == '%' ? ST_BRICK : ch == 'S' ? ST_SLATE : ST_STONE0 + (int)(hh % 3);
    const uint8_t *tt = side_tile[top], *tb = side_tile[cu->ceil ? (sd_solid_ch(sd_tile(tx, ty - 1)) ? body : top) : body];
    memset(mt, C_CLEAR, sizeof mt);
    for (int x = 0; x < STS; x++) {
        float h = sd_cut_h(cu, (float)x + 0.5f);
        int n = (int)lroundf(h);
        if (n <= 0) continue;
        if (!cu->ceil) {
            int v0 = STS - n;
            for (int v = v0; v < STS; v++) mt[v * STS + x] = v - v0 < 3 ? tt[(v - v0) * STS + x] : tb[v * STS + x];
        } else {
            for (int v = 0; v < n && v < STS; v++) mt[v * STS + x] = tb[v * STS + x];
            if (n < STS) mt[(n - 1) * STS + x] = (uint8_t)(R_STONE + 2);   /* its underside, in shadow */
        }
    }
    sd_draw_tile(f, mt, sx, sy, 17, 1.0f, 0);
}
static int sd_back_tile(int tx, int ty) {                          /* what shows behind a tile that isn't stone */
    int l = sd_tile(tx - 1, ty), r = sd_tile(tx + 1, ty), c = sd_tile(tx, ty);
    if (c == '.') return -1;
    if (c == ',') {
        uint32_t h = (uint32_t)tx * 73856093u ^ (uint32_t)ty * 19349663u;
        return h % 23 == 0 ? ST_BACK_NICHE : h % 17 == 0 ? ST_BACK_SKULLS : (h & 1) ? ST_BACK1 : ST_BACK0;
    }
    return l == '.' || r == '.' ? -1 : ST_BACK0;
}

static uint32_t sd_hash(int a, int b, int c) { uint32_t h = (uint32_t)a * 73856093u ^ (uint32_t)b * 19349663u ^ (uint32_t)c * 83492791u; return h ^ (h >> 13); }
/* ---- the builder's kit (side_kit.c) ---- */
static void sd_dots(Frame *f, int x0, int y0, int w, int h, uint8_t c) {   /* a box's outline, dotted: where something will be */
    for (int k = 0; k < w; k += 3) { sd_px(f, x0 + k, y0, c, 16); sd_px(f, x0 + k, y0 + h - 1, c, 16); }
    for (int k = 0; k < h; k += 3) { sd_px(f, x0, y0 + k, c, 16); sd_px(f, x0 + w - 1, y0 + k, c, 16); }
}
static void sd_draw_kit(Frame *f, int camx, int camy) {
    const SdLevel *L = SD.L;
    for (int i = 0; i < L->nth; i++) {
        const SdThing *t = &L->th[i];
        int sx = t->x * SD_TILE - camx, sy = t->y * SD_TILE - camy, W2 = t->w * SD_TILE, H2 = t->h * SD_TILE;
        switch (t->kind) {
        case SDT_CHAIN:                                            /* hanging; hauled up, a coil at its top */
            if (SD.st[i]) for (int k = 0; k < t->h; k++) sd_draw_tile(f, side_tile[ST_CLIMB], sx, sy + k * SD_TILE, 16, 1.0f, 0);
            else for (int k = 0; k < 6; k++) sd_px(f, sx + 5 + k, sy + 2 + (k & 1), (uint8_t)(R_IRON + 10), 18);
            break;
        case SDT_SPRING: sd_draw_tile(f, side_tile[SD.st[i] && KT[i] < 0.15f ? ST_SPRING0 : ST_SPRING1], sx, sy, SD.st[i] ? 18 : 12, 1.0f, 0); break;
        case SDT_CRACK:
            if (!KBRK[i]) { for (int y = 0; y < t->h; y++) for (int x = 0; x < t->w; x++) sd_draw_tile(f, side_tile[ST_CRACK], sx + x * SD_TILE, sy + y * SD_TILE, 17, 1.0f, 0); }
            else if (KT[i] < 1.2f)                                 /* its rubble, falling and gone */
                for (int y = 0; y < t->h; y++) for (int x = 0; x < t->w; x++)
                    for (int k = 0; k < 5; k++) {
                        uint32_t r = sd_hash(x + t->x, y + t->y, k);
                        float px = (float)(x * SD_TILE + (int)(r % 14)) + ((float)((r >> 4) % 9) - 4.0f) * KT[i] * 10.0f;
                        float py = (float)(y * SD_TILE + (int)((r >> 8) % 14)) + 260.0f * KT[i] * KT[i];
                        int c = R_STONE + 5 + (int)((r >> 12) % 6);
                        for (int q = 0; q < 4; q++) sd_px(f, sx + (int)px + (q & 1), sy + (int)py + (q >> 1), (uint8_t)c, 18);
                    }
            break;
        case SDT_STONE:
            if (KUP[i]) for (int y = 0; y < t->h; y++) for (int x = 0; x < t->w; x++) sd_draw_tile(f, side_tile[t->a ? ST_STONE_B : ST_STONE_A], sx + x * SD_TILE, sy + y * SD_TILE, 17, 1.0f, 0);
            else sd_dots(f, sx, sy, W2, H2, (uint8_t)(t->a ? R_PURPLE + 9 : R_GOLD + 6));
            break;
        case SDT_GHOST: {
            if (!KUP[i]) { sd_dots(f, sx, sy, W2, H2, (uint8_t)(R_GHOST + 7)); break; }
            float left = 9.0f;                                     /* how long it shows yet, on its clock */
            if (t->f[0] > 0.0f) { float per = t->f[0] + t->f[1]; left = t->f[0] - fmodf(KT[i], per); }
            int gone = left < 0.6f ? (int)((0.6f - left) / 0.6f * 8.0f) : 0;   /* the shimmer: more of it lets the dark through */
            for (int y = 0; y < t->h; y++) for (int x = 0; x < t->w; x++)
                for (int py = 0; py < STS; py++) for (int px = 0; px < STS; px++) {
                    uint8_t c = side_tile[ST_GHOST][py * STS + px];
                    if (c == C_CLEAR || (gone && (int)(sd_hash(px + x * 16, py + y * 16, (int)(SD.t * 12.0f)) % 9) < gone)) continue;
                    sd_px(f, sx + x * SD_TILE + px, sy + y * SD_TILE + py, c, 22);
                }
            break;
        }
        case SDT_BELL: {
            int fr = ST_BELL0;
            if (KRING[i] > 0.0f) fr = sinf(KRING[i] * 18.0f) > 0.0f ? ST_BELL1 : ST_BELL2;
            sd_draw_tile(f, side_tile[fr], sx, sy, 20, 1.0f, 0);
            break;
        }
        case SDT_PRESS: {                                          /* its chains up to the slot's top, its head; dust before it comes down */
            int shake = KPH[i] == 1 ? (((int)(SD.t * 40.0f)) & 1 ? 1 : -1) : 0, hy = sy + (int)KY[i];
            for (int y = sy; y < hy; y += SD_TILE) {
                int cut = hy - y < SD_TILE ? SD_TILE - (hy - y) : 0;
                sd_draw_tile(f, side_tile[ST_CHAIN], sx + 0, y - cut, 14, 1.0f, 0);
                sd_draw_tile(f, side_tile[ST_CHAIN], sx + W2 - SD_TILE, y - cut, 14, 1.0f, 0);
            }
            for (int x = 0; x < t->w; x++) sd_draw_tile(f, side_tile[ST_PRESS], sx + x * SD_TILE + shake, hy, 17, 1.0f, 0);
            if (KPH[i] == 1)
                for (int k = 0; k < 8; k++) {
                    uint32_t r = sd_hash(i, k, 7);
                    float fall = fmodf(KT[i] * 3.0f + (float)(r % 100) / 100.0f, 1.0f);
                    sd_px(f, sx + (int)(r % (uint32_t)W2), hy + SD_TILE + (int)(fall * (float)(H2 - (int)KY[i] - SD_TILE)), (uint8_t)(R_STONE + 10), 20);
                }
            break;
        }
        case SDT_TOMB: {
            int tx = (int)floorf(KTX[i]) - camx, ty = (int)floorf(KTY[i]) - SD_TILE - camy;
            sd_draw_tile(f, side_tile[ST_TOMB_L], tx, ty, 17, 1.0f, 0); sd_draw_tile(f, side_tile[ST_TOMB_R], tx + SD_TILE, ty, 17, 1.0f, 0);
            break;
        }
        case SDT_BELT: {
            int fr = ((int)floorf(KRUN[i] / 4.0f) % 4 + 4) % 4;
            for (int x = 0; x < t->w; x++) sd_draw_tile(f, side_tile[ST_BELT0 + fr], sx + x * SD_TILE, sy, SD.st[i] ? 17 : 13, 1.0f, 0);
            break;
        }
        default: break;
        }
    }
}

/* ---- things to dodge (side_dodge.c), drafts for the owner's sheet: each drawn from its own few lines, turned to its way ---- */
static void dg_tile_shift(Frame *f, const uint8_t *t, int sx, int sy, int ox, int oy, int light) {   /* a tile slid by (ox, oy), kept in its own square */
    for (int y = 0; y < STS; y++) for (int x = 0; x < STS; x++) {
        int dx = x + ox, dy = y + oy;
        if (dx < 0 || dy < 0 || dx >= STS || dy >= STS) continue;
        uint8_t c = t[y * STS + x];
        if (c != C_CLEAR) sd_px(f, sx + dx, sy + dy, c, light);
    }
}
static uint8_t dg_spout_px(float dx, float dy, float ux, float uy, float glow) {   /* a round stone boss in the wall, a mouth on its way */
    float r = sqrtf(dx * dx + dy * dy);
    if (r > 7.2f) return C_CLEAR;
    float mx = dx - ux * 3.6f, my = dy - uy * 3.6f;
    if (mx * mx + my * my <= 5.0f) return glow > 0.0f ? (uint8_t)(R_FLAME + clampi((int)(4.0f + glow * 11.0f) - (int)(sqrtf(mx * mx + my * my) * 2.0f), 0, 15)) : (uint8_t)(R_STONE + 1);
    if (mx * mx + my * my <= 8.0f) return (uint8_t)(R_STONE + 4);   /* the mouth's lip */
    if (r > 6.0f) return (uint8_t)(R_STONE + 5);                   /* its rim */
    return (uint8_t)(R_STONE + clampi(9 + (int)((-dx - dy) / 4.0f), 6, 12));
}
static uint8_t dg_nozzle_px(float u, float v, float glow) {        /* an iron nozzle on a plate, its mouth at the tile's edge */
    float a = fabsf(v);
    if (u >= 5.5f && u <= 7.5f && a <= 3.2f) return glow > 0.0f && a <= 1.6f ? (uint8_t)(R_FLAME + clampi((int)(6.0f + glow * 9.0f), 0, 15)) : (uint8_t)(R_IRON + 5);
    if (u >= -4.0f && u < 5.5f && a <= 2.2f) return (uint8_t)(R_IRON + (v < -1.0f ? 12 : v > 1.0f ? 6 : 9));
    if (u >= -7.5f && u < -4.0f && a <= 6.5f) return (uint8_t)(R_IRON + (a > 5.5f ? 4 : (((int)(v + 8.0f)) % 4 == 0 ? 5 : 7)));
    return C_CLEAR;
}
static uint8_t dg_bellows_px(float u, float v, float sq) {         /* a bellows: boards, a leather bag between, a brass nozzle on its way */
    float a = fabsf(v);
    if (u >= 3.5f && u <= 7.8f && a <= 1.4f) return (uint8_t)(R_GOLD + (u > 6.8f ? 4 : v < 0.0f ? 11 : 7));
    if (u < -7.8f || u >= 3.5f) return C_CLEAR;
    float w = 1.6f + (3.5f - u) * 0.62f * (1.0f - 0.38f * sq);     /* the boards' spread, squeezed as it blows */
    if (u < -5.8f) return a >= w - 1.4f && a <= w + 0.8f ? (uint8_t)(R_WOOD + 10) : C_CLEAR;   /* the handles */
    if (a > w) return C_CLEAR;
    if (a > w - 1.4f) return (uint8_t)(R_WOOD + (v < 0.0f ? 13 : 10));
    return (uint8_t)(R_SKIN + (((int)floorf(u + 8.0f)) % 3 == 0 ? 4 : 8));   /* the leather, pleated */
}
static void dg_ball(Frame *f, float x, float y, float vx, float vy) {   /* a fireball with its tail, as the dead's */
    float n = hypotf(vx, vy), tx = n > 1.0f ? vx / n : 0.0f, ty = n > 1.0f ? vy / n : 0.0f;
    for (int k = 3; k >= 1; k--) sd_blob(f, x - tx * 2.4f * (float)k, y - ty * 2.4f * (float)k, DG_BALL_R * (1.0f - 0.25f * (float)k), R_FLAME, 12 - k * 2);
    sd_blob(f, x, y, DG_BALL_R, R_FLAME, 15);
}
static void sd_draw_dodge(Frame *f, int camx, int camy) {
    const SdLevel *L = SD.L;
    for (int i = 0; i < L->nth; i++) {
        const SdThing *t = &L->th[i];
        int sx = t->x * SD_TILE - camx, sy = t->y * SD_TILE - camy;
        float cx = dg_cx(t), cy = dg_cy(t);
        switch (t->kind) {
        case SDT_SPOUT: {
            float ux = cosf(DGA[i]), uy = -sinf(DGA[i]), glow = DGP[i] == 1 ? clampf(DGT[i] / fmaxf(t->f[3], 0.05f), 0.0f, 1.0f) : 0.0f;
            int light = sd_lit(cx, cy, 18, 1.0f);
            for (int y = 0; y < STS; y++) for (int x = 0; x < STS; x++) sd_px(f, sx + x, sy + y, dg_spout_px((float)x - 7.5f, (float)y - 7.5f, ux, uy, glow), light);
            break;
        }
        case SDT_LEAP:
            if (DGP[i] == 1)                                       /* bubbling where it will come from */
                for (int k = 0; k < 5; k++) {
                    uint32_t r = sd_hash(i, k, 3);
                    float up = fmodf(DGT[i] * 2.5f + (float)(r % 100) / 100.0f, 1.0f);
                    sd_px(f, sx + 3 + (int)(r % 10), sy + 10 - (int)(up * 7.0f), (uint8_t)(R_FLAME + 8 + (int)((r >> 8) % 6)), 24);
                }
            else if (DGP[i] == 2 && DGY[i] > 0.0f) dg_ball(f, cx, cy - DGY[i], 0.0f, -DGV[i]);
            break;
        case SDT_WHEEL: {
            for (int k = 0; k < t->a * 2; k++) {
                float x, y; dg_wheel_ball(t, i, k, &x, &y);
                float r = 8.0f * (float)(k + 1), w = (float)DGW[i] * (SD.st[i] ? 1.0f : 0.0f);
                dg_ball(f, x, y, sinf(DGA[i]) * r * w * -1.0f, cosf(DGA[i]) * r * w * -1.0f);
            }
            int light = sd_lit(cx, cy, 18, 1.0f);                  /* the hub, iron, over the bar's root */
            for (int y = -3; y <= 3; y++) for (int x = -3; x <= 3; x++) {
                int d2 = x * x + y * y;
                if (d2 <= 10) sd_px(f, (int)cx - camx + x, (int)cy - camy + y, (uint8_t)(R_IRON + (d2 <= 2 ? 12 : d2 <= 5 ? 9 : 5) - (x + y > 2 ? 2 : 0)), light);
            }
            break;
        }
        case SDT_JUT: {
            static const int TILE4[4] = { ST_SPIKES, ST_SPIKES_DN, ST_SPIKES_L, ST_SPIKES_R };
            int hide = (int)lroundf((1.0f - fminf(DGE[i], 1.0f)) * 11.0f);
            int ox = t->a == 2 ? hide : t->a == 3 ? -hide : 0, oy = t->a == 0 ? hide : t->a == 1 ? -hide : 0;
            for (int k = 0; k < t->w * t->h; k++) {
                int tx = sx + (t->a < 2 ? k * SD_TILE : 0), ty = sy + (t->a < 2 ? 0 : k * SD_TILE);
                int light = sd_lit((float)(tx + camx + 8), (float)(ty + camy + 8), 18, 1.0f);
                if (DGE[i] > 0.02f) dg_tile_shift(f, side_tile[TILE4[t->a]], tx, ty, ox, oy, light);
                for (int s2 = 0; s2 < 3; s2++) {                    /* the slits they come from, in the stone's face */
                    int p = 3 + s2 * 5;
                    for (int q = 0; q < 2; q++) {
                        int px = t->a == 0 || t->a == 1 ? tx + p + q : t->a == 2 ? tx + 15 : tx;
                        int py = t->a == 0 ? ty + 15 : t->a == 1 ? ty : ty + p + q;
                        sd_px(f, px, py, (uint8_t)(R_STONE + 1), light);
                    }
                }
            }
            break;
        }
        case SDT_FLAME: {
            static const int AX[4] = { 1, 0, -1, 0 }, AY[4] = { 0, -1, 0, 1 };
            float ux = (float)AX[t->a], uy = (float)AY[t->a];
            float glow = DGP[i] == 1 ? clampf(DGT[i] / fmaxf(t->f[3], 0.05f), 0.0f, 1.0f) * (0.6f + 0.4f * sinf(SD.t * 40.0f)) : DGP[i] == 2 ? 1.0f : 0.0f;
            int light = sd_lit(cx, cy, 18, 1.0f);
            for (int y = 0; y < STS; y++) for (int x = 0; x < STS; x++) {
                float dx = (float)x - 7.5f, dy = (float)y - 7.5f;
                sd_px(f, sx + x, sy + y, dg_nozzle_px(dx * ux + dy * uy, -dx * uy + dy * ux, glow), light);
            }
            float len = DGE[i], bx = cx + ux * 8.0f, by = cy + uy * 8.0f;
            if (DGP[i] == 1)                                       /* sputtering: a few sparks at the mouth */
                for (int k = 0; k < 4; k++) {
                    uint32_t r = sd_hash(i, k, (int)(SD.t * 20.0f));
                    float d = (float)(r % 7), sp = (float)((int)((r >> 4) % 7) - 3);
                    sd_px(f, (int)(bx + ux * d - uy * sp) - camx, (int)(by + uy * d + ux * sp) - camy, (uint8_t)(R_FLAME + 10 + (int)((r >> 8) % 6)), 24);
                }
            for (float d = 0.0f; d < len; d += 1.0f) {             /* the flame: thin at the nozzle, wider and redder out, flickering */
                float k = d / fmaxf(len, 1.0f), hw = 1.5f + 4.0f * fminf(1.0f, d / 40.0f) * (1.0f - fmaxf(0.0f, (d - len + 8.0f) / 8.0f) * 0.7f);
                int hwi = (int)ceilf(hw);
                for (int v = -hwi; v <= hwi; v++) {
                    uint32_t r = sd_hash((int)d, v, (int)(SD.t * 24.0f) + i);
                    float edge = fabsf((float)v) / hw + (float)(r % 100) / 300.0f;
                    if (edge > 1.0f) continue;
                    int c = 15 - (int)(edge * 7.0f) - (int)(k * 4.0f) - (int)((r >> 8) % 2);
                    sd_px(f, (int)(bx + ux * d - uy * (float)v) - camx, (int)(by + uy * d + ux * (float)v) - camy, (uint8_t)(R_FLAME + clampi(c, 3, 15)), 24);
                }
            }
            break;
        }
        case SDT_BELLOWS: {
            float ux, uy; dg_way(t->a, &ux, &uy);
            float sq = DGE[i] * (0.5f + 0.5f * sinf(SD.t * 14.0f));
            int light = sd_lit(cx, cy, 21, 1.0f);
            for (int y = 0; y < STS; y++) for (int x = 0; x < STS; x++) {
                float dx = (float)x - 7.5f, dy = (float)y - 7.5f;
                sd_px(f, sx + x, sy + y, dg_bellows_px(dx * ux + dy * uy, -dx * uy + dy * ux, sq), light);
            }
            break;
        }
        default: break;
        }
    }
}
static void sd_dodge_lights(void) {
    const SdLevel *L = SD.L;
    for (int i = 0; i < L->nth; i++) {
        const SdThing *t = &L->th[i];
        float cx = dg_cx(t), cy = dg_cy(t);
        if (t->kind == SDT_LEAP && DGP[i] == 2) sd_light(cx, cy - DGY[i], 48.0f, 6.0f);
        else if (t->kind == SDT_WHEEL) sd_light(cx, cy, 16.0f * (float)t->a + 24.0f, 6.0f);
        else if (t->kind == SDT_SPOUT && DGP[i] == 1) sd_light(cx, cy, 36.0f, 4.0f * DGT[i] / fmaxf(t->f[3], 0.05f));
        else if (t->kind == SDT_FLAME && DGE[i] > 1.0f) {
            static const int AX[4] = { 1, 0, -1, 0 }, AY[4] = { 0, -1, 0, 1 };
            for (float d = 8.0f; d < DGE[i] + 8.0f; d += 32.0f) sd_light(cx + (float)AX[t->a] * d, cy + (float)AY[t->a] * d, 52.0f, 7.0f);
        }
    }
}

/* ---- the works (side_works.c) ---- */
static int sd_el_ramp(int el) { return el == EL_FIRE ? R_FLAME : el == EL_FROST ? R_GHOST : el == EL_LIGHT ? R_GLOW : el == EL_POISON ? R_MOSS : el == EL_SPIRIT ? R_PURPLE : R_BONE; }
static void sd_draw_fx(Frame *f, int camx, int camy);
static void sd_draw_works(Frame *f, int camx, int camy) {
    const SdLevel *L = SD.L;
    for (int i = 0; i < L->nth; i++) {
        const SdThing *t = &L->th[i];
        int x0 = t->x * SD_TILE - camx, y0 = t->y * SD_TILE - camy;
        if (t->kind == SDT_CURRENT && SD.st[i]) {                  /* water running: its body, and streaks going its way */
            int ramp = (t->flags & SDF_POISON) ? R_MOSS : R_GHOST, W2 = t->w * SD_TILE, H2 = t->h * SD_TILE;
            float n = hypotf((float)t->a, (float)t->b), run = SD.t * t->f[0] * SD_TILE;
            for (int y = 0; y < H2; y++) for (int x = 0; x < W2; x++) {
                if (((x + y) & 1) && !(t->flags & SDF_POISON)) continue;   /* clear water: half the pixels, the wall showing through */
                float along = ((float)x * (float)t->a + (float)y * (float)t->b) / n - run, across = ((float)x * -(float)t->b + (float)y * (float)t->a) / n;
                int streak = ((int)floorf(along / 6.0f + (float)(sd_hash((int)floorf(across / 3.0f), i, 0) % 5)) % 5) == 0;
                sd_px(f, x0 + x, y0 + y, (uint8_t)(ramp + (streak ? 13 : 7 + (int)(sd_hash(x, y, i) % 2))), 22);
            }
        } else if (t->kind == SDT_GATE) {                          /* iron bars, risen as far as it has opened */
            int W2 = t->w * SD_TILE, foot = (int)((float)(t->h * SD_TILE) * (1.0f - SD.gk[i]) + 0.5f);
            for (int y = 0; y < foot; y++) for (int x = 1; x < W2; x += 4) {
                sd_px(f, x0 + x, y0 + y, (uint8_t)(R_IRON + 11), sd_lit((float)(t->x * SD_TILE + x), (float)(t->y * SD_TILE + y), 16, 1.0f));
                sd_px(f, x0 + x + 1, y0 + y, (uint8_t)(R_IRON + 6), sd_lit((float)(t->x * SD_TILE + x), (float)(t->y * SD_TILE + y), 16, 1.0f));
            }
            for (int y = 3; y < foot; y += 8) for (int x = 0; x < W2; x++) sd_px(f, x0 + x, y0 + y, (uint8_t)(R_IRON + 8), 18);
            if (foot > 0) for (int x = 1; x < W2; x += 4) sd_px(f, x0 + x, y0 + foot, (uint8_t)(R_IRON + 13), 20);   /* the points */
        } else if (t->kind == SDT_PLATE) {                         /* a flagstone in the floor's top, sunk while pressed */
            int down = sd_pressed(i) ? 2 : 0, top = y0 + SD_TILE - 3 + down;
            for (int x = 2; x < 14; x++) for (int y = 0; y < 3 - down; y++) sd_px(f, x0 + x, top + y, (uint8_t)(R_STONE + (y == 0 ? 12 : 8) - (x == 2 || x == 13)), 18);
            if (down) for (int x = 4; x < 12; x++) sd_px(f, x0 + x, top - 1, (uint8_t)(R_GOLD + 9), 24);
        }
    }
    for (int h = 0; h < L->nhz; h++) {                            /* the traps, each in its own shape */
        int ph = SD.hz_ph[h];
        if (!ph || sd_fx_kind(L->hz[h].kind)) continue;          /* (run I's that pour and drift: sd_draw_fx) */
        const SdHaz *z = &L->hz[h];
        int ramp = z->kind == HZ_VOID ? R_PURPLE : z->kind == HZ_ASH ? R_STONE : sd_el_ramp(z->el);
        float w = sd_hz_warn(z), k = SD.hz_k[h];
        for (int c = 0; c < SD.hz_n[h]; c++) {
            int cx, cy;
            if (!sd_hz_cell(z, SD.hz_at[h] + c, &cx, &cy)) continue;
            int x0 = cx * SD_TILE - camx, y0 = cy * SD_TILE - camy, n = SD.hz_n[h];
            switch (z->fam) {
            case HZF_FALL:
                if (ph == 1) {                                     /* grit sifting down, a shadow gathering */
                    for (int d = 0; d < 6; d++) { int dx = (int)(sd_hash(d, c, h) % 14) + 1, dy = (int)(fmodf(k * 60.0f + (float)(sd_hash(d, h, c) % 40), 40.0f)) - 24; sd_px(f, x0 + dx, y0 + dy, (uint8_t)(R_STONE + 9), 20); }
                    int sw = (int)(k / w * 6.0f);
                    for (int x = 8 - sw; x < 8 + sw; x++) sd_px(f, x0 + x, y0 + SD_TILE - 1, 0, 0);
                } else {                                           /* down: a block falling, then rubble lying */
                    int fy = k < 0.15f ? (int)(-30.0f + k / 0.15f * 30.0f) : 0;
                    for (int y = 6; y < SD_TILE; y++) for (int x = 3; x < 13; x++) {
                        if (fy == 0 && y < 10 + (int)(sd_hash(x, c, h) % 3)) continue;
                        sd_px(f, x0 + x, y0 + y + fy, (uint8_t)(ramp + 6 + (int)(sd_hash(x, y, h) % 5)), sd_lit((float)(cx * SD_TILE + x), (float)(cy * SD_TILE + y), 16, 1.0f));
                    }
                }
                break;
            case HZF_LINE: {
                float lit = ph == 1 ? k / w * (float)n - (float)c : 1.0f;   /* the cracks wake one by one, in their order */
                if (lit <= 0.0f) break;
                for (int x = 0; x < SD_TILE; x++) if ((sd_hash(x, c, h) % 3) == 0 || x % 5 == 2) sd_px(f, x0 + x, y0 + SD_TILE - 1 - (int)(sd_hash(x, h, c) % 2), (uint8_t)(ramp + clampi((int)(6.0f + 8.0f * fminf(1.0f, lit)), 0, 15)), 24);
                if (ph == 2 || ph == 5) {                          /* the burst: a sheet of its element up from the cracks; embers after */
                    int tall = ph == 2 ? 22 : 6;
                    for (int y = 0; y < tall; y++) for (int x = 1; x < 15; x++) {
                        uint32_t hh = sd_hash(x, y + (int)(SD.t * 30.0f), c * 31 + h);
                        if (hh % (ph == 2 ? 3 : 9)) continue;
                        sd_px(f, x0 + x, y0 + SD_TILE - 1 - y, (uint8_t)(ramp + 15 - y / 3), 24);
                    }
                }
                break;
            }
            case HZF_CREEP: {                                      /* a sheen, cell by cell in its order, settled; drained back */
                float share = ph == 4 ? fmaxf(0.0f, 1.0f - k / (0.22f * (float)n)) : fminf(1.0f, k / (0.22f * (float)n));
                if ((float)c >= share * (float)n) break;
                for (int y = SD_TILE - 4; y < SD_TILE; y++) for (int x = 0; x < SD_TILE; x++)
                    if (((x + y + (int)(SD.t * 4.0f)) % 3) || y > SD_TILE - 3) sd_px(f, x0 + x, y0 + y, (uint8_t)(ramp + (y == SD_TILE - 4 ? 13 : 8)), 22);
                if (sd_hash(c, (int)(SD.t * 3.0f), h) % 4 == 0) sd_px(f, x0 + 5 + (int)(sd_hash(c, h, 1) % 6), y0 + SD_TILE - 6, (uint8_t)(ramp + 14), 24);
                break;
            }
            case HZF_CLOUD: {                                      /* gathering, hanging, lifting */
                float d = ph == 1 ? k / w * 0.35f : ph == 2 ? 0.75f : fmaxf(0.0f, 0.75f - k / 0.8f * 0.75f);
                for (int y = 0; y < SD_TILE; y++) for (int x = 0; x < SD_TILE; x++) {
                    uint32_t hh = sd_hash(x + (int)(SD.t * 9.0f), y - (int)(SD.t * 5.0f), c + h * 17);
                    if ((float)(hh % 100) >= d * 100.0f) continue;
                    sd_px(f, x0 + x, y0 + y, (uint8_t)(ramp + 5 + (int)(hh % 6)), 22);
                }
                break;
            }
            }
        }
    }
    sd_draw_fx(f, camx, camy);
}

/* ---- 2e: run I's traps, each with its sign while idle, and what they pour and breathe ---- */
static void sd_fx_line(Frame *f, float x0, float y0, float x1, float y1, uint8_t a, uint8_t b) {   /* a chain: links of two shades */
    int n = (int)fmaxf(fabsf(x1 - x0), fabsf(y1 - y0)) + 1;
    for (int k = 0; k <= n; k++) {
        float u = (float)k / (float)n, wx = x0 + (x1 - x0) * u, wy = y0 + (y1 - y0) * u;
        sd_px(f, (int)floorf(wx - SD.camx), (int)floorf(wy - SD.camy), ((int)(wx + wy) >> 1) & 1 ? a : b, sd_lit(wx, wy, 22, 1.0f));
    }
}
static void sd_draw_fx(Frame *f, int camx, int camy) {
    const SdLevel *L = SD.L;
    for (int i = 0; i < L->nth; i++) {
        const SdThing *t = &L->th[i];
        if (t->kind != SDT_HAZ) continue;
        int h = t->a, ph = SD.hz_ph[h], sx = t->x * SD_TILE - camx, sy = t->y * SD_TILE - camy;
        const SdHaz *z = &L->hz[h];
        float wx = (float)(t->x * SD_TILE) + 8.0f, wy = (float)(t->y * SD_TILE) + 8.0f;
        switch (z->kind) {
        case HZ_ROCK:                                              /* a crack in the roof over each cell, always; rubble where it fell */
            for (int c = 0; c < z->nc; c++) {
                int x, y; sd_hz_cell(z, c, &x, &y);
                int top = y; while (top > 0 && !sd_solid(x, top - 1) && y - top < 10) top--;
                if (top > 0 && sd_solid(x, top - 1)) {
                    int bx = x * SD_TILE - camx, by = top * SD_TILE - camy;
                    for (int k = 0; k < 14; k++) {                 /* a jagged seam along the roof's underside, and two bits hanging */
                        int px = 1 + k, py = -1 - (int)(sd_hash(k, x, top) % 3);
                        if (sd_hash(k, top, x) % 4) { sd_px(f, bx + px, by + py, 0, 0); sd_px(f, bx + px, by + py - 1, (uint8_t)(R_STONE + 13), 22); }
                    }
                    for (int q = 0; q < 3; q++) { sd_px(f, bx + 5, by + q, (uint8_t)(R_STONE + 12 - q * 2), 22); if (q < 2) sd_px(f, bx + 11, by + q, (uint8_t)(R_STONE + 11 - q * 2), 22); }   /* bits hanging loose */
                }
                if (FX.rubble[z->c0 + c]) {                        /* the rubble on the floor, walked through */
                    int bx = x * SD_TILE - camx, by = y * SD_TILE - camy;
                    for (int k = 0; k < 11; k++) {
                        int px = 1 + (int)(sd_hash(k, x, y) % 14), hgt = 1 + (int)(sd_hash(y, k, x) % 3);
                        for (int q = 0; q < hgt; q++) for (int r = 0; r < 2; r++) sd_px(f, bx + px + r, by + SD_TILE - 1 - q, (uint8_t)(R_STONE + 8 + (int)(sd_hash(k, q, r) % 6) - (q == 0 ? 0 : 1)), sd_lit(wx, wy, 22, 1.0f));
                    }
                }
            }
            break;
        case HZ_VOTIVE: {                                          /* an iron sconce on the wall; its candle tips the painted way and pours */
            float a = FX.tip[h] * (0.6f + 0.25f * (float)imin(4, FX.vn[h])) * (float)FX.vdir[h];
            int lt = sd_lit(wx, wy, 24, 1.0f), bx = sx + 8, by = sy + 10;
            for (int y = -2; y <= 4; y++) for (int x = -1; x <= 0; x++) sd_px(f, bx - 4 * FX.vdir[h] + x, by + y, (uint8_t)(R_IRON + 9 + x), lt);   /* the plate on the wall */
            for (int x = -3; x <= 3; x++) sd_px(f, bx + x, by + 1, (uint8_t)(R_IRON + 11), lt);   /* the cup it stands in */
            for (int x = -2; x <= 2; x++) sd_px(f, bx + x, by + 2, (uint8_t)(R_IRON + 8), lt);
            for (int v = 0; v < 9; v++) for (int u = -1; u <= 1; u++) {   /* the candle, turned on its foot */
                float px = (float)u * cosf(a) + (float)v * sinf(a), py = (float)u * sinf(a) - (float)v * cosf(a);
                sd_px(f, bx + (int)lroundf(px), by + (int)lroundf(py), (uint8_t)(R_BONE + (u < 0 ? 13 : u > 0 ? 9 : 11) - (v > 6 && ph == 2 ? 3 : 0)), lt);
            }
            if (FX.tip[h] < 0.6f) {                                /* lit while it stands: the sign it is there */
                float fx = (float)bx + sinf(a) * 10.5f, fy = (float)by - cosf(a) * 10.5f;
                int fl = (int)(SD.t * 10.0f + (float)h) % 3;
                sd_px(f, (int)fx, (int)fy, (uint8_t)(R_FLAME + 15), 31); sd_px(f, (int)fx, (int)fy - 1, (uint8_t)(R_FLAME + 12), 31);
                if (fl) sd_px(f, (int)fx, (int)fy - 2, (uint8_t)(R_FLAME + 8), 31);
            }
            break;
        }
        case HZ_BREATH:                                            /* the crypt's slab, as a tile; its seam lit as it cracks */
            sd_draw_tile(f, side_tile[ph ? ST_HZ_SLAB_OPEN : ST_HZ_SLAB], sx, sy, 21, 1.0f, 0);
            break;
        case HZ_COLD:                                              /* the crypt's cold crack, as a tile; frost glinting on it */
            sd_draw_tile(f, side_tile[ST_HZ_COLD], sx, sy, 21, 1.0f, 0);
            for (int k = 0; k < 3; k++) if (sd_hash(k, (int)(SD.t * 4.0f), h) % 3 == 0) sd_px(f, sx + 3 + (int)(sd_hash(k, h, 7) % 10), sy + 3 + (int)(sd_hash(h, k, 9) % 10), (uint8_t)(R_GHOST + 15), 31);
            break;
        case HZ_RELIQ: {                                           /* the crypt's reliquary on its plinth; its reach marked on the floor */
            int open = ph == 1 || ph == 2;
            sd_draw_spr(f, open ? SP_RELIQ_O : SP_RELIQ, sx + 8, sy + SD_TILE, 0, sd_lit(wx, wy, 23, 1.0f), 0);
            int r = (int)(sd_fx_radial(z) * SD_TILE + 8.0f);
            for (int d = -r; d <= r; d += 3) if (abs(d) > r - 4 || (abs(d) % 6 == 0 && sd_hash(d, h, 3) % 2))
                sd_px(f, sx + 8 + d, sy + SD_TILE - 1, (uint8_t)(R_PURPLE + (open ? 13 : 8)), open ? 31 : 20);
            break;
        }
        case HZ_BILE:                                              /* run II's: the crypt's grate, as a tile */
            sd_draw_tile(f, side_tile[ST_HZ_GRATE], sx, sy, 21, 1.0f, 0); break;
        case HZ_SLUICE:                                            /* the sluice gate, shut; thrown up in its turn */
            sd_draw_tile(f, side_tile[ph == 2 ? ST_HZ_SLUICE_OPEN : ST_HZ_SLUICE], sx, sy, 21, 1.0f, 0); break;
        case HZ_SAINT:                                             /* the saint in her alcove; her eyes alight as she weeps */
            sd_draw_tile(f, side_tile[ph ? ST_HZ_SAINT_LIT : ST_HZ_SAINT], sx, sy, 21, 1.0f, 0); break;
        case HZ_GALV: {                                            /* standing water over its cells, always; aglow in its warning; the bolt */
            for (int c = 0; c < z->nc; c++) {
                int x, y; sd_hz_cell(z, c, &x, &y);
                int bx = x * SD_TILE - camx, by = y * SD_TILE - camy;
                for (int yy = 9; yy < SD_TILE; yy++) for (int xx = 0; xx < SD_TILE; xx++) {
                    if (((xx + yy) & 1) && yy > 9) continue;       /* half the pixels, the wall behind showing through */
                    uint32_t hh = sd_hash(xx + (int)(SD.t * 6.0f), yy, c);
                    int top = yy == 9, glow = ph == 1 ? (hh % 3 == 0) : ph == 2;
                    sd_px(f, bx + xx, by + yy, glow ? (uint8_t)(R_GLOW + 11 + (int)(hh % 5)) : (uint8_t)(R_GHOST + (top ? 12 : 6 + (int)(hh % 3))), glow ? 31 : 22);
                }
                if (!ph && sd_hash(c, (int)(SD.t * 2.0f), h) % 7 == 0) sd_px(f, bx + 3 + (int)(sd_hash(c, h, 1) % 10), by + 9, (uint8_t)(R_GLOW + 14), 31);   /* a glint now and then */
            }
            if (FX.bolt[h] > 0.0f && z->nc) {                      /* a jagged bolt down from the roof into the first cell */
                int x = 0, y = 0; sd_hz_cell(z, 0, &x, &y);
                int top = y; while (top > 0 && !sd_solid(x, top - 1) && y - top < 12) top--;
                int px = x * SD_TILE + 8 - camx;
                for (int yy = top * SD_TILE; yy < y * SD_TILE + 10; yy++) {
                    px += (int)(sd_hash(yy / 3, (int)(SD.t * 30.0f), h) % 3) - 1;
                    sd_px(f, px, yy - camy, (uint8_t)C_WHITE, 31); sd_px(f, px + 1, yy - camy, (uint8_t)(R_GLOW + 13), 31);
                }
            }
            break;
        }
        case HZ_SILT:                                              /* a mud floor over its cells, always; bubbling as it wakes */
            for (int c = 0; c < z->nc; c++) {
                int x, y; sd_hz_cell(z, c, &x, &y);
                int bx = x * SD_TILE - camx, by = y * SD_TILE - camy;
                for (int yy = 12; yy < SD_TILE; yy++) for (int xx = 0; xx < SD_TILE; xx++)
                    sd_px(f, bx + xx, by + yy, (uint8_t)(R_WOOD + 4 + (int)(sd_hash(xx, yy, c) % 3) + (yy == 12 ? 3 : 0)), sd_lit(wx, wy, 20, 1.0f));
                if (sd_hash(c, (int)(SD.t * (ph ? 6.0f : 1.5f)), h) % 3 == 0) {
                    int bxx = bx + 3 + (int)(sd_hash(c, (int)(SD.t * 2.0f), 5) % 10);
                    sd_px(f, bxx, by + 11, (uint8_t)(R_GOLD + 7), 22); sd_px(f, bxx + 1, by + 11, (uint8_t)(R_GOLD + 9), 22);
                }
            }
            break;
        case HZ_SNARE:                                             /* a web across its cells, just to be made out; gone a while once torn */
            if (FX.web[h] > 0.0f) break;
            for (int c = 0; c < z->nc; c++) {
                int x, y; sd_hz_cell(z, c, &x, &y);
                int bx = x * SD_TILE - camx, by = y * SD_TILE - camy;
                for (int k = 0; k < 16; k++) {                     /* strands corner to corner and across, a hub in the middle */
                    sd_px(f, bx + k, by + k, (uint8_t)(R_BONE + 8), 18); sd_px(f, bx + 15 - k, by + k, (uint8_t)(R_BONE + 8), 18);
                    if (k % 2 == 0) { sd_px(f, bx + 8, by + k, (uint8_t)(R_BONE + 7), 16); sd_px(f, bx + k, by + 8, (uint8_t)(R_BONE + 7), 16); }
                }
                for (int a = 0; a < 24; a++) { float r = 5.0f, an = (float)a * 0.2618f; sd_px(f, bx + 8 + (int)lroundf(cosf(an) * r), by + 8 + (int)lroundf(sinf(an) * r), (uint8_t)(R_BONE + 9), 18); }
            }
            break;
        default: break;
        }
    }
    for (int k = 0; k < FX.nc; k++) {                              /* the censers: the hook, the chain as it hangs, the bowl */
        const SdCenser *c = &FX.c[k];
        sd_px(f, (int)c->px - camx - 1, (int)c->py - camy - 2, (uint8_t)(R_IRON + 9), 16); sd_px(f, (int)c->px - camx, (int)c->py - camy - 2, (uint8_t)(R_IRON + 11), 16);
        for (int l = 0; l < SDC_LINKS; l++) sd_fx_line(f, c->lx[l], c->ly[l], c->lx[l + 1], c->ly[l + 1], (uint8_t)(R_IRON + 13), (uint8_t)(R_IRON + 9));
        int bx = (int)floorf(c->bx) - camx, by = (int)floorf(c->by) - camy, lt = sd_lit(c->bx, c->by, 24, 1.0f);
        for (int y = 0; y < 7; y++) for (int x = -6; x <= 6; x++) {   /* the bowl: iron, rounded under, a rim */
            if (x * x * 4 + (y - 1) * (y - 1) * 10 > 170 || (y == 0 && abs(x) > 5)) continue;
            sd_px(f, bx + x, by + y, (uint8_t)(R_IRON + (y == 0 ? 12 : 9 - y + (x < 0))), lt);
        }
        for (int x = -4; x <= 4; x++) if ((x + (int)(SD.t * 8.0f)) % 3) sd_px(f, bx + x, by - 1, (uint8_t)(R_FLAME + 10 + (x & 3)), 31);   /* its coals */
        sd_px(f, bx, by - 2, (uint8_t)(R_IRON + 12), lt);
    }
    for (int k = 0; k < FX.n; k++) {                               /* the particles */
        const SdPart *p = &FX.p[k];
        int px = (int)floorf(p->x) - camx, py = (int)floorf(p->y) - camy;
        float left = p->life - p->age;
        uint32_t hh = sd_hash(k, (int)(p->age * 20.0f), p->kind);
        if (left < 1.0f && (float)(hh % 100) > left * 100.0f) continue;   /* thinning as it goes */
        switch (p->kind) {
        case PK_WAX: {
            uint8_t c = p->heat > 0.6f ? (uint8_t)(R_FLAME + 9 + (int)(p->heat * 6.0f)) : p->heat > 0.3f ? (uint8_t)(R_WARM + 10 + (int)(p->heat * 8.0f)) : (uint8_t)(R_BONE + 9 + (int)(hh % 2));
            int lt = sd_lit(p->x, p->y, 24, 1.0f);
            sd_px(f, px - 1, py - 1, c, lt); sd_px(f, px, py - 1, c, lt); sd_px(f, px - 1, py, c, lt); sd_px(f, px, py, c, lt);
            break;
        }
        case PK_VAPOUR:
            for (int q = 0; q < 5; q++) { static const int O[5][2] = { { 0, 0 }, { 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 } }; if (q && (hh >> q) % 3) continue;
                sd_px(f, px + O[q][0], py + O[q][1], (uint8_t)(p->harm ? R_MOSS + 8 + (int)(hh % 3) : R_STONE + 10), 26); }
            break;
        case PK_RIME: sd_px(f, px, py, (uint8_t)(R_GHOST + 11 + (int)(hh % 5)), 26); if (p->rest && hh % 3 == 0) sd_px(f, px + 1, py, (uint8_t)(R_GHOST + 13), 26); break;
        case PK_HAZE: sd_px(f, px, py, (uint8_t)(R_PURPLE + (p->harm ? 11 : 8) + (int)(hh % 4)), p->harm ? 31 : 24); if (p->harm && hh % 2) sd_px(f, px + 1, py, (uint8_t)(R_PURPLE + 9), 24); break;
        case PK_SMOKE: if (hh % 4) sd_px(f, px, py, (uint8_t)(R_STONE + 10 + (int)(hh % 3)), 24); if (p->age > 0.3f && hh % 3 == 0) sd_px(f, px + 1, py - 1, (uint8_t)(R_STONE + 9), 22); break;
        case PK_GRIT: sd_px(f, px, py, (uint8_t)(R_STONE + 10), 18); break;
        case PK_BILE: { int lt = sd_lit(p->x, p->y, 24, 1.0f); uint8_t c = (uint8_t)(R_MOSS + (p->harm ? 9 : 7) + (int)(hh % 3));
            sd_px(f, px - 1, py - 1, c, lt); sd_px(f, px, py - 1, c, lt); sd_px(f, px - 1, py, c, lt); sd_px(f, px, py, c, lt); break; }
        case PK_WATER: { int lt = sd_lit(p->x, p->y, 24, 1.0f); uint8_t c = p->rest ? (uint8_t)(R_GHOST + 8 + (int)(hh % 3)) : (uint8_t)(R_GHOST + 12 + (int)(hh % 4));
            sd_px(f, px - 1, py - 1, c, lt); sd_px(f, px, py - 1, (uint8_t)(R_GHOST + 14), lt); sd_px(f, px - 1, py, c, lt); sd_px(f, px, py, c, lt); break; }
        case PK_GAS:
            for (int q = 0; q < 5; q++) { static const int O[5][2] = { { 0, 0 }, { 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 } }; if (q && (hh >> q) % 3) continue;
                sd_px(f, px + O[q][0], py + O[q][1], (uint8_t)(p->harm ? R_GOLD + 6 + (int)(hh % 3) : R_WOOD + 8), 24); }
            break;
        case PK_FLAME: sd_px(f, px, py, (uint8_t)(R_FLAME + 9 + (int)(hh % 7)), 31); sd_px(f, px, py - 1, (uint8_t)(R_FLAME + 12), 31); if (hh % 2) sd_px(f, px + 1, py, (uint8_t)(R_FLAME + 10), 31); break;
        case PK_TEAR: { int lt = sd_lit(p->x, p->y, 26, 1.0f);
            if (p->rest) { sd_px(f, px - 1, py, (uint8_t)(R_PURPLE + 9 + (int)(hh % 2)), lt); sd_px(f, px, py, (uint8_t)(R_GHOST + 13), lt); sd_px(f, px, py - 1, (uint8_t)(R_PURPLE + 10), lt); }
            else sd_px(f, px, py, (uint8_t)(R_GHOST + 15), 31);
            break; }
        case PK_SPARK: sd_px(f, px, py, (uint8_t)(R_GLOW + 12 + (int)(hh % 4)), 31); break;
        case PK_STRAND: if (hh % 2) sd_px(f, px, py, (uint8_t)(R_BONE + 9), 20); break;
        }
    }
}

/* ---- the powerups (placeholders till the owner's art): quickened hands a gold double arrow, might a red fist of flame, a ward a pale
 * shield; on the caster while they last; their time left in the corner ---- */
static void sd_draw_power(Frame *f, int kind, int cx, int cy, float k) {
    static const char *const ICON[NPW][9] = {
        { "..#...#..", "...#...#.", "....#...#", ".....#...", "....#...#", "...#...#.", "..#...#..", ".........", "........." },
        { "...###...", "..#####..", ".###.###.", ".#######.", ".#######.", "..#####..", "...###...", "....#....", "........." },
        { ".#######.", ".#.....#.", ".#.###.#.", ".#.###.#.", ".#..#..#.", "..#...#..", "...#.#...", "....#....", "........." } };
    static const int RAMP[NPW] = { R_GOLD, R_FLAME, R_GHOST };
    for (int r = -6; r <= 6; r++) for (int c = -6; c <= 6; c++) {   /* a ring of its colour about it */
        int d2 = r * r + c * c;
        if (d2 >= 30 && d2 <= 38 && ((r + c + (int)(SD.t * 8.0f)) & 1)) sd_px(f, cx + c, cy + r, (uint8_t)(RAMP[kind] + (int)(10.0f * k)), 31);
    }
    for (int r = 0; r < 9; r++) for (int c = 0; c < 9; c++)
        if (ICON[kind][r][c] == '#') sd_px(f, cx - 4 + c, cy - 4 + r, (uint8_t)(RAMP[kind] + 13 + ((r + c) & 1) * 2), 31);
}
/* Christmas's snow (docs/PLAN-christmas.md; the owner's approved sheet, media/sheets/christmas/snow_draft1.png): flakes falling at three
 * depths, drawn each frame, not baked, each column looping every 96 pixels; and a box of the back wall broken away, raggedly, onto a
 * night sky (full bright: no torch darkens it) with a few stars. A passage's SNOW lines, in any month. */
static void sd_snow(Frame *f, const SdThing *t, int camx, int camy) {
    static const struct { float speed, sway; int count, big; } DEP[3] = { { 9.0f, 0.6f, 10, 0 }, { 16.0f, 1.2f, 6, 0 }, { 26.0f, 2.2f, 3, 1 } };
    static const int BAYER4[4][4] = { { 0, 8, 2, 10 }, { 12, 4, 14, 6 }, { 3, 11, 1, 9 }, { 15, 7, 13, 5 } };
    int sky = t->a == 1, X0 = t->x * SD_TILE, Y0 = t->y * SD_TILE, X1 = X0 + t->w * SD_TILE - 1, Y1 = Y0 + t->h * SD_TILE - 1;
    if (X1 - camx < 0 || Y1 - camy < 0 || X0 - camx >= W || Y0 - camy >= SD_VIEW_H) return;
    if (sky)
        for (int wy = imax(Y0, camy); wy <= imin(Y1, camy + SD_VIEW_H - 1); wy++)
            for (int wx = imax(X0, camx); wx <= imin(X1, camx + W - 1); wx++) {
                int edge = imin(imin(wx - X0, X1 - wx), imin(wy - Y0, Y1 - wy));
                int teeth = 1 + (int)(hash2(wx / 3, wy / 3) % 4u);
                if (edge < teeth - 1) continue;
                if (edge == teeth - 1) { sd_px(f, wx - camx, wy - camy, (uint8_t)(R_STONE + 3), 14); continue; }   /* the broken edge, in shadow */
                float g = (float)(wy - Y0) / (float)(Y1 - Y0 + 1);
                int b = BAYER4[wy & 3][wx & 3];
                uint8_t c = b < (int)(g * 9.0f) ? (uint8_t)R_GLOW : b < 4 + (int)(g * 8.0f) ? (uint8_t)(R_STONE + 1) : (uint8_t)(R_CEIL + 1);
                if (hash2(wx, wy * 7 + 77) % 97u == 0) c = (uint8_t)(R_GLOW + 11);   /* a star */
                f->pix[(wy - camy) * W + (wx - camx)] = c;
            }
    for (int d = 0; d < 3; d++)
        for (int cx = X0 / STS - 1; cx <= X1 / STS + 1; cx++)
            for (int k = 0; k < DEP[d].count; k++) {
                uint32_t h = hash2(cx * 3 + d, k * 31 + 7);
                float fx = (float)(cx * STS + (int)(h % STS)), ph = (float)((h >> 8) % 1000) / 1000.0f, period = 96.0f;
                float fy = fmodf(ph * period + SD.t * DEP[d].speed, period);
                for (int rep = (int)floorf(((float)Y0 - fy) / period) - 1; rep <= (int)ceilf(((float)Y1 - fy) / period) + 1; rep++) {
                    float y = fy + (float)rep * period, x = fx + DEP[d].sway * sinf(y * 0.09f + (float)(h % 7) + SD.t * 1.3f);
                    int ix = (int)lroundf(x), iy = (int)lroundf(y);
                    for (int p = 0; p < (DEP[d].big ? 5 : 1); p++) {
                        int px = ix + (p == 1) - (p == 2), py = iy + (p == 3) - (p == 4);
                        int e = imin(imin(px - X0, X1 - px), imin(py - Y0, Y1 - py));
                        if (e < (sky ? 4 : 0)) continue;
                        uint8_t c = sky ? (d == 0 ? (uint8_t)(R_GLOW + 9) : p == 0 ? (uint8_t)C_WHITE : (uint8_t)(R_GLOW + 12))
                                        : (uint8_t)(R_GHOST + (d == 0 ? 12 : p == 0 ? 15 : 13));
                        sd_px(f, px - camx, py - camy, c, d == 0 ? 20 : 26);
                    }
                }
            }
}
/* ---- the panels (2j, the owner, 28 November): the crypt's bar is not drawn in a passage; nothing is boxed, all of it floats over the
 * play, each word with a shadow and each picture with a dark edge round it, so it reads on any wall. Top left, the caster: the class over a
 * portrait (the passage's own figure, doubled), its lives, spell and gold beside it, and under it health (red, what was just lost a
 * darker red behind), spirit, and experience (purple, filling yellow), thickest to thinnest. Top right, mirrored, the creature looked at,
 * striking or struck: its name, its picture's head, its health. Made a third smaller at the owner's word: its own small type. ---- */
#define SDH_Y 2
#define SDH_W 78
#define SDH_H 44
#define SDH_P 18                                                   /* a portrait's square */
/* the panels' type: capitals, figures and a few marks, 4 by 5 in a 5 pixel cell */
static const char SDH_FCH[] = " ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789$-':.,";
static const char *const SDH_FONT[][5] = {
    { "....", "....", "....", "....", "...." },
    { ".##.", "#..#", "####", "#..#", "#..#" }, { "###.", "#..#", "###.", "#..#", "###." }, { ".###", "#...", "#...", "#...", ".###" },
    { "###.", "#..#", "#..#", "#..#", "###." }, { "####", "#...", "###.", "#...", "####" }, { "####", "#...", "###.", "#...", "#..." },
    { ".###", "#...", "#.##", "#..#", ".###" }, { "#..#", "#..#", "####", "#..#", "#..#" }, { "###.", ".#..", ".#..", ".#..", "###." },
    { "..##", "...#", "...#", "#..#", ".##." }, { "#..#", "#.#.", "##..", "#.#.", "#..#" }, { "#...", "#...", "#...", "#...", "####" },
    { "#..#", "####", "####", "#..#", "#..#" }, { "#..#", "##.#", "#.##", "#..#", "#..#" }, { ".##.", "#..#", "#..#", "#..#", ".##." },
    { "###.", "#..#", "###.", "#...", "#..." }, { ".##.", "#..#", "#..#", "#.#.", ".#.#" }, { "###.", "#..#", "###.", "#.#.", "#..#" },
    { ".###", "#...", ".##.", "...#", "###." }, { "###.", ".#..", ".#..", ".#..", ".#.." }, { "#..#", "#..#", "#..#", "#..#", ".##." },
    { "#..#", "#..#", "#..#", ".##.", ".##." }, { "#..#", "#..#", "####", "####", "#..#" }, { "#..#", "#..#", ".##.", "#..#", "#..#" },
    { "#.#.", "#.#.", ".#..", ".#..", ".#.." }, { "####", "..#.", ".#..", "#...", "####" },
    { ".##.", "#..#", "#..#", "#..#", ".##." }, { ".#..", "##..", ".#..", ".#..", "###." }, { "###.", "...#", ".##.", "#...", "####" },
    { "###.", "...#", ".##.", "...#", "###." }, { "#..#", "#..#", "####", "...#", "...#" }, { "####", "#...", "###.", "...#", "###." },
    { ".##.", "#...", "###.", "#..#", ".##." }, { "####", "...#", "..#.", ".#..", ".#.." }, { ".##.", "#..#", ".##.", "#..#", ".##." },
    { ".##.", "#..#", ".###", "...#", ".##." }, { ".###", "##..", ".##.", "..##", "###." }, { "....", "....", "###.", "....", "...." },
    { ".#..", ".#..", "....", "....", "...." }, { "....", ".#..", "....", ".#..", "...." }, { "....", "....", "....", "....", ".#.." },
    { "....", "....", "....", ".#..", "#..." },
};
_Static_assert(sizeof SDH_FONT / sizeof SDH_FONT[0] == sizeof SDH_FCH - 1, "a glyph for each of the panels' letters");
static int sd_htext_w(const char *s) { int n = (int)strlen(s); return n ? n * 5 - 1 : 0; }
static void sd_htext(Frame *f, int x, int y, const char *s, uint8_t c) {   /* in the small type, a shadow under it */
    for (int pass = 0; pass < 2; pass++)
        for (int i = 0; s[i]; i++) {
            const char *q = strchr(SDH_FCH, toupper((unsigned char)s[i]));
            if (!q) continue;
            const char *const *g = SDH_FONT[q - SDH_FCH];
            for (int r = 0; r < 5; r++) for (int k = 0; k < 4; k++)
                if (g[r][k] == '#') gfx_px(f, x + i * 5 + k + (pass ? 0 : 1), y + r + (pass ? 0 : 1), pass ? c : 0);
        }
}
static uint8_t sd_pbuf[SDH_P * SDH_P];                             /* a portrait drawn here first, then edged in black over the play */
static void sd_pflush(Frame *f, int x, int y) {
    for (int j = -1; j <= SDH_P; j++)
        for (int i = -1; i <= SDH_P; i++) {
            #define PB(a, b) ((a) >= 0 && (b) >= 0 && (a) < SDH_P && (b) < SDH_P ? sd_pbuf[(b) * SDH_P + (a)] : (uint8_t)C_CLEAR)
            uint8_t c = PB(i, j);
            if (c != C_CLEAR) { gfx_px(f, x + i, y + j, c); continue; }
            if (PB(i - 1, j) != C_CLEAR || PB(i + 1, j) != C_CLEAR || PB(i, j - 1) != C_CLEAR || PB(i, j + 1) != C_CLEAR) gfx_px(f, x + i, y + j, 0);
            #undef PB
        }
}
static void sd_bar(Frame *f, int x, int y, int w, int h, float k, float lag, int fill, int fill_top, uint8_t lagc, uint8_t empty, int right) {
    gfx_rect(f, x - 1, y - 1, w + 2, h + 2, 0);
    int n = (int)(clampf(k, 0.0f, 1.0f) * (float)w + 0.5f), nl = (int)(clampf(lag, 0.0f, 1.0f) * (float)w + 0.5f);
    for (int i = 0; i < w; i++) {
        int at = right ? w - 1 - i : i;                            /* mirrored: it empties toward the left edge */
        for (int j = 0; j < h; j++) {
            uint8_t c = at < n ? ramp_at(fill, fill_top - (j == 0 && h > 1 ? -2 : j == h - 1 && h > 2 ? 3 : 0)) : at < nl ? lagc : empty;
            gfx_px(f, x + i, y + j, c);
        }
    }
}
static void sd_portrait_fig(Frame *f, int x, int y, int fr) {      /* the caster's head and shoulders from its frame, doubled */
    memset(sd_pbuf, C_CLEAR, sizeof sd_pbuf);
    const uint8_t *p = side_fig[clampi(fr, 0, NSF - 1)];
    int y0 = SF_H, sx = 0, n = 0;
    for (int r = 0; r < SF_H && y0 == SF_H; r++) for (int c = 0; c < SF_W; c++) if (p[r * SF_W + c] != C_CLEAR) { y0 = r; break; }
    for (int r = y0; r < y0 + 4 && r < SF_H; r++) for (int c = 0; c < SF_W; c++) if (p[r * SF_W + c] != C_CLEAR) { sx += c; n++; }
    int cx = n ? sx / n : SF_W / 2, s = (SDH_P - 2) / 2, c0 = cx - s / 2, r0 = y0;
    for (int r = 0; r < s; r++)
        for (int c = 0; c < s; c++) {
            int u = c0 + c, v = r0 + r;
            if (u < 0 || v < 0 || u >= SF_W || v >= SF_H || p[v * SF_W + u] == C_CLEAR) continue;
            for (int k = 0; k < 4; k++) sd_pbuf[(1 + r * 2 + (k >> 1)) * SDH_P + 1 + c * 2 + (k & 1)] = p[v * SF_W + u];
        }
    sd_pflush(f, x, y);
}
static void sd_portrait_spr(Frame *f, int x, int y, int spr, int flip) {   /* a creature's head from its picture: a square of it 22 across
                                                                      (twice the passage's scale) drawn 16 across, facing the caster */
    const int s = 22, o = SDH_P - 2;
    int y0 = TS, sx = 0, n = 0;
    memset(sd_pbuf, C_CLEAR, sizeof sd_pbuf);
    for (int r = 0; r < TS && y0 == TS; r++) for (int c = 0; c < TS; c++) if (crawl_spr[spr][c * TS + r] != C_CLEAR) { y0 = r; break; }
    for (int r = y0; r < y0 + 6 && r < TS; r++) for (int c = 0; c < TS; c++) if (crawl_spr[spr][c * TS + r] != C_CLEAR) { sx += c; n++; }
    int cx = n ? sx / n : TS / 2, c0 = cx - s / 2, r0 = imin(y0 - 1, TS - s);
    for (int r = 0; r < o; r++)
        for (int c = 0; c < o; c++) {
            int u = c0 + (c * s + s / 2) / o, v = r0 + (r * s + s / 2) / o;
            if (u < 0 || v < 0 || u >= TS || v >= TS) continue;
            uint8_t px = crawl_spr[spr][u * TS + v];
            if (px != C_CLEAR) sd_pbuf[(1 + r) * SDH_P + 1 + (flip ? o - 1 - c : c)] = px;
        }
    sd_pflush(f, x, y);
}
static void sd_lamp(Frame *f, int x, int y, int lit) {             /* a life: the passage's lamp at a third of its size, cold when lost */
    const uint8_t *t = side_tile[ST_LIFE];
    for (int r = 0; r < 5; r++)
        for (int c = 0; c < 4; c++) {
            uint8_t px = C_CLEAR;
            for (int k = 0; k < 9 && px == C_CLEAR; k++) px = t[(2 + r * 3 - (r == 4) + k / 3) * STS + 2 + c * 3 + k % 3];
            if (px == C_CLEAR) continue;
            if (!lit) { if (IS_FULLBRIGHT(px)) continue; px = (uint8_t)(R_STONE + 7); }
            gfx_px(f, x + c + 1, y + r + 1, 0); gfx_px(f, x + c, y + r, px);
        }
}
static void sd_glyph5(Frame *f, int x, int y, int e) {             /* an element's glyph, 7 by 7, drawn 5 by 5 */
    static const int K[5] = { 0, 2, 3, 4, 6 };
    for (int pass = 0; pass < 2; pass++)
        for (int r = 0; r < 5; r++) for (int c = 0; c < 5; c++) {
            char ch = ELEM_GLYPH[e][K[r]][K[c]];
            if (ch == '#' || ch == 'o') gfx_px(f, x + c + !pass, y + r + !pass, pass ? ramp_at(ELEM_RAMP[e], ch == 'o' ? 15 : 11) : 0);
        }
}
static void sd_hud(Frame *f) {
    int x = 3, y = SDH_Y;
    {                                                              /* the class, over the portrait */
        int e = RUN.cls >= 1 && RUN.cls <= NELEM ? RUN.cls - 1 : -1;
        sd_htext(f, x, y + 1, e >= 0 ? CLASS_SHORT[e] : "NO CLASS YET", e >= 0 ? ramp_at(ELEM_RAMP[e], 14) : (uint8_t)(R_BONE + 13));
    }
    int px = x, py = y + 9;
    sd_portrait_fig(f, px, py, SD.hurt_t > 0.0f || SD.dying ? SF_HURT : SF_IDLE0);
    int bx = px + SDH_P + 3;                                       /* beside it: the lives, the spell in hand, the gold and the keys */
    for (int k = 0; k < SD_LIVES; k++) sd_lamp(f, bx + k * 6, py + 1, k < sd_lives());
    {
        int sp = clampi(G.spell, 0, NATK - 1), el = ATK_ELEM[sp];
        char t[16];
        if (sp == AT_BFS) snprintf(t, sizeof t, "BFS -%d", bfs_cost(RUN.gear.atk[AT_BFS])); else snprintf(t, sizeof t, "RANK %d", imax(RUN.gear.atk[sp], 1));
        if (el >= 0) sd_glyph5(f, bx, py + 7, el);
        sd_htext(f, bx + (el >= 0 ? 7 : 0), py + 7, t, ramp_at(gear_color(GK_ATK, sp), 13));
    }
    {
        char t[16];
        snprintf(t, sizeof t, "$%d", RUN.treasure);
        sd_htext(f, bx, py + 13, t, R_GOLD + 12);
        int kx = bx + sd_htext_w(t) + 3;
        for (int c = 0; c < NKEYS; c++) if (G.has_key[c]) { key_icon(f, kx, py + 13, c); kx += 9; }
    }
    int bw = SDH_W - 4, by = py + SDH_P + 3;                       /* health, spirit, experience: thickest to thinnest */
    float hp = G.max_hp > 0 ? (float)G.hp / (float)G.max_hp : 0.0f;
    sd_bar(f, x + 1, by, bw, 4, hp, SD.hp_lag, R_BLOOD, 12, (uint8_t)(R_BLOOD + 5), (uint8_t)(R_STONE + 2), 0);
    int cap = vessel(), full = RUN.souls >= cap;
    sd_bar(f, x + 1, by + 6, bw, 3, cap > 0 ? spirit() / (float)cap : 0.0f, 0.0f, full ? R_GOLD : R_GLOW, full ? 11 : 10, 0, (uint8_t)(R_STONE + 2), 0);
    int reach = atone_reach(), lo = atone_need(reach), hi = atone_need(reach + 1);
    sd_bar(f, x + 1, by + 11, bw, 2, hi > lo ? (float)(RUN.xp - lo) / (float)(hi - lo) : 0.0f, 0.0f, R_GOLD, 11, 0, (uint8_t)(R_PURPLE + 7), 0);
    if (SD.foe_t <= 0.0f || SD.foe < 0 || SD.foe >= SD_MOBS) return;
    const SdMob *m = &SD.mob[SD.foe];                              /* the creature, mirrored at the top right */
    const char *nm = KINDS[m->kind].name;
    int w = imax(SDH_W, sd_htext_w(nm) + 2), ex = W - 3 - w;
    sd_htext(f, ex + w - sd_htext_w(nm), y + 1, nm, m->rank > 0 ? ramp_at(KINDS[m->kind].family >= 0 ? R_BLOOD : R_BONE, 12) : (uint8_t)(R_BONE + 13));
    sd_portrait_spr(f, ex + w - SDH_P, py, sd_mob_spr(m), 1);
    float k = m->alive && m->state != SDM_DIE && m->maxhp > 0.0f ? fmaxf(0.0f, m->hp / m->maxhp) : 0.0f;
    sd_bar(f, ex + w - 1 - bw, by, bw, 4, k, SD.foe_lag, R_BLOOD, 12, (uint8_t)(R_BLOOD + 5), (uint8_t)(R_STONE + 2), 1);
}

/* ---- what is behind (2n): the far layer (BACK) and the layers of pieces (LAYER), drafts for the owner's sheet ---- */
static int bk_mod(int a, int m) { return ((a % m) + m) % m; }
static float bk_noise(int x, int y, int cell, int per, int seed) {   /* value noise, smooth, tiling every per cells */
    int cx = (int)floorf((float)x / (float)cell), cy = (int)floorf((float)y / (float)cell);
    float fx = (float)(x - cx * cell) / (float)cell, fy = (float)(y - cy * cell) / (float)cell;
    float v[4];
    for (int k = 0; k < 4; k++) v[k] = (float)(sd_hash(bk_mod(cx + (k & 1), per), bk_mod(cy + (k >> 1), per), seed) % 1000u) / 1000.0f;
    float ux = fx * fx * (3.0f - 2.0f * fx), uy = fy * fy * (3.0f - 2.0f * fy);
    return (v[0] * (1.0f - ux) + v[1] * ux) * (1.0f - uy) + (v[2] * (1.0f - ux) + v[3] * ux) * uy;
}
static uint8_t bk_ossuary(int x, int y) {              /* niches of skulls and of long bones, in rows, framed in stone */
    int cx = bk_mod(x, 32), cy = bk_mod(y, 24), col = (int)floorf((float)x / 32.0f), row = (int)floorf((float)y / 24.0f);
    if (cx < 3 || cx > 28 || cy < 2 || cy > 21) {         /* the frame: mortar between stones */
        if (cy == 0 || cx == 0 || (cy == 12 && (cx < 3 || cx > 28))) return (uint8_t)(R_STONE + 2);
        return (uint8_t)(R_STONE + 5 + (int)(sd_hash(x / 3, y / 3, 11) % 3u) - (cy > 21 ? 2 : 0));
    }
    int kind = (int)(sd_hash(col, row, 5) % 3u);
    if (kind == 0) {                                       /* skulls, three abreast, a row of bones under them */
        for (int k = 0; k < 3; k++) {
            int sx = 8 + k * 8, sy = 12;
            int dx = cx - sx, dy = cy - sy;
            if (dx * dx + dy * dy <= 12 || (dy >= 2 && dy <= 4 && dx >= -2 && dx <= 2)) {
                if ((dy == -1 || dy == 0) && (dx == -2 || dx == 1)) return (uint8_t)(R_STONE + 1);   /* the eyes */
                if (dy == 2 && dx == 0) return (uint8_t)(R_STONE + 2);
                return (uint8_t)(R_BONE + 9 - (dy > 0 ? 2 : 0) + (dx < 0 && dy < 0 ? 1 : 0));
            }
        }
        if (cy >= 18 && cy <= 20) return (uint8_t)(R_BONE + (cy == 18 ? 8 : 5));
    } else {                                               /* long bones stacked, their knobs at the ends */
        int b = (cy - 4) % 4, bi = (cy - 4) / 4;
        if (cy >= 4 && cy < 20 && b < 3) {
            int knob = cx < 6 || cx > 25, sh = (int)(sd_hash(col, row * 8 + bi, 9) % 3u) - 1;
            if (knob || b == 1) return (uint8_t)(R_BONE + 7 + (b == 0 ? 1 : 0) + sh - (knob && b == 1 ? 0 : 0));
        }
    }
    return (uint8_t)(R_STONE + 1);                         /* the niche's dark */
}
static uint8_t bk_cavern(int x, int y) {               /* raw wet rock, cracked, a drip catching the light now and then */
    float n = bk_noise(x, y, 16, 8, 21) * 0.6f + bk_noise(x, y, 5, 26, 22) * 0.4f, c = bk_noise(x, y, 9, 14, 23);
    if (fabsf(c - 0.5f) < 0.025f) return (uint8_t)(R_FLOOR + 1);
    int v = 4 + (int)(n * 8.0f);
    if (sd_hash(x / 2, y / 3, 24) % 211u == 0) v += 4;
    return (uint8_t)(R_FLOOR + clampi(v, 2, 13));
}
static void sd_draw_back(Frame *f, int camx, int camy) {
    static const int BAYER4[4][4] = { { 0, 8, 2, 10 }, { 12, 4, 14, 6 }, { 3, 11, 1, 9 }, { 15, 7, 13, 5 } };
    int bk = SD.L->back;
    if (bk == SBK_SKY) {                                   /* the crypt broken open: the night, its stars slower still, a moon */
        float mx = 252.0f - (float)camx * 0.03f, my = 42.0f;
        for (int yy = 0; yy < SD_VIEW_H; yy++)
            for (int xx = 0; xx < W; xx++) {
                float g = (float)yy / (float)SD_VIEW_H, dx = (float)xx - mx, dy = (float)yy - my, d2 = dx * dx + dy * dy;
                int b = BAYER4[yy & 3][xx & 3];
                uint8_t c = b < (int)(g * g * 7.0f) ? (uint8_t)(R_GLOW + 1) : b < 3 + (int)(g * 6.0f) ? (uint8_t)(R_STONE + 1) : (uint8_t)(R_CEIL + 1);
                int sx = xx + camx / 10, sy = yy + camy / 10;
                if (sd_hash(sx, sy, 31) % 211u == 0) c = (uint8_t)(sd_hash(sx, sy, 32) & 1 ? R_GLOW + 11 : C_WHITE);
                if (d2 < 14.0f * 14.0f) {
                    c = (uint8_t)(R_BONE + 14 - (d2 > 12.5f * 12.5f ? 2 : 0) - (dx + dy > 10.0f ? 1 : 0));
                    if (bk_noise((int)dx + 64, (int)dy + 64, 6, 64, 33) > 0.68f) c = (uint8_t)(R_BONE + 11);   /* its seas */
                } else if (d2 < 22.0f * 22.0f && b < (int)((22.0f - sqrtf(d2)) * 0.6f)) c = (uint8_t)(R_GLOW + 3);   /* its halo */
                f->pix[yy * W + xx] = c;
            }
        return;
    }
    for (int y = 0; y < SD_VIEW_H; y += 4)
        for (int x = 0; x < W; x += 4) {
            int light = 4 + (int)fminf(4.0f, sd_glow(SD.camx + (float)x, SD.camy + (float)y) * 0.4f);
            for (int yy = y; yy < y + 4 && yy < SD_VIEW_H; yy++)
                for (int xx = x; xx < x + 4; xx++) {
                    int px = xx + camx / 2, py = yy + camy / 2;
                    uint8_t c = bk == SBK_OSSUARY ? bk_ossuary(px, py) : bk == SBK_CAVERN ? bk_cavern(px, py)
                              : side_tile[ST_FAR][bk_mod(py, STS) * STS + bk_mod(px, STS)];
                    f->pix[yy * W + xx] = crawl_cmap[light][c];
                }
        }
}
/* a layer's piece at (u, v): u across its span (0 to per), v up from its row's foot (negative above), or down from its row's top for
 * what hangs (webs, roots); k which piece in the row it is, for its own lengths. C_CLEAR where there is none */
static uint8_t ly_piece(int pc, int u, int v, int per, int k, int sh) {
    uint32_t h = sd_hash(k, pc, 41);
    switch (pc) {
    case SLY_ARCHES: {                                     /* an arcade: piers, round arches, the wall over them */
        int pier = 12, r = (per - pier) / 2, cxa = pier + r, spring = -56;
        if (v > 0 || v < -96) return C_CLEAR;
        if (u < pier) return (uint8_t)(R_STONE + sh + (u == 0 || u == pier - 1 ? -1 : 0) + (v > -6 ? 1 : 0));
        if (v >= spring) return C_CLEAR;
        float d = sqrtf((float)((u - cxa) * (u - cxa) + (v - spring) * (v - spring)));
        if (d < (float)r) return C_CLEAR;
        return (uint8_t)(R_STONE + sh + (d < (float)r + 3.0f ? 1 : 0));
    }
    case SLY_PILLARS: {                                    /* free-standing columns, fluted, on a plinth */
        if (v > 0) return C_CLEAR;
        if (v > -7) return u < 16 ? (uint8_t)(R_STONE + sh + (v > -3 ? 0 : 1)) : C_CLEAR;
        if (u < 2 || u > 13) return C_CLEAR;
        return (uint8_t)(R_STONE + sh + ((u - 2) % 4 == 0 ? -1 : (u < 6 ? 1 : 0)));
    }
    case SLY_CHAINS: {                                     /* chains hanging from the row, each its own length, a weight on its end */
        int len = 30 + (int)(h % 70u), mid = per / 2;
        if (v < 0 || v > len + 6 || u < mid - 3 || u > mid + 3) return C_CLEAR;
        if (v >= len) return (u >= mid - 2 && u <= mid + 2) ? (uint8_t)(R_IRON + sh + (v == len ? 2 : 1) - (u == mid + 2 ? 1 : 0)) : C_CLEAR;
        int link = (v / 4) & 1, r = v % 4;
        if (link) return u == mid ? (uint8_t)(R_IRON + sh + 1) : C_CLEAR;   /* a link seen edge on */
        if ((u == mid - 1 || u == mid + 1) && r != 0) return (uint8_t)(R_IRON + sh + (u < mid ? 2 : 0));   /* a link seen flat */
        return (u == mid && r == 0) ? (uint8_t)(R_IRON + sh + 1) : C_CLEAR;
    }
    case SLY_WEBS: {                                       /* webs hanging from the row: strands from a corner, spun round */
        int len = 26 + (int)(h % 30u);
        if (v < 0 || v > len || u > len) return C_CLEAR;
        float a = atan2f((float)v, (float)u + 0.5f), d = sqrtf((float)(u * u + v * v));
        if (d > (float)len) return C_CLEAR;
        float sp = fmodf(a * 7.0f / (float)M_PI * 2.0f, 2.0f);
        if (sp < 0.18f || fmodf(d, 6.0f) < 0.8f) return (uint8_t)(R_BONE + sh);
        return C_CLEAR;
    }
    case SLY_ROOTS: {                                      /* roots hanging from the row, wandering as they go down */
        for (int r = 0; r < 3; r++) {
            uint32_t hr = sd_hash(k, r, 43);
            int len = 18 + (int)(hr % 50u), x0 = 4 + (int)(hr % (uint32_t)imax(1, per - 8));
            if (v < 0 || v > len) continue;
            int x = x0 + (int)lroundf(sinf((float)v * 0.16f + (float)(hr % 7u)) * 2.5f + (float)v * ((float)((int)(hr >> 8) % 5) - 2.0f) * 0.05f);
            int th = v < len / 3 ? 1 : 0;
            if (u >= x - th && u <= x) return (uint8_t)(R_WOOD + sh + (u == x ? 1 : 0));
        }
        return C_CLEAR;
    }
    default: return C_CLEAR;
    }
}
static void sd_draw_layers(Frame *f, int camx, int camy) {
    static const float EVERY[NSLY] = { 5.0f, 7.0f, 3.0f, 6.0f, 20.0f, 4.0f };
    static const int BAYER4[4][4] = { { 0, 8, 2, 10 }, { 12, 4, 14, 6 }, { 3, 11, 1, 9 }, { 15, 7, 13, 5 } };
    const SdLevel *L = SD.L;
    int ord[SD_LAYERS], n = L->nlay;
    for (int i = 0; i < n; i++) ord[i] = i;
    for (int i = 1; i < n; i++) for (int j = i; j > 0 && L->lay[ord[j]].depth < L->lay[ord[j - 1]].depth; j--) { int t = ord[j]; ord[j] = ord[j - 1]; ord[j - 1] = t; }
    for (int q = 0; q < n; q++) {                          /* the farthest first */
        const SdLayer *y = &L->lay[ord[q]];
        float d = y->depth, cyc = (float)camy + SD_VIEW_H * 0.5f;
        int per = (int)((y->every > 0.0f ? y->every : EVERY[y->piece]) * SD_TILE), sh = y->shade >= 0 ? 9 - y->shade : clampi((int)(7.0f - d * 5.0f), 1, 8);
        sh = clampi(sh - (y->piece == SLY_ARCHES || y->piece == SLY_PILLARS ? 2 : 0), 0, 9);
        int foot = (int)lroundf(((float)(y->row * SD_TILE) - cyc) * d + SD_VIEW_H * 0.5f), ox = (int)lroundf((float)camx * d) + ord[q] * 37;
        if (y->piece == SLY_MIST) ox -= (int)(SD.t * 6.0f);
        for (int yy = 0; yy < SD_VIEW_H; yy++) {
            int v = yy - foot;
            if (y->piece == SLY_MIST && (v < -30 || v > 6)) continue;
            for (int xx = 0; xx < W; xx++) {
                int lx = xx + ox, u = bk_mod(lx, per), k = (int)floorf((float)lx / (float)per);
                uint8_t c;
                if (y->piece == SLY_MIST) {
                    float m = bk_noise(lx, yy, 12, 4096, 44) * (1.0f - fabsf((float)v + 12.0f) / 20.0f);
                    c = m * 16.0f > (float)BAYER4[yy & 3][xx & 3] + 6.0f ? (uint8_t)(R_GHOST + clampi(sh, 1, 8)) : C_CLEAR;
                } else c = ly_piece(y->piece, u, v, per, k, sh);
                if (c != C_CLEAR) f->pix[yy * W + xx] = c;
            }
        }
    }
}

static void sd_render(Frame *f) {
    const SdLevel *L = SD.L;
    int camx = (int)floorf(SD.camx), camy = (int)floorf(SD.camy);
    /* the lights: the torches, the doorways, the caster's own, what flies */
    sdl_n = 0;
    float flick = 0.85f + 0.15f * sinf(SD.t * 11.0f) * sinf(SD.t * 7.3f);
    for (int i = 0; i < L->nth; i++) {
        const SdThing *t = &L->th[i];
        float x = (float)(t->x * SD_TILE) + 8.0f, y = (float)(t->y * SD_TILE) + 8.0f;
        if (t->kind == SDT_TORCH) sd_light(x, y - 4.0f, 96.0f, 9.0f * flick);
        else if (t->kind == SDT_DOOR) sd_light(x, y, 54.0f, (t->flags & SDF_GOAL) ? 8.0f : 5.0f);
        else if (t->kind == SDT_LIFE && !SD.taken[i]) sd_light(x, y, 30.0f, 4.0f);
        else if (t->kind == SDT_TREE && crawl_xmas) sd_light(x, y - 12.0f, 84.0f, 7.0f * flick);   /* Christmas: a tree's candles */
    }
    sd_dodge_lights();                                             /* things to dodge: their fire */
    sd_light(SD.x, SD.y - 14.0f, 64.0f, 4.0f);
    for (int i = 0; i < SD_SHOTS; i++)                             /* spells, and the dead's fire, light their way */
        if (SD.shot[i].alive && (!SD.shot[i].foe || SD.shot[i].el == EL_FIRE)) sd_light(SD.shot[i].x, SD.shot[i].y, 48.0f, 6.0f);
    if (SD.beam_t > 0.0f) sd_light((SD.bx0 + SD.bx1) * 0.5f, (SD.by0 + SD.by1) * 0.5f, 80.0f, 10.0f);

    /* the far layer, at half the pace, in the dark (BACK, 2n), and the layers between it and the back wall (LAYER) */
    sd_draw_back(f, camx, camy);
    sd_draw_layers(f, camx, camy);
    int tx0 = camx / SD_TILE, ty0 = camy / SD_TILE, tx1 = (camx + W) / SD_TILE, ty1 = (camy + SD_VIEW_H) / SD_TILE;
    /* the back wall, and behind the doorways */
    for (int ty = ty0; ty <= ty1; ty++)
        for (int tx = tx0; tx <= tx1; tx++) {
            if (sd_solid_ch(sd_tile(tx, ty)) && !sd_cut_at(tx, ty)) continue;
            int b = sd_cut_at(tx, ty) ? sd_cut_back(tx, ty) : sd_back_tile(tx, ty);
            if (b >= 0) sd_draw_tile(f, side_tile[b], tx * SD_TILE - camx, ty * SD_TILE - camy, 8, 0.7f, 0);
        }
    for (int i = 0; i < L->nth; i++) if (L->th[i].kind == SDT_SNOW) sd_snow(f, &L->th[i], camx, camy);   /* Christmas's snow: behind all that stands */
    /* what stands on the back wall: doorways, torches, levers */
    for (int i = 0; i < L->nth; i++) {
        const SdThing *t = &L->th[i];
        int sx = t->x * SD_TILE - camx, sy = t->y * SD_TILE - camy;
        switch (t->kind) {
        case SDT_DOOR: {
            int goal = (t->flags & SDF_GOAL) != 0;
            sd_draw_tile(f, side_tile[goal ? ST_GOAL_T : ST_DOOR_T], sx, sy - SD_TILE, 20, 1.0f, 0);
            sd_draw_tile(f, side_tile[goal ? ST_GOAL_B : ST_DOOR_B], sx, sy, 20, 1.0f, 0);
            break;
        }
        case SDT_TORCH: {
            int fr = (int)(SD.t * 9.0f + (float)i) % 3;
            sd_draw_tile(f, crawl_xmas ? side_wreath[XMAS_KIND(t->x, t->y)][fr] : side_tile[ST_TORCH0 + fr], sx, sy, 24, 0.0f, 0);   /* Christmas: a wreath */
            break;
        }
        case SDT_TREE:                                             /* Christmas: a tree, its foot on the tile's foot; dressing only */
            if (crawl_xmas) {
                const uint8_t *tr = side_tree[t->a][((int)(SD.t * 3.0f) + i) & 1];
                int ox = sx + 8 - SDTREE_W / 2, oy = sy + SD_TILE - SDTREE_H;
                for (int y = 0; y < SDTREE_H; y++) for (int x = 0; x < SDTREE_W; x++) {
                    uint8_t c = tr[y * SDTREE_W + x];
                    if (c != C_CLEAR) sd_px(f, ox + x, oy + y, c, sd_lit(SD.camx + (float)(ox + x), SD.camy + (float)(oy + y), 16, 1.0f));
                }
            }
            break;
        case SDT_SWITCH:
            sd_draw_tile(f, side_tile[SD.thrown[i] ? ST_SWITCH1 : ST_SWITCH0], sx, sy, 18, 1.0f, 0);
            if (t->f[0] > 0.0f) {                                  /* a timed one: its dial, a ring of marks going out as it runs */
                float frac = SWT[i] > 0.0f ? SWT[i] / t->f[0] : 1.0f;
                for (int a = 0; a < 16; a++) {
                    float an = (float)a / 16.0f * TAU_F - PI_F * 0.5f;
                    int lit = (float)a / 16.0f < frac;
                    sd_px(f, sx + 8 + (int)lroundf(cosf(an) * 6.0f), sy - 4 + (int)lroundf(sinf(an) * 3.0f), lit ? (uint8_t)(SWT[i] > 0.0f ? R_FLAME + 12 : R_GOLD + 9) : (uint8_t)(R_STONE + 6), lit ? 31 : 16);
                }
            }
            break;
        case SDT_LEDGE:                                            /* off: its length marked faintly (on, the tiles draw it) */
            if (!SD.st[i]) for (int k = 0; k < t->w * SD_TILE; k += 2) sd_px(f, sx + k, sy, (uint8_t)(R_WOOD + 9), 16);
            break;
        default: break;
        }
    }
    /* the tiles */
    for (int ty = ty0; ty <= ty1; ty++)
        for (int tx = tx0; tx <= tx1; tx++) {
            int ch = sd_tile(tx, ty), t = -1;
            uint32_t h = (uint32_t)(tx * 2654435761u) ^ (uint32_t)(ty * 40503u);
            const SdCut *cu = sd_cut_at(tx, ty);
            if (cu) { sd_draw_cut(f, cu, ch, tx, ty, tx * SD_TILE - camx, ty * SD_TILE - camy); continue; }   /* a slope (2k) */
            switch (ch) {
            case '#': t = !sd_solid_ch(sd_tile(tx, ty - 1)) ? ST_STONE_TOP : ST_STONE0 + (int)(h % 3); break;
            case '%': t = !sd_solid_ch(sd_tile(tx, ty - 1)) ? ST_BRICK_TOP : ST_BRICK; break;
            case '=': t = ST_LEDGE; break;
            case '^': t = ST_SPIKES; break;
            case 'v': t = ST_SPIKES_DN; break;                     /* (2l) */
            case '<': t = ST_SPIKES_L; break;
            case '>': t = ST_SPIKES_R; break;
            case '*': t = ST_SPIKEBLOCK; break;
            case '~': t = sd_tile(tx, ty - 1) == '~' ? ST_WATER_DEEP : ST_WATER0 + ((int)(SD.t * 6.0f) + tx) % 4; break;
            case 'S': t = !sd_solid_ch(sd_tile(tx, ty - 1)) ? ST_SLATE_TOP : ST_SLATE; break;
            case 'W':                                              /* a cobweb: whole, burning, or gone */
                if (tx < 0 || ty < 0 || tx >= L->w || ty >= L->h || KWEB[ty][tx] == 2) break;
                t = ST_WEB;
                if (KWEB[ty][tx] == 1)
                    for (int k = 0; k < 10; k++) {
                        uint32_t r = sd_hash(tx, ty, k + (int)(SD.t * 20.0f));
                        sd_px(f, tx * SD_TILE - camx + (int)(r % 16), ty * SD_TILE - camy + (int)((r >> 4) % 16), (uint8_t)(R_FLAME + 6 + (int)((r >> 8) % 10)), 31);
                    }
                break;
            default: break;
            }
            if (t >= 0) {
                const uint8_t *pic = side_tile[t];
                if (crawl_xmas) {                                      /* Christmas: snow on the tops and the ledges, the icicles moved about */
                    if (t == ST_STONE_TOP) pic = side_snow[SN_STONE + (int)(h % 3)];
                    else if (t == ST_BRICK_TOP) pic = side_snow[SN_BRICK + (int)(h % 3)];
                    else if (t == ST_LEDGE) pic = side_snow[SN_LEDGE];
                }
                sd_draw_tile(f, pic, tx * SD_TILE - camx, ty * SD_TILE - camy, ch == '~' ? 20 : 17, 1.0f, 0);
            }
        }
    /* the flows, as high as they have risen */
    for (int i = 0; i < L->nth; i++) {
        const SdThing *t = &L->th[i];
        if (t->kind != SDT_FLOW) continue;
        float k = sd_flow_k(t);
        if (k <= 0.02f) continue;
        int top = (int)floorf(sd_flow_top(t)), y1 = (t->y + t->h) * SD_TILE;
        for (int tx = t->x; tx < t->x + t->w; tx++)
            for (int y = top, first = 1; y < y1; y += SD_TILE, first = 0) {
                const uint8_t *tile = side_tile[first ? ST_WATER0 + ((int)(SD.t * 6.0f) + tx) % 4 : ST_WATER_DEEP];
                int sx = tx * SD_TILE - camx, sy = y - camy - (first ? 3 : 0);
                for (int yy = 0; yy < STS && y + yy - (first ? 3 : 0) < y1; yy++)
                    for (int xx = 0; xx < STS; xx++) sd_px(f, sx + xx, sy + yy, tile[yy * STS + xx], 22);
            }
    }
    sd_draw_works(f, camx, camy);                                  /* water running, gates, plates, the traps */
    sd_draw_kit(f, camx, camy);                                    /* the builder's kit (side_kit.c) */
    sd_draw_dodge(f, camx, camy);                                  /* things to dodge (side_dodge.c) */
    /* the falling blocks, shaking and falling */
    for (int i = 0; i < L->nth; i++) {
        const SdThing *t = &L->th[i];
        if (t->kind != SDT_FALL || SD.fall[i].state == 3) continue;
        if (!SD.st[i]) {                                           /* off: only its outline, faint, where it will come */
            int bx = t->x * SD_TILE - camx, by = t->y * SD_TILE - camy;
            for (int k = 0; k < SD_TILE; k += 2) { sd_px(f, bx + k, by, (uint8_t)(R_STONE + 8), 16); sd_px(f, bx + k, by + SD_TILE - 1, (uint8_t)(R_STONE + 8), 16);
                sd_px(f, bx, by + k, (uint8_t)(R_STONE + 8), 16); sd_px(f, bx + SD_TILE - 1, by + k, (uint8_t)(R_STONE + 8), 16); }
            continue;
        }
        const SdFall *fl = &SD.fall[i];
        int shake = fl->state == 1 ? ((int)(fl->t * 40.0f) & 1 ? 1 : -1) : 0;
        sd_draw_tile(f, side_tile[fl->state >= 1 ? ST_FALL_CRACK : ST_FALL], t->x * SD_TILE - camx + shake, t->y * SD_TILE - camy + (int)fl->dy, 17, 1.0f, 0);
    }
    /* the platforms, each on its chains up to the stone above */
    for (int i = 0; i < L->nth; i++) {
        const SdThing *t = &L->th[i];
        if (t->kind != SDT_PLAT) continue;
        const SdPlat *p = &SD.plat[i];
        int px = (int)floorf(p->x) - camx, py = (int)floorf(p->y) - camy;
        for (int side = 0; side < 2; side++) {
            float cx = p->x + (side ? (float)(t->w * SD_TILE) - 12.0f : 4.0f);
            int top = sd_floor_px(p->y) - 1;
            while (top > 0 && !sd_solid(sd_floor_px(cx), top)) top--;
            for (int y = (top + 1) * SD_TILE; y < (int)p->y; y += SD_TILE)
                sd_draw_tile(f, side_tile[ST_CHAIN], (int)cx - 4 - camx, y - camy - ((int)p->y - y < SD_TILE ? SD_TILE - ((int)p->y - y) : 0), 14, 1.0f, 0);
        }
        for (int k = 0; k < t->w; k++) sd_draw_tile(f, side_tile[t->w == 1 ? ST_PLAT_M : k == 0 ? ST_PLAT_L : k == t->w - 1 ? ST_PLAT_R : ST_PLAT_M], px + k * SD_TILE, py, 18, 1.0f, 0);
    }
    /* what lies to be found */
    for (int i = 0; i < L->nth; i++) {
        const SdThing *t = &L->th[i];
        if (SD.taken[i]) continue;
        int loose = t->flags & SDF_LOOSE, bob = loose ? 0 : (int)floorf(1.5f * sinf(SD.t * 3.0f + (float)i));
        int sx = (int)floorf(SD.ix[i]) - 8 - camx, sy = (int)floorf(SD.iy[i]) + 5 - SD_TILE - camy + bob;   /* where it lies now: loose things move */
        switch (t->kind) {
        case SDT_KEY: sd_draw_tile(f, side_tile[ST_KEY0 + t->a], sx, sy, 24, 1.0f, 0); break;
        case SDT_LIFE: sd_draw_tile(f, side_tile[ST_LIFE], sx, sy - bob, 24, 1.0f, 0); break;
        case SDT_POWER: sd_draw_power(f, t->a, sx + 8, sy + 8 - bob, 1.0f); break;
        case SDT_GOLD: {
            static const int SPR[] = { SP_COINS_A, SP_CHALICE, SP_GEMS, SP_CROWN, SP_CHEST };
            int g = clampi(t->a, 0, 4);
            sd_draw_spr(f, crawl_xmas ? SP_PRESENT0 + g : SPR[g], sx + 8, sy + 16, 0, 24, 0);   /* its foot on the tile's foot (it was drawn a tile low); Christmas: presents */
            break;
        }
        default: break;
        }
    }
    /* vermin (side_vermin.c): a tile each, turned to its stone */
    for (int i = 0; i < SD_VERM; i++) {
        const SdVerm *v = &VRM[i];
        if (!v->alive || (v->state == 2 && ((int)(v->die_t * 16.0f) & 1))) continue;
        int tile, rot, flip, ox, oy;
        verm_pose(v, &tile, &rot, &flip, &ox, &oy);
        int light = sd_lit((float)(ox + 8), (float)(oy + 8), 18, 1.0f);
        for (int w = 0; w < STS; w++) for (int u = 0; u < STS; u++) {
            uint8_t c = crawl_xmas && (tile == ST_RAT0 || tile == ST_RAT1) ? side_rathat[tile - ST_RAT0][w * STS + u] : side_tile[tile][w * STS + u];   /* Christmas: its hat */
            if (c == C_CLEAR) continue;
            int x, y; verm_map(rot, flip, u, w, &x, &y);
            sd_px(f, ox + x - camx, oy + y - camy + (v->state == 2 ? (int)(v->die_t * 10.0f) : 0), c, light);
        }
    }
    /* the dead: their bestiary pictures from the side, until their own are drawn (step 13); what strikes them strikes these pixels
     * (side_dead.c's masks). A warning shows: the last of it a white flash, a thrower's bone held up, a skull's fire in its mouth */
    for (int i = 0; i < SD_MOBS; i++) {
        const SdMob *m = &SD.mob[i];
        if (!m->alive) continue;
        if (m->state == SDM_DIE && ((int)(m->t * 16.0f) & 1)) continue;
        int sink = m->state == SDM_DIE ? (int)(m->t * 12.0f) : 0, light = sd_lit(m->x, m->y - 10.0f, 18, 1.0f);
        int warn = m->state != SDM_DIE && m->act == SA_WIND && m->act_t > m->wind - 0.16f && ((int)(m->act_t * 30.0f) & 1);
        if (m->way == SW_DROP && m->state != SDM_DIE)              /* the spider's thread, up to where it is tied */
            for (int y = (int)m->aim_y; y < (int)sd_mob_top(m) + 2; y++) sd_px(f, (int)m->x - camx, y - camy, R_BONE + 9, light);
        if (m->way == SW_LEECH && m->act == SA_HIDE) continue;     /* under the poison: nothing shows (its rings, below) */
        if (m->way == SW_LEECH && m->act == SA_WIND) {             /* bubbles rising where it waits */
            for (int k = 0; k < 6; k++) { uint32_t r = sd_hash(i, k, (int)(SD.t * 12.0f)); sd_px(f, (int)m->x - camx - 5 + (int)(r % 11), (int)m->home_y - camy - (int)((r >> 4) % 4), (uint8_t)(R_MOSS + 12), 24); }
            continue;
        }
        sd_draw_spr(f, sd_mob_spr(m), (int)m->x - camx, (int)m->y - camy + sink, m->face < 0, light, m->hurt_t > 0.1f || warn);
        if (crawl_xmas && m->state != SDM_DIE && (m->kind == MOB_SKEL || m->kind == MOB_SHIELD || m->kind == MOB_KNIGHT || m->kind == MOB_RAT)) {   /* Christmas: its hat */
            int sp = sd_mob_spr(m);
            sd_draw_hat(f, sp, m->kind, (int)m->x - camx, (int)m->y - camy, m->face < 0, light, sp == KINDS[m->kind].side2 ? 1.0f : -0.6f);
        }
        if (m->state == SDM_DIE) continue;
        if (m->act == SA_WIND && m->next == SA_THROW) {
            int hx = (int)m->x + m->face * 3 - camx, hy = (int)sd_mob_top(m) + 2 - camy;
            float k = fminf(1.0f, m->act_t / fmaxf(0.05f, m->wind));
            if (m->way == SW_THROW) for (int d = -2; d <= 2; d++) sd_px(f, hx + d, hy - 2 - (int)(k * 3.0f), (uint8_t)(R_BONE + 14), light + 4);
            else sd_blob(f, m->x + (float)m->face * 5.0f, sd_mob_cy(m) - 2.0f, 0.8f + 1.8f * k, R_FLAME, 15);
        }
        if (m->act == SA_LASH && m->act_t < 0.24f) {               /* the whip, out from his hand */
            float hx = m->x + (float)m->face * 6.0f, hy = sd_mob_top(m) + 10.0f;
            int n = (int)fabsf(m->aim_x - hx);
            for (int p = 0; p <= n; p++) {
                float k = (float)p / (float)imax(1, n);
                sd_px(f, (int)floorf(hx + (m->aim_x - hx) * k) - camx, (int)floorf(hy + (m->aim_y - hy) * k) - camy, (uint8_t)(R_BONE + 6 + (p & 1) * 4), light + 4);
            }
        }
    }
    /* the shots: their pixels are what strike (sd_shot_shape) */
    for (int i = 0; i < SD_SHOTS; i++) {
        const SdShot *s = &SD.shot[i];
        if (!s->alive) continue;
        if (s->kind == SS_BONE) {
            int dx[SD_SHOT_PX], dy[SD_SHOT_PX], n = sd_shot_shape(s, dx, dy);
            for (int k = 0; k < n; k++) sd_px(f, (int)floorf(s->x) + dx[k] - camx, (int)floorf(s->y) + dy[k] - camy, (uint8_t)(R_BONE + (k == 0 || k == n - 1 ? 15 : 12)), 26);
            continue;
        }
        if (s->kind == SS_EMBER || s->kind == SS_FIREBALL) {
            float r = sd_shot_r(s);
            for (int k = 3; k >= 1; k--) sd_blob(f, s->x - s->vx * 0.02f * (float)k, s->y - s->vy * 0.02f * (float)k, r * (1.0f - 0.25f * (float)k), R_FLAME, 12 - k * 2);
            sd_blob(f, s->x, s->y, r, R_FLAME, 15);
            continue;
        }
        if (s->kind == SS_FLASK) { sd_blob(f, s->x, s->y, sd_shot_r(s), R_MOSS, 13); continue; }
        int ramp = s->el == EL_FIRE ? R_FLAME : s->el == EL_FROST ? R_GLOW : s->el == EL_SPIRIT ? R_GHOST : s->el == EL_PHYS ? R_BONE : R_GLOW;
        for (int k = 3; k >= 0; k--) sd_blob(f, s->x - s->vx * 0.012f * (float)k, s->y, sd_shot_r(s) - 0.5f * (float)k, ramp, 15 - k * 2);
    }
    if (SD.beam_t > 0.0f) {                                        /* lightning: jagged, a moment */
        float x = SD.bx0, y = SD.by0;
        int n = imax(2, (int)(fabsf(SD.bx1 - SD.bx0) / 6.0f));
        for (int k = 1; k <= n; k++) {
            float nx = SD.bx0 + (SD.bx1 - SD.bx0) * (float)k / (float)n, ny = SD.by0 + (SD.by1 - SD.by0) * (float)k / (float)n + (k < n ? (float)((k * 7 + (int)(SD.t * 60.0f)) % 7 - 3) : 0.0f);
            for (int j = 0; j <= 6; j++) { float a = (float)j / 6.0f; sd_px(f, (int)(x + (nx - x) * a) - camx, (int)(y + (ny - y) * a) - camy, R_GLOW + 15, 24); }
            x = nx; y = ny;
        }
    }
    if (SD.holding) {                                              /* the flask held: its arc dotted, and where it lands */
        float vx, vy, x = SD.x + (float)SD.face * 6.0f, y = SD.y - SD_HAND;
        sd_flask_way(sd_flask_k(), &vx, &vy);
        for (int i = 0; i < 400; i++) {
            float nx = x + vx * 0.01f, ny = y + vy * 0.01f;
            vy += SD_G * 0.01f;
            if (sd_solid(sd_floor_px(nx), sd_floor_px(ny)) || ny > (float)(L->h * SD_TILE)) break;
            x = nx; y = ny;
            if (i % 4 == 0) sd_px(f, (int)x - camx, (int)y - camy, R_MOSS + 13, 24);
        }
        int mx = (int)SD.mark_x - camx, my = (int)SD.mark_y - camy;
        for (int k = -3; k <= 3; k++) { sd_px(f, mx + k, my + k, R_MOSS + 15, 24); sd_px(f, mx + k, my - k, R_MOSS + 15, 24); }
    }
    /* the caster */
    if (!(SD.inv_t > 0.0f && !SD.dying && ((int)(SD.inv_t * 14.0f) & 1))) {
        int sx = (int)floorf(SD.x) - camx - SF_W / 2, sy = (int)floorf(SD.y) - camy - SF_H;
        int light = sd_lit(SD.x, SD.y - 14.0f, 17, 1.0f);
        const uint8_t *fr = side_fig[clampi(SD.frame, 0, NSF - 1)];
        for (int y = 0; y < SF_H; y++)
            for (int x = 0; x < SF_W; x++) {
                uint8_t c = fr[y * SF_W + (SD.face < 0 ? SF_W - 1 - x : x)];
                if (c != C_CLEAR) sd_px(f, sx + x, sy + y, SD.pois_k > 0.0f && c != R_STONE && ((x + y) & 3) == 0 ? (uint8_t)(R_MOSS + 9) : c, light);
            }
        for (int k = 0; k < NPW; k++) {                            /* a powerup on the caster: an edge of its colour, flickering; sparks at
                                                                      the hand for quickened hands */
            if (FX.pw[k] <= 0.0f) continue;
            float left = FX.pw[k];
            if (left < 2.0f && ((int)(SD.t * 10.0f) & 1)) continue; /* (running out: it blinks) */
            static const int RAMP[NPW] = { R_GOLD, R_FLAME, R_GHOST };
            for (int y = -1; y <= SF_H; y++) for (int x = -1; x <= SF_W; x++) {
                int inside = x >= 0 && y >= 0 && x < SF_W && y < SF_H && fr[y * SF_W + (SD.face < 0 ? SF_W - 1 - x : x)] != C_CLEAR;
                if (inside) continue;
                int near = 0;
                for (int d = 0; d < 4 && !near; d++) {
                    int nx = x + (d == 0) - (d == 1), ny = y + (d == 2) - (d == 3);
                    near = nx >= 0 && ny >= 0 && nx < SF_W && ny < SF_H && fr[ny * SF_W + (SD.face < 0 ? SF_W - 1 - nx : nx)] != C_CLEAR;
                }
                if (!near || (k == PW_RAPID) || ((x * 3 + y + (int)(SD.t * 12.0f)) % (k == PW_WARD ? 2 : 3)) == 0) continue;
                sd_px(f, sx + x, sy + y, (uint8_t)(RAMP[k] + 10 + (int)(sd_hash(x, y, (int)(SD.t * 10.0f)) % 5)), 31);
            }
            if (k == PW_RAPID) for (int s = 0; s < 3; s++) {
                float a = SD.t * 9.0f + (float)s * 2.1f;
                sd_px(f, (int)floorf(SD.x) - camx + SD.face * 6 + (int)lroundf(cosf(a) * 3.0f), (int)floorf(SD.y - SD_HAND) - camy + (int)lroundf(sinf(a) * 3.0f), (uint8_t)(R_GOLD + 14), 31);
            }
        }
    }
    sd_hud(f);                                                     /* the panels, over the view (2j) */
    for (int k = 0, n = 0; k < NPW; k++) {                         /* the powerups' time left, under the left panel: the icon and a bar running down */
        if (FX.pw[k] <= 0.0f) continue;
        int cx = 14 + n * 26, cy = SDH_Y + SDH_H + 12;
        sd_draw_power(f, k, cx, cy, 1.0f);
        int bw = (int)(18.0f * FX.pw[k] / fmaxf(FX.pw_full[k], 0.1f));
        for (int x = 0; x < 18; x++) f->pix[(cy + 9) * W + cx - 9 + x] = x < bw ? (uint8_t)(k == PW_RAPID ? R_GOLD + 13 : k == PW_MIGHT ? R_FLAME + 12 : R_GHOST + 13) : (uint8_t)(R_STONE + 4);
        n++;
    }
}
