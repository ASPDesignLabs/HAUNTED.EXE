/* A part of scene_crawl.c (docs/PLAN-tidy.md): it is #included there in its place and never compiled on its own.
 * The spells' particles drawn (docs/PLAN-spellfx.md; game/spellfx.c keeps them): the marks on the stone, a spear standing in
 * it, the particles each in its way; Hellfire's heat and a frame's flash over the view (fx_post). They glow, lit by nothing,
 * and hide behind the walls. */

static int fx_on_screen(float x, float y, float z, float dx, float dy, float horizon, int *ix, int *iy, float *dep) {
    float sx, sy;
    if (!project(x, y, z, dx, dy, horizon, &sx, &sy, dep) || *dep > 14.0f) return 0;
    *ix = (int)sx; *iy = (int)sy;
    return *ix >= 0 && *ix < W && *iy >= 0 && *iy < H && *dep < zbuf[*ix];
}
static void fx_px(Frame *f, int x, int y, int s, uint8_t c) {
    for (int v = 0; v < s; v++)
        for (int u = 0; u < s; u++) {
            int px = x + u - s / 2, py = y + v - s / 2;
            if (px >= 0 && px < W && py >= 0 && py < H) f->pix[py * W + px] = c;
        }
}
static void fx_line(Frame *f, int x0, int y0, int x1, int y1, uint8_t head, uint8_t tail) {   /* a screen line, head to tail */
    int n = imax(abs(x1 - x0), abs(y1 - y0));
    if (n > 24) n = 24;
    for (int k = 0; k <= n; k++) {
        int x = x0 + (n ? (x1 - x0) * k / n : 0), y = y0 + (n ? (y1 - y0) * k / n : 0);
        if (x >= 0 && x < W && y >= 0 && y < H) f->pix[y * W + x] = k * 2 < n ? head : tail;
    }
}
static uint8_t fx_col(const FxP *p, float u) {
    if (p->ramp == C_WHITE) return C_WHITE;
    return ramp_at(p->ramp, (int)lerpf((float)p->ramp_hi, (float)p->ramp_lo, u));
}

/* a mark on the stone or the floor: points cast on its plane by its seed, kept by the wall's own depth */
static void fx_draw_mark(Frame *f, const FxMark *m, float dx, float dy, float horizon) {
    float fade = 1.0f - smoothstepf(m->life - 1.5f, m->life, m->t), young = 1.0f - smoothstepf(0.0f, 0.9f, m->t);
    uint32_t r = m->seed;
    int n = m->floor ? 700 : 520, cx = (int)floorf(m->x), cy = (int)floorf(m->y);
    for (int k = 0; k < n; k++) {
        float a = rng_f(&r) * TAU_F, h = rng_f(&r), keep = rng_f(&r), d;
        float spoke = 0.0f;
        if (m->el == EL_FROST || m->el == EL_PHYS || m->el == EL_LIGHT) {   /* rime feathers, cracks: along spokes */
            int ns = m->el == EL_FROST ? 7 : 5;
            float sa = (float)((int)(a / TAU_F * ns)) * TAU_F / ns + (float)(m->seed % 97) * 0.07f;
            a = sa + (rng_f(&r) - 0.5f) * (m->el == EL_FROST ? 0.35f : 0.05f) * (1.0f + h);   /* cracks are thin */
            d = h * m->r * 1.4f; spoke = 1.0f;
        } else d = sqrtf(h) * m->r;
        if (keep > fade || (m->el != EL_FROST && spoke && (k % 3))) continue;   /* cracks: a third of the points, so they stay lines */
        float ox = cosf(a) * d, oz = sinf(a) * d, px, py, pz;
        if (m->floor) { px = m->x + ox; py = m->y + oz * 1.0f; pz = 0.005f; if (blocks_light((int)px, (int)py)) continue; }
        else {
            px = m->x + m->tx * ox; py = m->y + m->ty * ox; pz = m->z + oz;
            if (pz < 0.02f || pz > 0.98f || (m->tx != 0.0f ? (int)floorf(px) != cx : (int)floorf(py) != cy)) continue;   /* on its own face */
        }
        float sx, sy, dep;
        if (!project(px, py, pz, dx, dy, horizon, &sx, &sy, &dep) || dep > 14.0f) continue;
        int x = (int)sx, y = (int)sy;
        if (x < 0 || x >= W || y < 0 || y >= H || dep >= zbuf[x] + (m->floor ? 0.0f : 0.06f)) continue;
        float rr = d / (m->r * (spoke ? 1.4f : 1.0f) + 1e-4f);
        uint8_t c;
        switch (m->el) {
        case EL_FIRE: c = young > 0.0f && rr < 0.45f && keep < young ? ramp_at(R_FLAME, (int)(6 + 9 * young * (1.0f - rr))) : (uint8_t)(R_STONE + (rr < 0.6f ? 1 : 2 + (int)(keep * 2))); break;
        case EL_FROST: c = rr > 0.8f && keep < 0.5f ? (uint8_t)C_WHITE : ramp_at(R_GLOW, (int)(13 - rr * 6)); break;
        case EL_LIGHT: c = rr < 0.25f ? (uint8_t)(R_STONE + 1) : young > 0.6f ? ramp_at(R_GOLD, (int)(12 * young)) : (uint8_t)(R_STONE + 2); break;
        case EL_POISON: c = ramp_at(R_MOSS, (int)(9 - rr * 4 + (keep < 0.1f ? 4 : 0))); break;
        default: c = (uint8_t)(R_STONE + 1 + (rr > 0.7f)); break;
        }
        f->pix[y * W + x] = c;
        if (m->floor && dep < 3.0f && x + 1 < W) f->pix[y * W + x + 1] = c;   /* the floor near: a little wider */
    }
}

static void render_spellfx(Frame *f, float dx, float dy, float horizon) {
    if (!SPX.synced) return;
    int gentle = fx_mode() != FXM_FULL;
    for (int i = 0; i < FX_NMARK; i++) if (SPX.mark[i].alive) fx_draw_mark(f, &SPX.mark[i], dx, dy, horizon);
    for (int i = 0; i < FX_NSPEAR; i++) {                          /* a spear in the stone, shuddering a moment */
        const FxSpear *s = &SPX.spear[i];
        if (!s->alive) continue;
        float sh = s->t < 0.2f ? sinf(s->t * 110.0f) * 0.03f * (1.0f - s->t / 0.2f) : 0.0f, L = 0.38f;
        float bx = s->x - s->ux * L - s->uy * sh, by = s->y - s->uy * L + s->ux * sh;
        float light = clampf(lm_at(s->x, s->y) + 0.25f, 0.2f, 1.2f);
        uint8_t core = shade((uint8_t)(R_BONE + 13), light, 0, 0), halo = shade((uint8_t)(R_BONE + 7), light, 0, 0);
        line3d(f, dx, dy, horizon, s->x, s->y, s->z, bx, by, s->z, core, halo, s->t > 0.8f);
    }
    for (int i = 0; i < FX_NP; i++) {
        const FxP *p = &SPX.p[i];
        if (!p->alive) continue;
        float u = p->t / p->life, x = p->x, y = p->y, z = p->z, dep;
        if (p->flags & PF_CURL) { float w = sinf(p->ph + p->t * 8.0f) * 0.05f * (0.3f + u); x += -dy * w; y += dx * w; }
        int ix, iy;
        if (!fx_on_screen(x, y, z, dx, dy, horizon, &ix, &iy, &dep)) continue;
        float sc = FOCAL / dep;                                    /* pixels to a cell, here */
        uint8_t c = fx_col(p, u);
        if ((p->flags & PF_TWINKLE) && (hash2(i, (int)(G.t * 24.0)) & 3) == 0) c = C_WHITE;
        int sz = clampi((int)(p->size * sc * 0.03f + 0.5f), 1, (p->flags & PF_TWINKLE) || p->kind == PK_GOB ? 3 : 4);
        switch (p->kind) {
        case PK_DOT: fx_px(f, ix, iy, sz, c); break;
        case PK_GOB:
            if (p->flags & PF_STUCK) { fx_px(f, ix, iy, 1, c); if (ix + 1 < W) f->pix[iy * W + ix + 1] = c; if (sz > 1 && ix - 1 >= 0) f->pix[iy * W + ix - 1] = ramp_at(p->ramp, p->ramp_lo); }
            else fx_px(f, ix, iy, sz + 1, c);
            break;
        case PK_STREAK: case PK_SHARD: {                          /* drawn along its way: a spark's streak, a splinter's length */
            float k = p->kind == PK_SHARD ? 0.08f : 0.045f, tx = x - p->vx * k, ty = y - p->vy * k, tz = z - p->vz * k, td, tsx, tsy;
            if (!project(tx, ty, tz, dx, dy, horizon, &tsx, &tsy, &td)) { fx_px(f, ix, iy, 1, c); break; }
            uint8_t head = p->kind == PK_SHARD ? (u < 0.5f ? (uint8_t)C_WHITE : c) : (u < 0.3f ? (uint8_t)C_WHITE : c);
            fx_line(f, ix, iy, (int)tsx, (int)tsy, head, c);
            break; }
        case PK_STAR: {                                            /* a frame's star: a cross, and a smaller one turned */
            if (gentle && p->ramp == C_WHITE) break;
            int arm = clampi((int)(p->size * sc * 0.36f), 3, 40), dg = arm * 2 / 3;
            uint8_t edge = p->ramp == C_WHITE ? (uint8_t)(R_GLOW + 12) : ramp_at(p->ramp, p->ramp_lo);
            fx_line(f, ix - arm, iy, ix + arm, iy, C_WHITE, edge); fx_line(f, ix + arm, iy, ix - arm, iy, C_WHITE, edge);
            fx_line(f, ix, iy - arm, ix, iy + arm, C_WHITE, edge); fx_line(f, ix, iy + arm, ix, iy - arm, C_WHITE, edge);
            fx_line(f, ix - dg / 2, iy - dg / 2, ix + dg / 2, iy + dg / 2, edge, edge); fx_line(f, ix - dg / 2, iy + dg / 2, ix + dg / 2, iy - dg / 2, edge, edge);
            fx_px(f, ix, iy, clampi(arm / 4, 1, 4), C_WHITE);
            break; }
        case PK_BUBBLE: {                                          /* rising, then a pop */
            int rr = clampi((int)(sc * 0.012f * (1.0f + u)), 1, 3);
            if (u < 0.85f) { for (int q = 0; q < 8; q++) { int bx = ix + (int)lrintf(cosf((float)q * TAU_F / 8.0f) * rr), by = iy + (int)lrintf(sinf((float)q * TAU_F / 8.0f) * rr);
                                 if (bx >= 0 && bx < W && by >= 0 && by < H) f->pix[by * W + bx] = c; } }
            else for (int q = 0; q < 4; q++) { int bx = ix + (q & 1 ? rr + 1 : -rr - 1) * (q < 2), by = iy + (q & 1 ? rr + 1 : -rr - 1) * (q >= 2);
                                               if (bx >= 0 && bx < W && by >= 0 && by < H) f->pix[by * W + bx] = ramp_at(p->ramp, p->ramp_hi); }
            break; }
        case PK_BRANCH: {                                          /* a fork off the bolt, jagged, gone in a few frames */
            uint32_t r = hash2(i, (int)(G.t * 30.0));
            float px = p->x, py = p->y, pz = p->z, a = p->ph;
            for (int s = 0; s < 3; s++) {
                a += (rng_f(&r) - 0.5f) * 1.2f;
                float nx = px + cosf(a) * 0.22f, ny = py + sinf(a) * 0.22f, nz = pz + (rng_f(&r) - 0.5f) * 0.16f;
                line3d(f, dx, dy, horizon, px, py, pz, nx, ny, nz, s ? ramp_at(R_GOLD, 10) : (uint8_t)C_WHITE, ramp_at(R_GOLD, 5), s == 2);
                px = nx; py = ny; pz = nz;
            }
            break; }
        }
    }
}

/* over the view, after the hand: Hellfire's heat shimmering where it fell; a frame's flash (neither when gentle) */
static void fx_post(Frame *f, float dx, float dy, float horizon) {
    if (!SPX.synced || fx_mode() != FXM_FULL) return;
    if (SPX.shim_t > 0.0f) {
        float sx, sy, dep;
        if (project(SPX.shim_x, SPX.shim_y, 0.35f, dx, dy, horizon, &sx, &sy, &dep)) {
            float k = SPX.shim_t / 1.1f, sc = FOCAL / dep;
            int x0 = clampi((int)(sx - sc * 0.5f), 0, W - 1), x1 = clampi((int)(sx + sc * 0.5f), 0, W - 1);
            int y0 = clampi((int)(sy - sc * 0.6f), 0, H - 1), y1 = clampi((int)(sy + sc * 0.3f), 0, H - 1);
            uint8_t row[W];
            for (int y = y0; y <= y1; y++) {
                float e = 1.0f - fabsf((float)(y - y0) / (float)imax(1, y1 - y0) * 2.0f - 1.0f);   /* most in the middle */
                int sh = (int)lrintf(sinf((float)y * 0.7f + (float)G.t * 25.0f) * 2.0f * k * e);
                if (!sh) continue;
                memcpy(row, f->pix + y * W, W);
                for (int x = x0; x <= x1; x++) f->pix[y * W + x] = row[clampi(x + sh, 0, W - 1)];
            }
        }
    }
    if (SPX.flash > 0.0f) {                                         /* everything a step brighter, a frame */
        for (int i = 0; i < W * H; i++) {
            uint8_t c = f->pix[i];
            if (c >= 1 && c < C_WHITE) { int b = (c - 1) & 15; f->pix[i] = (uint8_t)(c - b + imin(15, b + 4)); }
            else if (c >= R_GOLD && c < R_GOLD + NGOLD) f->pix[i] = (uint8_t)imin(R_GOLD + NGOLD - 1, c + 3);
        }
    }
}
static float fx_shake_ang(void) { return SPX.synced && fx_mode() == FXM_FULL ? SPX.shake * 0.018f * sinf((float)G.t * 67.0f) : 0.0f; }
static float fx_shake_up(void) { return SPX.synced && fx_mode() == FXM_FULL ? SPX.shake * 3.5f * sinf((float)G.t * 53.0f + 1.3f) : 0.0f; }
