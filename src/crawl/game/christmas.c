/* A part of scene_crawl.c (docs/PLAN-tidy.md): it is #included there in its place and never compiled on its own.
 * Christmas (docs/PLAN-christmas.md): the trees in the crypt. A tree is solid, a pillar's cell, its picture (SP_XTREE, the owner's
 * approved sheet) standing in it, its candles a light. Laid by hand in the World Editor (a light's style, DL_XTREE_*: drawn.c lays
 * them), and by the generator here, last of all on a level, on cells chosen by a hash of the run and the level, never the dice: so
 * with Christmas on the level is as it would be but for the trees, and with it off nothing at all is done. The generator's keep to
 * a budget; the owner's are laid whatever it, and count against it. */

#define XMAS_TREES 2                                               /* the generator's budget, a level */
static void xmas_tree(int x, int y, int kind) {                    /* one tree in the cell: solid, its picture, its light */
    float ph = (float)(hash2(x * 7 + 3, y * 13 + 5) % 1000u) / 100.0f;
    G.map[y][x].kind = K_PILLAR;
    if (G.ndecos < MAXDECO) G.decos[G.ndecos++] = (Deco){ x + 0.5f, y + 0.5f, ph, SP_XTREE + kind * 2, 2, 0, 0.0f, 0 };
    light_static_ph(x + 0.5f, y + 0.5f, 1.15f, 4.8f, ph);
}
static int xmas_tree_spot(int x, int y) {                          /* the middle of a room, room to walk round it, nothing in the way */
    if (x < 2 || y < 2 || x >= MAPN - 2 || y >= MAPN - 2) return 0;
    const Cell *c = &G.map[y][x];
    if (c->kind != K_FLOOR || c->secret || by_way(x, y) || G.bulky[y][x] || item_at(x, y) || in_band(y) || occupied(x, y, NULL)) return 0;
    if (x == G.cx && y == G.cy) return 0;
    for (int dy = -1; dy <= 1; dy++) for (int dx = -1; dx <= 1; dx++) if (G.map[y + dy][x + dx].kind != K_FLOOR || G.map[y + dy][x + dx].secret || G.bulky[y + dy][x + dx]) return 0;   /* open all round: never shuts a way */
    return 1;
}
static void xmas_trees(void) {                                     /* the generator's, last of all on a level */
    if (!crawl_xmas || G.shop || PK.depth || G.boss >= 0) return;
    int have = 0;
    for (int i = 0; i < G.ndecos; i++) have += G.decos[i].spr == SP_XTREE || G.decos[i].spr == SP_XTREE + 2;   /* the owner's, laid already, count */
    for (int n = have; n < XMAS_TREES; n++) {
        int bx = -1, by = -1; uint32_t best = 0xFFFFFFFFu;
        for (int y = 2; y < MAPN - 2; y++)
            for (int x = 2; x < MAPN - 2; x++) {
                if (!xmas_tree_spot(x, y)) continue;
                int near = 0;                                      /* well apart from the others */
                for (int i = 0; i < G.ndecos && !near; i++)
                    if (G.decos[i].spr >= SP_XTREE && G.decos[i].spr <= SP_XTREE_LAST && fabsf(G.decos[i].x - x) + fabsf(G.decos[i].y - y) < 10.0f) near = 1;
                if (near) continue;
                uint32_t h = hash2(x * 31 + (int)(RUN.run_id & 0xFFFF), y * 17 + G.level * 101);
                if (h < best) { best = h; bx = x; by = y; }
            }
        if (bx < 0) break;
        xmas_tree(bx, by, (int)(best >> 7 & 1));
#ifdef CRAWL_DEBUG
        fprintf(stderr, "EVENT xmas tree level %d at (%d,%d)\n", G.level, bx, by);
#endif
    }
}
