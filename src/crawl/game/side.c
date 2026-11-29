/* A part of scene_crawl.c (docs/PLAN-tidy.md): it is #included there in its place and never compiled on its own.
 * Side passages (docs/PLAN-side.md): a platformer behind a doorway in the crypt. In by a doorway and out by one, the crypt
 * waiting as it is meanwhile (G untouched but for the caster's health, keys and the run's purse, which are the caster's own);
 * the caster's box and how it moves; the tiles, platforms, falling blocks, flows and spikes; doorways, lives and their end;
 * the spells by element; the run's creatures; what is found. The dream's hands are side_dream.c's, the drawing draw/side.c's. */

#define SD_MOBS 40
#define SD_SHOTS 40
#define SD_STEP (1.0f / 240.0f)                                    /* the physics' fixed step, so a run comes out the same */
#define SD_VIEW_H 200                                              /* the view: the whole screen, its own panels over it (2j; 156 over the crypt's bar till then) */
#define SD_CAM_Y 124                                               /* the caster this far down the view, under the panels */
#define SD_LIVES 3
#define SD_LIFE_PRICE 500                                          /* at the merchant's (step 11) */
#define SD_HW 5.0f                                                 /* the caster's box: half its width, its height, crouched */
#define SD_HT 13.0f                                                /* half the first figure's height (the owner, 26 November) */
#define SD_HC 8.0f
static float SDT[NTU];                                             /* the tuned numbers this passage plays with (TUNE, side_text.c) */
#define SD_WALK SDT[TU_WALK]
#define SD_RUN SDT[TU_RUN]
#define SD_CREEP SDT[TU_CREEP]
#define SD_JUMP SDT[TU_JUMP]
#define SD_G_HELD SDT[TU_GRAV_HELD]
#define SD_G SDT[TU_GRAV]
#define SD_FALL_MAX SDT[TU_FALL_MAX]
#define SD_COYOTE SDT[TU_COYOTE]
#define SD_JBUF SDT[TU_JUMP_BUF]
#define SD_HAND (SD.crouch ? 5.0f : 9.0f)                          /* where a spell leaves the hand, above the feet */
#define SD_SIDES 8                                                 /* side passages a run's levels can name: SIDE_TEXT's */

enum { SS_BOLT, SS_FLASK, SS_BONE, SS_EMBER, SS_FIREBALL };      /* the caster's two; the dead's bone, ember and fireball (side_dead.c) */
enum { SDM_WALK, SDM_WIND, SDM_DIE };
/* a creature: its way and what it is doing in it (side_dead.c's SW_* and SA_*), the warning before a blow (wind), where it last saw
 * the caster and how long it keeps that (lx, ly, mem), what the warning leads to (next), what called it (alert), whose young it is
 * (parent), whether it has called (kids), how often it has called the fallen up (raised) */
typedef struct { int alive, kind, rank, thing, face, fly, state, way, act, next, fa, kids, parent, raised, ground;
                 float x, y, vx, vy, hp, maxhp, dmgk, speed, t, cool, hurt_t, home_x, home_y, pois_t, pois_dps, slow_t,
                       wind, act_t, lx, ly, mem, alert, aim_x, aim_y, touch_t, sub_t; } SdMob;
typedef struct { int alive, kind, sp, el, tier, foe, from; float x, y, vx, vy, life, dmg, g; } SdShot;   /* from: the kind that threw it */
typedef struct { float x, y, px, py, s; int dir; float wait; } SdPlat;   /* where it is (its top's left), where it was; s along its way */
typedef struct { int state; float t, dy, vy; } SdFall;             /* 0 in place, 1 shaking, 2 falling, 3 gone */
typedef struct { int left, right, run, jump, jump_hit, down, up_hit, cast, cast_hit, up; } SdIn;   /* up: held (a chain climbed) */

static SdLevel SDL[SD_SIDES];                                      /* each read once, when first walked into */
static int sdl_read[SD_SIDES];
static struct {
    int on, side, link_in, cx, cy;                                 /* in one; which; by which link; the crypt doorway walked into */
    SdLevel *L;
    float t;                                                       /* its own clock: the crypt's waits */
    uint32_t rs;                                                   /* its own dice: the crypt's are left as they were */
    float x, y, vx, vy;                                            /* the caster: the middle of its feet, in pixels */
    int face, ground, crouch, on_plat, drop, on_body, climb;      /* on_body: a press or a sarcophagus stood on; climb: the chain held, -1 */
    int on_cut;                                                    /* stood on a slope (2k) */
    float coyote, jbuf, anim, cast_t, cd, inv_t, hurt_t, pois_k, held, in_t, pois_t;   /* held: the flask drawn back; pois_t: the poison's clock */
    int frame, dying, leaving, out_link, out_goal, holding;
    float aim_d, aim_dy;                                           /* the flask held: how far ahead it lands, and how far below the hand */
    float die_t, fade, mark_x, mark_y;
    float beam_t, bx0, by0, bx1, by1;                              /* lightning, a moment */
    SdPlat plat[SD_THINGS]; SdFall fall[SD_THINGS];
    uint8_t taken[SD_THINGS], thrown[SD_THINGS];
    SdMob mob[SD_MOBS]; SdShot shot[SD_SHOTS];
    float camx, camy;
    SdIn in;
    int dream_on;
    /* the works (side_works.c): each thing's state, on or off; a gate's openness; a flow's clock and fill; what is loose, where;
     * each trigger's state; each trap's turn */
    uint8_t st[SD_THINGS];
    float gk[SD_THINGS], fc[SD_THINGS], fk[SD_THINGS];
    float ix[SD_THINGS], iy[SD_THINGS], ivx[SD_THINGS], ivy[SD_THINGS];
    uint8_t tr_on[SD_TRIGS], tr_was[SD_TRIGS]; float tr_t[SD_TRIGS];
    int hz_ph[SD_HAZ], hz_at[SD_HAZ], hz_n[SD_HAZ], hz_in[SD_HAZ]; float hz_t[SD_HAZ], hz_k[SD_HAZ], hz_bite[SD_HAZ];
    float silence_t, hold_t;
    int foe; float foe_t, foe_lag, hp_lag;                         /* the panels (2j): the creature shown, how long yet, the HP behind */
} SD;
static struct {                                                    /* what stays done for the rest of the crypt level's visit */
    int stamp;
    uint8_t taken[SD_SIDES][SD_THINGS], thrown[SD_SIDES][SD_THINGS], slain[SD_SIDES][SD_THINGS], done[SD_SIDES], tried[SD_SIDES];   /* tried: the dream went in */
} SDP;
static struct { uint8_t taken[SD_THINGS], thrown[SD_THINGS], slain[SD_THINGS]; int keys[NKEYS], treasure, level_treasure; } SD0;   /* as it was when you came in */
#define SDX_DOORS 16
static struct { int n; struct { int x, y, side, link; } d[SDX_DOORS]; } SDX;   /* the crypt level's side doorways */
static int sd_stamp;                                               /* a level laid */
static int sd_dream_lost = -1;                                     /* the level the dream lost its last life on: not again there */

static int sd_lives(void) { return SD_LIVES - clampi(RUN.sd_lost, 0, SD_LIVES); }
static float sd_rndf(void) { return (float)(rng_next(&SD.rs) & 0xFFFFFF) / 16777216.0f; }
/* a sound where it happens (the owner, 26 November): whole within 140 px of the caster (about the screen's half), gone by 260, some 100
 * past its edge (up and down count half again, the view being low), and to the side it is on. The caster's own stay whole. */
static void sd_sfx_at(int id, float gain, float x, float y) {
    float dx = x - SD.x, dy = (y - (SD.y - 12.0f)) * 1.6f, d = sqrtf(dx * dx + dy * dy);
    float g = gain * clampf(1.0f - (d - 140.0f) / 120.0f, 0.0f, 1.0f);
    if (g > 0.02f) snd_sfx_ex(id, g, 0.5f + 0.4f * clampf(dx / 160.0f, -1.0f, 1.0f));
#ifdef CRAWL_DEBUG
    if (getenv("CRAWL_SIDESND")) fprintf(stderr, "SND %d at %.0f px: %s %.2f of %.2f t=%.2f\n", id, d, g > 0.02f ? "heard" : "unheard", g, gain, SD.t);
#endif
}
static void sd_jump_sfx(void) {                                    /* the jump, as TUNING's jump_sound chooses (2g) */
    int k = clampi((int)(SDT[TU_JUMP_SND] + 0.5f), 0, 4);
    if (k) snd_sfx_ex(SFX_SJUMP1 + k - 1, 0.26f, 0.5f); else snd_sfx_ex(SFX_WHOOSH, 0.25f, 0.5f);
}
static void sd_death_sfx(int pit) {                                /* a life lost, as death_sound chooses: 0 the groan (none for the drop) */
    int k = clampi((int)(SDT[TU_DEATH_SND] + 0.5f), 0, 3);
    if (k) snd_sfx_ex(SFX_SDEATH1 + k - 1, 0.8f, 0.5f); else if (!pit) snd_sfx(SFX_DEATH);
#ifdef CRAWL_DEBUG
    fprintf(stderr, "EVENT side_death_sound %d%s t=%.2f\n", k, pit ? " (the drop)" : "", SD.t);
#endif
}
static void sd_sfx_th(int id, float gain, int i) { const SdThing *t = &SD.L->th[i]; sd_sfx_at(id, gain, (float)(t->x * SD_TILE) + 8.0f, (float)(t->y * SD_TILE) + 8.0f); }
static void sd_sfx_hz(int id, float gain, int h) {                 /* a trap: at the thing that holds it */
    for (int i = 0; i < SD.L->nth; i++) if (SD.L->th[i].kind == SDT_HAZ && SD.L->th[i].a == h) { sd_sfx_th(id, gain, i); return; }
}

/* ---- the crypt's side: its doorways, laid with the level ---- */
static void sd_add_door(int x, int y, int side, int link) {
    if (SDX.n >= SDX_DOORS || x <= 0 || y <= 0 || x >= MAPN - 1 || y >= MAPN - 1) return;
    Cell *c = &G.map[y][x];
    if (c->kind != K_WALL) return;
    c->tex = T_PASSAGE; memset(c->face, 0, sizeof c->face); memset(c->fover, 0, sizeof c->fover);   /* the draft's look: a pocket's way in */
    SDX.d[SDX.n].x = x; SDX.d[SDX.n].y = y; SDX.d[SDX.n].side = side; SDX.d[SDX.n].link = link; SDX.n++;
#ifdef CRAWL_DEBUG
    fprintf(stderr, "SIDE door (%d,%d) to side %d link %d\n", x, y, side, link);
#endif
}
static void sd_level_laid(void) {                                  /* start_level, after the level's things: no dice are thrown here */
    SDX.n = 0; sd_stamp++;
    memset(&SDP, 0, sizeof SDP); SDP.stamp = sd_stamp;
    SD.on = 0;
    if (g_drawn && !G.shop) {                                      /* the drawing's doorways (the World Editor's) */
        const Drawn *D = drawn();
        for (int i = 0; i < D->nthing; i++)
            if (D->thing[i].what == DT_SIDEDOOR) sd_add_door(D->ox + (int)D->thing[i].x, D->oy + (int)D->thing[i].y, D->thing[i].kind / 16, D->thing[i].kind % 16);
    }
#ifdef CRAWL_DEBUG
    const char *tp = getenv("CRAWL_TPSIDE");                       /* testing: a doorway in the first wall ahead of the start */
    if (tp && !G.shop) {
        int d = G.h;
        for (int k = 1; k < 12; k++) {
            int x = G.cx + DX[d] * k, y = G.cy + DY[d] * k;
            if (x <= 0 || y <= 0 || x >= MAPN - 1 || y >= MAPN - 1) break;
            if (G.map[y][x].kind == K_WALL) { for (int l = 0; l < 16; l++) sd_add_door(x, y, atoi(tp), l); break; }
            if (G.map[y][x].kind != K_FLOOR) break;
        }
    }
#endif
}
static int sd_crypt_door(int x, int y) {                           /* the side doorway at (x, y), -1 none */
    for (int i = 0; i < SDX.n; i++) if (SDX.d[i].x == x && SDX.d[i].y == y) return i;
    return -1;
}

/* ---- the crypt's dream and the doorways (step 7): the nearest doorway to a passage not yet tried this visit, while it is early,
 * whole and has two lives or more; it stands on the lane beside it, turns and goes in, as into a chain's doorway (PS_USE) ---- */
static int sd_dream_goal(int x, int y, int *gx, int *gy) {         /* pick_goal; bfs_dist is from (x, y) already (chain_goal) */
    if (!SDX.n || G.player || G.shop || PK.depth || G.level == sd_dream_lost || G.leaving || G.level_t > 200.0 || G.hp * 3 < G.max_hp * 2 || sd_lives() < 2) return 0;
    int best = -1, bd = 61, sx, sy;
    for (int i = 0; i < SDX.n; i++) {
        int s = SDX.d[i].side;
        if (s < 0 || s >= SD_SIDES || SDP.done[s] || SDP.tried[s] || !use_spot(SDX.d[i].x, SDX.d[i].y, &sx, &sy)) continue;
        int d = bfs_dist[sy][sx];
        if (d >= 0 && d < bd) { bd = d; best = i; *gx = sx; *gy = sy; }
    }
    if (best < 0) return 0;
    G.use_x = SDX.d[best].x; G.use_y = SDX.d[best].y; G.use_kind = USE_SIDE;
    return 1;
}
static int sd_walk_in(int x, int y);
static int sd_dream_in(void) {                                     /* PS_USE: through it */
    int k = sd_crypt_door(G.use_x, G.use_y);
    G.use_kind = USE_NONE;
    if (k < 0) return 0;
    if (SDX.d[k].side >= 0 && SDX.d[k].side < SD_SIDES) SDP.tried[SDX.d[k].side] = 1;
    return sd_walk_in(G.use_x, G.use_y);
}

/* ---- the world as it stands ---- */
static uint8_t SDLG[SD_H][SD_W];                                   /* 1 + the LEDGE thing over a tile, 0 none (sd_works_build) */
static int sd_tile(int tx, int ty) {                               /* the letter, the dark outside the sides and under the foot */
    if (tx < 0 || tx >= SD.L->w) return '#';
    if (ty < 0) return '#';
    if (ty >= SD.L->h) return '.';
    int c = SD.L->t[ty][tx];
    if (SDLG[ty][tx] && SD.st[SDLG[ty][tx] - 1] && c != '#' && c != '%') return '=';   /* a ledge laid by a thing, while it is on */
    return c;
}
static int sd_fall_at(int tx, int ty) {                            /* a falling block standing there, -1 none */
    const SdLevel *L = SD.L;
    for (int i = 0; i < L->nth; i++)
        if (L->th[i].kind == SDT_FALL && L->th[i].x == tx && L->th[i].y == ty && SD.fall[i].state <= 1 && SD.st[i]) return i;   /* (off: not there) */
    return -1;
}
static int sd_gate_at(int tx, int ty);                             /* side_works.c */
static int sd_in_current_poison(float x, float y);
static void sd_fx_ignite(float x, float y);                     /* side_fx.c */
static void sd_works_build(void); static void sd_waters(float dt); static void sd_items(float dt); static void sd_trigs(float dt); static void sd_traps(float dt);
/* the kit (side_kit.c): its tiles solid now (bell stones, ghost stone, cracked masonry, belts), and what is solid and moves (a press's
 * head, a sarcophagus), each a box in pixels */
static uint8_t KSOL[SD_H][SD_W];
#define SD_BODIES 32
static struct { int n; struct { int thing, tomb; float x, y, w, h, px, py; } b[SD_BODIES]; } KB;
static int sd_body_at(float x0, float y0, float x1, float y1, int skip);
static void sd_kit_build(void); static void sd_kit(float dt); static void sd_kit_after(float dt); static int sd_kit_act(int target, int verb, int back);
static void sd_kit_block_x(float dx); static void sd_kit_block_y(float prev, float dy); static int sd_kit_on_body(void); static void sd_kit_ride(void);
static int sd_kit_climb(float dt); static float sd_kit_belt_under(float x, float y); static int sd_kit_slate_under(void); static int sd_kit_web(float x, float y, float h);
static int sd_kit_web_at(float x, float y); static void sd_kit_burn(float x, float y); static void sd_kit_struck(int tx, int ty); static void sd_kit_burst(float x, float y);
static int sd_kit_bell_hit(float x, float y); static void sd_kit_beam(float x0, float y, float x1); static int sd_kit_use(void); static int sd_kit_pressed(int i, int *is_kit);
static void sd_dodge_build(void); static void sd_dodge(float dt); static int sd_dodge_act(int target, int verb, int back);   /* side_dodge.c */
static void sd_verm_build(void); static void sd_verm(float dt); static void sd_verm_burst(float bx, float by); static void sd_verm_beam(float x0, float y0, float x1);
static int sd_solid(int tx, int ty) {
    return sd_solid_ch(sd_tile(tx, ty)) || sd_fall_at(tx, ty) >= 0 || sd_gate_at(tx, ty) || (tx >= 0 && ty >= 0 && tx < SD.L->w && ty < SD.L->h && KSOL[ty][tx]);
}
static int sd_floor_px(float px) { return (int)floorf(px / SD_TILE); }
/* ---- slopes (2k): a stone tile cut to a wedge. sd_solid still calls it stone, so whatever was not taught them meets it as a block;
 * the caster, the dead that walk, what is thrown and the dream ask sd_solid_open (stone uncut), sd_solid_pt (at a pixel) and the
 * surfaces ---- */
static int16_t SDCG[SD_H][SD_W];                                   /* 1 + the cut on a tile, 0 none: laid as a passage is entered */
static void sd_cuts_build(void) {
    const SdLevel *L = SD.L;
    for (int y = 0; y < L->h; y++) memset(SDCG[y], 0, sizeof SDCG[y][0] * (size_t)L->w);
    for (int k = 0; k < L->ncut; k++) SDCG[L->cut[k].y][L->cut[k].x] = (int16_t)(k + 1);
}
static const SdCut *sd_cut_at(int tx, int ty) {
    if (!SD.L->ncut || tx < 0 || ty < 0 || tx >= SD.L->w || ty >= SD.L->h || !SDCG[ty][tx] || !sd_solid_ch(SD.L->t[ty][tx]) || SD.L->t[ty][tx] == '*') return NULL;
    return &SD.L->cut[SDCG[ty][tx] - 1];
}
static float sd_cut_h(const SdCut *c, float u) { return clampf((float)c->l + (float)(c->r - c->l) * u / (float)SD_TILE, 0.0f, (float)SD_TILE); }
static float sd_cut_rise(const SdCut *c, float u) {                /* the floor's rise a pixel rightward there; 0 where it is held flat */
    float h = (float)c->l + (float)(c->r - c->l) * u / (float)SD_TILE;
    return h <= 0.0f || h >= (float)SD_TILE ? 0.0f : (float)(c->r - c->l) / (float)SD_TILE;
}
static int sd_solid_open(int tx, int ty) { return sd_solid(tx, ty) && !sd_cut_at(tx, ty); }   /* stone, and uncut */
static int sd_solid_pt(float x, float y) {                         /* stone at this pixel, a cut's wedge as it is */
    int tx = sd_floor_px(x), ty = sd_floor_px(y);
    const SdCut *c = sd_cut_at(tx, ty);
    if (!c) return sd_solid(tx, ty);
    float h = sd_cut_h(c, x - (float)(tx * SD_TILE)), v = y - (float)(ty * SD_TILE);
    return c->ceil ? v < h : v >= (float)SD_TILE - h;
}
static int sd_floor_surf(float x, float ya, float yb, float *s) {  /* the first floor under x from ya down to yb: a slope, or the top
                                                                      of stone with room over it; 1 if there is one */
    int tx = sd_floor_px(x);
    for (int ty = sd_floor_px(ya); ty <= sd_floor_px(yb); ty++) {
        const SdCut *c = sd_cut_at(tx, ty);
        float y;
        if (c) {
            float h = sd_cut_h(c, x - (float)(tx * SD_TILE));
            if (h <= 0.0f) continue;
            y = c->ceil ? (float)(ty * SD_TILE) : (float)((ty + 1) * SD_TILE) - h;
            if (c->ceil && sd_solid_pt(x, y - 0.5f)) continue;
        } else if (sd_solid(tx, ty)) {
            if (sd_solid_pt(x, (float)(ty * SD_TILE) - 0.5f)) continue;   /* (stone over it: no floor here) */
            y = (float)(ty * SD_TILE);
        } else continue;
        if (y >= ya && y <= yb) { *s = y; return 1; }
    }
    return 0;
}
static int sd_roof_surf(float x, float ya, float yb, float *s) {   /* the first roof over x from yb up to ya: a hanging slope, or the
                                                                      underside of stone; 1 if there is one */
    int tx = sd_floor_px(x);
    for (int ty = sd_floor_px(yb); ty >= sd_floor_px(ya); ty--) {
        const SdCut *c = sd_cut_at(tx, ty);
        float y;
        if (c) {
            float h = sd_cut_h(c, x - (float)(tx * SD_TILE));
            if (h <= 0.0f) continue;
            y = c->ceil ? (float)(ty * SD_TILE) + h : (float)((ty + 1) * SD_TILE);
        } else if (sd_solid(tx, ty)) y = (float)((ty + 1) * SD_TILE);
        else continue;
        if (sd_solid_pt(x, y + 0.5f)) continue;                    /* (stone under it: no roof here) */
        if (y >= ya && y <= yb) { *s = y; return 1; }
    }
    return 0;
}
static float sd_slope_under(float x, float y) {                    /* the rise of the slope the feet are on there, 0 none */
    for (int ty = sd_floor_px(y - 0.5f); ty <= sd_floor_px(y + 0.5f); ty++) {
        const SdCut *c = sd_cut_at(sd_floor_px(x), ty);
        if (!c || c->ceil) continue;
        float u = x - (float)(sd_floor_px(x) * SD_TILE), s = (float)((ty + 1) * SD_TILE) - sd_cut_h(c, u);
        if (fabsf(s - y) < 1.0f) return sd_cut_rise(c, u);
    }
    return 0.0f;
}
static float sd_flow_k(const SdThing *t) { return SD.fk[t - SD.L->th]; }   /* how full a flow is now (side_works.c keeps it) */
static float sd_flow_top(const SdThing *t) { return (float)((t->y + t->h) * SD_TILE) - sd_flow_k(t) * (float)(t->h * SD_TILE); }
static int sd_in_poison(float x, float y, float top) {             /* any of the box in standing poison or a flow that is up */
    const SdLevel *L = SD.L;
    for (int ty = sd_floor_px(top); ty <= sd_floor_px(y - 1.0f); ty++)
        for (int tx = sd_floor_px(x - SD_HW); tx <= sd_floor_px(x + SD_HW - 1.0f); tx++)
            if (sd_tile(tx, ty) == '~' && y - 1.0f >= (float)(ty * SD_TILE) + 4.0f) return 1;
    if (sd_in_current_poison(x, y - 1.0f) || sd_in_current_poison(x, top + 1.0f)) return 1;
    for (int i = 0; i < L->nth; i++) {
        const SdThing *t = &L->th[i];
        if (t->kind != SDT_FLOW || sd_flow_k(t) <= 0.05f) continue;
        float x0 = (float)(t->x * SD_TILE), x1 = (float)((t->x + t->w) * SD_TILE), y1 = (float)((t->y + t->h) * SD_TILE);
        if (x + SD_HW > x0 + 2.0f && x - SD_HW < x1 - 2.0f && y > sd_flow_top(t) + 2.0f && top < y1) return 1;
    }
    return 0;
}
static float sd_box_h(void) { return SD.crouch ? SD_HC : SD_HT; }

/* the platforms' places along their ways */
static void sd_plat_place(int i) {
    const SdThing *t = &SD.L->th[i];
    SdPlat *p = &SD.plat[i];
    float len = t->f[0] * SD_TILE, s = clampf(p->s, 0.0f, len), n = hypotf((float)t->a, (float)t->b);
    p->x = (float)(t->x * SD_TILE) + (float)t->a / n * s;
    p->y = (float)(t->y * SD_TILE) + (float)t->b / n * s;
}
static void sd_plats(float dt) {
    const SdLevel *L = SD.L;
    for (int i = 0; i < L->nth; i++) {
        const SdThing *t = &L->th[i];
        if (t->kind != SDT_PLAT) continue;
        SdPlat *p = &SD.plat[i];
        p->px = p->x; p->py = p->y;
        float len = t->f[0] * SD_TILE;
        if (!SD.st[i]) continue;                                   /* stopped by a trigger, or OFF till one */
        if (p->wait > 0.0f) p->wait -= dt;
        else {
            p->s += (float)p->dir * t->f[1] * SD_TILE * dt;
            if (p->s >= len) {
                p->s = len; p->wait = t->f[2];
                if (t->flags & SDF_LOOP) { p->s = 0.0f; } else p->dir = -1;
            } else if (p->s <= 0.0f) { p->s = 0.0f; p->dir = 1; p->wait = t->f[2]; }
        }
        sd_plat_place(i);
    }
}
static int sd_on_plat(float x, float y, float prev_y, int *which, float *top) {   /* landing on a platform's top from above */
    const SdLevel *L = SD.L;
    for (int i = 0; i < L->nth; i++) {
        const SdThing *t = &L->th[i];
        if (t->kind != SDT_PLAT) continue;
        const SdPlat *p = &SD.plat[i];
        float w = (float)(t->w * SD_TILE);
        if (x + SD_HW <= p->x || x - SD_HW >= p->x + w) continue;
        if (prev_y <= p->py + 0.5f && y >= p->y) { *which = i; *top = p->y; return 1; }
    }
    return 0;
}

/* ---- the caster ---- */
static void sd_life_lost(void);
static int sd_fx_ward(void);
static float sd_knock = 1.0f;                                      /* the next hurt's throw, of TUNING's (a small biter's is light) */
static void sd_hurt(float dmg, int el, float from_x) {
    if (SD.dying || SD.inv_t > 0.0f || dmg <= 0.0f || sd_fx_ward() || PDBG.invuln) { sd_knock = 1.0f; return; }   /* (PDBG: PLAY's testing) */   /* (the ward: untouchable) */
    const Gear *g = &RUN.gear;
    int phys = el == EL_PHYS;
    float d = dmg;
    if (!phys) d *= 1.0f - el_resist(g, el);
    d *= 1.0f - armour_keep(g, phys);
    int n = (int)(d + 0.5f);
    if (n < 1) n = 1;
    G.hp -= n;
    SD.hurt_t = 0.35f; SD.inv_t = SDT[TU_HURT_SAFE];
    float kk = sd_knock; sd_knock = 1.0f;
    if (kk >= 0.99f) { SD.vx = (SD.x < from_x ? -1.0f : 1.0f) * SDT[TU_KNOCK_X]; SD.vy = -SDT[TU_KNOCK_Y]; SD.ground = 0; SD.on_plat = -1; }
    else SD.vx += (SD.x < from_x ? -1.0f : 1.0f) * SDT[TU_KNOCK_X] * kk;   /* a nudge: the feet stay where they are */
    rumble(0.3f, 0.2f, 0.2f);
#ifdef CRAWL_DEBUG
    fprintf(stderr, "EVENT side_hurt %d el %d hp=%d/%d t=%.2f\n", n, el, G.hp, G.max_hp, SD.t);
#endif
    if (G.hp > 0) { snd_sfx(SFX_HURT); return; }
    G.hp = 0; SD.dying = 1; SD.die_t = 0.0f; SD.vx *= 0.4f;
    sd_death_sfx(0);
}
/* a slope met at the box's leading edge (2k): a floor too steep to walk onto (more than forty-five degrees over half the box), or met in
 * the air well above the feet; a hanging slope at the head's height. Stopped, the step is undone; in the air, a roof only just met
 * pushes the head down instead */
static void sd_cut_block_x(float dx) {
    float h = sd_box_h(), xe = SD.x + (dx > 0.0f ? SD_HW - 0.01f : -SD_HW), s;
    int hit = 0;
    if (sd_cut_at(sd_floor_px(xe), sd_floor_px(SD.y - 0.5f)) || sd_cut_at(sd_floor_px(xe), sd_floor_px(SD.y - h * 0.5f)) || sd_cut_at(sd_floor_px(xe), sd_floor_px(SD.y - h + 0.5f)))
        if (sd_floor_surf(xe, SD.y - h, SD.y - 0.01f, &s) && s < SD.y - (SD.ground ? SD_HW + 1.5f : 4.0f)) hit = 1;
    if (!hit && sd_roof_surf(xe, SD.y - h - SD_TILE, SD.y - 1.0f, &s) && s > SD.y - h && sd_cut_at(sd_floor_px(xe), sd_floor_px(s - 0.01f))) {
        if (!SD.ground && s - (SD.y - h) < 3.0f) SD.y = s + h; else hit = 1;
    }
    if (hit) { SD.x -= dx; SD.vx = 0.0f; }
}
static void sd_move_x(float dx) {
    float h = sd_box_h();
    SD.x += dx;
    int r0 = sd_floor_px(SD.y - h), r1 = sd_floor_px(SD.y - 0.5f);
    int step = SD.ground && SD.on_cut;                             /* on a slope: the stone at its top is walked onto, not into (2k) */
    #define SD_STEPPED(c, r) (step && (r) == r1 && (float)((r) * SD_TILE) >= SD.y - (SD_HW + 1.5f))
    if (dx > 0.0f) {
        int c = sd_floor_px(SD.x + SD_HW - 0.01f);
        for (int r = r0; r <= r1; r++) if (sd_solid_open(c, r) && !SD_STEPPED(c, r)) { SD.x = (float)(c * SD_TILE) - SD_HW; SD.vx = 0.0f; break; }
    } else if (dx < 0.0f) {
        int c = sd_floor_px(SD.x - SD_HW);
        for (int r = r0; r <= r1; r++) if (sd_solid_open(c, r) && !SD_STEPPED(c, r)) { SD.x = (float)((c + 1) * SD_TILE) + SD_HW; SD.vx = 0.0f; break; }
    }
    #undef SD_STEPPED
    if (dx != 0.0f && SD.L->ncut) sd_cut_block_x(dx);
    if (dx != 0.0f && KB.n) sd_kit_block_x(dx);                    /* a press's head, a sarcophagus (pushed) */
}
static void sd_move_y(float dy) {
    float prev = SD.y, h = sd_box_h();
    SD.y += dy;
    int c0 = sd_floor_px(SD.x - SD_HW + 0.01f), c1 = sd_floor_px(SD.x + SD_HW - 0.01f);
    if (dy > 0.0f) {
        int r = sd_floor_px(SD.y - 0.001f);
        float top = (float)(r * SD_TILE);
        for (int c = c0; c <= c1; c++) {
            int ch = sd_tile(c, r);
            if (sd_solid_open(c, r) || (ch == '=' && !SD.drop && prev <= top + 0.5f)) {
                if (prev <= top + 0.5f || sd_solid_open(c, r)) { SD.y = top; SD.vy = 0.0f; SD.ground = 1; SD.on_plat = -1; SD.on_body = -1; break; }
            }
        }
        float sl;                                                  /* onto a slope, under the middle of the feet (2k) */
        if (!SD.ground && SD.L->ncut && sd_floor_surf(SD.x, prev - 0.5f, SD.y, &sl)) { SD.y = sl; SD.vy = 0.0f; SD.ground = 1; SD.on_plat = -1; SD.on_body = -1; }
        int pi; float pt;
        if (!SD.ground && sd_on_plat(SD.x, SD.y, prev, &pi, &pt)) { SD.y = pt; SD.vy = 0.0f; SD.ground = 1; SD.on_plat = pi; SD.on_body = -1; }
    } else if (dy < 0.0f) {
        int r = sd_floor_px(SD.y - h);
        for (int c = c0; c <= c1; c++) if (sd_solid_open(c, r)) { SD.y = (float)((r + 1) * SD_TILE) + h; SD.vy = 0.0f; break; }
        if (SD.L->ncut) for (int k = -1; k <= 1; k++) {            /* a hanging slope overhead (2k) */
            float rs;
            if (sd_roof_surf(SD.x + (float)k * (SD_HW - 1.0f), SD.y - h, prev - h + 0.5f, &rs) && rs > SD.y - h) { SD.y = rs + h; SD.vy = 0.0f; }
        }
    }
    if (KB.n && !SD.ground) sd_kit_block_y(prev, dy);               /* onto a press's head or a sarcophagus, or its foot overhead */
}
static int sd_stands(void) {                                       /* something under the feet now */
    int c0 = sd_floor_px(SD.x - SD_HW + 0.01f), c1 = sd_floor_px(SD.x + SD_HW - 0.01f), r = sd_floor_px(SD.y + 0.5f);
    if (fmodf(SD.y, (float)SD_TILE) < 0.6f || fmodf(SD.y, (float)SD_TILE) > SD_TILE - 0.6f)
        for (int c = c0; c <= c1; c++) if (sd_solid_open(c, r) || (sd_tile(c, r) == '=' && !SD.drop)) return 1;
    float sl;
    if (SD.L->ncut && sd_floor_surf(SD.x, SD.y - 0.6f, SD.y + 0.6f, &sl)) return 1;   /* a slope (2k) */
    if (SD.on_plat >= 0) {
        const SdThing *t = &SD.L->th[SD.on_plat]; const SdPlat *p = &SD.plat[SD.on_plat];
        if (SD.x + SD_HW > p->x && SD.x - SD_HW < p->x + (float)(t->w * SD_TILE) && fabsf(SD.y - p->y) < 1.5f) return 1;
    }
    if (SD.on_body >= 0 && sd_kit_on_body()) return 1;
    return 0;
}
static void sd_cast(int held_release);
static void sd_caster(float dt) {
    SdIn *in = &SD.in;
    if (SD.dying) {                                                /* falling over, sliding to a stop */
        SD.vx *= expf(-dt * 4.0f); SD.vy = fminf(SD_FALL_MAX, SD.vy + SD_G * dt);
        sd_move_x(SD.vx * dt); SD.ground = 0; sd_move_y(SD.vy * dt);
        return;
    }
    if (sd_kit_climb(dt)) return;                                  /* on a chain: its own way of moving (side_kit.c) */
    /* riding: carried by what is under you */
    if (SD.ground && SD.on_plat >= 0) { const SdPlat *p = &SD.plat[SD.on_plat]; sd_move_x(p->x - p->px); SD.y += p->y - p->py; }
    if (SD.ground && SD.on_body >= 0) sd_kit_ride();
    if (SD.ground) { float carry = sd_kit_belt_under(SD.x, SD.y); if (carry != 0.0f) sd_move_x(carry * dt); }   /* a belt running */
    int webbed = sd_kit_web(SD.x, SD.y, sd_box_h());
    int want_crouch = in->down && SD.ground;
    if (!want_crouch && SD.crouch) {                               /* up again, if there is room */
        int r = sd_floor_px(SD.y - SD_HT), c0 = sd_floor_px(SD.x - SD_HW + 0.01f), c1 = sd_floor_px(SD.x + SD_HW - 0.01f), room = 1;
        for (int c = c0; c <= c1; c++) if (sd_solid(c, r)) room = 0;
        if (room) SD.crouch = 0;
    } else if (want_crouch) SD.crouch = 1;
    int dir = SD.hold_t > 0.0f ? 0 : (in->right ? 1 : 0) - (in->left ? 1 : 0);   /* held by a snare: still */
    if (SD.hold_t > 0.0f) in->jump_hit = 0;
    if (dir) SD.face = dir;
    float top = SD.crouch ? SD_CREEP : in->run ? SD_RUN : SD_WALK;
    if (SD.pois_k > 0.0f) top *= SDT[TU_WADE];                      /* wading in poison */
    if (webbed) top *= SDT[TU_WEB];                                /* caught in a cobweb */
    float rise = SD.ground && SD.L->ncut ? sd_slope_under(SD.x, SD.y) : 0.0f;   /* a slope (2k): slower up it, quicker down */
    if (rise != 0.0f && dir) { float g = fminf(fabsf(rise), 1.0f); top *= (float)dir * rise > 0.0f ? 1.0f - SDT[TU_SLOPE_UP] * g : 1.0f + SDT[TU_SLOPE_DOWN] * g; }
    float want = (float)dir * top, acc = SD.ground ? (dir ? SDT[TU_ACCEL] : SDT[TU_BRAKE]) : SDT[TU_AIR];
    if (SD.ground && sd_kit_slate_under()) acc *= SDT[TU_SLATE];    /* wet slate: slow to start and slow to stop */
    if (fabsf(rise) > 1.5f) { want = (rise > 0.0f ? -1.0f : 1.0f) * SDT[TU_SLIDE] * 2.0f; acc = SDT[TU_ACCEL]; }   /* two in one: it will
                                                                      not be stood on, whatever is pressed */
    else if (fabsf(rise) > 0.99f && !dir) { want = (rise > 0.0f ? -1.0f : 1.0f) * SDT[TU_SLIDE]; acc = SDT[TU_BRAKE] * 0.25f; }   /* forty-five:
                                                                      stood still, it slides */
    if (SD.vx < want) SD.vx = fminf(want, SD.vx + acc * dt); else if (SD.vx > want) SD.vx = fmaxf(want, SD.vx - acc * dt);
    /* the jump: a short grace off an edge, and one pressed just before landing still counts */
    SD.coyote = SD.ground ? SD_COYOTE : SD.coyote - dt;
    SD.jbuf = in->jump_hit ? SD_JBUF : SD.jbuf - dt;
    SD.drop = 0;
    if (SD.jbuf > 0.0f && in->down && SD.ground && SD.on_plat < 0) {  /* down and jump on a ledge: through it */
        int r = sd_floor_px(SD.y + 0.5f), c = sd_floor_px(SD.x);
        if (sd_tile(c, r) == '=') { SD.drop = 1; SD.ground = 0; SD.y += 2.0f; SD.jbuf = 0.0f; }
    }
    if (SD.jbuf > 0.0f && SD.coyote > 0.0f && !SD.crouch) {
        SD.vy = -SD_JUMP; SD.ground = 0; SD.on_plat = -1; SD.coyote = 0.0f; SD.jbuf = 0.0f;
        sd_jump_sfx();
    }
    if (!SD.ground) SD.vy = fminf(SD_FALL_MAX, SD.vy + (in->jump && SD.vy < 0.0f ? SD_G_HELD : SD_G) * dt);
    if (webbed) SD.vy = clampf(SD.vy, -SD_JUMP * 0.55f, SD_FALL_MAX * SDT[TU_WEB] * 0.5f);   /* (it holds: a weak jump, a slow fall) */
    int was = SD.ground;
    sd_move_x(SD.vx * dt);
    if (was && SD.L->ncut && SD.on_plat < 0 && SD.on_body < 0 && SD.vy >= 0.0f) {   /* along a slope, up or down it (2k) */
        float d = fabsf(SD.vx * dt), sl;
        if (sd_floor_surf(SD.x, SD.y - d * 2.2f - 0.6f, SD.y + d * 2.2f + 1.2f, &sl)) SD.y = sl;
    }
    SD.ground = 0;
    if (SD.vy != 0.0f || !was) sd_move_y(SD.vy * dt);
    if (!SD.ground && was && SD.vy >= 0.0f) {                      /* walking: still on something? */
        if (sd_stands()) SD.ground = 1; else if (SD.vy == 0.0f) SD.vy = 1.0f;
    }
    if (!SD.ground) { SD.on_plat = -1; SD.on_body = -1; }
    { float sl; SD.on_cut = SD.ground && SD.L->ncut && (sd_cut_at(sd_floor_px(SD.x), sd_floor_px(SD.y - 0.5f)) || sd_cut_at(sd_floor_px(SD.x), sd_floor_px(SD.y + 0.5f)))
                && sd_floor_surf(SD.x, SD.y - 0.6f, SD.y + 0.6f, &sl); }
    if (SD.ground && !was && SD.vy == 0.0f) snd_sfx_ex(SFX_STEP, 0.3f, 0.5f);
}

/* ---- harm from the place ---- */
static void sd_place_at(int link);
static void sd_place_harm(float dt) {
    if (SD.dying) return;
    float h = sd_box_h(), top = SD.y - h;
    for (int ty = sd_floor_px(top - 1.0f); ty <= sd_floor_px(SD.y); ty++)   /* spikes: the part of their tile they stand in (2l), and a
                                                                      spiked block touched from any side */
        for (int tx = sd_floor_px(SD.x - SD_HW - 1.0f); tx <= sd_floor_px(SD.x + SD_HW); tx++) {
            int ch = sd_tile(tx, ty);
            if (!sd_spiky(ch)) continue;
            float x0 = (float)(tx * SD_TILE), y0 = (float)(ty * SD_TILE), x1 = x0 + SD_TILE, y1 = y0 + SD_TILE;
            float bl = SD.x - SD_HW, br = SD.x + SD_HW, inx = br > x0 + 1.0f && bl < x1 - 1.0f, iny = SD.y > y0 + 0.5f && top < y1 - 0.5f;
            float kx = 0.0f, ky = 0.0f;                            /* the throw: away from the points */
            if (ch == '^') { if (!(inx && iny && SD.y > y0 + 7.0f)) continue; ky = -200.0f; }
            else if (ch == 'v') { if (!(inx && iny && top < y0 + 9.0f)) continue; ky = 60.0f; }
            else if (ch == '<') { if (!(iny && br > x0 + 7.0f && bl < x1)) continue; kx = -SDT[TU_KNOCK_X]; }
            else if (ch == '>') { if (!(iny && bl < x0 + 9.0f && br > x0)) continue; kx = SDT[TU_KNOCK_X]; }
            else {                                                 /* the block: its box and the caster's touching, a pixel apart */
                if (!(br >= x0 - 0.6f && bl <= x1 + 0.6f && SD.y >= y0 - 0.6f && top <= y1 + 0.6f)) continue;
                float cx = x0 + 8.0f, cy = y0 + 8.0f, mx = SD.x - cx, my = (SD.y - h * 0.5f) - cy;
                if (fabsf(my) > fabsf(mx)) ky = my < 0.0f ? -200.0f : 60.0f; else kx = (mx < 0.0f ? -1.0f : 1.0f) * SDT[TU_KNOCK_X];
            }
            G.blame = (Blame){ BL_HAZARD, 0, 0 };
            sd_hurt(SDT[TU_SPIKES] * (float)G.max_hp, EL_PHYS, kx != 0.0f ? SD.x - kx : SD.x - (float)SD.face);
            if (!SD.dying) {
                if (ky != 0.0f) { SD.vy = ky; SD.ground = 0; }
                if (kx != 0.0f) SD.vx = kx;
            }
            return;
        }
    int in = sd_in_poison(SD.x, SD.y, top);
    SD.pois_k = in ? 1.0f : 0.0f;
    if (in) {
        SD.pois_t += dt;
        if (SD.pois_t >= SDT[TU_BITE_EVERY] && !sd_fx_ward() && !PDBG.invuln) {   /* a share of your health each while */
            SD.pois_t = 0.0f;
            int n = imax(1, (int)(SDT[TU_BITE] * (float)G.max_hp * (1.0f - el_resist(&RUN.gear, EL_POISON)) + 0.5f));
            G.hp -= n; snd_sfx_ex(SFX_HURT, 0.5f, 0.5f);
            if (G.hp <= 0) { G.hp = 0; SD.dying = 1; SD.die_t = 0.0f; sd_death_sfx(0); }
        }
    } else SD.pois_t = SDT[TU_BITE_EVERY] * 0.8f;                 /* the first bite comes quick (its own clock: it shared the flask's
                                                                      till 26 November, and every flask flew at four tenths) */
    if (SD.y > (float)(SD.L->h * SD_TILE + 48) && PDBG.invuln) { sd_place_at(SD.link_in); return; }   /* PLAY's testing: back to the doorway */
    if (SD.y > (float)(SD.L->h * SD_TILE + 48)) {                  /* down past the foot: gone */
        G.hp = imax(0, G.hp); SD.dying = 1; SD.die_t = 1.0f; sd_death_sfx(1);
#ifdef CRAWL_DEBUG
        fprintf(stderr, "EVENT side_pit t=%.2f\n", SD.t);
#endif
    }
}

/* ---- the falling blocks ---- */
static void sd_falls(float dt) {
    const SdLevel *L = SD.L;
    for (int i = 0; i < L->nth; i++) {
        const SdThing *t = &L->th[i];
        if (t->kind != SDT_FALL || !SD.st[i]) continue;
        SdFall *f = &SD.fall[i];
        switch (f->state) {
        case 0:                                                    /* in place: stood on, it starts to go */
            if (SD.ground && SD.on_plat < 0 && fabsf(SD.y - (float)(t->y * SD_TILE)) < 1.0f
                && SD.x + SD_HW > (float)(t->x * SD_TILE) && SD.x - SD_HW < (float)((t->x + 1) * SD_TILE)) {
                f->state = 1; f->t = 0.0f;
                sd_sfx_th(SFX_BONES, 0.4f, i);
            }
            break;
        case 1: if ((f->t += dt) >= t->f[0]) { f->state = 2; f->t = 0.0f; f->vy = 0.0f; sd_sfx_th(SFX_KNOCK, 0.5f, i); } break;
        case 2:
            f->vy = fminf(420.0f, f->vy + SD_G * dt); f->dy += f->vy * dt; f->t += dt;
            if (f->t > 2.5f) { f->state = 3; f->t = 0.0f; }
            break;
        case 3: {                                                  /* gone: back when its time is up and nothing stands in its place */
            float x0 = (float)(t->x * SD_TILE), y0 = (float)(t->y * SD_TILE);
            int clear = !(SD.x + SD_HW > x0 && SD.x - SD_HW < x0 + SD_TILE && SD.y > y0 && SD.y - sd_box_h() < y0 + SD_TILE);
            if ((f->t += dt) >= t->f[1] && clear) { f->state = 0; f->dy = 0.0f; f->vy = 0.0f; }
            break;
        }
        }
    }
}

/* ---- the creatures: the run's own, from the crypt's numbers ---- */
static int sd_flier(int k) { return k == MOB_BAT || k == MOB_GHOST || k == MOB_SHADE || k == MOB_WRAITH || k == MOB_IMP; }
static void sd_mob_way(SdMob *m);                                  /* side_dead.c: each kind's way in the side view */
static SdMob *sd_mob_spawn(int k, int rank, float x, float y, int thing) {   /* one of kind k at (x, y), its feet; rank -1 the dice's */
    for (int i = 0; i < SD_MOBS; i++) {
        SdMob *m = &SD.mob[i];
        if (m->alive) continue;
        memset(m, 0, sizeof *m);
        Mob tmp; memset(&tmp, 0, sizeof tmp); tmp.type = k;
        uint32_t keep = G.rs; G.rs = SD.rs;
        if (rank < 0) rank = pick_rank(k); else rank = clampi(rank, 0, KINDS[k].top);
        SD.rs = G.rs; G.rs = keep;
        set_rank(&tmp, rank);
        m->alive = 1; m->kind = k; m->rank = rank; m->thing = thing; m->parent = -1;
        m->hp = m->maxhp = tmp.maxhp; m->dmgk = tmp.dmgk; m->speed = tmp.speed;
        m->fly = sd_flier(k);
        m->x = m->home_x = x; m->y = m->home_y = y;
        if (m->fly) m->y -= 4.0f;
        m->face = -1; m->cool = 1.0f + sd_rndf();
        sd_mob_way(m);
        return m;
    }
    return NULL;
}
static void sd_mob_make(int thing) {
    const SdThing *t = &SD.L->th[thing];
    int k = t->a;
    if (k < 0) {                                                   /* the run's choice, on the side's own dice */
        uint32_t keep = G.rs; G.rs = SD.rs;
        k = random_type();
        SD.rs = G.rs; G.rs = keep;
    }
    sd_mob_spawn(k, t->b, (float)(t->x * SD_TILE) + 8.0f, (float)((t->y + 1) * SD_TILE), thing);
}
static float sd_mob_h(const SdMob *m); static float sd_mob_cy(const SdMob *m);   /* side_dead.c: its picture's height and middle */
static float sd_blow(const SdMob *m) { return (4.0f + 0.8f * (float)G.level) * m->dmgk; }
static SdShot *sd_shot_new(int kind, float x, float y, float vx, float vy, float dmg, float life, float g, int foe, int sp, int tier) {
    for (int i = 0; i < SD_SHOTS; i++) {
        SdShot *s = &SD.shot[i];
        if (s->alive) continue;
        *s = (SdShot){ 1, kind, sp, sp >= 0 && sp < NATK ? ATK_ELEM[sp] : EL_PHYS, tier, foe, -1, x, y, vx, vy, life, dmg, g };
        return s;
    }
    return NULL;
}
static void sd_fallen(const SdMob *m); static void sd_dead_build(void);   /* side_dead.c: where it fell, for a deacon; forgotten */
static void sd_mob_slain(SdMob *m, int sp) {
    m->state = SDM_DIE; m->t = 0.0f;
    if (m->thing >= 0) SDP.slain[SD.side][m->thing] = 1;
    sd_fallen(m);
    Mob tmp; memset(&tmp, 0, sizeof tmp);
    tmp.type = m->kind; tmp.rank = m->rank; tmp.last_atk = sp; tmp.x = G.px; tmp.y = G.py;
    if (!KINDS[m->kind].flags || !(KINDS[m->kind].flags & KF_UNCOUNTED)) { rec_kill(&tmp); xp_kill(&tmp); }
    gain_souls(RANK_SOULS[m->rank] * soul_share());
    sd_sfx_at(KINDS[m->kind].sfx_die, 0.8f, m->x, m->y - 8.0f);
    if (m->kind == MOB_CRAB) {                                     /* a coin crab, caught or slain: its gold is yours (docs/PLAN-vermin.md) */
        int it = m->thing >= 0 ? (int)SD.L->th[m->thing].f[1] : IT_COINS;
        Item g; memset(&g, 0, sizeof g); g.alive = 1; g.type = clampi(it, IT_COINS, IT_CHEST); g.secret = 1; collect(&g);
    }
#ifdef CRAWL_DEBUG
    fprintf(stderr, "EVENT side_slain %s rank %d by %s t=%.2f\n", KINDS[m->kind].name, m->rank, sp >= 0 && sp < NATK ? ATK_NAME[sp] : "?", SD.t);
#endif
}
/* the panels (2j): which creature the right one shows. Struck, or striking, it holds three seconds; looked at (ahead of you, near your
 * height, nothing between) it is shown while you look and a moment after, unless one in a fight holds it. Drawing only: no dice. */
static void sd_foe_set(int i, float secs) {
    if (i < 0 || i >= SD_MOBS) return;
    if (i != SD.foe && SD.foe_t > 1.0f && secs < 2.0f) return;    /* looking does not take it from a fight */
    if (i != SD.foe || SD.foe_t <= 0.0f) SD.foe_lag = SD.mob[i].maxhp > 0.0f ? SD.mob[i].hp / SD.mob[i].maxhp : 0.0f;
    SD.foe = i; SD.foe_t = fmaxf(SD.foe_t, secs);
}
static void sd_foe_kind(int kind, float x, float y) {              /* a shot's thrower: the nearest of its kind */
    int best = -1; float bd = 1e9f;
    for (int i = 0; i < SD_MOBS; i++) {
        const SdMob *m = &SD.mob[i];
        if (!m->alive || m->state == SDM_DIE || m->kind != kind) continue;
        float d = hypotf(m->x - x, m->y - y);
        if (d < bd) { bd = d; best = i; }
    }
    sd_foe_set(best, 3.0f);
}
static int sd_line_clear(float x0, float y0, float x1, float y1);
static void sd_foe_watch(float dt) {
    SD.foe_t = fmaxf(0.0f, SD.foe_t - dt);
    int best = -1; float bd = 1e9f;
    for (int i = 0; i < SD_MOBS; i++) {
        const SdMob *m = &SD.mob[i];
        if (!m->alive || m->state == SDM_DIE || (m->kind == MOB_LEECH && m->act == 21)) continue;   /* (21: a leech under its pool) */
        float dx = m->x - SD.x;
        if (dx * (float)SD.face < -4.0f || fabsf(dx) > 10.0f * SD_TILE || fabsf(m->y - SD.y) > 4.0f * SD_TILE) continue;
        if (!sd_line_clear(SD.x, SD.y - 10.0f, m->x, m->y - 8.0f)) continue;
        if (fabsf(dx) < bd) { bd = fabsf(dx); best = i; }
    }
    if (best >= 0) sd_foe_set(best, 1.2f);
    float k = G.max_hp > 0 ? (float)G.hp / (float)G.max_hp : 0.0f;  /* what was lost shows dark a moment, then goes */
    SD.hp_lag = k >= SD.hp_lag ? k : fmaxf(k, SD.hp_lag - dt * 0.35f);
    if (SD.foe_t > 0.0f) {
        const SdMob *m = &SD.mob[SD.foe];
        float f = m->alive && m->state != SDM_DIE && m->maxhp > 0.0f ? fmaxf(0.0f, m->hp / m->maxhp) : 0.0f;
        SD.foe_lag = f >= SD.foe_lag ? f : fmaxf(f, SD.foe_lag - dt * 0.35f);
        if (!m->alive) SD.foe_t = 0.0f;
    }
}
static void sd_mob_hit(SdMob *m, float dmg, int sp, int el) {
    if (m->state == SDM_DIE || !m->alive) return;
    sd_foe_set((int)(m - SD.mob), 3.0f);
    if ((KINDS[m->kind].flags & KF_SPIRIT) && el != EL_SPIRIT) return;   /* nothing carried hurts a spirit but spirit */
    if (el >= 0 && el < NELEM) dmg *= KINDS[m->kind].weak[el];
    if (el == EL_FROST) m->slow_t = 2.0f;
    if (el == EL_POISON) { m->pois_t = 4.0f; m->pois_dps = dmg * 0.75f / 4.0f; dmg *= 0.25f; }
    m->hp -= dmg; m->hurt_t = 0.2f;
    m->vx += (m->x < SD.x ? -1.0f : 1.0f) * 40.0f;
    if (m->hp <= 0.0f) sd_mob_slain(m, sp);
}
static int sd_line_clear(float x0, float y0, float x1, float y1) {
    float d = hypotf(x1 - x0, y1 - y0);
    int n = (int)(d / 4.0f) + 1;
    for (int i = 1; i < n; i++) { float k = (float)i / (float)n; if (sd_solid_pt(x0 + (x1 - x0) * k, y0 + (y1 - y0) * k)) return 0; }
    return 1;
}
static void sd_mobs(float dt); static void sd_shots(float dt);   /* side_dead.c */
static int sd_mob_line(const SdMob *m, float x0, float y0, float x1, float y1, int band, float *hx, float *hy);
static float sd_mob_near(const SdMob *m, float wx, float wy);
/* How far each element goes, in tiles (the owner, 1.2): fire short, ice slower and a fifth further, lightning at once to five,
 * the bone till it strikes, spirit three for now; the flask where its mark says. */
static float sd_reach(int el) {
    switch (el) {
    case EL_FIRE: return SDT[TU_FIRE_REACH];
    case EL_FROST: return SDT[TU_FROST_REACH];
    case EL_LIGHT: return SDT[TU_LIGHT_REACH];
    case EL_SPIRIT: return SDT[TU_SPIRIT_REACH];
    default: return 40.0f;
    }
}
static float sd_speed(int el) { return el == EL_FIRE ? SDT[TU_FIRE_SPEED] : el == EL_FROST ? SDT[TU_FROST_SPEED] : el == EL_SPIRIT ? SDT[TU_SPIRIT_SPEED] : SDT[TU_BOLT_SPEED]; }
static void sd_flask_way(float k, float *vx, float *vy);
#define SD_FLASK_KMAX 2.2f                                         /* the furthest a held flask goes: about fourteen tiles, as tuned */
static float sd_flask_land(float k, float dy) {                    /* how far ahead a throw lands, dy below the hand */
    float vx, vy; sd_flask_way(k, &vx, &vy); vx = fabsf(vx);
    float disc = vy * vy + 2.0f * SD_G * dy;
    return disc < 0.0f ? 0.0f : vx * (-vy + sqrtf(disc)) / SD_G;
}
static float sd_flask_k(void) {                                    /* the throw that lands where it is aimed (the owner, 26 November) */
    float best = 1e9f, bk = 0.5f;
    for (float k = 0.0f; k <= SD_FLASK_KMAX; k += 0.02f) { float e = fabsf(sd_flask_land(k, SD.aim_dy) - SD.aim_d); if (e < best) { best = e; bk = k; } }
    return bk;
}
static void sd_flask_aim0(void) {                                  /* pressed: aimed at the nearest of the dead ahead, else between near and far */
    SD.aim_d = 0.5f * (sd_flask_land(0.0f, SD_HAND - 2.0f) + sd_flask_land(1.0f, SD_HAND - 2.0f)); SD.aim_dy = SD_HAND - 2.0f;
    float best = sd_flask_land(SD_FLASK_KMAX, SD_HAND - 2.0f) + 6.0f;   /* (only what it can reach) */
    for (int i = 0; i < SD_MOBS; i++) {
        const SdMob *m = &SD.mob[i];
        float dx = (m->x - SD.x) * (float)SD.face;
        if (!m->alive || m->state == SDM_DIE || dx < 4.0f || dx > best || fabsf(m->y - SD.y) > 80.0f) continue;
        best = dx; SD.aim_d = dx - 6.0f; SD.aim_dy = (m->y - 2.0f) - (SD.y - SD_HAND);
    }
}
static void sd_flask_way(float k, float *vx, float *vy) { *vx = (float)SD.face * (SDT[TU_FLASK_NEAR] + (SDT[TU_FLASK_FAR] - SDT[TU_FLASK_NEAR]) * k); *vy = -SDT[TU_FLASK_LIFT] - 60.0f * k; }
static void sd_flask_mark(void) {                                  /* where the flask would land now: its arc tried */
    float vx, vy, x = SD.x + (float)SD.face * 6.0f, y = SD.y - SD_HAND;
    sd_flask_way(sd_flask_k(), &vx, &vy);
    for (int i = 0; i < 400; i++) {
        float nx = x + vx * 0.01f, ny = y + vy * 0.01f;
        vy += SD_G * 0.01f;
        if (sd_solid_pt(nx, ny) || ny > (float)(SD.L->h * SD_TILE)) break;
        x = nx; y = ny;
    }
    SD.mark_x = x; SD.mark_y = y;
}
static float sd_fx_rapid(void), sd_fx_might(void); static int sd_fx_ward(void); static void sd_fx_power(int kind, float secs);   /* side_fx.c: powerups */
static float sd_cast_every(void) { return SDT[TU_CAST_EVERY] * sd_fx_rapid(); }
static void sd_cast(int release) {
    int sp = G.spell;
    if (sp < 0 || sp >= NATK || RUN.gear.atk[sp] < 0) { sp = own_spell(); if (sp < 0) return; G.spell = sp; }
    if (SD.cd > 0.0f || SD.dying) return;
    if (SD.silence_t > 0.0f) { if (G.msg_t <= 0.0f) say("THE VOID TAKES THE SPELL FROM YOUR HAND"); SD.cd = 0.3f; return; }
    const Gear *g = &RUN.gear;
    int el = ATK_ELEM[sp];
    if (sp == AT_BFS) {                                            /* the BFS9000: everything on the screen */
        if (RUN.souls < bfs_cost(RUN.gear.atk[AT_BFS])) { say("THE BFS9000 NEEDS %d SOULS", bfs_cost(RUN.gear.atk[AT_BFS])); return; }
        RUN.souls -= bfs_cost(RUN.gear.atk[AT_BFS]);
        for (int i = 0; i < SD_MOBS; i++) {
            SdMob *m = &SD.mob[i];
            if (m->alive && m->state != SDM_DIE && fabsf(m->x - SD.camx - 160.0f) < 170.0f && fabsf(m->y - SD.camy - (float)SD_VIEW_H * 0.5f) < (float)SD_VIEW_H * 0.5f + 12.0f
                && !(KINDS[m->kind].flags & KF_SPIRIT)) { m->hp = 0.0f; sd_mob_slain(m, AT_BFS); }
        }
        snd_sfx_ex(SFX_IMPLODE, 1.3f, 0.5f); rumble(1.0f, 1.0f, 0.7f);
        SD.cd = cast_cycle(sp) * sd_cast_every(); SD.cast_t = 0.3f;
        return;
    }
    int splinter = sp == AT_SPEAR && spear_bare();
    if (splinter && splint_left() <= 0) { say("NO BONES, AND NO SPLINTERS YET"); SD.cd = 0.3f; return; }
    int tier = spell_tier(sp);
    if (!spend_spirit(spell_cost(g, sp, tier) * (1.0f + aug_cost(sp)))) {
        tier = 1;
        if (!G.spirit_said) { G.spirit_said = 1; say("LOW ON SPIRIT: SPELLS CAST WEAK"); }
    }
    if (sp == AT_SPEAR) { if (splinter) RUN.splint_used++; else if (rndf() >= bone_spared()) RUN.gear.bones--; }
    float dmg = spell_damage_at(g, sp, tier) * aug_dmg(sp) * (splinter ? SPLINTER_DMG : 1.0f) * sd_fx_might();
    float hx = SD.x + (float)SD.face * 6.0f, hy = SD.y - SD_HAND;
    SD.cd = cast_cycle(sp) * sd_cast_every(); SD.cast_t = 0.3f;
#ifdef CRAWL_DEBUG
    fprintf(stderr, "EVENT side_cast %s tier %d t=%.2f\n", ATK_NAME[sp], tier, SD.t);
#endif
    switch (el) {
    case EL_LIGHT: {                                               /* at once, five tiles: the first in the way, and two more near it */
        float reach = sd_reach(el) * SD_TILE, end = hx + (float)SD.face * reach;
        for (float x = hx; fabsf(x - hx) < reach; x += (float)SD.face * 2.0f) if (sd_solid_pt(x, hy)) { end = x; break; }
        SdMob *first = NULL;                                       /* the first whose picture the bolt's line crosses */
        float best = 1e9f, fx = end, fy = hy;
        for (int i = 0; i < SD_MOBS; i++) {
            SdMob *m = &SD.mob[i];
            float px, py;
            if (!m->alive || m->state == SDM_DIE || !sd_mob_line(m, hx, hy, end, hy, 1, &px, &py)) continue;
            float d = fabsf(px - hx);
            if (d < best) { best = d; first = m; fx = px; fy = py; }
        }
        SD.beam_t = 0.14f; SD.bx0 = hx; SD.by0 = hy; SD.bx1 = fx; SD.by1 = fy;
        sd_kit_beam(hx, hy, fx);                                   /* a bell on its way rung; masonry where it stops broken */
        sd_verm_beam(hx, hy, fx);                                  /* and vermin along it */
        if (first) {
            sd_mob_hit(first, dmg, sp, el);
            for (int hop = 0, done = 0; hop < SD_MOBS && done < 2; hop++) {   /* and on, to two whose pictures are near where it struck */
                SdMob *m = &SD.mob[hop];
                if (m == first || !m->alive || m->state == SDM_DIE || sd_mob_near(m, fx, fy) > 48.0f) continue;
                sd_mob_hit(m, dmg * 0.6f, sp, el); done++;
            }
        }
        snd_sfx_ex(SFX_ZAP, 0.8f, 0.5f);
        break;
    }
    case EL_POISON: {                                              /* lobbed, where the mark showed */
        float vx, vy; sd_flask_way(sd_flask_k(), &vx, &vy);
#ifdef CRAWL_DEBUG
        fprintf(stderr, "EVENT side_flask aimed %.0f px ahead (%.0f below), held %.2f s t=%.2f\n", SD.aim_d, SD.aim_dy, SD.held, SD.t);
#endif
        sd_shot_new(SS_FLASK, hx, hy, vx, vy, dmg, 4.0f, SD_G, 0, sp, tier);
        snd_sfx_ex(SFX_WHOOSH, 0.5f, 0.5f);
        break;
    }
    case EL_SPIRIT:
        if (sp == AT_DRAIN) {                                      /* the drain: the nearest before you, three tiles */
            SdMob *best = NULL; float bd = 1e9f, reach = sd_reach(el) * SD_TILE, bx = hx, by = hy;
            for (int i = 0; i < SD_MOBS; i++) {                    /* the first picture within three pixels of its line */
                SdMob *m = &SD.mob[i];
                float px, py;
                if (!m->alive || m->state == SDM_DIE || !sd_mob_line(m, hx, hy, hx + (float)SD.face * reach, hy, 3, &px, &py)) continue;
                if (fabsf(px - hx) < bd) { bd = fabsf(px - hx); best = m; bx = px; by = py; }
            }
            if (best) {
                float before = best->hp;
                sd_mob_hit(best, dmg, sp, el);
                float heal = fminf((before - fmaxf(best->hp, 0.0f)) * 0.5f, (float)(G.max_hp - G.hp));
                G.hp += (int)heal;
                SD.beam_t = 0.18f; SD.bx0 = hx; SD.by0 = hy; SD.bx1 = bx; SD.by1 = by;
            }
            snd_sfx_ex(SFX_ZAP, 0.5f, 0.5f);
            break;
        }
        /* the wisps: fly, as the rest */
        /* fallthrough */
    default: {
        float reach = sd_reach(el) * SD_TILE, v = sd_speed(el);
        sd_shot_new(SS_BOLT, hx, hy, (float)SD.face * v, 0.0f, dmg * (sp == AT_WISPS ? (float)wisp_count(tier) : 1.0f), reach / v, 0.0f, 0, sp, tier);
        snd_sfx_ex(el == EL_FIRE ? SFX_IGNITE : el == EL_FROST ? SFX_FROST : SFX_CAST, 0.6f, 0.5f);
        break;
    }
    }
}

/* ---- what is found ---- */
static void sd_take(int i) {
    const SdThing *t = &SD.L->th[i];
    SD.taken[i] = 1; SDP.taken[SD.side][i] = 1;
    switch (t->kind) {
    case SDT_GOLD: { Item it; memset(&it, 0, sizeof it); it.alive = 1; it.type = t->a; it.secret = 1; collect(&it); break; }
    case SDT_KEY: G.has_key[t->a] = 1; snd_sfx(SFX_KEYGET); say("A %s KEY", t->a == 0 ? "GOLD" : t->a == 1 ? "SILVER" : "CRIMSON"); break;
    case SDT_POWER: sd_fx_power(t->a, t->f[0]); break;
    case SDT_LIFE:
        if (RUN.sd_lost > 0) { RUN.sd_lost--; say("A LIFE: %d NOW", sd_lives()); } else { gain_souls(5.0f); say("LIVES FULL: FIVE SOULS"); }
        snd_sfx_ex(SFX_SHIMMER, 0.9f, 0.5f);
        break;
    default: break;
    }
#ifdef CRAWL_DEBUG
    fprintf(stderr, "EVENT side_take %d kind %d t=%.2f\n", i, t->kind, SD.t);
#endif
}
static void sd_switch_timer(int i, float secs);                    /* side_works.c */
static void sd_throw(int i) {
    const SdThing *t = &SD.L->th[i];
    int on = (t->flags & SDF_TOGGLE) ? !SD.thrown[i] : 1;
    if (!(t->flags & SDF_TOGGLE) && SD.thrown[i] && t->f[0] <= 0.0f) return;
    if (t->f[0] > 0.0f) { on = 1; sd_switch_timer(i, t->f[0]); }   /* timed: thrown again, it starts over */
    SD.thrown[i] = (uint8_t)on; SDP.thrown[SD.side][i] = (uint8_t)on;
    snd_sfx_ex(SFX_KNOCK, 0.7f, 0.5f); snd_sfx_ex(SFX_DEEPCHIME, 0.5f, 0.5f);
    if (t->a >= 0 && ev_live() && t->a < drawn()->nthing) ev_touch(TG_USE, t->a);   /* the crypt's own triggers on that thing */
    if (t->a >= 0) say(on ? "SOMEWHERE IN THE CRYPT, SOMETHING MOVES" : "SOMETHING IN THE CRYPT GOES BACK");
    else if (t->f[0] > 0.0f) say("THE LEVER IS THROWN: %d SECONDS", (int)(t->f[0] + 0.5f));
#ifdef CRAWL_DEBUG
    fprintf(stderr, "EVENT side_switch %d thing %d %s t=%.2f\n", i, t->a, on ? "on" : "off", SD.t);
#endif
}
static int sd_at_thing(int i, float rx, float ry) {                /* the caster's box over a thing, give or take */
    const SdThing *t = &SD.L->th[i];
    float cx = (float)(t->x * SD_TILE) + 8.0f, cy = (float)(t->y * SD_TILE) + 8.0f;
    if (t->kind == SDT_GOLD || t->kind == SDT_KEY || t->kind == SDT_LIFE) { cx = SD.ix[i]; cy = SD.iy[i]; }   /* (where it lies now: loose things move) */
    return fabsf(SD.x - cx) < rx && SD.y - sd_box_h() * 0.5f > cy - ry && SD.y - sd_box_h() * 0.5f < cy + ry + 8.0f;
}
static int sd_door_here(void) {                                    /* the doorway stood before, -1 none */
    const SdLevel *L = SD.L;
    for (int i = 0; i < L->nth; i++)
        if (L->th[i].kind == SDT_DOOR && fabsf(SD.x - (float)(L->th[i].x * SD_TILE + 8)) < 8.0f && fabsf(SD.y - (float)((L->th[i].y + 1) * SD_TILE)) < 4.0f) return i;
    return -1;
}

/* ---- in and out ---- */
static void sd_build(void) {                                       /* the place as SDP and the entry left it */
    const SdLevel *L = SD.L;
    memset(SD.plat, 0, sizeof SD.plat); memset(SD.fall, 0, sizeof SD.fall);
    sd_works_build();
    sd_cuts_build();                                               /* the slopes (2k) */
    memset(SD.mob, 0, sizeof SD.mob); memset(SD.shot, 0, sizeof SD.shot);
    sd_dead_build();
    sd_verm_build();
    memcpy(SD.taken, SDP.taken[SD.side], sizeof SD.taken); memcpy(SD.thrown, SDP.thrown[SD.side], sizeof SD.thrown);
    for (int i = 0; i < L->nth; i++)                              /* a timed switch is never left thrown: its time began again */
        if (L->th[i].kind == SDT_SWITCH && L->th[i].f[0] > 0.0f) SD.thrown[i] = SDP.thrown[SD.side][i] = 0;
    SD.rs = 0x51DE0000u ^ (uint32_t)(G.level * 7919 + SD.side * 104729) ^ ((uint32_t)G.retries << 20);
    for (int i = 0; i < L->nth; i++) {
        const SdThing *t = &L->th[i];
        if (t->kind == SDT_PLAT) { SdPlat *p = &SD.plat[i]; p->dir = 1; p->s = clampf(t->f[3], 0.0f, 1.0f) * t->f[0] * SD_TILE; sd_plat_place(i); p->px = p->x; p->py = p->y; }
        if (t->kind == SDT_MOB && !SDP.slain[SD.side][i]) sd_mob_make(i);
    }
}
static void sd_place_at(int link) {
    const SdLevel *L = SD.L;
    int d = -1;
    for (int i = 0; i < L->nth; i++) if (L->th[i].kind == SDT_DOOR && (d < 0 || L->th[i].a == link)) { if (L->th[i].a == link) { d = i; break; } if (d < 0) d = i; }
    const SdThing *t = &L->th[d];
    SD.x = (float)(t->x * SD_TILE) + 8.0f; SD.y = (float)((t->y + 1) * SD_TILE);
    SD.vx = SD.vy = 0.0f; SD.ground = 1; SD.on_plat = -1; SD.on_body = -1; SD.climb = -1; SD.crouch = 0; SD.face = t->x < L->w / 2 ? 1 : -1;
    SD.dying = 0; SD.die_t = 0.0f; SD.inv_t = 1.0f; SD.cd = 0.4f; SD.in_t = 0.0f; SD.held = 0.0f; SD.holding = 0;
    SD.camx = clampf(SD.x - 160.0f, 0.0f, fmaxf(0.0f, (float)(L->w * SD_TILE - W)));
    SD.camy = clampf(SD.y - (float)SD_CAM_Y, 0.0f, fmaxf(0.0f, (float)(L->h * SD_TILE - SD_VIEW_H)));
}
static int sd_enter(int side, int link, int cx, int cy) {
    if (side < 0 || side >= SD_SIDES || (side >= NSIDE_TEXT && !sdl_read[side])) return 0;   /* built in, or handed over by PLAY */
    side_art_init();                                               /* the tiles and the figure, made once */
    side_art_traps();                                              /* and those taken from the crypt's walls, in the run's look now */
    if (!sdl_read[side]) {
        char err[160];
        if (!sd_read(SIDE_TEXT[side], &SDL[side], err, sizeof err)) {
#ifdef CRAWL_DEBUG
            fprintf(stderr, "SIDE %d unreadable: %s\n", side, err);
#endif
            return 0;
        }
        sdl_read[side] = 1;
    }
    if (SDP.stamp != sd_stamp) { memset(&SDP, 0, sizeof SDP); SDP.stamp = sd_stamp; }
    SD.on = 1; SD.side = side; SD.link_in = link; SD.cx = cx; SD.cy = cy; SD.L = &SDL[side];
    for (int k = 0; k < NTU; k++) SDT[k] = (SD.L->tuned >> k & 1) ? SD.L->tune[k] : TUNE[k].def;   /* its own numbers, else the game's */
    SD.leaving = 0; SD.fade = 1.0f; SD.t = 0.0f;
    SD.foe = 0; SD.foe_t = 0.0f; SD.hp_lag = G.max_hp > 0 ? (float)G.hp / (float)G.max_hp : 1.0f;
    memcpy(SD0.taken, SDP.taken[side], sizeof SD0.taken); memcpy(SD0.thrown, SDP.thrown[side], sizeof SD0.thrown);
    memcpy(SD0.slain, SDP.slain[side], sizeof SD0.slain);
    memcpy(SD0.keys, G.has_key, sizeof SD0.keys); SD0.treasure = RUN.treasure; SD0.level_treasure = G.level_treasure;
    sd_build();
    sd_place_at(link);
    thing_drop_home();                                             /* what you carried stays in the crypt */
    snd_set_room(1);                                               /* the pockets' echo; the run's piece goes on under it */
    snd_sfx_ex(SFX_WHOOSH, 0.9f, 0.5f); snd_sfx_ex(SFX_SHIMMER, 0.5f, 0.5f);
    say("%s", SD.L->name);
    show_bar();
#ifdef CRAWL_DEBUG
    fprintf(stderr, "EVENT side_in %d link %d lives %d hp=%d/%d player=%d t=%.2f\n", side, link, sd_lives(), G.hp, G.max_hp, G.player, G.t);
#endif
    return 1;
}
static void sd_leave(int link, int goal) {
    SD.on = 0;
    snd_set_room(0);
    int k = -1;
    for (int i = 0; i < SDX.n; i++) if (SDX.d[i].side == SD.side && SDX.d[i].link == link) { k = i; break; }
    int x = k >= 0 ? SDX.d[k].x : SD.cx, y = k >= 0 ? SDX.d[k].y : SD.cy;
    stand_at_door(x, y);
    G.camz = 0.5f; G.spd = 0.0f; G.hurt = 0.0f;
    hunt_cx = -1;
    if (G.player) human_begin(); else { G.state = PS_MOVE; G.u = 1.0f; }
    if (goal && !SDP.done[SD.side]) {
        SDP.done[SD.side] = 1;
        if (RUN.sd_lost > 0) RUN.sd_lost--;
        xp_gain(60.0f * xp_level(), "A SIDE PASSAGE DONE");
        say("THE PASSAGE IS DONE: %d %s", sd_lives(), sd_lives() == 1 ? "LIFE" : "LIVES");
    }
    snd_sfx_ex(SFX_WHOOSH, 0.8f, 0.5f);
#ifdef CRAWL_DEBUG
    fprintf(stderr, "EVENT side_out %d link %d goal %d at (%d,%d) hp=%d/%d lives %d t=%.2f\n", SD.side, link, goal, x, y, G.hp, G.max_hp, sd_lives(), G.t);
#endif
}
static void sd_life_lost(void) {
    RUN.sd_lost = imin(SD_LIVES, RUN.sd_lost + 1);
#ifdef CRAWL_DEBUG
    fprintf(stderr, "EVENT side_life lost, %d left at %d,%d by %s t=%.2f\n", sd_lives(), sd_floor_px(SD.x), sd_floor_px(SD.y - 1.0f),
            SD.y > (float)(SD.L->h * SD_TILE) ? "the drop" : SD.pois_k > 0.0f ? "poison" : G.blame.what == BL_MOB ? KINDS[G.blame.type].name : "spikes", SD.t);
#endif
    if (sd_lives() <= 0) {                                         /* the last: the run ends, as a death in the crypt */
#ifdef CRAWL_DEBUG
        fprintf(stderr, "EVENT side_over t=%.2f\n", SD.t);
#endif
        SD.on = 0; snd_set_room(0);
        stand_at_door(SD.cx, SD.cy);
        RUN.sd_lost = 0;                                           /* a new run's three */
        if (!G.player) sd_dream_lost = G.level;
        G.blame = (Blame){ BL_NONE, 0, 0 };
        int wind = RUN.wind_spent; RUN.wind_spent = 1; G.lb_spent = 1;
        G.hp = 1; G.level_t = fmax(G.level_t, 2.0);
        hurt_ex(99999.0f, HURT_SPELL, G.px, G.py);
        RUN.wind_spent = wind;
        return;
    }
    /* back as it was when you came in: what was taken goes back, the switches too, and you whole at the doorway */
    memcpy(SDP.taken[SD.side], SD0.taken, sizeof SD0.taken); memcpy(SDP.thrown[SD.side], SD0.thrown, sizeof SD0.thrown);
    memcpy(SDP.slain[SD.side], SD0.slain, sizeof SD0.slain);
    memcpy(G.has_key, SD0.keys, sizeof SD0.keys); RUN.treasure = SD0.treasure; G.level_treasure = SD0.level_treasure;
    G.hp = G.max_hp; G.poison_t = 0.0f;
    sd_build();
    sd_place_at(SD.link_in);
    SD.fade = 1.0f;
    say("A LIFE LOST: %d LEFT", sd_lives());
}

/* ---- the frame ---- */
static void sd_dream(float dt);                                    /* side_dream.c */
static void sd_person(void) {
    SdIn *in = &SD.in;
    memset(in, 0, sizeof *in);
    in->left = IN.down[KEY_A] || IN.down[KEY_LEFT];
    in->right = IN.down[KEY_D] || IN.down[KEY_RIGHT];
    in->up = IN.down[KEY_W] || IN.down[KEY_UP];
    in->run = IN.down[KEY_SHIFT];
    in->jump = IN.down[KEY_SPACE]; in->jump_hit = IN.hit[KEY_SPACE];
    in->down = IN.down[KEY_S] || IN.down[KEY_DOWN];
    in->up_hit = IN.hit[KEY_W] || IN.hit[KEY_UP] || (IN.hit[KEY_E] && !(IN.pad && IN.pad_hit[PAD_A]));
    in->cast = IN.down[KEY_MOUSE1] || IN.down[KEY_CTRL]; in->cast_hit = IN.hit[KEY_MOUSE1] || IN.hit[KEY_CTRL];
    spell_keys();
    if (IN.pad) {                                                  /* a controller (the owner, 26 November): read as it is, not by the crypt's layout */
        static int up_was, lb_was, rb_was;
        const uint8_t *d = IN.pad_down, *h = IN.pad_hit;
        int up = IN.ly > 0.6f || d[PAD_UP];
        in->up |= up;
        in->left |= IN.lx < -0.3f || d[PAD_LEFT];                  /* the left stick or the pad to walk; pushed hard, or B held, to run */
        in->right |= IN.lx > 0.3f || d[PAD_RIGHT];
        in->run |= d[PAD_B] || fabsf(IN.lx) > 0.92f;
        in->jump |= d[PAD_A]; in->jump_hit |= h[PAD_A];             /* A to jump */
        in->down |= IN.ly < -0.6f || d[PAD_DOWN];                   /* down to crouch, and with A to drop through a ledge */
        in->up_hit |= (up && !up_was) || h[PAD_Y];                  /* up, or Y, through a doorway or at a lever */
        in->cast |= d[PAD_RT] || d[PAD_X]; in->cast_hit |= h[PAD_RT] || h[PAD_X];   /* the right trigger, or X, to cast */
        int lb = d[PAD_LB], rb = d[PAD_RB];                          /* the bumpers turn through the spells held */
        if ((lb && !lb_was) || (rb && !rb_was)) {
            static const int ORDER[7] = { AT_FIRE, AT_FROST, AT_CHAIN, AT_FLASK, AT_DRAIN, AT_SPEAR, AT_BFS };
            int at = 0;
            for (int k = 0; k < 7; k++) if (ORDER[k] == G.spell) at = k;
            for (int n = 0; n < 7; n++) { at = (at + (rb ? 1 : 6)) % 7; if (RUN.gear.atk[ORDER[at]] >= 0) { pick_spell(ORDER[at]); break; } }
        }
        up_was = up; lb_was = lb; rb_was = rb;
    }
    if (IN.touch && TCH.used) {                                    /* touch (step 12): the left stick walks, a finger on the right of the
                                                                      picture jumps, held for higher; the right strip casts, a tap at the
                                                                      left uses (E), as in the crypt */
        static int up_was, jump_was;
        int up = IN.ly > 0.6f, jump = 0;
        in->up |= up;
        in->left |= IN.lx < -0.3f; in->right |= IN.lx > 0.3f;
        in->run |= fabsf(IN.lx) > 0.92f;
        in->down |= IN.ly < -0.6f;
        in->up_hit |= up && !up_was;
        for (int k = 0; k < TCH.nf; k++) jump |= TCH.f[k].role == TF_TURN && !TCH.f[k].spent;
        in->jump |= jump; in->jump_hit |= jump && !jump_was;
        up_was = up; jump_was = jump;
    }
}
static void sd_update(float dt) {
    if (!SD.on) return;
    if (G.player && IN.hit[KEY_ESC]) { open_ui(UI_QUIT); return; }
    if (G.player) sd_person(); else sd_dream(dt);
#ifdef CRAWL_DEBUG
    if (!G.player && getenv("CRAWL_SIDESTILL")) memset(&SD.in, 0, sizeof SD.in);   /* testing: the dream stands still, for a scripted person */
#endif
#ifdef CRAWL_DEBUG
    static float trace_t;                                          /* CRAWL_SIDETRACE: where the caster is, twice a second */
    if (getenv("CRAWL_SIDETRACE") && (trace_t += dt) >= 0.5f) {
        trace_t = 0.0f;
        fprintf(stderr, "SIDE at %.1f,%.1f tile %d,%d v %.0f,%.0f ground %d plat %d crouch %d in L%d R%d J%d D%d C%d hp %d t=%.2f\n", SD.x, SD.y, sd_floor_px(SD.x), sd_floor_px(SD.y - 1.0f),
                SD.vx, SD.vy, SD.ground, SD.on_plat, SD.crouch, SD.in.left, SD.in.right, SD.in.jump, SD.in.down, SD.in.cast, G.hp, SD.t);
    }
#endif
    SD.fade = fmaxf(0.0f, SD.fade - dt / 0.4f);
    G.fade = 1.0f - SD.fade * 0.8f;
    G.bar = 1.0f; G.bar_t = BAR_T;                                  /* the status bar stays up in here */
    G.msg_t = fmaxf(0.0f, G.msg_t - dt);
    update_toasts(dt);
    SdIn *in = &SD.in;
    /* the cast: the flask is held to aim and let go to throw; the rest as pressed */
    int sp = G.spell >= 0 && G.spell < NATK ? G.spell : AT_FIRE;
    if (ATK_ELEM[sp] == EL_POISON && sp != AT_BFS) {
        if (in->cast && !SD.dying && (SD.holding || SD.cd <= 0.0f)) {   /* pressed: aimed at once; held: left and right move where it lands */
            if (!SD.holding) { SD.holding = 1; SD.held = 0.0f; sd_flask_aim0(); }
            SD.held += dt;
            int ad = (in->right ? 1 : 0) - (in->left ? 1 : 0);
            if (ad && SD.held > 0.15f) SD.aim_d = clampf(SD.aim_d + (float)(ad * SD.face) * SDT[TU_FLASK_AIM] * dt, 12.0f, sd_flask_land(SD_FLASK_KMAX, SD.aim_dy));
            in->left = in->right = 0;                               /* (it stands while it aims) */
            sd_flask_mark();
        }
        else if (SD.holding) { SD.holding = 0; sd_cast(1); }        /* let go, or tapped: thrown where it was aimed */
    } else {
        SD.holding = 0;
        if (in->cast && (in->cast_hit || SD.cd <= 0.0f)) sd_cast(0);
    }
    /* the world, in fixed steps */
    for (float left = fminf(dt, 0.1f); left > 1e-6f; left -= SD_STEP) {
        float st = fminf(SD_STEP, left);
        SD.t += st;
        sd_plats(st);
        sd_falls(st);
        sd_waters(st);                                             /* gates, flows, currents (side_works.c) */
        sd_kit(st);                                                /* the kit's stones, presses, belts, sarcophagi (side_kit.c) */
        sd_caster(st);
        sd_kit_after(st);                                          /* and the springs, landed on */
        sd_items(st);
        sd_trigs(st);
        sd_place_harm(st);
        sd_traps(st);
        sd_dodge(st);                                              /* things to dodge (side_dodge.c) */
        sd_mobs(st);
        sd_verm(st);                                               /* rats and spiderlings (side_vermin.c) */
        sd_foe_watch(st);                                          /* the panels' creature (2j) */
        sd_shots(st);
        if (!SD.on) return;                                        /* (the last life went in a step) */
        in->jump_hit = 0; in->cast_hit = 0;
    }
    SD.cd = fmaxf(0.0f, SD.cd - dt); SD.cast_t = fmaxf(0.0f, SD.cast_t - dt); SD.inv_t = fmaxf(0.0f, SD.inv_t - dt);
    SD.hurt_t = fmaxf(0.0f, SD.hurt_t - dt); SD.beam_t = fmaxf(0.0f, SD.beam_t - dt); SD.in_t += dt;
    if (SD.dying) {
        SD.die_t += dt;
        if (SD.die_t > 2.0f) { sd_life_lost(); return; }
    } else {
        for (int i = 0; i < SD.L->nth; i++) {                       /* what is found: walked over */
            const SdThing *t = &SD.L->th[i];
            if (SD.taken[i] || (t->kind != SDT_GOLD && t->kind != SDT_KEY && t->kind != SDT_LIFE && t->kind != SDT_POWER)) continue;
            if (sd_at_thing(i, 10.0f, 10.0f)) sd_take(i);
        }
        if (in->up_hit) {                                          /* up: a lever, or a doorway */
            int done = 0;
            for (int i = 0; i < SD.L->nth && !done; i++)
                if (SD.L->th[i].kind == SDT_SWITCH && sd_at_thing(i, 12.0f, 10.0f)) { sd_throw(i); done = 1; }
            if (!done && sd_kit_use()) done = 1;                    /* a bell rung by hand */
            int d = done ? -1 : sd_door_here();
            if (d >= 0 && SD.in_t > 0.3f) { sd_leave(SD.L->th[d].a, (SD.L->th[d].flags & SDF_GOAL) != 0); return; }
        }
    }
    /* the camera: a little ahead of where you face, kept in the map */
    float tx = SD.x - 160.0f + (float)SD.face * SDT[TU_CAM_LEAD], ty = SD.y - (float)SD_CAM_Y;
    SD.camx += (tx - SD.camx) * fminf(1.0f, dt * 5.0f);
    SD.camy += (ty - SD.camy) * fminf(1.0f, dt * 4.0f);
    SD.camx = clampf(SD.camx, 0.0f, fmaxf(0.0f, (float)(SD.L->w * SD_TILE - W)));
#ifdef CRAWL_DEBUG
    { float cx, cy; const char *e = getenv("CRAWL_SIDECAM"); if (e && sscanf(e, "%f,%f", &cx, &cy) == 2) { SD.camx = cx * SD_TILE; SD.camy = cy * SD_TILE; } }   /* testing: the view held at a tile */
#endif
    SD.camy = clampf(SD.camy, 0.0f, fmaxf(0.0f, (float)(SD.L->h * SD_TILE - SD_VIEW_H)));
    /* the figure's frame */
    SD.anim += dt * (fabsf(SD.vx) / 14.0f);
    if (SD.dying) SD.frame = SF_DIE0 + imin(4, (int)(SD.die_t / 0.18f));
    else if (SD.climb >= 0) SD.frame = ((int)SD.anim & 1) ? SF_RISE : SF_APEX;   /* on a chain (a draft: the figure has no climbing frames yet) */
    else if (SD.hurt_t > 0.0f) SD.frame = SF_HURT;
    else if (SD.cast_t > 0.0f || SD.holding) SD.frame = SD.cast_t > 0.15f ? SF_CAST1 : SF_CAST0;
    else if (!SD.ground) SD.frame = SD.vy < -60.0f ? SF_RISE : SD.vy < 60.0f ? SF_APEX : SF_FALL;
    else if (SD.crouch) SD.frame = fabsf(SD.vx) > 4.0f ? SF_CREEP0 + ((int)SD.anim & 1) : SF_CROUCH;
    else if (fabsf(SD.vx) > SD_WALK + 8.0f) SD.frame = SF_RUN0 + (int)SD.anim % 6;
    else if (fabsf(SD.vx) > 4.0f) SD.frame = SF_WALK0 + (int)SD.anim % 6;
    else SD.frame = SF_IDLE0 + ((int)(SD.t * 1.5f) & 1);
}

/* ---- the hooks: the crypt's doorway walked into; the frame handed over ---- */
static int sd_walk_in(int x, int y) {                              /* human_bump, human_use */
    int k = sd_crypt_door(x, y);
    if (k < 0 || G.shop || PK.depth) return 0;
    return sd_enter(SDX.d[k].side, SDX.d[k].link, x, y);
}
static int sd_frame(float dt) {                                    /* crawl_update: 1 while a side passage has the frame */
#ifdef CRAWL_DEBUG
    static int went = -1;                                          /* CRAWL_SIDE=n: straight in as the level opens, once a level */
    const char *s = getenv("CRAWL_SIDE");
    if (s && !SD.on && went != sd_stamp && !G.shop && !G.dead && !G.tally && G.level_t > 0.5) {
        went = sd_stamp;
        sd_enter(atoi(s), 0, G.cx + DX[G.h], G.cy + DY[G.h]);
    }
#endif
    static int went_now = -1;                                      /* the World Editor's PLAY of a passage: straight in, once a level */
    if (g_side_now >= 0 && !SD.on && went_now != sd_stamp && !G.shop && !G.dead && !G.tally && G.level_t > 0.5) {
        went_now = sd_stamp;
        sd_enter(g_side_now, 0, G.cx + DX[G.h], G.cy + DY[G.h]);
    }
    if (!SD.on) return 0;
    G.ui_t += dt;
    sd_update(dt);
    return 1;
}

/* ---- the World Editor's PLAY (docs/PLAN-side.md, 2c): passages handed over as text, before the game starts ---- */
int crawl_side_text(int n, const char *text, char *err, int nerr);   /* 0: read into slot n, in place of what is built in; else why not */
int crawl_side_text(int n, const char *text, char *err, int nerr) {
    if (n < 0 || n >= SD_SIDES) { snprintf(err, (size_t)nerr, "a side passage's number is 0 to %d", SD_SIDES - 1); return 1; }
    if (!sd_read(text, &SDL[n], err, nerr)) { sdl_read[n] = 0; return 1; }
    sdl_read[n] = 1;
    return 0;
}
void crawl_side_now(int n, int level);                             /* a new run begins on level, and goes straight into passage n */
void crawl_side_now(int n, int level) { g_side_now = n >= 0 && n < SD_SIDES ? n : -1; g_side_level = level < 1 ? 1 : level; }
void crawl_play_debug(int rank, int invuln, int straight, int level);   /* the World Editor's PLAY's testing (2j), before the run begins */
void crawl_play_debug(int rank, int invuln, int straight, int level) {
    PDBG.rank = clampi(rank, 0, 120); PDBG.invuln = invuln != 0; PDBG.straight = straight != 0; PDBG.level = clampi(level, 0, 999); PDBG.took = 0;
}
void crawl_play_xmas(int x);                                       /* PLAY's testing: Christmas as the game decides (0), on (1) or off (2) */
void crawl_play_xmas(int x) { PDBG.xmas = clampi(x, 0, 2); }
void crawl_side_tune(int k, float v);                              /* the World Editor's sliders while it plays: one number, now */
void crawl_side_tune(int k, float v) {
    if (k < 0 || k >= NTU) return;
    SDT[k] = clampf(v, TUNE[k].lo, TUNE[k].hi);
    for (int i = 0; i < SD_SIDES; i++) { SDL[i].tune[k] = SDT[k]; SDL[i].tuned |= 1ull << k; }   /* and kept through a life lost */
}
