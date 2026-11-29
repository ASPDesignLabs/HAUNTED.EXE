/* A part of scene_crawl.c (docs/PLAN-tidy.md): it is #included there in its place and never compiled on its own.
 * Side passages (docs/PLAN-side.md): what one is (SdLevel) and its text read (sd_read), the same text for those built in
 * (side_levels.c) and those the World Editor hands over. */

#define SD_W 256                                                   /* tiles across and down, at most */
#define SD_H 64
#define SD_THINGS 160
#define SD_TILE 16                                                 /* STS: a tile, in pixels */
enum { SDT_DOOR, SDT_PLAT, SDT_FALL, SDT_FLOW, SDT_MOB, SDT_GOLD, SDT_KEY, SDT_LIFE, SDT_SWITCH, SDT_TORCH,
       SDT_GATE, SDT_PLATE, SDT_ZONE, SDT_CURRENT, SDT_HAZ, SDT_LEDGE, SDT_POWER,   /* LEDGE, POWER: 26 November */
       SDT_CHAIN, SDT_SPRING, SDT_CRACK, SDT_STONE, SDT_BELL, SDT_GHOST, SDT_PRESS, SDT_TOMB, SDT_BELT,   /* the kit: 27 November */
       SDT_VERMIN, SDT_SNOW, SDT_TREE,
       SDT_SPOUT, SDT_LEAP, SDT_WHEEL, SDT_JUT, SDT_FLAME, SDT_BELLOWS,   /* things to dodge (29 November; side_dodge.c) */
       NSDT };   /* VERMIN x y RAT|LING: a rat or a spiderling, not a kind (docs/PLAN-vermin.md; side_vermin.c), a 0 or 1 */
/* small things that move (docs/PLAN-vermin.md): on a MOB line, SPAN n (the skull hopper's bounds either side of it, tiles; f0, 0 its
 * own 4) and GOLD IT_* (what a coin crab leaves; f1, 0 coins); after a coin crab's MOB line, CPATH x y, the cells of its way in order,
 * the last the place it runs to (w the first in cpc, h how many) */
#define SD_CPC 512
/* slopes (docs/PLAN-side.md, 2k, the owner's, 28 November): CUT x y l r [CEIL] cuts a stone, brick or slate tile to a wedge. l and r are
 * the solid's height at the tile's left and right edges in pixels, held to 0..16 within it, so a grade of two in one runs past a tile's
 * edge (0 32, then -16 16) and a gentle one is spread over tiles (0 4, 4 8, 8 12, 12 16). Floors rise from the tile's foot; CEIL hangs
 * from its top. What the cut leaves open is the dark behind */
#define SD_CUTS 1024
typedef struct { uint8_t x, y; int8_t l, r; uint8_t ceil; } SdCut;
/* what is behind (the owner, 29 November; docs/PLAN-side.md 2n). BACK FAR|OSSUARY|CAVERN|SKY: the far layer seen through the dark (.),
 * at half the pace; FAR, the crypt's far wall, unless told. LAYER piece depth row [EVERY tiles] [SHADE n] [FRONT]: a layer of pieces between the
 * far layer and the back wall (or, FRONT, before the play, black, at 1.05 to 3 times its pace), scrolling at depth (0.05 to 0.95) of the play's pace, the pieces standing on (or, for webs and roots,
 * hanging from) the row, one every EVERY tiles, darkened SHADE steps (0 to 9; its own by its depth unless told). Drawing only */
enum { SBK_FAR, SBK_OSSUARY, SBK_CAVERN, SBK_SKY, NSBK };
enum { SLY_ARCHES, SLY_PILLARS, SLY_CHAINS, SLY_WEBS, SLY_MIST, SLY_ROOTS, NSLY };
#define SD_LAYERS 8
typedef struct { uint8_t piece, front; int8_t shade; int16_t row; float depth, every; } SdLayer;   /* front: before the play, a silhouette */
/* The builder's kit (the owner, 27 November; side_kit.c), with the letters S (wet slate: a floor slow to start on and slow to stop)
 * and W (cobweb: slows the caster and what flies through it; fire burns it away for the visit).
 * CHAIN x y h: a chain hanging h tiles from (x, y), climbed with up and down, jumped from; OFF: hauled up till a trigger drops it.
 * SPRING x y: a bone bellows on the floor of (x, y) that throws what lands on it high, higher with jump held; OFF: flat.
 * CRACK x y w h: cracked masonry, solid till a spell or a flask breaks it; a trigger's source, pressed once broken; ON breaks it.
 * STONE x y w h A|B: bell stones, a 0 or b 1; A's stand at the start and B's are sunk; a bell, or any trigger on a stone, swaps them
 * (ON: A's up, OFF: B's up, FLIP: the other).
 * BELL x y [CLOCK s]: a bell on the back wall; struck by a spell, rung with up beside it, by a trigger, or every s seconds (f0): it swaps
 * the stones, and is a trigger's source the moment it rings.
 * GHOST x y w h [CLOCK on off [AT s]]: ghost stone, solid while it shows; on its clock (f0 on, f1 off, f2 where it begins) it shimmers
 * before it goes; without, triggers show (ON) and hide it.
 * PRESS x y w h [CLOCK every [AT s]]: a stone head in the slot w by h tiles, raised to its top; it slams to the foot and rises again,
 * every f0 seconds (f1 where it begins), or once each time a trigger's ON or FLIP comes; it can be ridden. OFF: its clock stopped.
 * TOMB x y: a sarcophagus two tiles wide on the floor of (x, y): pushed by walking into it, it falls, rides water and belts, weighs on
 * plates, and is stood on.
 * BELT x y w dir speed: a bone-mill belt w tiles along row y, carrying what is on it dir (a) at speed tiles a second (f0); ON runs,
 * OFF stops, FLIP turns it about. */
/* SNOW x y w h FALL|SKY (Christmas, docs/PLAN-christmas.md; drawn in any month): snow falling in the box, over the back wall (FALL, a 0)
 * or through it broken away onto a night sky (SKY, a 1). TREE x y OSSUARY|YEW: a Christmas tree on the back wall, its foot on the
 * tile's foot, lit; only while Christmas is on, and never in the way */
/* LEDGE x y w: a ledge w tiles wide (as '='), off at the start with OFF, a trigger's ON laying it. POWER x y RAPID|MIGHT|WARD [secs]: a
 * powerup, taken in passing, a: 0 casting twice as quick, 1 harm doubled, 2 untouchable; f0 seconds (10). SWITCH ... TIMER s: thrown,
 * it goes back by itself after f0 seconds, a metronome quickening the while. FALL ... OFF: no block there till a trigger's ON. */
enum { PW_RAPID, PW_MIGHT, PW_WARD, NPW };   /* the last five: 26 November, the owner's puzzles and the crypt's traps */
enum { SDF_GOAL = 1, SDF_LOOP = 2, SDF_TOGGLE = 4, SDF_OFF = 8, SDF_LOOSE = 16, SDF_POISON = 32, SDF_OPEN = 64, SDF_ZONE = 128, SDF_SAFE = 256,
       SDF_STEP = 512, SDF_CCW = 1024 };                           /* a jut's spikes woken by a step; a fire wheel turning against the clock */
/* Things to dodge (the owner, 29 November; side_dodge.c, docs/PLAN-side.md 2m). A way is E NE N NW W SW S SE (a 0 to 7 by eighths of a
 * turn, 0 east, 2 north); one of four ways, E N W S. Each answers the triggers: with a clock, ON runs it and OFF stops it; without,
 * an ON or a FLIP sets it off once (a spout, a leap, a jut) or lights it (a flame, the bellows: ON on, OFF off, FLIP the other).
 * SPOUT x y way [AIM reach] [CLOCK every [AT s]] [SPEED tiles] [WARN s]: a stone mouth that spits a fireball along its way at SPEED
 *   tiles a second (f2, 7), every f0 seconds (f1 where it begins), after a glow of f3 (0.5). AIM: it turns to the caster within b tiles
 *   with nothing between, and spits only then.
 * LEAP x y h [CLOCK every [AT s]] [WARN s]: a fireball that leaps from the tile straight up a tiles (1 to 16) and falls back, every f0
 *   seconds, after f3 (0.6) of bubbling.
 * WHEEL x y len secs [CCW] [AT deg]: fireballs on a bar a tiles long (1 to 8), two a tile, turning about the tile's middle once every f0
 *   seconds; CCW the other way; f1 the bar's angle at the start. ON turns it, OFF stops it, FLIP turns it about.
 * JUT x y n N|S|W|E [CLOCK out in [AT s]] [OUT s] [STEP s] [WARN s]: spikes hidden in n tiles, a along a row pointing up (N, a 0) or down
 *   (S, 1), down a column pointing left (W, 2) or right (E, 3); out f0 seconds (1), in f1 (with a clock), f2 where it begins; f3 (0.4)
 *   their rattle first. STEP: stood near (within two tiles before their points), they rattle STEP's seconds (in f3) and strike.
 * FLAME x y E|N|W|S len [CLOCK on off [AT s]] [WARN s]: an iron nozzle whose flame runs b tiles (1 to 16) its way, short of stone; lit f0
 *   seconds, out f1, f2 where it begins, sputtering f3 (0.6) before it catches.
 * BELLOWS x y way force reach [WIDTH w] [CLOCK on off [AT s]]: a bellows whose unseen gust pushes the caster, and nothing else, its way at
 *   f0 tiles a second (0.5 to 20; up, ten of them hold the caster against its fall), b tiles out (1 to 24, short of stone), w tiles wide
 *   (1 to 8); blowing f1 seconds and still f2, f3 where it begins. */
/* A thing, at a tile (x, y). DOOR: a its link, GOAL; it stands on the tile below, two tiles high. PLAT: w tiles wide, (a, b) its
 * way, f0 how far (tiles), f1 how fast (tiles a second), f2 the wait at each end (s), f3 where it begins (0 to 1); LOOP: on round
 * and back to its start at once, else back and forth. FALL: f0 the shaking before it goes, f1 how long till it is back. FLOW: w by
 * h tiles, f0 seconds full, f1 seconds dry, f2 where in that it begins. MOB: a MOB_* or -1 the run's choice, b a rank or -1.
 * GOLD: a an IT_*. KEY: a its colour. SWITCH: a the crypt's thing whose USE triggers it fires; TOGGLE: thrown back and forth. */
typedef struct { int kind, x, y, w, h, a, b, flags; float f[4]; char tag[16]; } SdThing;   /* tag: what a trigger names it by */
/* GATE x y w h: bars across w by h tiles, shut unless OPEN; a trigger's ON opens it. PLATE x y: pressed while the caster, or a loose
 * thing, stands on it. ZONE x y w h: pressed while the caster is in the box; never seen. CURRENT x y w h dx dy speed: water running
 * (tiles a second) through the box, carrying what is loose and pushing the caster; OFF: dry until a trigger. POISON: it bites.
 * HAZ kind x y: one of the crypt's traps (HZ_*), on the cells its HZC lines give in order; below, SdHaz. LOOSE on gold, a key or
 * a life: it falls, and water carries it. OFF on a platform, a flow or a trap: still until a trigger. */
enum { HZF_FALL, HZF_LINE, HZF_CREEP, HZF_CLOUD };
#define SD_HAZ 16
#define SD_HZC 512
typedef struct { int kind, fam, el, c0, nc, how, x0, y0, x1, y1, harm, chance; float every, give, first, warn, hold;
                 float e_rate, e_speed, e_spread, e_life, e_dir, radial, len, hang, swing; } SdHaz;   /* how: HH_*; the rest (2e) below */
/* 2e (the owner, 26 November): a trap's emitter and the censer's swing, each -1 for its kind's own. EMIT rate speed spread life: particles
 * a second, tiles a second, degrees either side, seconds; DIR degrees (0 right, 90 up); RADIAL tiles about the anchor (the reliquary: 1,
 * three by three); the censer: LEN its chain in tiles (3 at the least), HANG seconds still at each end, SWING seconds a pass. */
#define SD_TRIGS 32
#define SD_ACTS 8
enum { TRM_ONCE, TRM_TOGGLE, TRM_HOLD, TRM_TIMED };
enum { TRV_ON, TRV_OFF, TRV_FLIP, TRV_CRYPT };
typedef struct { int src, mode, nact, target[SD_ACTS], verb[SD_ACTS], arg[SD_ACTS]; float secs; } SdTrig;   /* target: a thing, -1 the crypt */

/* What the owner tunes (the World Editor's sliders): every number of how the caster moves and what harms it, by name. A passage's
 * TUNE lines set its own; the rest are these defaults. Distances in pixels (a tile is 16), times in seconds, harm in shares of
 * health. extract.py reads this table for the editor, so its order and names are the text's. */
enum { TU_WALK, TU_RUN, TU_CREEP, TU_ACCEL, TU_BRAKE, TU_AIR, TU_JUMP, TU_GRAV_HELD, TU_GRAV, TU_FALL_MAX, TU_COYOTE, TU_JUMP_BUF,
       TU_HURT_SAFE, TU_KNOCK_X, TU_KNOCK_Y, TU_SPIKES, TU_BITE, TU_BITE_EVERY, TU_WADE, TU_CURRENT, TU_GATE_TIME,
       TU_FIRE_REACH, TU_FROST_REACH, TU_LIGHT_REACH, TU_SPIRIT_REACH, TU_FIRE_SPEED, TU_FROST_SPEED, TU_SPIRIT_SPEED, TU_BOLT_SPEED,
       TU_FLASK_NEAR, TU_FLASK_FAR, TU_FLASK_LIFT, TU_FLASK_HOLD, TU_DEAD_PACE, TU_DEAD_SIGHT, TU_CAM_LEAD,
       TU_CAST_EVERY, TU_FLASK_AIM, TU_JUMP_SND, TU_DEATH_SND,
       TU_BONE_TIME, TU_BONE_GRAV, TU_BONE_AIM, TU_DEAD_WIND, TU_DEAD_MEMORY, TU_DEAD_SHOT,
       TU_CLIMB, TU_SPRING, TU_SLATE, TU_WEB, TU_PRESS, TU_SLOPE_UP, TU_SLOPE_DOWN, TU_SLIDE,
       TU_FIREBALL, TU_FLAME, NTU };     /* the kit's (27 November) */   /* CAST_EVERY and FLASK_AIM: 26 November, the owner's (fire rate doubled; the flask aimed while held); the last six
                                                               the dead's (2h) */
static const struct { const char *name; float def, lo, hi, step; const char *what; } TUNE[NTU] = {
    { "walk", 72.0f, 20.0f, 200.0f, 1.0f, "walking pace, pixels a second" },
    { "run", 128.0f, 40.0f, 300.0f, 1.0f, "running pace (Shift, B, or the stick pushed hard)" },
    { "creep", 40.0f, 10.0f, 120.0f, 1.0f, "crouched pace" },
    { "accel", 900.0f, 100.0f, 4000.0f, 10.0f, "how fast it gets up to pace on the ground" },
    { "brake", 1100.0f, 100.0f, 5000.0f, 10.0f, "how fast it stops on the ground" },
    { "air", 560.0f, 0.0f, 3000.0f, 10.0f, "how much it can steer in the air" },
    { "jump", 236.0f, 100.0f, 500.0f, 1.0f, "the jump's speed upward" },
    { "grav_held", 520.0f, 100.0f, 2000.0f, 10.0f, "the pull down while jump is held and it rises (a longer jump)" },
    { "grav", 950.0f, 200.0f, 3000.0f, 10.0f, "the pull down otherwise" },
    { "fall_max", 340.0f, 100.0f, 800.0f, 5.0f, "the fastest it falls" },
    { "coyote", 0.08f, 0.0f, 0.3f, 0.01f, "grace to jump after running off an edge" },
    { "jump_buf", 0.10f, 0.0f, 0.3f, 0.01f, "a jump pressed this soon before landing still counts" },
    { "hurt_safe", 0.9f, 0.0f, 3.0f, 0.05f, "untouchable after a hurt" },
    { "knock_x", 110.0f, 0.0f, 400.0f, 5.0f, "thrown back by a hurt, sideways" },
    { "knock_y", 150.0f, 0.0f, 400.0f, 5.0f, "and upward" },
    { "spikes", 0.34f, 0.0f, 1.0f, 0.01f, "spikes take this share of health" },
    { "bite", 0.10f, 0.0f, 0.5f, 0.01f, "poison takes this share of health" },
    { "bite_every", 0.5f, 0.1f, 3.0f, 0.05f, "each this many seconds in it" },
    { "wade", 0.5f, 0.1f, 1.0f, 0.05f, "pace kept wading in poison or a current" },
    { "current", 0.5f, 0.0f, 2.0f, 0.05f, "a current's push on the caster, of its speed" },
    { "gate_time", 0.6f, 0.05f, 3.0f, 0.05f, "a gate's time to open or shut" },
    { "fire_reach", 6.0f, 1.0f, 20.0f, 0.25f, "fire's reach, in tiles" },
    { "frost_reach", 7.2f, 1.0f, 20.0f, 0.25f, "frost's reach, in tiles" },
    { "light_reach", 5.0f, 1.0f, 20.0f, 0.25f, "lightning's reach, in tiles (at once)" },
    { "spirit_reach", 3.0f, 1.0f, 20.0f, 0.25f, "spirit's reach, in tiles" },
    { "fire_speed", 230.0f, 40.0f, 600.0f, 5.0f, "fire's flight, pixels a second" },
    { "frost_speed", 190.0f, 40.0f, 600.0f, 5.0f, "frost's flight" },
    { "spirit_speed", 160.0f, 40.0f, 600.0f, 5.0f, "spirit's flight" },
    { "bolt_speed", 280.0f, 40.0f, 800.0f, 5.0f, "the bone's flight, and the rest" },
    { "flask_near", 60.0f, 0.0f, 300.0f, 5.0f, "the flask's throw, barely held" },
    { "flask_far", 200.0f, 20.0f, 500.0f, 5.0f, "the flask's throw, held a full while" },
    { "flask_lift", 150.0f, 0.0f, 400.0f, 5.0f, "the flask's throw upward" },
    { "flask_hold", 1.0f, 0.1f, 3.0f, 0.05f, "seconds held for the far throw" },
    { "dead_pace", 26.0f, 5.0f, 80.0f, 1.0f, "the dead's pace: their crypt pace times this" },
    { "dead_sight", 150.0f, 30.0f, 400.0f, 5.0f, "how far the dead see you, in pixels" },
    { "cam_lead", 24.0f, 0.0f, 100.0f, 1.0f, "how far ahead the view looks" },
    { "cast_every", 0.5f, 0.1f, 2.0f, 0.05f, "the time between casts, of the crypt's (0.5: twice as quick)" },
    { "flask_aim", 140.0f, 20.0f, 400.0f, 5.0f, "the flask held: how fast left and right move where it lands, pixels a second" },
    { "jump_sound", 4.0f, 0.0f, 4.0f, 1.0f, "the jump's sound: 4 the bone pipe (the owner's); 0 the whoosh, 1 a cloak, 2 a hop, 3 a boot and a breath" },
    { "death_sound", 1.0f, 0.0f, 3.0f, 1.0f, "a life lost: 1 the toll (the owner's); 0 the groan, 2 the music box, 3 the choir's sigh" },
    { "bone_time", 1.1f, 0.3f, 3.0f, 0.05f, "a skeleton's bone: seconds in the air over seven tiles (longer: slower and higher, more time to step aside)" },
    { "bone_grav", 380.0f, 100.0f, 1500.0f, 10.0f, "the pull down on what the dead throw (less: a longer hang at the top)" },
    { "bone_aim", 8.0f, 0.0f, 80.0f, 1.0f, "how far a thrown bone may land from where you stood, pixels (less for the higher ranks)" },
    { "dead_wind", 1.0f, 0.2f, 3.0f, 0.05f, "the warning before each of the dead's blows, throws and leaps: the crypt's own times this" },
    { "dead_memory", 3.0f, 0.0f, 10.0f, 0.25f, "seconds the dead go on after you once you are out of their sight" },
    { "dead_shot", 110.0f, 30.0f, 400.0f, 5.0f, "the flight of an imp's ember and a wall skull's fireball, pixels a second" },
    { "climb", 64.0f, 10.0f, 200.0f, 1.0f, "climbing a chain, pixels a second" },
    { "spring", 430.0f, 150.0f, 900.0f, 5.0f, "a springboard's throw upward, jump held (seven tenths of it, not held)" },
    { "slate", 0.15f, 0.02f, 1.0f, 0.01f, "the grip on wet slate, of the floor's (less: slower to start and to stop)" },
    { "web", 0.35f, 0.05f, 1.0f, 0.01f, "pace kept in a cobweb, and what flies through it" },
    { "press", 0.5f, 0.0f, 1.0f, 0.01f, "a press coming down takes this share of health (and, with no room to be thrown clear, all of it)" },
    { "slope_up", 0.35f, 0.0f, 0.9f, 0.01f, "pace lost walking up a slope, at forty-five degrees (gentler slopes lose less)" },
    { "slope_down", 0.25f, 0.0f, 1.0f, 0.01f, "pace gained walking down a slope, at forty-five degrees (gentler slopes gain less)" },
    { "slide", 40.0f, 0.0f, 200.0f, 1.0f, "sliding down a slope of forty-five degrees stood still, pixels a second (twice it on two in one)" },
    { "fireball", 0.15f, 0.0f, 1.0f, 0.01f, "a spout's, a leaping or a wheel's fireball takes this share of health" },
    { "flame", 0.12f, 0.0f, 1.0f, 0.01f, "a flamethrower's flame takes this share of health at each touch" },
};
_Static_assert(NTU <= 64, "the tuned bits fit");
static int sd_tune_of(const char *name) { for (int k = 0; k < NTU; k++) if (!strcmp(TUNE[k].name, name)) return k; return -1; }
typedef struct { char name[40]; int w, h; uint8_t t[SD_H][SD_W]; SdThing th[SD_THINGS]; int nth; float tune[NTU]; uint64_t tuned;
                 SdHaz hz[SD_HAZ]; int nhz; int16_t hzc[SD_HZC][2]; int nhzc; SdTrig tr[SD_TRIGS]; int ntr;
                 int16_t cpc[SD_CPC][2]; int ncpc; SdCut cut[SD_CUTS]; int ncut;
                 uint8_t back; SdLayer lay[SD_LAYERS]; int nlay; } SdLevel;   /* cpc: the coin crabs' ways (CPATH); cut: slopes */
/* the crypt's traps in side view: each kind in the shape of its own (docs/PLAN-side.md, 2d) */
static int sd_haz_family(int k) {
    switch (k) {
    case HZ_ROCK: case HZ_TIMBER: case HZ_GLASS: case HZ_CRYSTAL: return HZF_FALL;
    case HZ_BILE: case HZ_SILT: case HZ_DAMP: case HZ_SLUICE: case HZ_COLD: case HZ_DCOLD: case HZ_SAINT: case HZ_TITHE: return HZF_CREEP;
    case HZ_VOID: case HZ_ASH: case HZ_BREATH: case HZ_RELIQ: case HZ_MIRROR: return HZF_CLOUD;
    default: return HZF_LINE;                                      /* Hellrent, votive wax, fissure, lodestone, galvanic, cart, censer, snare */
    }
}

static int sd_solid_ch(int c) { return c == '#' || c == '%' || c == 'S' || c == '*'; }
/* spikes (2l, the owner's, 28 November): ^ up from a floor, v down from a roof, < out of a wall to the right, > out of a wall to the left;
 * * a block of stone spiked on every side, solid, harm from whichever side it is touched */
static int sd_spiky(int c) { return c == '^' || c == 'v' || c == '<' || c == '>' || c == '*'; }
static int sd_name(const char *s, const char *prefix, int *v) {    /* a name in drawn_text.c's table, of the kind asked */
    if (strncmp(s, prefix, strlen(prefix))) return 0;
    for (unsigned i = 0; i < sizeof DXT_NAMES / sizeof DXT_NAMES[0]; i++) if (!strcmp(DXT_NAMES[i].n, s)) { *v = DXT_NAMES[i].v; return 1; }
    return 0;
}

/* one line in words: names and numbers, or a "string" whole; ; to the line's end is a note */
#define SD_WORDS 16
#define SD_WORD (SD_W + 8)
static int sd_words(const char *p, const char *end, char w[SD_WORDS][SD_WORD]) {
    int n = 0;
    while (p < end && n < SD_WORDS) {
        while (p < end && (*p == ' ' || *p == '\t' || *p == '\r')) p++;
        if (p >= end || *p == ';') break;
        int k = 0;
        if (*p == '"') {
            w[n][k++] = '"'; p++;
            while (p < end && *p != '"' && k < SD_WORD - 1) w[n][k++] = *p++;
            if (p < end) p++;
        } else while (p < end && *p != ' ' && *p != '\t' && *p != '\r' && *p != ';' && k < SD_WORD - 1) w[n][k++] = *p++;
        w[n][k] = 0; n++;
    }
    return n;
}

/* the text into L; 0 and the reason, with its line, if it is not one */
static int sd_read(const char *text, SdLevel *L, char *err, int nerr) {
    memset(L, 0, sizeof *L);
    memset(L->t, '.', sizeof L->t);
    snprintf(L->name, sizeof L->name, "A SIDE PASSAGE");
    int line = 0, rows = 0, version = 0, last_crab = -1;
    static char trsrc[SD_TRIGS][16], tract[SD_TRIGS][SD_ACTS][16];   /* the triggers' names, till all is read */
    char w[SD_WORDS][SD_WORD];
#define SDBAD(...) do { char m_[96]; snprintf(m_, sizeof m_, __VA_ARGS__); snprintf(err, (size_t)nerr, "line %d: %s", line, m_); return 0; } while (0)
    for (const char *p = text; *p; ) {
        const char *e = strchr(p, '\n');
        if (!e) e = p + strlen(p);
        line++;
        int n = sd_words(p, e, w);
        p = *e ? e + 1 : e;
        if (!n) continue;
        const char *op = w[0];
        int iv[8] = { 0 }; float fv[8] = { 0 };
        for (int i = 1; i < n && i < 8; i++) { iv[i] = atoi(w[i]); fv[i] = (float)atof(w[i]); }
        if (!strcmp(op, "SIDE")) { version = iv[1]; if (version != 1) SDBAD("a side passage of version %d: this game reads 1", version); continue; }
        if (!version) SDBAD("SIDE 1 must come first");
        if (!strcmp(op, "NAME")) { if (n < 2 || w[1][0] != '"') SDBAD("NAME wants a \"name\""); snprintf(L->name, sizeof L->name, "%.39s", w[1] + 1); continue; }
        if (!strcmp(op, "SIZE")) {
            if (n < 3 || iv[1] < 20 || iv[2] < 10 || iv[1] > SD_W || iv[2] > SD_H) SDBAD("SIZE wants 20 to %d across and 10 to %d down", SD_W, SD_H);
            L->w = iv[1]; L->h = iv[2];
            continue;
        }
        if (!L->w) SDBAD("SIZE must come before the rest");
        if (!strcmp(op, "ROW")) {
            if (n < 2 || w[1][0] != '"' || (int)strlen(w[1] + 1) != L->w) SDBAD("a ROW is \"...\", %d letters long", L->w);
            if (rows >= L->h) SDBAD("more ROWs than SIZE gives (%d)", L->h);
            for (int x = 0; x < L->w; x++) {
                int c = w[1][1 + x];
                if (!strchr("#%,.=^~FSWv<>*", c)) SDBAD("a letter the game has no tile for: %c", c);
                if (c == 'F') {                                     /* a falling block: a thing, the dark behind it */
                    if (L->nth >= SD_THINGS) SDBAD("more than %d things", SD_THINGS);
                    L->th[L->nth++] = (SdThing){ SDT_FALL, x, rows, 1, 1, 0, 0, 0, { 0.45f, 4.0f, 0.0f, 0.0f }, "" };
                    c = '.';
                }
                L->t[rows][x] = (uint8_t)c;
            }
            rows++;
            continue;
        }
        if (!strcmp(op, "TUNE")) {                                  /* a passage's own number for something tuned */
            int k = n >= 3 ? sd_tune_of(w[1]) : -1;
            if (k < 0) SDBAD("TUNE wants a name the game tunes and a number: %.30s", n >= 2 ? w[1] : "");
            L->tune[k] = clampf(fv[2], TUNE[k].lo, TUNE[k].hi); L->tuned |= 1ull << k;
            continue;
        }
        if (!strcmp(op, "HZC")) {                                   /* a cell of the trap last named, in the order painted */
            if (!L->nhz) SDBAD("HZC before any HAZ");
            if (L->nhzc >= SD_HZC) SDBAD("more than %d trap cells", SD_HZC);
            if (n < 3 || iv[1] < 0 || iv[2] < 0 || iv[1] >= L->w || iv[2] >= L->h) SDBAD("HZC wants a cell in the map");
            L->hzc[L->nhzc][0] = (int16_t)iv[1]; L->hzc[L->nhzc][1] = (int16_t)iv[2];
            L->nhzc++; L->hz[L->nhz - 1].nc++;
            continue;
        }
        if (!strcmp(op, "BACK")) {                                  /* what is seen through the dark (2n) */
            static const char *const BK[NSBK] = { "FAR", "OSSUARY", "CAVERN", "SKY" };
            int b = -1;
            for (int k = 0; k < NSBK && n > 1; k++) if (!strcmp(w[1], BK[k])) b = k;
            if (b < 0) SDBAD("BACK is FAR, OSSUARY, CAVERN or SKY: %.20s", n > 1 ? w[1] : "");
            L->back = (uint8_t)b;
            continue;
        }
        if (!strcmp(op, "LAYER")) {                                 /* LAYER piece depth row [EVERY tiles] [SHADE n] (2n) */
            static const char *const LY[NSLY] = { "ARCHES", "PILLARS", "CHAINS", "WEBS", "MIST", "ROOTS" };
            if (L->nlay >= SD_LAYERS) SDBAD("more than %d layers", SD_LAYERS);
            int pc = -1;
            for (int k = 0; k < NSLY && n > 1; k++) if (!strcmp(w[1], LY[k])) pc = k;
            if (pc < 0 || n < 4) SDBAD("LAYER wants ARCHES, PILLARS, CHAINS, WEBS, MIST or ROOTS, a depth and a row");
            SdLayer y = { (uint8_t)pc, 0, -1, (int16_t)iv[3], fv[2], 0.0f };
            for (int i = 4; i + 1 < n; i++) {
                if (!strcmp(w[i], "EVERY")) y.every = (float)atof(w[++i]);
                else if (!strcmp(w[i], "SHADE")) y.shade = (int8_t)atoi(w[++i]);
            }
            for (int i = 4; i < n; i++) if (!strcmp(w[i], "FRONT")) y.front = 1;   /* in front of the play: black, quicker than it */
            if (y.front && (y.depth < 1.05f || y.depth > 3.0f)) SDBAD("a layer in front goes 1.05 to 3 times the play's pace");
            if (!y.front && (y.depth < 0.05f || y.depth > 0.95f)) SDBAD("a layer's depth is 0.05 to 0.95 of the play's pace");
            if (y.row < 0 || y.row > L->h) SDBAD("a layer's row is in the map");
            if (y.every != 0.0f && (y.every < 1.0f || y.every > 64.0f)) SDBAD("a layer's pieces come every 1 to 64 tiles");
            if (y.shade < -1 || y.shade > 9) SDBAD("a layer's shade is 0 to 9");
            L->lay[L->nlay++] = y;
            continue;
        }
        if (!strcmp(op, "CUT")) {                                   /* CUT x y l r [CEIL]: a slope cut in a stone tile (2k) */
            if (L->ncut >= SD_CUTS) SDBAD("more than %d cut tiles", SD_CUTS);
            if (n < 5 || iv[1] < 0 || iv[2] < 0 || iv[1] >= L->w || iv[2] >= L->h) SDBAD("CUT wants a tile in the map and its two heights");
            if (!sd_solid_ch(L->t[iv[2]][iv[1]]) || L->t[iv[2]][iv[1]] == '*') SDBAD("CUT on a tile that is not stone, brick or slate");
            if (iv[3] < -48 || iv[3] > 64 || iv[4] < -48 || iv[4] > 64 || iv[3] == iv[4] || (iv[3] <= 0 && iv[4] <= 0) || (iv[3] >= 16 && iv[4] >= 16))
                SDBAD("a cut's heights are -48 to 64, not equal, and leave something of the tile both cut and standing");
            for (int k = 0; k < L->ncut; k++) if (L->cut[k].x == iv[1] && L->cut[k].y == iv[2]) SDBAD("two cuts on one tile");
            L->cut[L->ncut] = (SdCut){ (uint8_t)iv[1], (uint8_t)iv[2], (int8_t)iv[3], (int8_t)iv[4], (uint8_t)(n > 5 && !strcmp(w[5], "CEIL")) };
            L->ncut++;
            continue;
        }
        if (!strcmp(op, "CPATH")) {                                 /* a cell of the last coin crab's way, in order */
            if (last_crab < 0) SDBAD("CPATH before any coin crab (MOB x y MOB_CRAB)");
            if (L->ncpc >= SD_CPC) SDBAD("more than %d cells of crabs' ways", SD_CPC);
            if (n < 3 || iv[1] < 0 || iv[2] < 0 || iv[1] >= L->w || iv[2] >= L->h) SDBAD("CPATH wants a cell in the map");
            L->cpc[L->ncpc][0] = (int16_t)iv[1]; L->cpc[L->ncpc][1] = (int16_t)iv[2];
            L->ncpc++; L->th[last_crab].h++;
            continue;
        }
        if (!strcmp(op, "TRIG")) {                                  /* TRIG source MODE [secs] tag:VERB ... (resolved once all is read) */
            if (n < 4) SDBAD("TRIG wants a source, a mode and something to do");
            if (L->ntr >= SD_TRIGS) SDBAD("more than %d triggers", SD_TRIGS);
            SdTrig *g = &L->tr[L->ntr];
            memset(g, 0, sizeof *g);
            static const char *const MODES[4] = { "ONCE", "TOGGLE", "HOLD", "TIMED" };
            g->mode = -1;
            for (int k = 0; k < 4; k++) if (!strcmp(w[2], MODES[k])) g->mode = k;
            if (g->mode < 0) SDBAD("a trigger's mode is ONCE, TOGGLE, HOLD or TIMED: %.20s", w[2]);
            int i = 3;
            if (g->mode == TRM_TIMED) { g->secs = fv[3]; i = 4; if (g->secs <= 0.0f) SDBAD("TIMED wants its seconds"); }
            snprintf(trsrc[L->ntr], sizeof trsrc[0], "%.15s", w[1]);
            for (; i < n && g->nact < SD_ACTS; i++) {
                char *c = strchr(w[i], ':');
                if (!c) SDBAD("a trigger's action is tag:ON, tag:OFF, tag:FLIP or CRYPT:n: %.20s", w[i]);
                *c = 0;
                const char *verb = c + 1;
                int a = g->nact++;
                if (!strcmp(w[i], "CRYPT")) { g->target[a] = -1; g->verb[a] = TRV_CRYPT; g->arg[a] = atoi(verb); continue; }
                g->verb[a] = !strcmp(verb, "ON") ? TRV_ON : !strcmp(verb, "OFF") ? TRV_OFF : !strcmp(verb, "FLIP") ? TRV_FLIP : -1;
                if (g->verb[a] < 0) SDBAD("a trigger's verb is ON, OFF or FLIP: %.10s", verb);
                snprintf(tract[L->ntr][a], sizeof tract[0][0], "%.15s", w[i]);
            }
            if (!g->nact) SDBAD("a trigger with nothing to do");
            L->ntr++;
            continue;
        }
        static const char *const OPS[NSDT] = { "DOOR", "PLAT", "FALL", "FLOW", "MOB", "GOLD", "KEY", "LIFE", "SWITCH", "TORCH",
                                               "GATE", "PLATE", "ZONE", "CURRENT", "HAZ", "LEDGE", "POWER",
                                               "CHAIN", "SPRING", "CRACK", "STONE", "BELL", "GHOST", "PRESS", "TOMB", "BELT", "VERMIN", "SNOW", "TREE",
                                               "SPOUT", "LEAP", "WHEEL", "JUT", "FLAME", "BELLOWS" };
        static const int NEED[NSDT] = { 4, 8, 3, 7, 4, 4, 4, 3, 4, 3, 5, 3, 5, 8, 4, 4, 4, 4, 3, 5, 6, 3, 5, 5, 3, 6, 4, 6, 4, 4, 4, 5, 5, 5, 6 };
        int k = 0;
        while (k < NSDT && strcmp(op, OPS[k])) k++;
        if (k == NSDT) SDBAD("a word the game doesn't know: %.40s", op);
        if (n < NEED[k]) SDBAD("%.20s wants %d more", op, NEED[k] - n);
        if (L->nth >= SD_THINGS) SDBAD("more than %d things", SD_THINGS);
        SdThing t = { k, iv[1], iv[2], 1, 1, 0, 0, 0, { 0 }, "" };
        if (k == SDT_HAZ) { t.x = iv[2]; t.y = iv[3]; }                 /* HAZ kind x y: its kind comes first */
        if (t.x < 0 || t.y < 0 || t.x >= L->w || t.y >= L->h) SDBAD("%.20s outside the map", op);
        for (int i = 3; i + 1 < n; i++) if (!strcmp(w[i], "TAG")) snprintf(t.tag, sizeof t.tag, "%.15s", w[i + 1]);   /* any thing may be named */
        for (int i = 3; i < n; i++) {                              /* and these words on any that takes them */
            if (!strcmp(w[i], "OFF")) t.flags |= SDF_OFF;
            else if (!strcmp(w[i], "LOOSE")) t.flags |= SDF_LOOSE;
            else if (!strcmp(w[i], "POISON")) t.flags |= SDF_POISON;
            else if (!strcmp(w[i], "OPEN")) t.flags |= SDF_OPEN;
            else if (!strcmp(w[i], "TAG")) i++;
        }
        switch (k) {
        case SDT_DOOR:
            t.a = iv[3];
            if (t.a < 0 || t.a > 15) SDBAD("a doorway's link is 0 to 15");
            if (t.y < 1) SDBAD("a doorway stands two tiles high: not on the top row");
            for (int i = 4; i < n; i++) if (!strcmp(w[i], "GOAL")) t.flags |= SDF_GOAL;
            break;
        case SDT_PLAT:
            t.w = iv[3]; t.a = iv[4]; t.b = iv[5]; t.f[0] = fv[6]; t.f[1] = fv[7]; t.f[3] = 0.0f;
            if (t.w < 1 || t.w > 8) SDBAD("a platform is 1 to 8 tiles wide");
            if (t.a < -1 || t.a > 1 || t.b < -1 || t.b > 1 || (!t.a && !t.b)) SDBAD("a platform's way is -1, 0 or 1 each, not both 0");
            if (t.f[0] <= 0.0f || t.f[1] <= 0.0f) SDBAD("a platform goes some way, at some speed");
            for (int i = 8; i < n; i++) {
                if (!strcmp(w[i], "LOOP")) t.flags |= SDF_LOOP;
                else if (!strcmp(w[i], "WAIT") && i + 1 < n) t.f[2] = (float)atof(w[++i]);
                else if (!strcmp(w[i], "AT") && i + 1 < n) t.f[3] = (float)atof(w[++i]);
            }
            break;
        case SDT_FALL:
            t.f[0] = 0.45f; t.f[1] = 4.0f;
            for (int i = 3; i + 1 < n; i++) {
                if (!strcmp(w[i], "DELAY")) t.f[0] = (float)atof(w[++i]);
                else if (!strcmp(w[i], "BACK")) t.f[1] = (float)atof(w[++i]);
            }
            break;
        case SDT_FLOW:
            t.w = iv[3]; t.h = iv[4]; t.f[0] = fv[5]; t.f[1] = fv[6];
            if (t.w < 1 || t.h < 1 || t.x + t.w > L->w || t.y + t.h > L->h) SDBAD("a flow's box is outside the map");
            if (t.f[0] < 0.5f || t.f[1] < 0.5f) SDBAD("a flow is full and dry half a second each at the least");
            for (int i = 7; i + 1 < n; i++) if (!strcmp(w[i], "AT")) t.f[2] = (float)atof(w[++i]);
            break;
        case SDT_MOB:
            t.a = -1; t.b = -1;
            if (strcmp(w[3], "ANY") && !sd_name(w[3], "MOB_", &t.a)) SDBAD("not a kind: %.40s", w[3]);
            if (n > 4 && strcmp(w[4], "-1") && strcmp(w[4], "SPAN") && strcmp(w[4], "GOLD") && strcmp(w[4], "TAG") && !sd_name(w[4], "RK_", &t.b)) SDBAD("not a rank: %.40s", w[4]);
            for (int i = 4; i + 1 < n; i++) {                       /* the hopper's span; the crab's gold */
                if (!strcmp(w[i], "SPAN")) t.f[0] = (float)atof(w[++i]);
                else if (!strcmp(w[i], "GOLD")) { int it = -1; if (!sd_name(w[++i], "IT_", &it) || it > IT_CHEST) SDBAD("not gold: %.40s", w[i]); t.f[1] = (float)it; }
            }
            if (t.f[0] < 0.0f || t.f[0] > 30.0f) SDBAD("a skull hopper's span is 0 to 30 tiles");
            if (t.a == MOB_CRAB) { t.w = L->ncpc; t.h = 0; last_crab = L->nth; }
            break;
        case SDT_VERMIN:
            if (!strcmp(w[3], "RAT")) t.a = 0; else if (!strcmp(w[3], "LING")) t.a = 1; else SDBAD("vermin is a RAT or a LING: %.20s", w[3]);
            break;
        case SDT_GOLD:
            if (!sd_name(w[3], "IT_", &t.a) || t.a > IT_CHEST) SDBAD("not gold: %.40s", w[3]);
            break;
        case SDT_KEY:
            t.a = iv[3];
            if (t.a < 0 || t.a >= NKEYS) SDBAD("a key's colour is 0 to %d", NKEYS - 1);
            break;
        case SDT_SWITCH:
            t.a = iv[3];
            if (t.a < -1 || t.a >= EV_THINGS) SDBAD("a switch's thing is -1 or 0 to %d", EV_THINGS - 1);
            for (int i = 4; i < n; i++) {
                if (!strcmp(w[i], "TOGGLE")) t.flags |= SDF_TOGGLE;
                else if (!strcmp(w[i], "TIMER") && i + 1 < n) t.f[0] = (float)atof(w[++i]);
            }
            if (t.f[0] < 0.0f || t.f[0] > 120.0f) SDBAD("a switch's timer is 0 to 120 seconds");
            break;
        case SDT_SNOW:
            t.w = iv[3]; t.h = iv[4];
            if (t.w < 1 || t.h < 1 || t.x + t.w > L->w || t.y + t.h > L->h) SDBAD("snow's box is outside the map");
            if (!strcmp(w[5], "SKY")) t.a = 1; else if (strcmp(w[5], "FALL")) SDBAD("snow is FALL or SKY: %.10s", w[5]);
            break;
        case SDT_TREE:
            if (!strcmp(w[3], "YEW")) t.a = 1; else if (strcmp(w[3], "OSSUARY")) SDBAD("a tree is OSSUARY or YEW: %.10s", w[3]);
            break;
        case SDT_SPOUT: case SDT_LEAP: case SDT_WHEEL: case SDT_JUT: case SDT_FLAME: case SDT_BELLOWS: {
            static const char *const WAY[8] = { "E", "NE", "N", "NW", "W", "SW", "S", "SE" };
            int way = -1, first = 4, clocked = 0;
            if (k != SDT_LEAP && k != SDT_WHEEL) {                 /* the way: the fourth word, or a jut's fifth */
                const char *ww = w[k == SDT_JUT ? 4 : 3];
                for (int d = 0; d < 8; d++) if (!strcmp(ww, WAY[d])) way = d;
                if (way < 0 || ((k == SDT_JUT || k == SDT_FLAME) && (way & 1))) SDBAD("%.10s's way is %s: %.10s", op, k == SDT_JUT || k == SDT_FLAME ? "E, N, W or S" : "E, NE, N, NW, W, SW, S or SE", ww);
            }
            switch (k) {
            case SDT_SPOUT: t.a = way; t.f[2] = 7.0f; t.f[3] = 0.5f; break;
            case SDT_LEAP: t.a = iv[3]; t.f[3] = 0.6f; if (t.a < 1 || t.a > 16) SDBAD("a fireball leaps 1 to 16 tiles"); break;
            case SDT_WHEEL:
                t.a = iv[3]; t.f[0] = fv[4]; first = 5;
                if (t.a < 1 || t.a > 8) SDBAD("a fire wheel's bar is 1 to 8 tiles"); if (t.f[0] < 0.5f || t.f[0] > 60.0f) SDBAD("a fire wheel turns once in half a second to 60");
                break;
            case SDT_JUT: {
                int n2 = iv[3];
                t.a = way == 2 ? 0 : way == 6 ? 1 : way == 4 ? 2 : 3; t.f[0] = 1.0f; t.f[3] = 0.4f; first = 5;
                if (n2 < 1 || n2 > 16) SDBAD("spikes that jut are 1 to 16 tiles along");
                if (t.a < 2) t.w = n2; else t.h = n2;
                if (t.x + t.w > L->w || t.y + t.h > L->h) SDBAD("spikes that jut run off the map");
                break;
            }
            case SDT_FLAME: t.a = way / 2; t.b = iv[4]; t.f[0] = 1.5f; t.f[1] = 2.0f; t.f[3] = 0.6f; first = 5;
                if (t.b < 1 || t.b > 16) SDBAD("a flame runs 1 to 16 tiles"); break;
            case SDT_BELLOWS: t.a = way; t.f[0] = fv[4]; t.b = iv[5]; first = 6;
                if (t.f[0] < 0.5f || t.f[0] > 20.0f) SDBAD("a bellows blows 0.5 to 20 tiles a second"); if (t.b < 1 || t.b > 24) SDBAD("a bellows reaches 1 to 24 tiles");
                break;
            }
            for (int i = first; i < n; i++) {
                if (!strcmp(w[i], "CLOCK") && (k == SDT_SPOUT || k == SDT_LEAP) && i + 1 < n) { t.f[0] = (float)atof(w[++i]); clocked = 1; }
                else if (!strcmp(w[i], "CLOCK") && k == SDT_JUT && i + 2 < n) { t.f[0] = (float)atof(w[i + 1]); t.f[1] = (float)atof(w[i + 2]); i += 2; clocked = 1; }
                else if (!strcmp(w[i], "CLOCK") && k == SDT_FLAME && i + 2 < n) { t.f[0] = (float)atof(w[i + 1]); t.f[1] = (float)atof(w[i + 2]); i += 2; clocked = 1; }
                else if (!strcmp(w[i], "CLOCK") && k == SDT_BELLOWS && i + 2 < n) { t.f[1] = (float)atof(w[i + 1]); t.f[2] = (float)atof(w[i + 2]); i += 2; clocked = 1; }
                else if (!strcmp(w[i], "AT") && i + 1 < n) t.f[k == SDT_BELLOWS ? 3 : k == SDT_JUT || k == SDT_FLAME ? 2 : 1] = (float)atof(w[++i]);
                else if (!strcmp(w[i], "AIM") && k == SDT_SPOUT && i + 1 < n) t.b = atoi(w[++i]);
                else if (!strcmp(w[i], "SPEED") && k == SDT_SPOUT && i + 1 < n) t.f[2] = (float)atof(w[++i]);
                else if (!strcmp(w[i], "WARN") && k != SDT_WHEEL && k != SDT_BELLOWS && i + 1 < n) t.f[3] = (float)atof(w[++i]);
                else if (!strcmp(w[i], "OUT") && k == SDT_JUT && i + 1 < n) t.f[0] = (float)atof(w[++i]);
                else if (!strcmp(w[i], "STEP") && k == SDT_JUT && i + 1 < n) { t.f[3] = (float)atof(w[++i]); t.flags |= SDF_STEP; }
                else if (!strcmp(w[i], "WIDTH") && k == SDT_BELLOWS && i + 1 < n) t.w = atoi(w[++i]);
                else if (!strcmp(w[i], "CCW") && k == SDT_WHEEL) t.flags |= SDF_CCW;
                else if (!strcmp(w[i], "TAG")) i++;
            }
            if (k == SDT_FLAME && !clocked) t.f[0] = t.f[1] = 0.0f;   /* no clock: lit while on */
            if ((k == SDT_SPOUT || k == SDT_LEAP) && clocked && (t.f[0] < 0.4f || t.f[0] > 120.0f)) SDBAD("%.10s's clock is 0.4 to 120 seconds", op);
            if ((k == SDT_JUT || k == SDT_FLAME) && clocked && (t.f[0] < 0.2f || t.f[1] < 0.2f || t.f[0] > 120.0f || t.f[1] > 120.0f)) SDBAD("%.10s's clock is 0.2 to 120 seconds each way", op);
            if (k == SDT_BELLOWS && clocked && (t.f[1] < 0.2f || t.f[2] < 0.2f || t.f[1] > 120.0f || t.f[2] > 120.0f)) SDBAD("a bellows' clock is 0.2 to 120 seconds each way");
            if (k == SDT_JUT && (t.f[0] < 0.1f || t.f[0] > 120.0f)) SDBAD("spikes that jut stay out 0.1 to 120 seconds");
            if (t.f[3] < 0.0f || t.f[3] > 5.0f) SDBAD("a warning is 0 to 5 seconds");
            if (k == SDT_SPOUT && (t.f[2] < 1.0f || t.f[2] > 30.0f || t.b < 0 || t.b > 30)) SDBAD("a spout's fireball flies 1 to 30 tiles a second, and aims 0 to 30 tiles");
            if (k == SDT_BELLOWS && (t.w < 1 || t.w > 8)) SDBAD("a bellows' gust is 1 to 8 tiles wide");
            break;
        }
        case SDT_LEDGE:
            t.w = iv[3];
            if (t.w < 1 || t.x + t.w > L->w) SDBAD("a ledge runs off the map");
            break;
        case SDT_POWER: {
            static const char *const PW[NPW] = { "RAPID", "MIGHT", "WARD" };
            t.a = -1;
            for (int k2 = 0; k2 < NPW; k2++) if (!strcmp(w[3], PW[k2])) t.a = k2;
            if (t.a < 0) SDBAD("a powerup is RAPID, MIGHT or WARD: %.20s", w[3]);
            t.f[0] = n > 4 && fv[4] > 0.0f ? fv[4] : 10.0f;
            if (t.f[0] > 120.0f) SDBAD("a powerup lasts 120 seconds at the most");
            break;
        }
        case SDT_GATE: case SDT_ZONE: case SDT_CRACK:
            t.w = iv[3]; t.h = iv[4];
            if (t.w < 1 || t.h < 1 || t.x + t.w > L->w || t.y + t.h > L->h) SDBAD("%.10s's box is outside the map", op);
            break;
        case SDT_CHAIN:
            t.h = iv[3];
            if (t.h < 1 || t.y + t.h > L->h) SDBAD("a chain hangs 1 tile at the least, and not off the map");
            break;
        case SDT_STONE:
            t.w = iv[3]; t.h = iv[4];
            if (t.w < 1 || t.h < 1 || t.x + t.w > L->w || t.y + t.h > L->h) SDBAD("STONE's box is outside the map");
            if (strcmp(w[5], "A") && strcmp(w[5], "B")) SDBAD("a bell stone is of set A or set B");
            t.a = w[5][0] == 'B';
            break;
        case SDT_BELL:
            for (int i = 3; i + 1 < n; i++) if (!strcmp(w[i], "CLOCK")) t.f[0] = (float)atof(w[++i]);
            if (t.f[0] != 0.0f && (t.f[0] < 0.5f || t.f[0] > 120.0f)) SDBAD("a bell's clock is half a second to 120");
            break;
        case SDT_GHOST: case SDT_PRESS:
            t.w = iv[3]; t.h = iv[4];
            if (t.w < 1 || t.h < 1 || t.x + t.w > L->w || t.y + t.h > L->h) SDBAD("%.10s's box is outside the map", op);
            if (k == SDT_PRESS && (t.h < 2 || t.w > 8)) SDBAD("a press's slot is 2 tiles high at the least and 8 wide at the most");
            for (int i = 5; i < n; i++) {
                if (!strcmp(w[i], "CLOCK") && k == SDT_GHOST && i + 2 < n) { t.f[0] = (float)atof(w[i + 1]); t.f[1] = (float)atof(w[i + 2]); i += 2; }
                else if (!strcmp(w[i], "CLOCK") && k == SDT_PRESS && i + 1 < n) t.f[0] = (float)atof(w[++i]);
                else if (!strcmp(w[i], "AT") && i + 1 < n) t.f[k == SDT_GHOST ? 2 : 1] = (float)atof(w[++i]);
            }
            if (k == SDT_GHOST && t.f[0] > 0.0f && (t.f[0] < 0.5f || t.f[1] < 0.5f)) SDBAD("a ghost stone shows and goes half a second each at the least");
            if (k == SDT_PRESS && t.f[0] != 0.0f && t.f[0] < 1.5f) SDBAD("a press's clock is a second and a half at the least");
            break;
        case SDT_TOMB:
            if (t.x + 2 > L->w) SDBAD("a sarcophagus is two tiles wide: not on the map's last column");
            break;
        case SDT_BELT:
            t.w = iv[3]; t.a = iv[4]; t.f[0] = fv[5];
            if (t.w < 1 || t.x + t.w > L->w) SDBAD("a belt runs off the map");
            if ((t.a != -1 && t.a != 1) || t.f[0] <= 0.0f || t.f[0] > 20.0f) SDBAD("a belt runs -1 or 1, at 0 to 20 tiles a second");
            break;
        case SDT_CURRENT:
            t.w = iv[3]; t.h = iv[4]; t.a = iv[5]; t.b = iv[6]; t.f[0] = fv[7];
            if (t.w < 1 || t.h < 1 || t.x + t.w > L->w || t.y + t.h > L->h) SDBAD("a current's box is outside the map");
            if (t.a < -1 || t.a > 1 || t.b < -1 || t.b > 1 || (!t.a && !t.b) || t.f[0] <= 0.0f) SDBAD("a current runs -1, 0 or 1 each way, at some speed");
            break;
        case SDT_HAZ: {
            if (L->nhz >= SD_HAZ) SDBAD("more than %d traps", SD_HAZ);
            SdHaz *z = &L->hz[L->nhz];
            memset(z, 0, sizeof *z);
            z->kind = -1;
            if (!sd_name(w[1], "HZ_", &z->kind) || z->kind == HZ_ARC || z->kind == HZ_GRASP) SDBAD("not one of the crypt's traps: %.20s", w[1]);
            t.x = iv[2]; t.y = iv[3];
            if (t.x < 0 || t.y < 0 || t.x >= L->w || t.y >= L->h) SDBAD("HAZ outside the map");
            z->fam = sd_haz_family(z->kind); z->el = HZ_ELEM[z->kind]; z->c0 = L->nhzc;
            z->harm = z->chance = -1; z->warn = -1.0f; z->hold = 6.0f;
            z->e_rate = z->e_speed = z->e_spread = z->e_life = z->radial = z->len = z->hang = z->swing = -1.0f; z->e_dir = -999.0f;
            for (int i = 4; i < n; i++) {
                if (!strcmp(w[i], "ZONE")) t.flags |= SDF_ZONE;
                else if (!strcmp(w[i], "SAFE")) t.flags |= SDF_SAFE;
                else if (!strcmp(w[i], "CLOCK") && i + 3 < n) { z->how |= HH_CLOCK; z->every = (float)atof(w[i + 1]); z->give = (float)atof(w[i + 2]); z->first = (float)atof(w[i + 3]); i += 3; }
                else if (!strcmp(w[i], "ENTER") && i + 4 < n) { z->how |= HH_ENTER; z->x0 = atoi(w[i + 1]); z->y0 = atoi(w[i + 2]); z->x1 = atoi(w[i + 3]); z->y1 = atoi(w[i + 4]); i += 4; }
                else if (!strcmp(w[i], "HARM") && i + 1 < n) z->harm = atoi(w[++i]);
                else if (!strcmp(w[i], "CHANCE") && i + 1 < n) z->chance = atoi(w[++i]);
                else if (!strcmp(w[i], "WARN") && i + 1 < n) z->warn = (float)atof(w[++i]);
                else if (!strcmp(w[i], "STAYS") && i + 1 < n) z->hold = (float)atof(w[++i]);
                else if (!strcmp(w[i], "EMIT") && i + 4 < n) { z->e_rate = (float)atof(w[i + 1]); z->e_speed = (float)atof(w[i + 2]); z->e_spread = (float)atof(w[i + 3]); z->e_life = (float)atof(w[i + 4]); i += 4; }
                else if (!strcmp(w[i], "DIR") && i + 1 < n) z->e_dir = (float)atof(w[++i]);
                else if (!strcmp(w[i], "RADIAL") && i + 1 < n) z->radial = (float)atof(w[++i]);
                else if (!strcmp(w[i], "LEN") && i + 1 < n) z->len = (float)atof(w[++i]);
                else if (!strcmp(w[i], "HANG") && i + 1 < n) z->hang = (float)atof(w[++i]);
                else if (!strcmp(w[i], "SWING") && i + 1 < n) z->swing = (float)atof(w[++i]);
                else if (!strcmp(w[i], "TAG")) i++;
            }
            if ((z->how & HH_CLOCK) && z->every < 0.5f) SDBAD("a trap's clock wants half a second at the least");
            if (z->e_rate > 400.0f || z->e_life > 30.0f || z->radial > 8.0f || z->len > 20.0f) SDBAD("an emitter past its limits (rate 400, life 30, radial 8, chain 20)");
            if ((z->swing >= 0.0f && z->swing < 0.2f) || z->hang > 30.0f) SDBAD("a censer's swing wants a fifth of a second at the least");
            t.a = L->nhz++;
            break;
        }
        default: break;
        }
        L->th[L->nth++] = t;
    }
    if (!version) SDBAD("no SIDE 1");
    if (rows != L->h) SDBAD("%d ROWs, and SIZE says %d", rows, L->h);
    int doors = 0;
    for (int i = 0; i < L->nth; i++) if (L->th[i].kind == SDT_DOOR) doors++;
    if (!doors) SDBAD("no doorway: there is no way in");
    for (int k = 0; k < L->ntr; k++) {                             /* the triggers' names, now all is read */
        SdTrig *g = &L->tr[k];
        int src = -1;
        for (int i = 0; i < L->nth; i++) if (L->th[i].tag[0] && !strcmp(L->th[i].tag, trsrc[k])) src = i;
        if (src < 0 || (L->th[src].kind != SDT_PLATE && L->th[src].kind != SDT_ZONE && L->th[src].kind != SDT_SWITCH
                        && L->th[src].kind != SDT_CRACK && L->th[src].kind != SDT_BELL))
            { snprintf(err, (size_t)nerr, "a trigger's source is no plate, zone, switch, cracked masonry or bell named %s", trsrc[k]); return 0; }
        g->src = src;
        for (int a = 0; a < g->nact; a++) {
            if (g->verb[a] == TRV_CRYPT) continue;
            int t = -1;
            for (int i = 0; i < L->nth; i++) if (L->th[i].tag[0] && !strcmp(L->th[i].tag, tract[k][a])) t = i;
            if (t < 0) { snprintf(err, (size_t)nerr, "a trigger names nothing called %s", tract[k][a]); return 0; }
            g->target[a] = t;
        }
    }
#undef SDBAD
    return 1;
}
