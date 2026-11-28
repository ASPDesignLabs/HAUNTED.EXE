/* A part of scene_crawl.c (docs/PLAN-tidy.md): it is #included there in its place and never compiled on its own.
 * Vermin in a side passage (docs/PLAN-vermin.md): rats and spiderlings, a tile each, not kinds: no record, no souls, nothing saved.
 * A rat runs its floor back and forth, turning at walls and edges; a spiderling keeps to the stone, along floors, up walls and over
 * ceilings, turning every corner, and drops on the caster passing under it. Each bites on touch, a nudge; each dies to a spell, a
 * flask's splash or lightning, struck by its pixels as it is drawn. The dream is not taught them. */

#define SD_VERM 32
#define VERM_SPEED_RAT 62.0f
#define VERM_SPEED_LING 46.0f
typedef struct {
    int alive, kind, thing, state;                                 /* kind 0 rat, 1 spiderling; state: 0 going, 1 falling, 2 dying */
    float x, y, vy, t, cool, die_t;                                /* a rat: its feet; a spiderling: the middle of its cell, drawn hugging its stone */
    int face;                                                      /* a rat's way, -1 or 1 */
    int cx, cy, dx, dy, sx, sy, wrap;                              /* a spiderling: its cell, its way along the stone, the stone's side; turning a corner */
    float k;                                                       /* how far to the next cell, 0 to 1 */
    int pix, pd, side, prot;                                       /* near a slope (2k): its hand on the stone's outline, pixel by pixel:
                                                                      the way it goes (E S W N), which hand the stone is on, as drawn */
    float fx, fy, acc;                                             /* the open pixel by the stone it is at; pixels owed */
} SdVerm;
static SdVerm VRM[SD_VERM];

static int verm_solid(int tx, int ty) { return sd_solid(tx, ty); }
static void verm_says(const SdVerm *v, const char *what) {
#ifdef CRAWL_DEBUG
    fprintf(stderr, "EVENT side_vermin %s %s at %.0f,%.0f t=%.2f\n", v->kind ? "spiderling" : "rat", what, v->x, v->y, SD.t);
#else
    (void)v; (void)what;
#endif
}
/* near a slope a spiderling keeps a hand on the stone's outline, a pixel at a time (2k); its stone's way there from the stone nearby */
static const int VD4[4][2] = { { 1, 0 }, { 0, 1 }, { -1, 0 }, { 0, -1 } };   /* E S W N: a right turn on the screen is the next */
static int vp_open(int x, int y) { return !sd_solid_pt((float)x + 0.5f, (float)y + 0.5f); }
static void vp_stone(const SdVerm *v, float *sx, float *sy) {      /* toward the stone, from the solid pixels about it */
    float ax = 0.0f, ay = 0.0f; int x = (int)v->fx, y = (int)v->fy;
    for (int j = -3; j <= 3; j++) for (int i = -3; i <= 3; i++) if (!vp_open(x + i, y + j)) { ax += (float)i; ay += (float)j; }
    float l = hypotf(ax, ay);
    if (l < 0.01f) { *sx = (float)VD4[(v->pd + (v->side > 0 ? 1 : 3)) % 4][0]; *sy = (float)VD4[(v->pd + (v->side > 0 ? 1 : 3)) % 4][1]; return; }
    *sx = ax / l; *sy = ay / l;
}
/* a spiderling's place drawn: its cell's middle moved toward the next, and pressed to its stone */
static void verm_pos(const SdVerm *v, float *x, float *y) {
    if (v->kind == 0 || v->state == 1) { *x = v->x; *y = v->y; return; }
    if (v->pix) { float sx, sy; vp_stone(v, &sx, &sy); *x = v->fx + 0.5f - sx * 3.5f; *y = v->fy + 0.5f - sy * 3.5f; return; }
    *x = (float)(v->cx * SD_TILE) + 8.0f + (float)v->dx * v->k * SD_TILE + (float)v->sx * 4.0f;
    *y = (float)(v->cy * SD_TILE) + 8.0f + (float)v->dy * v->k * SD_TILE + (float)v->sy * 4.0f;
}
/* how it is drawn: the tile, its turn (0 upright, 1 its feet to the right, 2 upside down, 3 its feet to the left) and whether flipped */
static void verm_pose(const SdVerm *v, int *tile, int *rot, int *flip, int *ox, int *oy) {
    float x, y; verm_pos(v, &x, &y);
    *tile = (v->kind ? ST_LING0 : ST_RAT0) + (((int)(v->t * 8.0f)) & 1);
    if (v->kind == 0 || v->state == 1) { *rot = 0; *flip = v->face < 0 || (v->kind && v->state == 1 && v->dx < 0); *ox = (int)x - 8; *oy = (int)y - 16 + (v->kind ? 8 : 0); return; }
    int ddx = v->dx, ddy = v->dy;
    if (v->pix) { *rot = v->prot; ddx = VD4[v->pd][0]; ddy = VD4[v->pd][1]; }
    else *rot = v->sy > 0 ? 0 : v->sx > 0 ? 1 : v->sy < 0 ? 2 : 3;
    int fwd = *rot == 0 ? ddx > 0 : *rot == 1 ? ddy < 0 : *rot == 2 ? ddx < 0 : ddy > 0;   /* going the way its picture faces */
    *flip = !fwd; *ox = (int)x - 8; *oy = (int)y - 8;
}
/* a pixel of the tile at (u, v) on the screen, turned and flipped as drawn */
static void verm_map(int rot, int flip, int u, int w, int *x, int *y) {
    if (flip) u = STS - 1 - u;
    switch (rot) {
    case 1: *x = w; *y = STS - 1 - u; break;
    case 2: *x = STS - 1 - u; *y = STS - 1 - w; break;
    case 3: *x = STS - 1 - w; *y = u; break;
    default: *x = u; *y = w; break;
    }
}
static int verm_px(const SdVerm *v, int wx, int wy) {               /* one of its pixels at (wx, wy) in the passage */
    if (!v->alive || v->state == 2) return 0;
    int tile, rot, flip, ox, oy;
    verm_pose(v, &tile, &rot, &flip, &ox, &oy);
    if (wx < ox || wy < oy || wx >= ox + STS || wy >= oy + STS) return 0;
    for (int w = 0; w < STS; w++) for (int u = 0; u < STS; u++) {   /* (small: each of its pixels where it lands) */
        int x, y; verm_map(rot, flip, u, w, &x, &y);
        if (ox + x == wx && oy + y == wy) return side_tile[tile][w * STS + u] != C_CLEAR;
    }
    return 0;
}
static int verm_touches(const SdVerm *v) {                          /* its pixels over the caster's */
    if (SD.dying || !v->alive || v->state == 2) return 0;
    float x, y; verm_pos(v, &x, &y);
    if (fabsf(x - SD.x) > 16.0f || fabsf(y - (SD.y - 8.0f)) > 20.0f) return 0;
    int tile, rot, flip, ox, oy;
    verm_pose(v, &tile, &rot, &flip, &ox, &oy);
    for (int w = 0; w < STS; w++) for (int u = 0; u < STS; u++) {
        if (side_tile[tile][w * STS + u] == C_CLEAR) continue;
        int px, py; verm_map(rot, flip, u, w, &px, &py);
        if (sd_fig_px(ox + px, oy + py)) return 1;
    }
    return 0;
}
static void verm_kill(SdVerm *v, const char *how) {
    if (v->state == 2) return;
    v->state = 2; v->die_t = 0.0f;
    float x, y; verm_pos(v, &x, &y); v->x = x; v->y = y;
    sd_sfx_at(v->kind ? SFX_SKITTER : SFX_RAT_SQUEAL, 0.6f, x, y);
    verm_says(v, how);
}

/* ---- laid as the passage opens ---- */
static void sd_verm_build(void) {
    memset(VRM, 0, sizeof VRM);
    const SdLevel *L = SD.L;
    int n = 0;
    for (int i = 0; i < L->nth && n < SD_VERM; i++) {
        const SdThing *t = &L->th[i];
        if (t->kind != SDT_VERMIN) continue;
        SdVerm *v = &VRM[n++];
        v->alive = 1; v->kind = t->a; v->thing = i; v->face = (i & 1) ? -1 : 1; v->t = (float)i * 0.37f;
        v->x = (float)(t->x * SD_TILE) + 8.0f; v->y = (float)((t->y + 1) * SD_TILE);
        if (v->kind == 1) {                                        /* a spiderling: the stone nearest, below first */
            v->cx = t->x; v->cy = t->y;
            static const int S4[4][2] = { { 0, 1 }, { 1, 0 }, { -1, 0 }, { 0, -1 } };
            v->state = 1; v->x = (float)(t->x * SD_TILE) + 8.0f; v->y = (float)(t->y * SD_TILE) + 8.0f;
            for (int k = 0; k < 4; k++) if (verm_solid(t->x + S4[k][0], t->y + S4[k][1])) {
                v->sx = S4[k][0]; v->sy = S4[k][1]; v->state = 0;
                v->dx = -v->sy * v->face; v->dy = v->sx * v->face;   /* along it, one way or the other */
                if (!v->dx && !v->dy) v->dx = 1;
                break;
            }
        }
    }
}

/* ---- each step ---- */
static int verm_near_cut(int tx, int ty) {
    for (int j = -1; j <= 1; j++) for (int i = -1; i <= 1; i++) if (sd_cut_at(tx + i, ty + j)) return 1;
    return 0;
}
static int vp_step(SdVerm *v) {                                    /* a pixel along the outline, its hand on the stone; 0: turned only */
    int x = (int)v->fx, y = (int)v->fy, ts = (v->pd + (v->side > 0 ? 1 : 3)) % 4, ta = (v->pd + (v->side > 0 ? 3 : 1)) % 4;
    if (vp_open(x + VD4[ts][0], y + VD4[ts][1])) { v->pd = ts; v->fx += (float)VD4[ts][0]; v->fy += (float)VD4[ts][1]; return 1; }   /* round an outer corner */
    if (vp_open(x + VD4[v->pd][0], y + VD4[v->pd][1])) { v->fx += (float)VD4[v->pd][0]; v->fy += (float)VD4[v->pd][1]; return 1; }
    v->pd = ta;                                                    /* an inner corner: turn from it */
    return 0;
}
static void vp_face(SdVerm *v) {                                   /* how it is drawn from the stone's way, holding to the last unless clear */
    float sx, sy; vp_stone(v, &sx, &sy);
    int want = fabsf(sy) >= fabsf(sx) ? (sy > 0.0f ? 0 : 2) : (sx > 0.0f ? 1 : 3);
    if (want != v->prot && (fabsf(fabsf(sx) - fabsf(sy)) > 0.35f || ((want ^ v->prot) & 1) == 0)) v->prot = want;
}
static int verm_to_pix(SdVerm *v) {                                /* from its cell to the outline */
    float x, y; verm_pos(v, &x, &y);
    int found = 0;
    for (int i = 0; i < 16; i++) {
        float nx = x + (float)v->sx, ny = y + (float)v->sy;
        if (!vp_open((int)floorf(nx), (int)floorf(ny))) { found = 1; break; }
        x = nx; y = ny;
    }
    if (!found) return 0;
    v->fx = floorf(x); v->fy = floorf(y); v->acc = 0.0f;
    for (int d = 0; d < 4; d++) if (VD4[d][0] == v->dx && VD4[d][1] == v->dy) v->pd = d;
    v->side = VD4[(v->pd + 1) % 4][0] == v->sx && VD4[(v->pd + 1) % 4][1] == v->sy ? 1 : -1;
    v->prot = v->sy > 0 ? 0 : v->sx > 0 ? 1 : v->sy < 0 ? 2 : 3;
    v->pix = 1; v->wrap = 0;
    return 1;
}
static int verm_to_tile(SdVerm *v) {                               /* back to its cells, on a plain face of whole stone */
    int sd = (v->pd + (v->side > 0 ? 1 : 3)) % 4, cx = sd_floor_px(v->fx + 0.5f), cy = sd_floor_px(v->fy + 0.5f);
    int sx = VD4[sd][0], sy = VD4[sd][1], dx = VD4[v->pd][0], dy = VD4[v->pd][1];
    if (!sd_solid_open(cx + sx, cy + sy) || sd_solid(cx, cy)) return 0;
    float mx = (float)(cx * SD_TILE) + 8.0f, my = (float)(cy * SD_TILE) + 8.0f;
    float along = (v->fx + 0.5f - mx) * (float)dx + (v->fy + 0.5f - my) * (float)dy, off = (v->fx + 0.5f - mx) * (float)sx + (v->fy + 0.5f - my) * (float)sy;
    if (along < 0.0f || along > 4.0f || off < 6.0f || !sd_solid_open(cx + dx + sx, cy + dy + sy) || sd_solid(cx + dx, cy + dy)) return 0;
    v->cx = cx; v->cy = cy; v->sx = sx; v->sy = sy; v->dx = dx; v->dy = dy; v->k = along / SD_TILE; v->wrap = 0; v->pix = 0;
    return 1;
}
static void verm_ling_pix(SdVerm *v, float dt) {                   /* along the outline, near a slope */
    int x = (int)v->fx, y = (int)v->fy, held = 0;
    for (int j = -1; j <= 1; j++) for (int i = -1; i <= 1; i++) held |= !vp_open(x + i, y + j);   /* (beside it, or a corner of it) */
    if (!held) { float px, py; verm_pos(v, &px, &py); v->pix = 0; v->state = 1; v->x = px; v->y = py; v->vy = 0.0f; return; }   /* nothing to hold: it falls */
    if (v->prot == 2 && !SD.dying) {                               /* under a roof, over the caster: it lets go */
        float px, py; verm_pos(v, &px, &py);
        if (fabsf(SD.x - px) < 8.0f && SD.y > py && SD.y - py < 9.0f * SD_TILE && sd_line_clear(px, py + 6.0f, SD.x, SD.y - SD_HT)) {
            v->pix = 0; v->state = 1; v->x = px; v->y = py; v->vy = 0.0f; sd_sfx_at(SFX_SKITTER, 0.6f, px, py); verm_says(v, "drops");
            return;
        }
    }
    v->acc += VERM_SPEED_LING * dt;
    for (int guard = 0; v->acc >= 1.0f && guard < 12; guard++) if (vp_step(v)) v->acc -= 1.0f;
    vp_face(v);
    if (!verm_near_cut(sd_floor_px(v->fx), sd_floor_px(v->fy))) verm_to_tile(v);
}
static void verm_ling(SdVerm *v, float dt) {
    if (v->state == 0 && v->pix) { verm_ling_pix(v, dt); return; }
    if (v->state == 0 && SD.L->ncut && verm_near_cut(v->cx, v->cy) && verm_to_pix(v)) { verm_ling_pix(v, dt); return; }   /* a slope near (2k) */
    if (v->state == 1) {                                           /* falling: onto the floor, then along it toward where the caster was */
        v->vy = fminf(SD_FALL_MAX, v->vy + SD_G * dt);
        float ny = v->y + v->vy * dt;
        int tx = sd_floor_px(v->x), ty = sd_floor_px(ny + 4.0f);
        float sl;
        if (SD.L->ncut && verm_near_cut(tx, ty) && sd_floor_surf(v->x, v->y, ny + 4.0f, &sl)) {   /* onto a slope (2k): its hand on it */
            v->state = 0; v->pix = 1; v->fx = floorf(v->x); v->fy = floorf(sl - 0.5f); v->acc = 0.0f; v->prot = 0;
            v->pd = SD.x >= v->x ? 0 : 2; v->side = v->pd == 0 ? 1 : -1;
            verm_says(v, "lands");
        } else if (verm_solid(tx, ty)) {
            v->state = 0; v->cx = tx; v->cy = ty - 1; v->sx = 0; v->sy = 1; v->k = 0.0f;
            v->dx = SD.x >= v->x ? 1 : -1; v->dy = 0; v->wrap = 0;
            verm_says(v, "lands");
        } else v->y = ny;
        if (v->y > (float)(SD.L->h * SD_TILE + 64)) v->alive = 0;
        return;
    }
    if (!verm_solid(v->cx + v->sx, v->cy + v->sy) && !v->wrap) {    /* its stone gone (a stone sunk, masonry broken): it falls */
        v->state = 1; v->x = (float)(v->cx * SD_TILE) + 8.0f; v->y = (float)(v->cy * SD_TILE) + 8.0f; v->vy = 0.0f;
        return;
    }
    if (v->sy < 0 && !SD.dying) {                                  /* on a ceiling, over the caster: it lets go */
        float x, y; verm_pos(v, &x, &y);
        if (fabsf(SD.x - x) < 8.0f && SD.y > y && SD.y - y < 9.0f * SD_TILE && sd_line_clear(x, y + 6.0f, SD.x, SD.y - SD_HT)) {
            v->state = 1; v->x = x; v->y = y; v->vy = 0.0f; sd_sfx_at(SFX_SKITTER, 0.6f, x, y); verm_says(v, "drops");
            return;
        }
    }
    v->k += VERM_SPEED_LING * dt / SD_TILE;
    while (v->k >= 1.0f) {                                         /* into the next cell: then which way on */
        v->k -= 1.0f; v->cx += v->dx; v->cy += v->dy;
        if (v->wrap == 1) {                                        /* round a corner it was going over: its way down the stone's side */
            int ndx = v->sx, ndy = v->sy; v->sx = -v->dx; v->sy = -v->dy; v->dx = ndx; v->dy = ndy; v->wrap = 2;   /* (2: on its way round) */
            continue;
        }
        v->wrap = 0;
        for (int turn = 0; turn < 4; turn++) {
            if (verm_solid(v->cx + v->dx, v->cy + v->dy)) {         /* stone ahead: up it (the stone's side becomes its way) */
                int ndx = -v->sx, ndy = -v->sy; v->sx = v->dx; v->sy = v->dy; v->dx = ndx; v->dy = ndy;
                continue;
            }
            if (!verm_solid(v->cx + v->dx + v->sx, v->cy + v->dy + v->sy)) v->wrap = 1;   /* its stone ends ahead: over the corner */
            break;
        }
    }
}
static void verm_rat(SdVerm *v, float dt) {
    int cut = SD.L->ncut != 0;                                     /* slopes (2k): up and down them, as the dead walk */
    int ground = sd_floor_at(v->x, v->y, 1) && (cut || fmodf(v->y, (float)SD_TILE) < 0.5f);
    if (!ground) {                                                 /* off its floor: it falls */
        v->vy = fminf(SD_FALL_MAX, v->vy + SD_G * dt);
        float ny = v->y + v->vy * dt, sl;
        int r = sd_floor_px(ny - 0.001f);
        if (cut && sd_floor_surf(v->x, v->y - 0.5f, ny, &sl)) { v->y = sl; v->vy = 0.0f; }
        else if ((cut ? sd_solid_open(sd_floor_px(v->x), r) : verm_solid(sd_floor_px(v->x), r)) || sd_tile(sd_floor_px(v->x), r) == '=') { v->y = (float)(r * SD_TILE); v->vy = 0.0f; }
        else v->y = ny;
        if (v->y > (float)(SD.L->h * SD_TILE + 64)) v->alive = 0;
        return;
    }
    float nx = v->x + (float)v->face * VERM_SPEED_RAT * dt, lead = nx + (float)v->face * 6.0f;
    int wall, edge;
    if (!cut) { wall = verm_solid(sd_floor_px(lead), sd_floor_px(v->y - 4.0f)); edge = !sd_floor_at(lead, v->y, 1); }
    else {
        float s;
        int on = sd_cut_at(sd_floor_px(v->x), sd_floor_px(v->y - 0.5f)) != NULL, r1 = sd_floor_px(v->y - 0.5f), c = sd_floor_px(lead);
        wall = 0;
        for (int r = sd_floor_px(v->y - 6.0f); r <= r1; r++)
            if (sd_solid_open(c, r) && !(on && r == r1 && (float)(r * SD_TILE) >= v->y - 7.5f)) wall = 1;
        if (sd_floor_surf(lead, v->y - 6.0f, v->y - 0.01f, &s) && s < v->y - 7.5f) wall = 1;   /* steeper than forty-five */
        edge = !sd_floor_at(lead, v->y, 1) && !sd_slope_walk(lead, v->y, 7.0f, on);
    }
    int bad = sd_spiky(sd_tile(sd_floor_px(lead), sd_floor_px(v->y - 1.0f)));
    if (wall || edge || bad) v->face = -v->face;                   /* a wall, an edge, spikes: about */
    else {
        float d = fabsf(nx - v->x), s;
        v->x = nx;
        if (cut && sd_floor_surf(v->x, v->y - d * 2.2f - 0.6f, v->y + d * 2.2f + 1.2f, &s)) v->y = s;
    }
}
static void sd_verm(float dt) {
#ifdef CRAWL_DEBUG
    static int trace = -1;
    if (trace < 0) trace = getenv("CRAWL_SIDEMOBS") != NULL;
    if (trace && (int)(SD.t * 2.0f) != (int)((SD.t - dt) * 2.0f))  /* CRAWL_SIDEMOBS: each of them too, twice a second */
        for (int i = 0; i < SD_VERM; i++) {
            const SdVerm *v = &VRM[i];
            float x, y; verm_pos(v, &x, &y);
            if (v->alive) fprintf(stderr, "SIDE vermin %d %s at %.0f,%.0f stone %d,%d way %d,%d state %d t=%.2f\n", i, v->kind ? "spiderling" : "rat", x, y, v->sx, v->sy, v->dx, v->dy, v->state, SD.t);
        }
#endif
    for (int i = 0; i < SD_VERM; i++) {
        SdVerm *v = &VRM[i];
        if (!v->alive) continue;
        v->t += dt; v->cool = fmaxf(0.0f, v->cool - dt);
        if (v->state == 2) { if ((v->die_t += dt) > 0.6f) v->alive = 0; continue; }
        if (v->kind) verm_ling(v, dt); else verm_rat(v, dt);
        if (v->cool <= 0.0f && verm_touches(v)) {                  /* a bite, a nudge */
            float x, y; verm_pos(v, &x, &y);
            G.blame = (Blame){ BL_MOB, v->kind ? MOB_LING : MOB_RAT, 0 };
            sd_knock = 0.3f;
            sd_hurt(2.0f + 0.4f * (float)G.level, EL_PHYS, x);
            v->cool = 0.9f;
            verm_says(v, "bites");
        }
    }
}

/* ---- what strikes them: the caster's shots, a flask's splash, lightning ---- */
static int sd_verm_shot(const SdShot *s) {                         /* a pixel of the shot over one: it dies, and the shot is spent */
    for (int i = 0; i < SD_VERM; i++) {
        SdVerm *v = &VRM[i];
        if (!v->alive || v->state == 2) continue;
        float x, y; verm_pos(v, &x, &y);
        if (fabsf(s->x - x) > 10.0f || fabsf(s->y - y) > 18.0f) continue;
        int dx[SD_SHOT_PX], dy[SD_SHOT_PX], n = sd_shot_shape(s, dx, dy), cx = (int)floorf(s->x), cy = (int)floorf(s->y);
        for (int k = 0; k < n; k++) if (verm_px(v, cx + dx[k], cy + dy[k])) { verm_kill(v, "struck"); return 1; }
    }
    return 0;
}
static void sd_verm_burst(float bx, float by) {
    for (int i = 0; i < SD_VERM; i++) {
        SdVerm *v = &VRM[i];
        if (!v->alive || v->state == 2) continue;
        float x, y; verm_pos(v, &x, &y);
        if (hypotf(x - bx, y - by) < 26.0f) verm_kill(v, "splashed");
    }
}
static void sd_verm_beam(float x0, float y0, float x1) {           /* lightning: any along its line, within three pixels */
    for (int i = 0; i < SD_VERM; i++) {
        SdVerm *v = &VRM[i];
        if (!v->alive || v->state == 2) continue;
        float x, y; verm_pos(v, &x, &y);
        if (x < fminf(x0, x1) - 8.0f || x > fmaxf(x0, x1) + 8.0f || fabsf(y - y0) > 12.0f) continue;
        for (int yy = (int)y0 - 3; yy <= (int)y0 + 3; yy++)
            for (int xx = (int)fminf(x0, x1); xx <= (int)fmaxf(x0, x1); xx++) if (verm_px(v, xx, yy)) { verm_kill(v, "struck by lightning"); goto next; }
    next:;
    }
}
