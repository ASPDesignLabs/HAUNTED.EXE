/* Host-side test harness (Linux/anywhere): renders sound to WAV and scene
 * frames to PNG so the saver can be checked without a Windows machine.
 *
 *   host wav   <haunt|crawl> <seconds> out.wav [sfx_id@time ...]
 *   host music <piece> <seconds> out.wav [event@time ...]   (CATACOMB's pieces alone: see below)
 *   host shot  <haunt|crawl> <t1,t2,...> prefix [scale]   (PNG frames, 1x scale by default)
 *   host dump  <haunt|crawl> <seconds> prefix <every_n_s> (frames + audio together)
 *   host apl   <haunt|crawl> <seconds>                    (average picture level)
 *
 * HOST_INPUT plays a person at the keys, e.g. "1:+H;4.2:-H;5:m300,0;6:+W;8:-W;9:+MOUSE1;9.2:-MOUSE1;
 * 10:w1" (+ press, - release, m mouse counts, w wheel notches); a controller's buttons are PAD_A ...
 * PAD_RT ("12:+PAD_A"), its sticks aLX, aLY, aRX, aRY with a value ("13:aLY1;15:aLY0"). It stops when
 * the player chooses to leave. HOST_LOAD=file is the progress to start from (a run, or the ledger page to open) and HOST_SAVE=file
 * gets it whenever the game writes it; HOST_SLOTS=dir keeps the ledger's pages as dir/slot1.bin to
 * slot3.bin, the dead's mark as dir/mark.bin, and a person's own settings (the pad's sprint button) as dir/prefs.bin.
 */
#include <stdio.h>
#include <time.h>
#include <stdlib.h>
#include <string.h>
#include <zlib.h>
#include "core.h"
#include "snd.h"
#include "app.h"

static void put32(FILE *f, uint32_t v) { fputc(v >> 24, f); fputc(v >> 16, f); fputc(v >> 8, f); fputc(v, f); }
static void chunk(FILE *f, const char *type, const uint8_t *data, uint32_t len) {
    put32(f, len);
    fwrite(type, 1, 4, f);
    if (len) fwrite(data, 1, len, f);
    uint32_t crc = crc32(0, (const Bytef *)type, 4);
    if (len) crc = crc32(crc, data, len);
    put32(f, crc);
}

static void write_png(const char *path, const uint8_t *rgb, int w, int h, int scale) {
    int W = w * scale, H = h * scale;
    size_t rowlen = 1 + (size_t)W * 3;
    uint8_t *raw = malloc(rowlen * H);
    for (int y = 0; y < H; y++) {
        uint8_t *row = raw + rowlen * y;
        row[0] = 0;
        for (int x = 0; x < W; x++) memcpy(row + 1 + x * 3, rgb + ((y / scale) * w + x / scale) * 3, 3);
    }
    uLongf clen = compressBound((uLong)(rowlen * H));
    uint8_t *comp = malloc(clen);
    compress2(comp, &clen, raw, (uLong)(rowlen * H), 6);
    FILE *f = fopen(path, "wb");
    static const uint8_t sig[8] = { 0x89, 'P', 'N', 'G', 13, 10, 26, 10 };
    fwrite(sig, 1, 8, f);
    uint8_t ihdr[13] = { W >> 24, W >> 16, W >> 8, W, H >> 24, H >> 16, H >> 8, H, 8, 2, 0, 0, 0 };
    chunk(f, "IHDR", ihdr, 13);
    chunk(f, "IDAT", comp, (uint32_t)clen);
    chunk(f, "IEND", NULL, 0);
    fclose(f);
    free(raw); free(comp);
}

static void write_wav(const char *path, const int16_t *pcm, int frames) {
    FILE *f = fopen(path, "wb");
    uint32_t dlen = (uint32_t)frames * 4, rate = SND_RATE;
    fwrite("RIFF", 1, 4, f); uint32_t v = 36 + dlen; fwrite(&v, 4, 1, f);
    fwrite("WAVEfmt ", 1, 8, f); v = 16; fwrite(&v, 4, 1, f);
    uint16_t s = 1; fwrite(&s, 2, 1, f); s = 2; fwrite(&s, 2, 1, f);
    fwrite(&rate, 4, 1, f); v = rate * 4; fwrite(&v, 4, 1, f);
    s = 4; fwrite(&s, 2, 1, f); s = 16; fwrite(&s, 2, 1, f);
    fwrite("data", 1, 4, f); fwrite(&dlen, 4, 1, f);
    fwrite(pcm, 4, (size_t)frames, f);
    fclose(f);
}

static int scene_by_name(const char *n) { return (!strcmp(n, "crawl") || !strcmp(n, "demo")) ? 1 : 0; }

/* ---- a scripted player ---- */
static Input g_in;
static struct { double t; int key, down, dx, dy, wheel, pad, axis; float v; char text[24]; } g_ev[4096];
static int g_nev, g_iev;
static const char *const KEYNAME[KEY_COUNT] = { "UP", "DOWN", "LEFT", "RIGHT", "W", "A", "S", "D", "E", "Q", "SPACE", "CTRL",
    "SHIFT", "TAB", "ESC", "ENTER", "H", "Y", "N", "1", "2", "3", "4", "5", "6", "7", "8", "9", "MOUSE1", "MOUSE2", "B", "L",
    "CONSOLE", "BACK", "PGUP", "PGDN", "C", "M" };
static const char *const PADNAME[PAD_COUNT] = { "PAD_A", "PAD_B", "PAD_X", "PAD_Y", "PAD_LB", "PAD_RB", "PAD_VIEW", "PAD_MENU",
    "PAD_LS", "PAD_RS", "PAD_UP", "PAD_DOWN", "PAD_LEFT", "PAD_RIGHT", "PAD_LT", "PAD_RT" };
static const char *const AXISNAME[4] = { "LX", "LY", "RX", "RY" };
static void input_parse(const char *s) {
    static char buf[65536];
    snprintf(buf, sizeof buf, "%s", s);
    for (char *tok = strtok(buf, ";"); tok && g_nev < 4096; tok = strtok(NULL, ";")) {
        char *c = strchr(tok, ':');
        if (!c) continue;
        *c = 0;
        double t = atof(tok);
        char *a = c + 1;
        g_ev[g_nev].t = t; g_ev[g_nev].key = -1; g_ev[g_nev].pad = -1; g_ev[g_nev].axis = -1;
        if (*a == 'a') {                                            /* a stick: aLX0.8 */
            for (int k = 0; k < 4; k++) if (!strncmp(a + 1, AXISNAME[k], 2)) g_ev[g_nev].axis = k;
            if (g_ev[g_nev].axis < 0) { fprintf(stderr, "unknown stick %s\n", a + 1); continue; }
            g_ev[g_nev].v = (float)atof(a + 3); g_in.pad = 1;
        } else if ((*a == '+' || *a == '-') && !strncmp(a + 1, "PAD_", 4)) {   /* a controller's button */
            for (int k = 0; k < PAD_COUNT; k++) if (!strcmp(a + 1, PADNAME[k])) g_ev[g_nev].pad = k;
            if (g_ev[g_nev].pad < 0) { fprintf(stderr, "unknown button %s\n", a + 1); continue; }
            g_ev[g_nev].down = *a == '+'; g_in.pad = 1;
        } else if (*a == 'm') sscanf(a + 1, "%d,%d", &g_ev[g_nev].dx, &g_ev[g_nev].dy);
        else if (*a == 'w') g_ev[g_nev].wheel = atoi(a + 1);
        else if (*a == 't') snprintf(g_ev[g_nev].text, sizeof g_ev[g_nev].text, "%s", a + 1);   /* typed: t then the letters */
        else if (*a == '+' || *a == '-') {
            for (int k = 0; k < KEY_COUNT; k++) if (!strcmp(a + 1, KEYNAME[k])) g_ev[g_nev].key = k;
            if (g_ev[g_nev].key < 0) { fprintf(stderr, "unknown key %s\n", a + 1); continue; }
            g_ev[g_nev].down = *a == '+';
        } else continue;
        g_nev++;
    }
}
static void input_step(double now) {
    float lo, hi;                                                   /* the controller's motors, when they start and stop */
    static int on;
    app_pad_motors(&lo, &hi);
    if ((lo > 0.0f || hi > 0.0f) != on) { on = !on; fprintf(stderr, on ? "RUMBLE %.2f %.2f t=%.2f\n" : "RUMBLE off t=%.2f\n", on ? lo : now, hi, now); }
    while (g_iev < g_nev && g_ev[g_iev].t <= now) {
        int k = g_ev[g_iev].key;
        if (k >= 0) { if (g_ev[g_iev].down && !g_in.down[k]) g_in.hit[k] = 1; g_in.down[k] = (uint8_t)g_ev[g_iev].down; }
        int p = g_ev[g_iev].pad;
        if (p >= 0) {
            if (g_ev[g_iev].down && !g_in.pad_down[p]) g_in.pad_hit[p] = 1;
            g_in.pad_down[p] = (uint8_t)g_ev[g_iev].down;
            if (p == PAD_LT) g_in.lt = g_ev[g_iev].down ? 1.0f : 0.0f;
            if (p == PAD_RT) g_in.rt = g_ev[g_iev].down ? 1.0f : 0.0f;
        }
        float *ax[4] = { &g_in.lx, &g_in.ly, &g_in.rx, &g_in.ry };
        if (g_ev[g_iev].axis >= 0) *ax[g_ev[g_iev].axis] = g_ev[g_iev].v;
        g_in.mdx += (float)g_ev[g_iev].dx; g_in.mdy += (float)g_ev[g_iev].dy; g_in.wheel += g_ev[g_iev].wheel;
        for (const char *c = g_ev[g_iev].text; *c && g_in.ntext < (int)sizeof g_in.text; c++)
            if ((*c >= 'A' && *c <= 'Z') || (*c >= '0' && *c <= '9')) g_in.text[g_in.ntext++] = *c;
        g_iev++;
    }
}
/* slots written this step: the pages and the mark go to HOST_SLOTS, the progress to HOST_SAVE, as the
 * saver keeps them in the registry */
static void slots_flush(void) {
    const char *dir = getenv("HOST_SLOTS"), *save = getenv("HOST_SAVE");
    for (int i = 0; i < SLOT_ALL; i++) {
        static uint8_t buf[SLOT_MAX];
        int n = app_slot_take(i, buf, sizeof buf);
        if (n <= 0) continue;
        char path[512];
        if (i == SLOT_PROGRESS) snprintf(path, sizeof path, "%s", save ? save : "");
        else if (dir) snprintf(path, sizeof path, i == SLOT_MARK ? "%s/mark.bin" : i == SLOT_PREFS ? "%s/prefs.bin" : "%s/slot%d.bin", dir, i + 1);
        else path[0] = 0;
        FILE *f = path[0] ? fopen(path, "wb") : NULL;
        if (f) { fwrite(buf, 1, (size_t)n, f); fclose(f); }
        if (i == SLOT_PROGRESS) fprintf(stderr, "PROGRESS: saved %d bytes%s%s\n", n, save ? " to " : "", save ? save : "");
        else if (i == SLOT_MARK) fprintf(stderr, "MARK: saved %d bytes\n", n);
        else if (i == SLOT_PREFS && n >= 23 && !memcmp(buf, "HVQ1", 4)) {   /* the pad's layout (1.0.0b18.1): each button's job */
            fprintf(stderr, "PREFS: saved %d bytes, layout", n);
            for (int b = 0; b < 16; b++) fprintf(stderr, " %d", buf[5 + b]);
            fprintf(stderr, " swap %d quiet %d turn %d\n", buf[21] & 1, buf[21] >> 1 & 1, buf[22]);
        }
        else if (i == SLOT_PREFS) fprintf(stderr, "PREFS: saved %d bytes (pad sprint %d)\n", n, buf[0]);
        else fprintf(stderr, "SLOT %d: saved %d bytes\n", i + 1, n);
    }
}
/* the player chose to leave: what is kept is already written */
static int input_quit(void) {
    slots_flush();
    if (!app_quit_requested()) return 0;
    fprintf(stderr, "QUIT\n");
    return 1;
}
static void slot_file(int i, const char *path) {
    static uint8_t buf[SLOT_MAX];
    FILE *f = fopen(path, "rb");
    if (f) { size_t n = fread(buf, 1, sizeof buf, f); fclose(f); app_slot_load(i, buf, (int)n); }
}
static void input_init(void) {
    if (getenv("HOST_INPUT")) input_parse(getenv("HOST_INPUT"));
    app_set_input(&g_in);
    if (getenv("HOST_LOAD")) slot_file(SLOT_PROGRESS, getenv("HOST_LOAD"));
    const char *dir = getenv("HOST_SLOTS");
    for (int i = 0; dir && i < SLOT_COUNT + 2; i++) {
        char p[512];
        snprintf(p, sizeof p, i == SLOT_COUNT ? "%s/mark.bin" : i == SLOT_COUNT + 1 ? "%s/prefs.bin" : "%s/slot%d.bin", dir, i + 1);
        slot_file(i == SLOT_COUNT ? SLOT_MARK : i == SLOT_COUNT + 1 ? SLOT_PREFS : i, p);
    }
}

#ifdef CRAWL_DEBUG
void crawl_combat_sheet(FILE *f);
int crawl_drawn_same(int n, char *why, int nwhy);
#endif
int crawl_drawn_text(const char *text, char *err, int nerr);
typedef struct { int style, x, y; } DrawnLight;                    /* as the game's (docs/PLAN-lights.md) */
int crawl_drawn_lights(DrawnLight *out, int max);
static char *read_text(const char *path) {                         /* a whole file, ended with a 0; NULL if it cannot be read */
    FILE *f = fopen(path, "rb");
    if (!f) return NULL;
    fseek(f, 0, SEEK_END); long n = ftell(f); fseek(f, 0, SEEK_SET);
    char *t = n >= 0 ? malloc((size_t)n + 1) : NULL;
    if (t) { t[fread(t, 1, (size_t)n, f)] = 0; }
    fclose(f);
    return t;
}
static int drawn_file(const char *path) {                         /* HOST_DRAWN: a level from the world editor's export, read as PLAY reads it */
    char err[256], *t = read_text(path);
    if (!t) { fprintf(stderr, "HOST_DRAWN: cannot read %s\n", path); return 1; }
    int bad = crawl_drawn_text(t, err, sizeof err);
    if (bad) fprintf(stderr, "HOST_DRAWN: %s: %s\n", path, err);
    return bad;                                                    /* the text stays: the strings point into it */
}
int crawl_side_text(int n, const char *text, char *err, int nerr);
void crawl_side_now(int n, int level);
void crawl_play_debug(int rank, int invuln, int straight, int level);
void crawl_play_xmas(int x);
static int side_files(const char *list) {                         /* HOST_SIDE=file:n[,file:n]: side passages read as PLAY reads them */
    char buf[1024];
    snprintf(buf, sizeof buf, "%s", list);
    for (char *tok = strtok(buf, ","); tok; tok = strtok(NULL, ",")) {
        char *colon = strrchr(tok, ':'), err[256];
        int n = colon ? atoi(colon + 1) : 1;
        if (colon) *colon = 0;
        char *t = read_text(tok);
        if (!t) { fprintf(stderr, "HOST_SIDE: cannot read %s\n", tok); return 1; }
        int bad = crawl_side_text(n, t, err, sizeof err);
        free(t);
        if (bad) { fprintf(stderr, "HOST_SIDE: %s: %s\n", tok, err); return 1; }
    }
    return 0;
}
int main(int argc, char **argv) {
    if (!getenv("HVS_XMAS")) setenv("HVS_XMAS", "0", 1);       /* Christmas never by the calendar here (docs/PLAN-christmas.md) */
#ifdef CRAWL_DEBUG
    if (argc >= 2 && !strcmp(argv[1], "combat")) { crawl_combat_sheet(stdout); return 0; }   /* the balance sheet (docs/PLAN-combat.md) */
    if (argc >= 4 && !strcmp(argv[1], "drawncheck")) {            /* drawncheck <export> <n>: the text read against DRAWN[n - 1] */
        char why[256];
        if (drawn_file(argv[2])) return 1;
        int bad = crawl_drawn_same(atoi(argv[3]), why, sizeof why);
        printf("%s against drawing %s: %s\n", argv[2], argv[3], bad ? why : "the same, field for field");
        return bad;
    }
#endif
    if (argc >= 3 && !strcmp(argv[1], "drawnlights")) {           /* drawnlights <export>: the generator's lights on it, one a line */
        static const char *const DLN[] = { "DL_CHANDELIER", "DL_LANTERN", "DL_CANDLESTAND", "DL_BRAZIER", "DL_MINELAMP", "DL_CRYSTALS",
                                           "DL_FIREPIT", "DL_MAGMA", "DL_TOTEM", "DL_CORONA", "DL_SANCTUARY", "DL_BONES", "DL_CAGE" };
        static DrawnLight L[256];
        if (drawn_file(argv[2])) return 1;
        int n = crawl_drawn_lights(L, 256);
        for (int i = 0; i < n; i++) printf("%s %d %d\n", L[i].style >= 0 && L[i].style < 13 ? DLN[L[i].style] : "?", L[i].x, L[i].y);
        fprintf(stderr, "%s: %d lights the generator hangs or stands\n", argv[2], n);
        return n < 0;
    }
    if (getenv("HOST_DRAWN") && drawn_file(getenv("HOST_DRAWN"))) return 1;
    if (getenv("HOST_SIDE") && side_files(getenv("HOST_SIDE"))) return 1;   /* side (PLAN-side) */
    if (getenv("HOST_PLAYDBG")) {                                  /* HOST_PLAYDBG=rank,invuln,straight,level[,xmas]: the World Editor's PLAY's testing */
        int r = 0, i = 0, s = 0, l = 0, x = 0;
        sscanf(getenv("HOST_PLAYDBG"), "%d,%d,%d,%d,%d", &r, &i, &s, &l, &x);
        crawl_play_debug(r, i, s, l);
        crawl_play_xmas(x);
    }
    if (getenv("HOST_SIDE_NOW")) {                                 /* HOST_SIDE_NOW=n[:level]: a run straight into passage n */
        const char *v = getenv("HOST_SIDE_NOW"), *c = strchr(v, ':');
        crawl_side_now(atoi(v), c ? atoi(c + 1) : 1);
    }
    if (argc < 4) { fprintf(stderr, "usage: see source header\n"); return 1; }
    const char *cmd = argv[1];
    AppConfig cfg;
    app_default_config(&cfg);
    cfg.first_scene = scene_by_name(argv[2]);
    cfg.scene_enabled[0] = cfg.scene_enabled[1] = 0;
    cfg.scene_enabled[cfg.first_scene] = 1;
    cfg.pixel_shift = 0;
    cfg.start_fade = 0;
    if (getenv("BOTH")) cfg.scene_enabled[0] = cfg.scene_enabled[1] = 1;   /* exercise scene rotation */
    if (getenv("STAY")) cfg.stay_seconds = atoi(getenv("STAY"));
    if (getenv("HOST_MUSIC")) cfg.music = atoi(getenv("HOST_MUSIC"));          /* the Music and Effects sliders, 0-100 */
    if (getenv("HOST_EFFECTS")) cfg.effects = atoi(getenv("HOST_EFFECTS"));

    if (!strcmp(cmd, "wav") || !strcmp(cmd, "dump")) {
        double secs = atof(argv[3]);
        const char *out = argv[4];
        double every = (!strcmp(cmd, "dump") && argc > 5) ? atof(argv[5]) : 0;
        input_init();
        app_init(&cfg, 1);
        int total = (int)(secs * SND_RATE);
        int16_t *pcm = malloc((size_t)total * 4);
        int pos = 0, tick = 0;
        const double dt = 1.0 / 70.0;
        int per = (int)(SND_RATE * dt);
        double next_shot = 0;
        uint8_t *rgb = malloc(FB_MAX_W * FB_MAX_H * 3);
        int nfx = 0, fx_id[32], fx_done[32] = { 0 };               /* wav: sound effects to play, as id@seconds */
        double fx_at[32];
        for (int i = 5; !strcmp(cmd, "wav") && i < argc && nfx < 32; i++)
            if (sscanf(argv[i], "%d@%lf", &fx_id[nfx], &fx_at[nfx]) == 2) nfx++;
        while (pos + per <= total) {
            input_step(tick * dt);
            app_update(dt);
            for (int i = 0; i < nfx; i++)
                if (!fx_done[i] && tick * dt >= fx_at[i]) { snd_sfx(fx_id[i]); fx_done[i] = 1; }
            if (input_quit()) break;
            snd_render(pcm + pos * 2, per);
            pos += per; tick++;
            double now = tick * dt;
            if (every > 0 && now >= next_shot) {
                int w, h;
                app_present_rgb(rgb, &w, &h);
                char name[512];
                snprintf(name, sizeof name, "%s_%05.1f.png", out, now);
                write_png(name, rgb, w, h, w <= 320 ? 2 : 1);
                next_shot += every;
            }
        }
        if (!strcmp(cmd, "wav")) write_wav(out, pcm, pos);
        else { char name[512]; snprintf(name, sizeof name, "%s.wav", out); write_wav(name, pcm, pos); }
        free(pcm); free(rgb);
        return 0;
    }
    if (!strcmp(cmd, "music")) {
        /* host music <piece> <seconds> out.wav [event@t ...]: a piece of CATACOMB's alone (docs/PLAN-music.md).
         * Pieces: crypts, catacombs, hollows, deep, merchant, perfect, title, special, ending, lamp, office, ossuary
         * (docs/PLAN-music-work.md), menu1-menu4. Events: fight0-fight3, frail, well, menu, title (the ledger opened), lamp
         * (the Lampstand or ascending), back, trial, untrial, place0-place2, run1-run4 (the
         * run's piece), sfxN (an effect, SFX_* by number; the piece none for it alone), as name@seconds. HOST_DRIPS=0 leaves out the cave's drips and moans; HOST_MUTE=mask the patches
         * by number (bit 63 the pieces' drums), to weigh a mix. */
        static const char *PN[] = { "none", "crypts", "catacombs", "hollows", "deep" };
        const char *piece = argv[2];
        double secs = atof(argv[3]);
        snd_init();
        snd_start_program(SND_PROG_CRAWL);
        snd_set_volume(0.8f);
        snd_fade_master(1.0f, 0.01f);
        int mu = MU_CRYPTS;
        for (int i = 0; i < 5; i++) if (!strcmp(piece, PN[i])) mu = i;
        if (!strcmp(piece, "office")) mu = MU_OFFICE;              /* run I's attempts the owner kept */
        if (!strcmp(piece, "ossuary")) mu = MU_OSSUARY;
        if (!strncmp(piece, "menu", 4) && piece[4] >= '1' && piece[4] <= '4') mu = MU_CRYPTS + piece[4] - '1';
        const char *err = snd_check();
        if (err) fprintf(stderr, "music: faults in the scores:\n%s", err);
        uint64_t mute = getenv("HOST_MUTE") ? strtoull(getenv("HOST_MUTE"), NULL, 0) : 0;
        if (getenv("HOST_DRIPS") && !atoi(getenv("HOST_DRIPS"))) mute |= 1ull << 62;
        snd_mute(mute);
        snd_set_track(mu);
        if (!strcmp(piece, "merchant")) snd_set_place(1);
        static const char *HN[] = { "perfect", "title", "special", "ending" };   /* her hall's others, played as her hall plays them */
        for (int i = 0; i < 4; i++) if (!strcmp(piece, HN[i])) { snd_set_shop(MU_PERFECT + i); snd_set_place(1); }
        if (!strcmp(piece, "lamp")) { snd_set_shop(MU_LAMP); snd_set_place(1); }
        if (!strncmp(piece, "menu", 4)) {                         /* the run's piece gives way first: that second isn't kept */
            static int16_t pre[SND_RATE * 2];
            snd_set_menu(1);
            snd_render(pre, SND_RATE);
        }
        int nev = 0; char ev[64][16]; double at[64]; int done[64] = { 0 };
        for (int i = 5; i < argc && nev < 64; i++) {
            const char *m = strchr(argv[i], '@');
            if (!m || m - argv[i] >= 16) continue;
            memcpy(ev[nev], argv[i], (size_t)(m - argv[i])); ev[nev][m - argv[i]] = 0;
            at[nev++] = atof(m + 1);
        }
        int total = (int)(secs * SND_RATE), per = SND_RATE / 70, pos = 0;
        int16_t *pcm = malloc((size_t)total * 4);
        while (pos + per <= total) {
            double now = (double)pos / SND_RATE;
            for (int i = 0; i < nev; i++) {
                if (done[i] || now < at[i]) continue;
                const char *e = ev[i];
                done[i] = 1;
                if (!strncmp(e, "fight", 5)) snd_set_fight(atoi(e + 5));
                else if (!strcmp(e, "frail")) snd_set_frail(1);
                else if (!strcmp(e, "well")) snd_set_frail(0);
                else if (!strcmp(e, "menu")) snd_set_menu(1);
                else if (!strcmp(e, "title")) snd_set_menu(3);
                else if (!strcmp(e, "lamp")) snd_set_menu(4);
                else if (!strcmp(e, "waltz")) snd_set_menu(5);
                else if (!strcmp(e, "nocturne")) snd_set_menu(6);
                else if (!strcmp(e, "back")) snd_set_menu(0);
                else if (!strcmp(e, "trial")) snd_set_trial(1);
                else if (!strcmp(e, "untrial")) snd_set_trial(0);
                else if (!strncmp(e, "place", 5)) snd_set_place(atoi(e + 5));
                else if (!strncmp(e, "run", 3)) snd_set_track(MU_NONE + atoi(e + 3));
                else if (!strncmp(e, "sfx", 3)) snd_sfx(atoi(e + 3));     /* an effect by its number, to hear it with a piece or alone */
                else fprintf(stderr, "music: no event %s\n", e);
            }
            snd_render(pcm + pos * 2, per);
            pos += per;
        }
        write_wav(argv[4], pcm, pos);
        free(pcm);
        return 0;
    }
    if (!strcmp(cmd, "bench")) {
        /* host bench <scene> <seconds>: CPU per frame for update + render, no audio */
        double secs = atof(argv[3]);
        input_init();
        app_init(&cfg, 1);
        uint8_t *rgb = malloc(FB_MAX_W * FB_MAX_H * 3);
        const double dt = 1.0 / 70.0;
        int frames = (int)(secs / dt), w, h;
        struct timespec a, b;
        clock_gettime(CLOCK_MONOTONIC, &a);
        for (int i = 0; i < frames; i++) { input_step(i * dt); app_update(dt); app_present_rgb(rgb, &w, &h); if (input_quit()) { frames = i + 1; break; } }
        clock_gettime(CLOCK_MONOTONIC, &b);
        double ms = ((b.tv_sec - a.tv_sec) * 1e3 + (b.tv_nsec - a.tv_nsec) / 1e6) / frames;
        printf("%s: %d frames, %.3f ms per frame\n", argv[2], frames, ms);
        free(rgb);
        return 0;
    }
    if (!strcmp(cmd, "apl")) {
        /* host apl <scene> <seconds>: average picture level (mean luma, % of white), sampled twice a second */
        double secs = atof(argv[3]), sum = 0.0, peak = 0.0, peak_t = 0.0;
        input_init();
        app_init(&cfg, getenv("HOST_NOSOUND") != NULL);            /* HOST_NOSOUND=1: the sound is not synthesised (most of the run's time); the dream's log must be the same */
        uint8_t *rgb = malloc(FB_MAX_W * FB_MAX_H * 3);
        /* HOST_HZ=n: the steps per second of the dream's time (70, the VGA refresh, unless set). It does not make a run faster (the time goes on
         * the sound: HOST_NOSOUND=1 below) and it changes what the dream does, so leave it be for a number that is to be weighed (docs/PLAN-stamps.md) */
        double hz = getenv("HOST_HZ") ? atof(getenv("HOST_HZ")) : 70.0;
        if (hz < 10.0 || hz > 240.0) hz = 70.0;
        const double dt = 1.0 / hz;
        const int every = (int)(hz / 2.0 + 0.5);                   /* a sample twice a second, as ever */
        int frames = (int)(secs / dt), n = 0, w, h;
        static double hist[101];
        for (int i = 1; i <= frames; i++) {
            input_step((i - 1) * dt);                              /* HOST_INPUT plays here too */
            app_update(dt);
            if (i % every) continue;
            app_present_rgb(rgb, &w, &h);
            double acc = 0.0;
            for (int p = 0; p < w * h; p++) acc += 0.2126 * rgb[p * 3] + 0.7152 * rgb[p * 3 + 1] + 0.0722 * rgb[p * 3 + 2];
            double apl = acc / (w * h) / 255.0 * 100.0;
            sum += apl; n++; if (apl > peak) { peak = apl; peak_t = i * dt; }
            hist[(int)apl]++;
        }
        double c = 0.0; int p95 = 0;
        for (int i = 0; i <= 100; i++) { c += hist[i]; if (c >= 0.95 * n) { p95 = i; break; } }
        printf("%s: APL mean %.1f%%, 95th percentile %d%%, peak %.1f%% at %.0f s, over %d samples\n", argv[2], sum / n, p95, peak, peak_t, n);
        free(rgb);
        return 0;
    }
    if (!strcmp(cmd, "shot")) {
        /* host shot <scene> <t1,t2,t3,...> <prefix> [scale] */
        const char *prefix = argv[4];
        int scale = argc > 5 ? atoi(argv[5]) : 0;
        input_init();
        int stw = 0, sth = 0;                                       /* HOST_STAGE=WxH: touch's stage too, written beside each frame as _stage (docs/PLAN-mobile.md) */
        if (getenv("HOST_STAGE") && sscanf(getenv("HOST_STAGE"), "%dx%d", &stw, &sth) == 2 && stw > 0 && sth > 0) {
            g_in.touch = 1; g_in.stage_w = stw; g_in.stage_h = sth;
        } else stw = sth = 0;
        app_init(&cfg, 0);
        uint8_t *rgb = malloc(FB_MAX_W * FB_MAX_H * 3);
        const double dt = 1.0 / 70.0;
        double t = 0;
        char list[1024];
        snprintf(list, sizeof list, "%s", argv[3]);
        for (char *tok = strtok(list, ","); tok; tok = strtok(NULL, ",")) {
            double target = atof(tok);
            int quit = 0;
            while (t < target && !quit) { input_step(t); app_update(dt); t += dt; quit = input_quit(); }
            int w, h;
            app_present_rgb(rgb, &w, &h);
            char name[512];
            snprintf(name, sizeof name, "%s_%06.2f.png", prefix, target);
            write_png(name, rgb, w, h, scale ? scale : (w <= 320 ? 3 : 1));
            if (stw) {
                uint32_t *sp = malloc((size_t)stw * sth * 4);
                uint8_t *sr = malloc((size_t)stw * sth * 3);
                if (sp && sr && app_present_stage(sp, stw, sth, 0)) {
                    for (int i = 0; i < stw * sth; i++) { const uint8_t *q = (const uint8_t *)&sp[i]; sr[i * 3] = q[0]; sr[i * 3 + 1] = q[1]; sr[i * 3 + 2] = q[2]; }
                    snprintf(name, sizeof name, "%s_%06.2f_stage.png", prefix, target);
                    write_png(name, sr, stw, sth, 2);
                }
                free(sp); free(sr);
            }
        }
        free(rgb);
        return 0;
    }
    return 1;
}
