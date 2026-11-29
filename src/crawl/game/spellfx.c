/* A part of scene_crawl.c (docs/PLAN-tidy.md): it is #included there in its place and never compiled on its own.
 * The spells' particles (docs/PLAN-spellfx.md): what each element throws off in flight, where it strikes and what it leaves.
 * Only for show. Each step fx_watch looks at the bolts, beams and splashes as the game left them and notices a cast, a hit, a
 * pierce; it writes only SPX, which nothing of the game reads and nothing saves, and draws on its own random numbers, so the
 * dream's log is the build before's. HELP's third row: full, gentle (no flash, no shake), plain (none of this). */

enum { FXM_FULL, FXM_GENTLE, FXM_PLAIN };
enum { PK_DOT, PK_STREAK, PK_GOB, PK_STAR, PK_SHARD, PK_BUBBLE, PK_BRANCH };
enum { PF_GRAV = 1, PF_BOUNCE = 2, PF_STICK = 4, PF_DRAG = 8, PF_TWINKLE = 16, PF_STUCK = 32, PF_BOUNCED = 64, PF_CURL = 128 };
#define FX_NP 1024
#define FX_MORE 1.6f                                              /* the owner asked for them bigger: more in each burst */
#define FX_NMARK 24
#define FX_NSPEAR 6
typedef struct { float x, y, z, vx, vy, vz, t, life, size; uint8_t kind, ramp_lo, ramp_hi, alive; int ramp; uint16_t flags; float ph; } FxP;
typedef struct { int alive, el, floor; float x, y, z, tx, ty, r, t, life; uint32_t seed; } FxMark;   /* tx, ty: along the wall; floor: lies on the floor */
typedef struct { int alive; float x, y, z, ux, uy, t; } FxSpear;  /* a bone spear in the stone, a moment, then dust */
static struct {
    FxP p[FX_NP]; int pn;
    FxMark mark[FX_NMARK]; int mn;
    FxSpear spear[FX_NSPEAR]; int sn;
    uint32_t rs;
    int level, shop, depth, synced;
    double level_t;
    int s_alive[MAXSHOTS], s_kind[MAXSHOTS]; float s_x[MAXSHOTS], s_y[MAXSHOTS], s_vx[MAXSHOTS], s_vy[MAXSHOTS], s_z[MAXSHOTS], s_life[MAXSHOTS];
    uint64_t s_pierced[MAXSHOTS]; float s_acc[MAXSHOTS];
    int b_alive[MAXBEAMS]; float b_t[MAXBEAMS]; int bm_alive[MAXBOOMS]; float bm_t[MAXBOOMS];
    float drain_acc, venom_acc, fwall_acc;
    float shake, flash, recoil, recoil_el;                         /* the view's shake; a frame's flash; the hand's kick, by element */
    float shim_t, shim_x, shim_y;                                  /* Hellfire's heat over where it fell */
    float bright[MAXMOBS];                                         /* struck by lightning: picked out a frame or two */
} SPX;
static int fx_mode(void) {                                         /* HVS_SPELLFX=n (0-2) stands in for HELP's choice: the harness's sheets */
    static int env = -2;
    if (env == -2) { const char *e = getenv("HVS_SPELLFX"); env = e && *e ? clampi(atoi(e), 0, 2) : -1; }
    if (env >= 0) return env;
    pl_read(); return PL.fx % 3;
}
static float fxr(void) { return rng_f(&SPX.rs); }
static float fxs(void) { return fxr() * 2.0f - 1.0f; }

static void fx_clear(void) {
    memset(SPX.p, 0, sizeof SPX.p); memset(SPX.mark, 0, sizeof SPX.mark); memset(SPX.spear, 0, sizeof SPX.spear);
    SPX.shake = SPX.flash = SPX.recoil = SPX.shim_t = 0.0f;
    memset(SPX.bright, 0, sizeof SPX.bright);
}
static FxP *fx_p(int kind, float x, float y, float z, float vx, float vy, float vz, float life, int ramp, int lo, int hi, int flags) {
    FxP *p = &SPX.p[SPX.pn]; SPX.pn = (SPX.pn + 1) % FX_NP;            /* round and round: the oldest gives way */
    *p = (FxP){ x, y, z, vx, vy, vz, 0.0f, life, 1.0f, (uint8_t)kind, (uint8_t)lo, (uint8_t)hi, 1, ramp, (uint16_t)flags, fxr() * TAU_F };
    return p;
}
static void fx_shake(float k, float x, float y) {                  /* the nearer, the more */
    float d = hypotf(x - G.px, y - G.py), a = k * clampf(1.2f - d / 6.0f, 0.0f, 1.0f);
    SPX.shake = fmaxf(SPX.shake, a);
}
static void fx_kick(int el, float k) { SPX.recoil = fmaxf(SPX.recoil, k); SPX.recoil_el = (float)el; }

/* where a bolt met the stone: marched on from where it last was, the face it struck (its normal along x or y) */
static int fx_wall(float x, float y, float vx, float vy, float *hx, float *hy, int *alongx) {
    float sp = hypotf(vx, vy) + 1e-4f, ux = vx / sp, uy = vy / sp;
    int cx = (int)x, cy = (int)y;
    for (int k = 0; k < 40; k++) {
        float nx = x + ux * 0.03f, ny = y + uy * 0.03f;
        if (blocks_light((int)nx, (int)ny) || cell((int)nx, (int)ny)->kind == K_PILLAR) {
            *alongx = (int)nx != cx;                               /* the face is crossed going along x */
            if (*alongx) { *hx = ux > 0 ? (float)(int)nx - 0.005f : (float)cx + 0.005f; *hy = ny; }
            else { *hy = uy > 0 ? (float)(int)ny - 0.005f : (float)cy + 0.005f; *hx = nx; }
            return 1;
        }
        x = nx; y = ny; cx = (int)x; cy = (int)y;
    }
    return 0;
}
static void fx_mark(int el, float x, float y, float z, int alongx, int floor, float r, float life) {
    FxMark *m = &SPX.mark[SPX.mn]; SPX.mn = (SPX.mn + 1) % FX_NMARK;
    *m = (FxMark){ 1, el, floor, x, y, z, alongx ? 0.0f : 1.0f, alongx ? 1.0f : 0.0f, r, 0.0f, life, rng_next(&SPX.rs) };
}

/* ---- each element's flight ---- */
static void fx_fly(int i, const Shot *s, float dt) {
    float z = 0.42f + (s->kind == AT_FLASK ? s->z : 0.0f), sp = hypotf(s->vx, s->vy) + 1e-4f, bx = -s->vx / sp, by = -s->vy / sp;
    float rate;
    switch (s->kind) {
    case AT_FIRE: case AT_HELL: rate = s->kind == AT_HELL ? 90.0f : 45.0f; break;
    case AT_FROST: case SHOT_LANCE: rate = s->kind == SHOT_LANCE ? 70.0f : 34.0f; break;
    case SHOT_ORB: rate = 50.0f; break;
    case AT_FLASK: rate = 14.0f; break;
    case AT_WISPS: rate = 40.0f; break;
    case AT_SPEAR: case SHOT_BALLISTA: rate = 50.0f; break;
    case SHOT_SPLINTER: rate = 20.0f; break;
    default: return;
    }
    SPX.s_acc[i] += rate * 1.4f * dt;
    while (SPX.s_acc[i] >= 1.0f) {
        SPX.s_acc[i] -= 1.0f;
        float j = fxr();                                           /* spread back along the step it took */
        float px = s->x + bx * sp * dt * j, py = s->y + by * sp * dt * j;
        switch (s->kind) {
        case AT_FIRE: case AT_HELL: {                              /* embers falling off behind; now and then a spark spun away */
            float big = s->kind == AT_HELL ? 1.6f : 1.0f;
            if (fxr() < 0.15f) fx_p(PK_STREAK, px, py, z, fxs() * 2.5f, fxs() * 2.5f, fxr() * 1.5f, 0.18f, R_FLAME, 15, 10, 0);
            else { FxP *p = fx_p(PK_DOT, px + fxs() * 0.05f * big, py + fxs() * 0.05f * big, z + fxs() * 0.04f * big, bx * 0.4f + fxs() * 0.3f, by * 0.4f + fxs() * 0.3f, 0.3f + fxr() * 0.4f,
                              0.35f + fxr() * 0.35f, R_FLAME, 15, 4, PF_GRAV | PF_DRAG); p->size = big; }
            break; }
        case AT_FROST: case SHOT_LANCE:                            /* frost hanging where it passed, glittering */
            fx_p(PK_DOT, px + fxs() * 0.06f, py + fxs() * 0.06f, z + fxs() * 0.06f, fxs() * 0.05f, fxs() * 0.05f, -0.05f - fxr() * 0.08f,
                 0.6f + fxr() * 0.5f, R_GLOW, 15, 6, PF_TWINKLE);
            break;
        case SHOT_ORB:                                             /* threads crackling off it */
            fx_p(PK_STREAK, s->x, s->y, z, fxs() * 4.0f, fxs() * 4.0f, fxs() * 2.5f, 0.07f + fxr() * 0.05f, R_GOLD, 12, 8, 0);
            break;
        case AT_FLASK:                                             /* drips off the glass */
            fx_p(PK_GOB, s->x, s->y, z - 0.04f, s->vx * 0.2f, s->vy * 0.2f, 0.0f, 1.2f, R_MOSS, 14, 8, PF_GRAV | PF_STICK);
            break;
        case AT_WISPS: {                                           /* a ghost-trail, curling as it fades */
            FxP *p = fx_p(PK_DOT, px, py, z + fxs() * 0.02f, 0.0f, 0.0f, 0.08f, 0.5f, R_PURPLE, 15, 6, PF_CURL);
            p->ph = (float)G.t * 9.0f;
            break; }
        default:                                                   /* bone: a tight pale wake, a little dust */
            fx_p(PK_DOT, px + fxs() * 0.02f, py + fxs() * 0.02f, z + fxs() * 0.02f, fxs() * 0.05f, fxs() * 0.05f, 0.0f, 0.22f, R_BONE, 13, 6, 0);
            if (fxr() < 0.2f) fx_p(PK_DOT, px, py, z, fxs() * 0.2f, fxs() * 0.2f, 0.1f, 0.6f, R_STONE, 9, 4, PF_DRAG);
            break;
        }
    }
}

/* ---- each element's strike: at (x, y, z); wall: it met the stone, along x or y; hard: how hard (1 a bolt) ---- */
static void fx_strike(int el, float x, float y, float z, int wall, int alongx, float hard) {
    int n;
    float nx = 0.0f, ny = 0.0f;                                    /* off the wall, back the way it came */
    if (wall) { if (alongx) nx = x - G.px > 0.0f ? -1.0f : 1.0f; else ny = y - G.py > 0.0f ? -1.0f : 1.0f; }
    switch (el) {
    case EL_FIRE:                                                  /* a ring of embers thrown out, arcing down, guttering */
        n = (int)(18 * hard * FX_MORE);
        for (int k = 0; k < n; k++) {
            float a = fxr() * TAU_F, s = 1.2f + fxr() * 2.0f * hard;
            FxP *p = fx_p(PK_DOT, x, y, z, cosf(a) * s + nx * 1.5f, sinf(a) * s + ny * 1.5f, 0.6f + fxr() * 1.8f, 0.5f + fxr() * 0.5f, R_FLAME, 15, 3, PF_GRAV | PF_DRAG | PF_STICK);
            p->size = hard > 1.2f ? 1.5f : 1.0f;
        }
        for (int k = 0; k < (int)(8 * hard * FX_MORE); k++) { float a = fxr() * TAU_F; fx_p(PK_STREAK, x, y, z, cosf(a) * 5.0f + nx * 2.0f, sinf(a) * 5.0f + ny * 2.0f, fxs() * 3.0f, 0.15f, R_FLAME, 15, 11, 0); }
        fx_p(PK_STAR, x, y, z, 0, 0, 0, 0.06f, R_FLAME, 15, 12, 0)->size = 0.9f * hard;
        if (wall) fx_mark(EL_FIRE, x, y, z, alongx, 0, 0.16f * hard * 1.6f, 6.0f);
        else if (hard > 1.2f) fx_mark(EL_FIRE, x, y, 0.0f, 0, 1, 0.7f, 7.0f);   /* Hellfire scorches the floor where it falls */
        fx_shake(1.4f * 0.25f * hard, x, y);
        if (hard > 1.2f) { SPX.shim_t = 1.1f; SPX.shim_x = x; SPX.shim_y = y; SPX.flash = fmaxf(SPX.flash, 1.5f / 70.0f); }
        break;
    case EL_FROST:                                                 /* it shatters: hard splinters out, a bounce on the floor; a star a frame */
        n = (int)(14 * hard * FX_MORE);
        for (int k = 0; k < n; k++) {
            float a = fxr() * TAU_F, s = 1.5f + fxr() * 2.5f;
            fx_p(PK_SHARD, x, y, z, cosf(a) * s + nx * 2.0f, sinf(a) * s + ny * 2.0f, 0.4f + fxr() * 1.6f, 0.9f + fxr() * 0.4f, R_GLOW, 15, 9, PF_GRAV | PF_BOUNCE);
        }
        for (int k = 0; k < (int)(8 * FX_MORE); k++) fx_p(PK_DOT, x + fxs() * 0.1f, y + fxs() * 0.1f, z + fxs() * 0.1f, fxs() * 0.3f, fxs() * 0.3f, -0.1f, 0.8f, R_GLOW, 15, 6, PF_TWINKLE | PF_DRAG);
        fx_p(PK_STAR, x, y, z, 0, 0, 0, 1.0f / 35.0f, C_WHITE, 0, 0, 0)->size = 1.1f * hard;
        if (wall) fx_mark(EL_FROST, x, y, z, alongx, 0, 0.2f * hard * 1.6f, 5.0f);
        fx_shake(1.4f * 0.1f * hard, x, y);
        break;
    case EL_LIGHT:                                                 /* a burst of jagged sparks */
        for (int k = 0; k < (int)(16 * hard * FX_MORE); k++) {
            float a = fxr() * TAU_F, s = 3.0f + fxr() * 4.0f;
            fx_p(PK_STREAK, x, y, z, cosf(a) * s, sinf(a) * s, fxs() * 3.5f, 0.12f + fxr() * 0.1f, R_GOLD, 12, 7, 0);
        }
        for (int k = 0; k < 3; k++) fx_p(PK_BRANCH, x, y, z, 0, 0, 0, 0.08f, R_GOLD, 12, 9, 0)->ph = fxr() * TAU_F;
        fx_p(PK_STAR, x, y, z, 0, 0, 0, 1.0f / 35.0f, C_WHITE, 0, 0, 0)->size = 0.8f * hard;
        if (wall) fx_mark(EL_LIGHT, x, y, z, alongx, 0, 0.12f * hard * 1.6f, 3.0f);
        fx_shake(1.4f * 0.12f * hard, x, y);
        break;
    case EL_POISON:                                                /* the glass in pieces; heavy gobs, falling slow, sticking */
        for (int k = 0; k < (int)(7 * FX_MORE); k++) { float a = fxr() * TAU_F, s = 1.0f + fxr() * 1.5f;
                                      fx_p(PK_SHARD, x, y, z, cosf(a) * s, sinf(a) * s, 0.5f + fxr() * 1.2f, 0.8f, R_GHOST, 14, 9, PF_GRAV | PF_BOUNCE); }
        for (int k = 0; k < (int)(18 * FX_MORE); k++) {
            float a = fxr() * TAU_F, s = 0.4f + fxr() * 1.2f;
            FxP *p = fx_p(PK_GOB, x, y, z, cosf(a) * s, sinf(a) * s, 0.8f + fxr() * 1.4f, 2.0f + fxr() * 1.0f, R_MOSS, 15, 6, PF_GRAV | PF_STICK);
            p->size = 1.0f + fxr();
        }
        fx_mark(EL_POISON, x, y, 0.0f, 0, 1, 0.8f, 6.0f);
        fx_shake(1.4f * 0.08f, x, y);
        break;
    case EL_SPIRIT:                                                /* a puff, drifting up like smoke */
        for (int k = 0; k < (int)(14 * hard * FX_MORE); k++) {
            float a = fxr() * TAU_F, s = 0.3f + fxr() * 0.8f;
            FxP *p = fx_p(PK_DOT, x, y, z, cosf(a) * s, sinf(a) * s, 0.4f + fxr() * 0.6f, 0.7f + fxr() * 0.5f, R_PURPLE, 15, 5, PF_DRAG | PF_CURL);
            p->size = 1.0f + fxr() * 0.8f;
        }
        fx_p(PK_STAR, x, y, z, 0, 0, 0, 0.05f, R_PURPLE, 15, 12, 0)->size = 0.6f;
        break;
    default:                                                       /* bone: chips and stone dust; a short sharp shake */
        for (int k = 0; k < (int)(12 * hard * FX_MORE); k++) {
            float a = fxr() * TAU_F, s = 1.5f + fxr() * 2.5f;
            fx_p(PK_SHARD, x, y, z, cosf(a) * s + nx * 2.0f, sinf(a) * s + ny * 2.0f, 0.3f + fxr() * 1.5f, 0.7f, R_BONE, 14, 7, PF_GRAV | PF_BOUNCE);
        }
        for (int k = 0; k < (int)(10 * hard * FX_MORE); k++)
            fx_p(PK_DOT, x + fxs() * 0.08f, y + fxs() * 0.08f, z + fxs() * 0.1f, fxs() * 0.5f + nx * 0.4f, fxs() * 0.5f + ny * 0.4f, 0.1f + fxr() * 0.3f, 0.8f + fxr() * 0.5f, R_STONE, 10, 3, PF_DRAG);
        if (wall) fx_mark(EL_PHYS, x, y, z, alongx, 0, 0.14f * hard * 1.6f, 6.0f);
        fx_shake(1.4f * 0.35f * hard, x, y);
        break;
    }
}
static int fx_elem(int kind) {                                     /* a shot's element as it is drawn */
    switch (kind) {
    case AT_FIRE: case AT_HELL: return EL_FIRE;
    case AT_FROST: case SHOT_LANCE: return EL_FROST;
    case SHOT_ORB: return EL_LIGHT;
    case AT_FLASK: return EL_POISON;
    case AT_WISPS: return EL_SPIRIT;
    case AT_SPEAR: case SHOT_BALLISTA: case SHOT_SPLINTER: return EL_PHYS;
    default: return -1;
    }
}
static float fx_hard(int kind) { return kind == AT_HELL ? 2.0f : kind == SHOT_LANCE || kind == SHOT_BALLISTA ? 1.6f : kind == SHOT_SPLINTER ? 0.5f : kind == SHOT_ORB ? 1.3f : 1.0f; }

static void fx_cast(int i, const Shot *s) {                        /* it leaves the hand: the hand kicks, and a little of it at the fingers */
    if (s->tier < 0 || hypotf(s->x - G.px, s->y - G.py) > 1.0f) return;   /* only the caster's own, as it leaves */
    int el = fx_elem(s->kind);
    if (el < 0) return;
    static const float KICK[NELEM] = { 0.55f, 0.35f, 0.4f, 0.2f, 0.25f, 1.0f };
    fx_kick(el, KICK[el] * (s->kind == AT_HELL || s->kind == SHOT_BALLISTA ? 1.6f : 1.0f));
    if (el == EL_PHYS) fx_shake(s->kind == SHOT_BALLISTA ? 0.5f : 0.2f, G.px, G.py);
    if (s->kind == AT_HELL) fx_shake(0.25f, G.px, G.py);
    (void)i;
}
static void fx_end(int i) {                                        /* a shot gone: where it went, and what it met */
    int kind = SPX.s_kind[i], el = fx_elem(kind);
    if (el < 0 || kind == AT_FLASK) return;                        /* the flask's burst is its splash, below */
    float x = SPX.s_x[i], y = SPX.s_y[i], vx = SPX.s_vx[i], vy = SPX.s_vy[i], z = 0.42f, hx, hy;
    int alongx = 0;
    for (int k = 0; k < MAXMOBS; k++) {                            /* against something: the strike where it stands */
        const Mob *m = &G.mobs[k];
        if (!m->alive || m->ally) continue;
        float r = KINDS[m->type].rad + 0.4f;
        if (hypotf(m->x - x, m->y - y) < r) { fx_strike(el, x, y, m->z + 0.42f, 0, 0, fx_hard(kind)); return; }
    }
    if (fx_wall(x, y, vx, vy, &hx, &hy, &alongx)) {                /* against the stone */
        if (kind == AT_WISPS) return;                              /* wisps only fade */
        if (el == EL_PHYS && kind != SHOT_SPLINTER) {             /* the spear stands in the stone a moment */
            float sp = hypotf(vx, vy) + 1e-4f;
            SPX.spear[SPX.sn] = (FxSpear){ 1, hx, hy, z, vx / sp, vy / sp, 0.0f }; SPX.sn = (SPX.sn + 1) % FX_NSPEAR;
        }
        if (hypotf(hx - x, hy - y) < 0.6f) { fx_strike(el, hx, hy, z, 1, alongx, fx_hard(kind)); return; }
    }
    if (el == EL_FIRE) fx_strike(el, x, y, z, 0, 0, fx_hard(kind) * 0.7f);   /* burnt out in the air */
    else if (el == EL_SPIRIT) fx_strike(el, x, y, z, 0, 0, 0.5f);
}
static void fx_pierce(const Shot *s, uint64_t was) {               /* through one more: a strike on it as it goes */
    uint64_t now = s->pierced & ~was;
    int el = fx_elem(s->kind);
    if (el < 0) return;
    for (int k = 0; k < MAXMOBS && now; k++)
        if (now >> k & 1) {
            const Mob *m = &G.mobs[k];
            fx_strike(el, m->x, m->y, m->z + 0.42f, 0, 0, fx_hard(s->kind) * 0.7f);
            if (el == EL_LIGHT) SPX.bright[k] = 2.0f / 70.0f;
        }
}

static void fx_sync(void) {                                        /* take things as they are now, as though seen before */
    for (int i = 0; i < MAXSHOTS; i++) {
        const Shot *s = &G.shots[i];
        SPX.s_alive[i] = s->alive; SPX.s_kind[i] = s->kind; SPX.s_x[i] = s->x; SPX.s_y[i] = s->y; SPX.s_vx[i] = s->vx; SPX.s_vy[i] = s->vy;
        SPX.s_z[i] = s->z; SPX.s_life[i] = s->life; SPX.s_pierced[i] = s->pierced; SPX.s_acc[i] = 0.0f;
    }
    for (int i = 0; i < MAXBEAMS; i++) { SPX.b_alive[i] = G.beams[i].alive; SPX.b_t[i] = G.beams[i].t; }
    for (int i = 0; i < MAXBOOMS; i++) { SPX.bm_alive[i] = G.booms[i].alive; SPX.bm_t[i] = G.booms[i].t; }
    SPX.level = G.level; SPX.shop = G.shop; SPX.depth = PK.depth; SPX.level_t = G.level_t; SPX.synced = 1;
}

static void fx_step(float dt) {                                    /* the particles, marks and spears, a step on */
    for (int i = 0; i < FX_NP; i++) {
        FxP *p = &SPX.p[i];
        if (!p->alive) continue;
        if ((p->t += dt) >= p->life) { p->alive = 0; continue; }
        if (p->flags & PF_STUCK) continue;
        if (p->flags & PF_GRAV) p->vz -= (p->kind == PK_GOB ? 2.6f : 5.0f) * dt;
        if (p->flags & PF_DRAG) { float k = expf(-3.0f * dt); p->vx *= k; p->vy *= k; if (!(p->flags & PF_GRAV)) p->vz *= k; }
        float ox = p->x, oy = p->y;
        p->x += p->vx * dt; p->y += p->vy * dt; p->z += p->vz * dt;
        if (blocks_light((int)p->x, (int)p->y)) { p->x = ox; p->y = oy; p->vx *= -0.3f; p->vy *= -0.3f; }   /* the stone stops it */
        if (p->z <= 0.01f && (p->flags & PF_GRAV)) {               /* the floor */
            p->z = 0.01f;
            if ((p->flags & PF_BOUNCE) && !(p->flags & PF_BOUNCED)) { p->vz = -p->vz * 0.35f; p->vx *= 0.5f; p->vy *= 0.5f; p->flags |= PF_BOUNCED; p->life = fminf(p->life, p->t + 0.35f); }
            else if (p->flags & PF_STICK) { p->flags |= PF_STUCK; p->life = fminf(p->life, p->t + (p->kind == PK_GOB ? 1.6f : 0.35f)); }
            else p->alive = 0;
        }
        if (p->z > 1.0f) { p->z = 1.0f; p->vz = 0.0f; }           /* the ceiling */
    }
    for (int i = 0; i < FX_NMARK; i++) if (SPX.mark[i].alive && (SPX.mark[i].t += dt) >= SPX.mark[i].life) SPX.mark[i].alive = 0;
    for (int i = 0; i < FX_NSPEAR; i++) {
        FxSpear *s = &SPX.spear[i];
        if (!s->alive) continue;
        if ((s->t += dt) >= 1.0f) {                                /* it crumbles */
            s->alive = 0;
            for (int k = 0; k < 10; k++) { float u = fxr() * 0.35f;
                fx_p(PK_DOT, s->x - s->ux * u, s->y - s->uy * u, s->z + fxs() * 0.02f, fxs() * 0.2f, fxs() * 0.2f, 0.0f, 0.9f, R_BONE, 11, 4, PF_GRAV | PF_DRAG); }
        }
    }
    SPX.shake = fmaxf(0.0f, SPX.shake - dt * 2.2f);
    SPX.flash = fmaxf(0.0f, SPX.flash - dt);
    SPX.recoil = fmaxf(0.0f, SPX.recoil - dt / 0.14f);
    SPX.shim_t = fmaxf(0.0f, SPX.shim_t - dt);
    for (int i = 0; i < MAXMOBS; i++) SPX.bright[i] = fmaxf(0.0f, SPX.bright[i] - dt);
}

/* Each step, after the shots have moved (crawl_update): look, and throw off what is to be seen */
static void fx_watch(float dt) {
    if (fx_mode() == FXM_PLAIN) { if (SPX.synced) { fx_clear(); SPX.synced = 0; } return; }
    if (!SPX.synced || G.level != SPX.level || G.shop != SPX.shop || PK.depth != SPX.depth || G.level_t < SPX.level_t) {   /* a new level or room */
        if (!SPX.rs) SPX.rs = 0x5EC7F00Du;
        fx_clear(); fx_sync(); return;
    }
    for (int i = 0; i < MAXSHOTS; i++) {
        const Shot *s = &G.shots[i];
        int fresh = s->alive && (!SPX.s_alive[i] || s->kind != SPX.s_kind[i] || s->life > SPX.s_life[i] + 1e-3f);
        if (SPX.s_alive[i] && (!s->alive || fresh)) fx_end(i);
        if (fresh) { fx_cast(i, s); SPX.s_acc[i] = 0.0f; SPX.s_pierced[i] = s->kind == AT_FIRE ? 0 : s->pierced; }
        else if (s->alive && s->kind != AT_FIRE && s->pierced != SPX.s_pierced[i]) fx_pierce(s, SPX.s_pierced[i]);   /* AT_FIRE keeps Firestarter's count there */
        if (s->alive) fx_fly(i, s, dt);
        SPX.s_alive[i] = s->alive; SPX.s_kind[i] = s->kind; SPX.s_x[i] = s->x; SPX.s_y[i] = s->y; SPX.s_vx[i] = s->vx; SPX.s_vy[i] = s->vy;
        SPX.s_z[i] = s->z; SPX.s_life[i] = s->life; SPX.s_pierced[i] = s->pierced;
    }
    for (int i = 0; i < MAXBEAMS; i++) {
        const Beam *b = &G.beams[i];
        if (b->alive && (!SPX.b_alive[i] || b->t < SPX.b_t[i])) {    /* a beam begun */
            if (b->kind == AT_CHAIN) {
                fx_strike(EL_LIGHT, b->x1, b->y1, b->z1, 0, 0, 1.0f);
                if (hypotf(b->x0 - G.px, b->y0 - G.py) < 0.8f) { SPX.flash = fmaxf(SPX.flash, 1.5f / 70.0f); fx_kick(EL_LIGHT, 0.4f); }   /* from the hand: a frame's flash */
                for (int k = 0; k < MAXMOBS; k++)
                    if (G.mobs[k].alive && hypotf(G.mobs[k].x - b->x1, G.mobs[k].y - b->y1) < 0.4f) SPX.bright[k] = 2.0f / 70.0f;
                for (int k = 0; k < 4; k++) {                      /* side branches off the bolt, snapping off */
                    float u = 0.2f + 0.6f * fxr();
                    fx_p(PK_BRANCH, lerpf(b->x0, b->x1, u), lerpf(b->y0, b->y1, u), lerpf(b->z0, b->z1, u), 0, 0, 0, 0.06f + 0.04f * fxr(), R_GOLD, 12, 8, 0)->ph = fxr() * TAU_F;
                }
            } else if (hypotf(b->x0 - G.px, b->y0 - G.py) < 0.8f) fx_kick(EL_SPIRIT, 0.25f);
        }
        if (b->alive && b->kind != AT_CHAIN) {                     /* the drain: motes drawn out of it, home along the thread */
            SPX.drain_acc += 40.0f * dt;
            while (SPX.drain_acc >= 1.0f) {
                SPX.drain_acc -= 1.0f;
                float ddx = b->x0 - b->x1, ddy = b->y0 - b->y1, ddz = b->z0 - b->z1, L = hypotf(ddx, ddy) + 1e-3f, sp = 3.5f + fxr() * 1.5f, life = L / sp;
                fx_p(PK_DOT, b->x1 + fxs() * 0.12f, b->y1 + fxs() * 0.12f, b->z1 + fxs() * 0.15f, ddx / L * sp, ddy / L * sp, ddz / L * sp, fminf(life, 1.2f), R_PURPLE, 15, 9, PF_CURL);
            }
        }
        SPX.b_alive[i] = b->alive; SPX.b_t[i] = b->t;
    }
    for (int i = 0; i < MAXBOOMS; i++) {
        const Boom *b = &G.booms[i];
        if (b->alive && b->big == 2 && (!SPX.bm_alive[i] || b->t < SPX.bm_t[i])) fx_strike(EL_POISON, b->x, b->y, 0.3f, 0, 0, 1.0f);   /* the flask's burst */
        SPX.bm_alive[i] = b->alive; SPX.bm_t[i] = b->t;
    }
    SPX.venom_acc += dt;                                            /* the pools: bubbles rising off them, popping */
    while (SPX.venom_acc >= 0.1f) {
        SPX.venom_acc -= 0.1f;
        for (int i = 0; i < MAXVENOM; i++) {
            const Venom *v = &G.venoms[i];
            if (!v->alive || v->rime || fxr() > 0.35f) continue;
            float a = fxr() * TAU_F, r = sqrtf(fxr()) * v->r * 0.8f;
            fx_p(PK_BUBBLE, v->x + cosf(a) * r, v->y + sinf(a) * r, 0.01f, 0, 0, 0.12f + fxr() * 0.08f, 0.5f + fxr() * 0.6f, R_MOSS, 14, 9, 0);
        }
    }
    if (G.fwall_t > 0.0f) {                                        /* Firewall's spirits: embers off each */
        SPX.fwall_acc += 30.0f * dt;
        while (SPX.fwall_acc >= 1.0f) {
            SPX.fwall_acc -= 1.0f;
            int k = (int)(fxr() * 3.0f) % 3;
            float an = (float)G.t * 2.2f + (float)k * TAU_F / 3.0f;
            fx_p(PK_DOT, G.px + cosf(an) * 1.2f, G.py + sinf(an) * 1.2f, 0.3f + fxs() * 0.05f, fxs() * 0.3f, fxs() * 0.3f, 0.4f + fxr() * 0.4f, 0.4f + fxr() * 0.3f, R_FLAME, 15, 4, PF_GRAV | PF_DRAG);
        }
    }
    fx_step(dt);
    SPX.level_t = G.level_t;
    if (fx_mode() == FXM_GENTLE) { SPX.shake = SPX.flash = SPX.shim_t = 0.0f; memset(SPX.bright, 0, sizeof SPX.bright); }   /* the view kept still */
}
