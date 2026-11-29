/* A part of scene_crawl.c (docs/PLAN-tidy.md): it is #included there in its place and never compiled on its own.
 * Things to dodge (the owner, 29 November 2026; docs/PLAN-side.md, 2m): six pieces for the World Editor's passages that ask the caster
 * to move. The spout's fireball (the dead's own shot, SS_FIREBALL), the fireball that leaps from a pit, the fire wheel, spikes that jut
 * from a floor, a roof or a wall, the flamethrower, and the bellows whose unseen gust pushes the caster and nothing else. Each answers the
 * triggers as side_text.c says. The dream knows none of them: the owner plays them first. */

static float DGT[SD_THINGS];                                       /* each one's clock in its phase */
static uint8_t DGP[SD_THINGS];                                     /* its phase: 0 resting, 1 warning, 2 going (out, in flight, lit,
                                                                      blowing), 3 coming back (a jut going in, a flame dying) */
static float DGE[SD_THINGS];                                       /* a jut's spikes out, 0 to 1; a flame's length, pixels; a bellows'
                                                                      squeeze, 0 to 1 */
static float DGA[SD_THINGS];                                       /* a wheel's turn, radians; an aimed spout's mouth, radians */
static float DGY[SD_THINGS], DGV[SD_THINGS];                       /* a leaping fireball: how far above its tile, and its rise */
static float DGR[SD_THINGS];                                       /* a flame's or a gust's reach as far as stone, pixels */
static int8_t DGW[SD_THINGS];                                      /* a wheel's way now: 1 with the clock, -1 against */
static float DGC[SD_THINGS];                                       /* a spout's or a leap's clock: the time till its next */

#define DG_LEAP_G 700.0f                                           /* the pull down on a leaping fireball */
#define DG_BALL_R 3.0f                                             /* a leaping or a wheel's fireball: the dead's fireball's size */
#define DG_JUT_OUT 0.06f                                           /* spikes out, and going back in */
#define DG_JUT_IN 0.30f
#define DG_TIP 9.0f                                                /* a spike's reach from its tile's edge, as the fixed spikes' */
#define DG_FLAME_GROW 420.0f                                       /* a flame's length growing, and dying, pixels a second */
#define DG_FLAME_DIE 300.0f

static void dg_says(const char *what, int i) {
#ifdef CRAWL_DEBUG
    fprintf(stderr, "EVENT side_dodge %s %d t=%.2f\n", what, i, SD.t);
#else
    (void)what; (void)i;
#endif
}
static float dg_cx(const SdThing *t) { return (float)(t->x * SD_TILE) + 8.0f; }
static float dg_cy(const SdThing *t) { return (float)(t->y * SD_TILE) + 8.0f; }
static void dg_way(int a8, float *ux, float *uy) { float r = (float)a8 * (float)M_PI * 0.25f; *ux = cosf(r); *uy = -sinf(r); }   /* (y down) */
static float dg_harm(int tu) { return SDT[tu] * (float)G.max_hp; }

/* a fireball of its own (a leap's, a wheel's): its pixels against the caster's, as the dead's shots are */
static int dg_ball_hits(float bx, float by, float r) {
    if (SD.dying || SD.inv_t > 0.0f) return 0;
    float h = sd_box_h();
    if (bx + r < SD.x - SD_HW - 8.0f || bx - r > SD.x + SD_HW + 8.0f || by + r < SD.y - h - 8.0f || by - r > SD.y + 2.0f) return 0;
    int ri = (int)ceilf(r), cx = (int)floorf(bx), cy = (int)floorf(by);
    for (int y = -ri; y <= ri; y++) for (int x = -ri; x <= ri; x++)
        if ((float)(x * x + y * y) <= r * r && sd_fig_px(cx + x, cy + y)) return 1;
    return 0;
}
static void dg_burn(float x, int i, const char *what) {
    G.blame = (Blame){ BL_HAZARD, 0, 0 };
    dg_says(what, i);
    sd_hurt(dg_harm(TU_FIREBALL), EL_FIRE, x);
}
/* how far along a way from (x, y) before stone, by steps of two pixels, to at most far */
static float dg_reach(float x, float y, float ux, float uy, float far) {
    for (float d = 2.0f; d <= far; d += 2.0f) if (sd_solid_pt(x + ux * d, y + uy * d)) return d - 2.0f;
    return far;
}
static int dg_sees(float x, float y, float tx, float ty, float far) {   /* nothing between, within far */
    float dx = tx - x, dy = ty - y, d = hypotf(dx, dy);
    if (d > far || d < 1.0f) return d < 1.0f;
    return dg_reach(x, y, dx / d, dy / d, d) >= d - 2.0f;
}
/* a jut's tiles, in pixels, and the box a step wakes it from (two tiles before its points) */
static void dg_jut_box(const SdThing *t, float *x0, float *y0, float *x1, float *y1) {
    *x0 = (float)(t->x * SD_TILE); *y0 = (float)(t->y * SD_TILE); *x1 = *x0 + (float)(t->w * SD_TILE); *y1 = *y0 + (float)(t->h * SD_TILE);
}

/* ---- laid as the passage opens, and again after a life lost ---- */
static void sd_dodge_build(void) {
    const SdLevel *L = SD.L;
    memset(DGT, 0, sizeof DGT); memset(DGP, 0, sizeof DGP); memset(DGE, 0, sizeof DGE); memset(DGA, 0, sizeof DGA);
    memset(DGY, 0, sizeof DGY); memset(DGV, 0, sizeof DGV); memset(DGR, 0, sizeof DGR); memset(DGW, 0, sizeof DGW); memset(DGC, 0, sizeof DGC);
    for (int i = 0; i < L->nth; i++) {
        const SdThing *t = &L->th[i];
        switch (t->kind) {
        case SDT_SPOUT: case SDT_LEAP:                             /* the time till its first: where AT says it is in its clock */
            DGC[i] = t->f[0] > 0.0f ? t->f[0] - fmodf(fmaxf(t->f[1], 0.0f), t->f[0]) : 0.0f;
            if (t->kind == SDT_SPOUT) DGA[i] = (float)t->a * (float)M_PI * 0.25f;
            break;
        case SDT_WHEEL: DGA[i] = t->f[1] * (float)M_PI / 180.0f; DGW[i] = (t->flags & SDF_CCW) ? 1 : -1; break;   /* (y down: -1 turns with the clock) */
        case SDT_JUT:
            if (t->f[1] > 0.0f) {                                   /* on a clock: in for f1, a rattle, out for f0 */
                float per = t->f[1] + t->f[3] + t->f[0], c = fmodf(fmaxf(t->f[2], 0.0f), per);
                if (c < t->f[1]) { DGP[i] = 0; DGT[i] = c; }
                else if (c < t->f[1] + t->f[3]) { DGP[i] = 1; DGT[i] = c - t->f[1]; DGE[i] = 0.15f; }
                else { DGP[i] = 2; DGT[i] = c - t->f[1] - t->f[3]; DGE[i] = 1.0f; }
            }
            break;
        case SDT_FLAME:
            if (t->f[0] > 0.0f) {                                   /* out for f1, sputtering, lit for f0 */
                float per = t->f[1] + t->f[3] + t->f[0], c = fmodf(fmaxf(t->f[2], 0.0f), per);
                if (c < t->f[1]) { DGP[i] = 0; DGT[i] = c; }
                else if (c < t->f[1] + t->f[3]) { DGP[i] = 1; DGT[i] = c - t->f[1]; }
                else { DGP[i] = 2; DGT[i] = c - t->f[1] - t->f[3]; DGE[i] = 9999.0f; }
            }
            break;
        case SDT_BELLOWS:
            if (t->f[1] > 0.0f) {                                   /* blowing for f1, still for f2 */
                float per = t->f[1] + t->f[2], c = fmodf(fmaxf(t->f[3], 0.0f), per);
                DGP[i] = c < t->f[1] ? 2 : 0; DGT[i] = c < t->f[1] ? c : c - t->f[1];
            }
            break;
        default: break;
        }
    }
}

/* ---- what triggers do to them: with a clock, ON runs it and OFF stops it; without, ON or FLIP sets it off (or lights it) ---- */
static void dg_go(int i) {                                         /* a spout, a leap or a jut set off: its warning first */
    const SdThing *t = &SD.L->th[i];
    if (DGP[i] != 0) return;
    DGP[i] = 1; DGT[i] = 0.0f;
    if (t->kind == SDT_JUT) { DGE[i] = 0.15f; sd_sfx_th(SFX_RATTLE, 0.6f, i); }
    else sd_sfx_th(t->kind == SDT_LEAP ? SFX_HISS : SFX_IGNITE, 0.35f, i);
    dg_says("warns", i);
}
static int sd_dodge_act(int target, int verb, int back) {
    const SdThing *t = &SD.L->th[target];
    int on = verb == TRV_ON ? !back : verb == TRV_OFF ? back : -1;  /* -1: FLIP */
    int clocked = 0;
    switch (t->kind) {
    case SDT_SPOUT: case SDT_LEAP: clocked = t->f[0] > 0.0f; break;
    case SDT_JUT: clocked = t->f[1] > 0.0f || (t->flags & SDF_STEP); break;
    case SDT_FLAME: case SDT_BELLOWS: clocked = 1; break;          /* lit or blowing while on, on a clock or not */
    case SDT_WHEEL:
        if (on < 0) { DGW[target] = (int8_t)-DGW[target]; sd_sfx_th(SFX_CREAK, 0.6f, target); dg_says("turned about", target); return 1; }
        clocked = 1; break;
    default: return 0;
    }
    if (!clocked) { if (on != 0) dg_go(target); return 1; }         /* set off once */
    int was = SD.st[target], now = on < 0 ? !was : on;
    SD.st[target] = (uint8_t)now;
    if (was != now) {
        sd_sfx_th(t->kind == SDT_FLAME ? SFX_HISS : t->kind == SDT_BELLOWS ? SFX_WIND : SFX_KNOCK, 0.5f, target);
        dg_says(now ? "on" : "off", target);
    }
    return 1;
}

/* ---- each step ---- */
static void dg_spout(int i, const SdThing *t, float dt) {
    float cx = dg_cx(t), cy = dg_cy(t), tx = SD.x, ty = SD.y - sd_box_h() * 0.5f;
    int aim = t->b > 0, sees = aim && !SD.dying && dg_sees(cx, cy, tx, ty, (float)(t->b * SD_TILE));
    if (aim && sees) {                                             /* its mouth turns toward the caster, quick but not at once */
        float want = atan2f(-(ty - cy), tx - cx), d = remainderf(want - DGA[i], 2.0f * (float)M_PI);
        DGA[i] += clampf(d, -6.0f * dt, 6.0f * dt);
    }
    if (t->f[0] > 0.0f && SD.st[i] && (DGC[i] -= dt) <= 0.0f) { DGC[i] += t->f[0]; if (DGP[i] == 0 && (!aim || sees)) dg_go(i); }
    switch (DGP[i]) {
    case 1:
        if ((DGT[i] += dt) >= t->f[3]) {
            DGP[i] = 0;
            if (aim && !sees) break;                               /* gone from its sight in the glow: it holds its fire */
            float ux = cosf(DGA[i]), uy = -sinf(DGA[i]), v = t->f[2] * SD_TILE;
            SdShot *s = sd_shot_new(SS_FIREBALL, cx + ux * 9.0f, cy + uy * 9.0f, ux * v, uy * v, dg_harm(TU_FIREBALL), 12.0f, 0.0f, 1, -1, 0);
            if (s) { s->el = EL_FIRE; s->from = -2; }                /* (from -2: a trap's, blamed on the passage) */
            sd_sfx_th(SFX_WHOOSH, 0.5f, i);
            dg_says("spits", i);
        }
        break;
    }
}
static void dg_leap(int i, const SdThing *t, float dt) {
    if (t->f[0] > 0.0f && SD.st[i] && (DGC[i] -= dt) <= 0.0f) { DGC[i] += t->f[0]; if (DGP[i] == 0) dg_go(i); }
    switch (DGP[i]) {
    case 1:
        if ((DGT[i] += dt) >= t->f[3]) {
            DGP[i] = 2; DGY[i] = 0.0f; DGV[i] = sqrtf(2.0f * DG_LEAP_G * (float)(t->a * SD_TILE));
            sd_sfx_th(SFX_WHOOSH, 0.45f, i); dg_says("leaps", i);
        }
        break;
    case 2:
        DGV[i] -= DG_LEAP_G * dt; DGY[i] += DGV[i] * dt;
        if (DGY[i] <= 0.0f && DGV[i] < 0.0f) { DGP[i] = 0; DGY[i] = 0.0f; sd_sfx_th(SFX_SPLASH, 0.3f, i); break; }
        if (dg_ball_hits(dg_cx(t), dg_cy(t) - DGY[i], DG_BALL_R)) dg_burn(dg_cx(t), i, "leap strikes");
        break;
    }
}
static void dg_wheel_ball(const SdThing *t, int i, int k, float *x, float *y) {   /* its k-th fireball, from the hub out */
    float r = 8.0f * (float)(k + 1);
    *x = dg_cx(t) + cosf(DGA[i]) * r; *y = dg_cy(t) - sinf(DGA[i]) * r;
}
static void dg_wheel(int i, const SdThing *t, float dt) {
    if (SD.st[i]) DGA[i] += (float)DGW[i] * 2.0f * (float)M_PI / t->f[0] * dt;
    for (int k = 0; k < t->a * 2; k++) {
        float x, y;
        dg_wheel_ball(t, i, k, &x, &y);
        if (dg_ball_hits(x, y, DG_BALL_R)) { dg_burn(x, i, "wheel strikes"); return; }
    }
}
static void dg_jut_strike(int i, const SdThing *t) {               /* the caster's box past the points' tips, as the fixed spikes' */
    if (SD.dying || DGE[i] < 0.3f) return;
    float x0, y0, x1, y1, h = sd_box_h(), top = SD.y - h, bl = SD.x - SD_HW, br = SD.x + SD_HW, e = DG_TIP * fminf(DGE[i], 1.0f);
    dg_jut_box(t, &x0, &y0, &x1, &y1);
    int inx = br > x0 + 1.0f && bl < x1 - 1.0f, iny = SD.y > y0 + 0.5f && top < y1 - 0.5f, hit = 0;
    float kx = 0.0f, ky = 0.0f;
    switch (t->a) {
    case 0: hit = inx && iny && SD.y > y1 - e + 1.0f; ky = -200.0f; break;   /* up, from the floor */
    case 1: hit = inx && iny && top < y0 + e; ky = 60.0f; break;   /* down, from a roof */
    case 2: hit = iny && br > x1 - e && bl < x1; kx = -SDT[TU_KNOCK_X]; break;   /* left, from a wall on their right */
    default: hit = iny && bl < x0 + e && br > x0; kx = SDT[TU_KNOCK_X]; break;   /* right, from a wall on their left */
    }
    if (!hit || SD.inv_t > 0.0f) return;
    G.blame = (Blame){ BL_HAZARD, 0, 0 };
    dg_says("jut strikes", i);
    sd_hurt(SDT[TU_SPIKES] * (float)G.max_hp, EL_PHYS, kx != 0.0f ? SD.x - kx : SD.x - (float)SD.face);
    if (!SD.dying) { if (ky != 0.0f) { SD.vy = ky; SD.ground = 0; } if (kx != 0.0f) SD.vx = kx; }
}
static int dg_jut_near(const SdThing *t) {                         /* the caster within two tiles before the points, or among them */
    if (SD.dying) return 0;
    float x0, y0, x1, y1, h = sd_box_h();
    dg_jut_box(t, &x0, &y0, &x1, &y1);
    switch (t->a) { case 0: y0 -= 2.0f * SD_TILE; break; case 1: y1 += 2.0f * SD_TILE; break; case 2: x0 -= 2.0f * SD_TILE; break; default: x1 += 2.0f * SD_TILE; break; }
    return SD.x + SD_HW > x0 && SD.x - SD_HW < x1 && SD.y > y0 && SD.y - h < y1;
}
static void dg_jut(int i, const SdThing *t, float dt) {
    int clock = t->f[1] > 0.0f;
    DGT[i] += dt;
    switch (DGP[i]) {
    case 0:
        DGE[i] = fmaxf(0.0f, DGE[i] - dt / DG_JUT_IN);
        if (!SD.st[i]) { DGT[i] = 0.0f; break; }
        if ((clock && DGT[i] >= t->f[1]) || ((t->flags & SDF_STEP) && dg_jut_near(t))) dg_go(i);
        break;
    case 1:                                                        /* the rattle: their tips just showing */
        if (DGT[i] >= t->f[3]) { DGP[i] = 2; DGT[i] = 0.0f; sd_sfx_th(SFX_SWORD, 0.55f, i); dg_says("juts", i); }
        break;
    case 2:
        DGE[i] = fminf(1.0f, DGE[i] + dt / DG_JUT_OUT);
        dg_jut_strike(i, t);
        if (DGT[i] >= t->f[0]) { DGP[i] = 0; DGT[i] = 0.0f; sd_sfx_th(SFX_CREAK, 0.3f, i); }
        break;
    }
}
static void dg_flame(int i, const SdThing *t, float dt) {
    static const int AX[4] = { 1, 0, -1, 0 }, AY[4] = { 0, -1, 0, 1 };
    float ux = (float)AX[t->a], uy = (float)AY[t->a], cx = dg_cx(t) + ux * 8.0f, cy = dg_cy(t) + uy * 8.0f;
    DGR[i] = dg_reach(cx, cy, ux, uy, (float)(t->b * SD_TILE));
    int clock = t->f[0] > 0.0f, lit = 0;
    DGT[i] += dt;
    switch (DGP[i]) {
    case 0:
        if (!SD.st[i]) { DGT[i] = 0.0f; break; }
        if (!clock || DGT[i] >= t->f[1]) { DGP[i] = 1; DGT[i] = 0.0f; sd_sfx_th(SFX_HISS, 0.45f, i); dg_says("sputters", i); }
        break;
    case 1:
        if (!SD.st[i]) { DGP[i] = 0; DGT[i] = 0.0f; break; }
        if (DGT[i] >= t->f[3]) { DGP[i] = 2; DGT[i] = 0.0f; sd_sfx_th(SFX_IGNITE, 0.7f, i); dg_says("lit", i); }
        break;
    case 2:
        lit = 1;
        if (!SD.st[i] || (clock && DGT[i] >= t->f[0])) { DGP[i] = 0; DGT[i] = 0.0f; sd_sfx_th(SFX_SNUFF, 0.4f, i); lit = 0; }
        else if (fmodf(DGT[i], 0.45f) < dt) sd_sfx_th(SFX_CRACKLE, 0.3f, i);
        break;
    }
    DGE[i] = lit ? fminf(DGR[i], DGE[i] + DG_FLAME_GROW * dt) : fmaxf(0.0f, DGE[i] - DG_FLAME_DIE * dt);
    if (DGE[i] > DGR[i]) DGE[i] = DGR[i];
    if (DGE[i] < 1.0f) return;
    float len = DGE[i];
    for (float d = 4.0f; d < len; d += 8.0f) sd_kit_burn(cx + ux * d, cy + uy * d);   /* a cobweb before it catches; silt gas bursts */
    for (float d = 4.0f; d < len; d += 8.0f) sd_fx_ignite(cx + ux * d, cy + uy * d);
    if (SD.dying || SD.inv_t > 0.0f) return;
    float half = 3.0f + 3.0f * fminf(1.0f, len / 48.0f);           /* its breadth: thin at the nozzle, wider out */
    float fx0 = ux ? fminf(cx, cx + ux * len) : cx - half, fx1 = ux ? fmaxf(cx, cx + ux * len) : cx + half;
    float fy0 = uy ? fminf(cy, cy + uy * len) : cy - half, fy1 = uy ? fmaxf(cy, cy + uy * len) : cy + half;
    float h = sd_box_h();
    if (SD.x + SD_HW > fx0 && SD.x - SD_HW < fx1 && SD.y > fy0 && SD.y - h < fy1) {
        G.blame = (Blame){ BL_HAZARD, 0, 0 };
        dg_says("flame strikes", i);
        sd_hurt(dg_harm(TU_FLAME), EL_FIRE, ux != 0.0f ? cx : SD.x - (float)SD.face);
    }
}
static void dg_bellows(int i, const SdThing *t, float dt) {
    float ux, uy;
    dg_way(t->a, &ux, &uy);
    float cx = dg_cx(t) + ux * 8.0f, cy = dg_cy(t) + uy * 8.0f;
    DGR[i] = dg_reach(cx, cy, ux, uy, (float)(t->b * SD_TILE));
    int clock = t->f[1] > 0.0f;
    DGT[i] += dt;
    if (!SD.st[i]) DGP[i] = 0;
    else if (!clock) DGP[i] = 2;
    else if (DGP[i] == 2 && DGT[i] >= t->f[1]) { DGP[i] = 0; DGT[i] = 0.0f; dg_says("still", i); }
    else if (DGP[i] == 0 && DGT[i] >= t->f[2]) { DGP[i] = 2; DGT[i] = 0.0f; sd_sfx_th(SFX_WIND, 0.5f, i); dg_says("blows", i); }
    DGE[i] = DGP[i] == 2 ? fminf(1.0f, DGE[i] + dt * 4.0f) : fmaxf(0.0f, DGE[i] - dt * 2.0f);
    if (DGP[i] != 2 || SD.dying) return;
    /* the gust: a box reach long and w wide along its way, its push full at the mouth and half at the end */
    float h = sd_box_h(), px = SD.x - cx, py = (SD.y - h * 0.5f) - cy;
    float along = px * ux + py * uy, across = -px * uy + py * ux, half = (float)t->w * SD_TILE * 0.5f + h * 0.35f;
    if (along < -4.0f || along > DGR[i] || fabsf(across) > half) return;
    float k = 1.0f - 0.5f * clampf(along / fmaxf(DGR[i], 1.0f), 0.0f, 1.0f), push = t->f[0] * SD_TILE * k * DGE[i];
    if (fabsf(ux) > 0.01f) sd_move_x(ux * push * dt);
    if (uy < -0.01f) {                                             /* up: lifted against the fall, ten tiles a second holding it */
        float a = -uy * push * 6.0f;
        SD.vy = fmaxf(SD.vy - a * dt, -t->f[0] * SD_TILE * 1.2f * -uy);
        if (SD.vy < 0.0f) { SD.ground = 0; SD.on_plat = -1; }
    } else if (uy > 0.01f) SD.vy = fminf(SD.vy + uy * push * 6.0f * dt, SDT[TU_FALL_MAX]);
}
static void sd_dodge(float dt) {
    const SdLevel *L = SD.L;
    for (int i = 0; i < L->nth; i++) {
        const SdThing *t = &L->th[i];
        switch (t->kind) {
        case SDT_SPOUT: dg_spout(i, t, dt); break;
        case SDT_LEAP: dg_leap(i, t, dt); break;
        case SDT_WHEEL: dg_wheel(i, t, dt); break;
        case SDT_JUT: dg_jut(i, t, dt); break;
        case SDT_FLAME: dg_flame(i, t, dt); break;
        case SDT_BELLOWS: dg_bellows(i, t, dt); break;
        default: break;
        }
    }
}
