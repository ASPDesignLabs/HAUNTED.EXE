# PLAN-christmas: a Christmas accent

An accent laid over CATACOMB in December, not an overhaul: a few things swapped for their Christmas selves, everything else as it
is. With it off, nothing of the game may move (the dream's log line for line against the build before; see the standing rules).

## What the owner settled (28 November 2026)

1. **The switch.** Automatic: on through December, with no setting for the player. For testing, a toggle in the title screen's
   HELP menu (off, on, by the date). Not saved in a grave, so no new save version.
2. **Wreaths.** Every wall torch, in the crypt and in the side passages, becomes a wreath with a candle at its middle, giving the
   same light. Wall torches only: no new hanging light. Some variety between wreaths.
3. **Trees.** Two trees, the third sheet's III and IV (approved; see 7). In the crypt: solid, lit, placed by the generator within a
   budget, and by hand in the World Editor, where hand-placed trees may go past the budget. In side passages: dressing only, lit.
4. **Presents.** Gold becomes presents tied with a bow, each rank bigger and more of them to a pile.
5. **Santa hats.** The skeletons, the rats in the side passages, and the merchant. Eyes stay bright under them.
6. **Snow.** The grass on side-passage blocks becomes snow in December. A falling-snow background tile, a layer of its own, for
   building passages in the World Editor, usable in December and out of it.

   Later the same day: all six treasures become presents (`SP_COINS_A`, `SP_COINS_B`, `SP_CHALICE`, `SP_GEMS`, `SP_CROWN`,
   `SP_CHEST`), in that order of size; every skeleton gets a hat, pinned rather than drawn into each creature; a skeleton's hat
   floats down after it when it falls and comes to rest on its bones.
7. **The trees** are the third sheet's III and IV (`media/sheets/christmas/trees_draft3.png`); the owner: "great work on those
   trees".

## How the hats are pinned

One hat, drawn by code at three sizes (`tools/hatmock.c`, `hat`), set on a head from where its eyes are recorded (`crawl_eyes`,
the record that keeps eyes bright): over the two eyes for a front view, behind the one for a side view, and at the front's place
for a back view, which has none. The tip falls the other way from behind. It never covers an eye. The merchant's comes from her
eyes and ears (`crawl_cat_eye`, `crawl_cat_ear`). Over every rank's dressing, at the side passages' half size too. When a
skeleton falls the hat leaves the head and drifts down with a sway to the top of its heap of bones (found from `SP_SKEL_D3`).

The hat follows the owner's photograph (second try): no brim, a thick cuff of white fur wrapped round the head and frayed at its
edges, in a cool white so it never reads as bone; a soft red bag slumping over to one side; a long tail hanging beside the head
with a fluffy pompom about the cuff's height. The tail bounces: it swings with the walking frames. While a fallen hat drifts down the pompom is pulled high and the bag
drawn taut after it, a tall cone with the pompom at its tip, for the comedy of it (the owner's word); landed on the bones, the hat
lies as worn. It needs 20 rows of room above a skeleton's picture. In
the game the hat is drawn as its own small overlay pinned to the creature, so it may rise above the creature's picture (a
skeleton's skull is a row from the top of its 64).

## The wreaths (step 2, a sheet)

`tools/wreathmock.c` (`media/sheets/christmas/wreaths_draft1.png`): four wreaths, each with a candle on an iron dish in its eye
and its own accent from the crypt. A holly: berries, a red bow, tallow. B bone and yew: finger bones, a little skull, mourning
violet, a candle that drips. C iron and pine: a wrought hoop, cones, hung on a chain, honey wax. D frosted: rime, bone beads, a
red bow, a red candle weeping. Each as a wall's overlay of 64 (hung from a nail, centred a little above the wall's middle, within
every run's own light: run I's torch stands 1 to 47 tall, run II's lantern 14 to 42, run III's lamp 22 to 36, run IV's 4 to 63),
three frames of flame, and as an event leaves a torch: guttering (two frames), just snuffed (an ember and a thread of smoke),
cold. And as the side passages' 16-pixel tile, the same in small. The second sheet (`wreaths_draft2.png`), as the trees were
made less geometric: each ring is laid from sprigs one over the next (`ring_k`), each tapering to a lighter tip and bristling with
needles, their tips tilted out so the outline is ragged while the eye stays open for the candle; the yew's close and flat, the
pine's long-needled; D's frost only on the upper side, where it would settle. The four are shared out at random, sconce by sconce, so every run
has all four (the owner's choice).

## The presents (step 2, a sheet)

The gold is five ranks (`ITEM_VALUE`: coins 10, chalice 25, gems 50, crown 100, chest 250); the sixth picture, `SP_COINS_B`, is the
coins' second frame, their shimmer. `tools/presentmock.c` (`media/sheets/christmas/presents_draft1.png`): a pile for each, one
present for the coins (its bow lifting a little in the second frame), two for the chalice, three, four, and a heap of six for the
chest, each a box seen from a little above with its top and right side, a ribbon crossed over it and a bow. Papers from the crypt's
palette: red tied in gold, green in red, mourning black in bone, ivory printed with little skulls tied in violet, violet in bone,
gold in red. Every bow's knot is the brightest gold, for the twinkle the gold has (`crawl_glint`). Shown on each run's floor, the
chest's heap large, and at half size as a side passage shows the gold. The second sheet (`presents_draft2.png`), at the owner's word
with more of the crypt: shapes (a coffin stood on its foot, its tie crossing at the shoulders; a gold reliquary casket under a low
roof of lead with a gold cross), ties (ribbon, an iron chain with a gold padlock, black lace), what sits on top (a bow, a wax seal
pressed with a skull, a dark rose, a bone skull charm), papers (damask's quatrefoils, bats, a cobweb, little skulls, mourning
black), and a cobweb strung down the chest's heap. Every pile keeps some gold for the twinkle.

## Step 3, the art in the game (two parts)

At the owner's word in two parts: **part 1** the pictures only (the wreaths, the presents, the snowed tops and ledges, the hats and
their fall), none of it changing how the game plays; **part 2** the things placed (the falling-snow layers, the trees), in the
World Editor, the trees in the generator too.

**The wreaths (part 1, built).** `src/art/parts/christmas.c` draws them (`crawl_xmas_wreath`, from the mock-up's code moved
whole; `tools/wreathmock.c` now draws the approved sheet from it, the same to the pixel). `crawl_art_init` keeps the crypt's as
textures at the end of the list: `T_WREATH` (four kinds, three frames), `T_WREATH_UL` (each as an event leaves a torch),
`T_XSTONE` (the plain torch's stone bare, made and aged each level as the torch is). Nothing of the game's own changes: at the
moment of drawing, with `crawl_xmas`, a torch's picture becomes its wreath (`xmas_over` in `draw/floor.c`, used by
`draw/walls.c`): the run's own light on a face, the plain torch wall (its wreath on `T_XSTONE`) and the events' dying states;
the kind is `XMAS_KIND(x, y)`, at random by the cell. The three-left ghost-light takes the wreaths too; the title's torches and
the side passages' (`side_wreath`, the approved 16-pixel tiles) are wreaths. Every rule that reads a torch (the spiders' way round
it, the generator, the light) reads it as before. Tested in the harness: the dream's log, switch off, the same as the build
before on seeds 3 and 11 (600 s) but the time-taken lines; switch on, the same but the line saying it is on and the dream's
average picture level (16.8% for 16.9%: the wreaths are a little darker than the flames); frames of each run and a passage
(`media/sheets/christmas/game_wreaths.png`); the sanitizers clean with it on, in the crypt and a passage.

**The presents (part 1, built).** `crawl_xmas_pile` in `src/art/parts/christmas.c` (the mock-up's code moved whole;
`tools/presentmock.c` draws the approved sheet from it, the same to the pixel); `crawl_art_init` keeps the piles as sprites at the
end of the list, `SP_PRESENT0` (the coins) to `SP_PRESENT4` (the chest) and `SP_PRESENT0B` (the coins' second frame), before the
glints are found, so the twinkle finds each pile's gold. Swapped in only where gold lies to be picked up, in the crypt
(`draw/sprites.c`) and in a side passage (`draw/side.c`); the record's and the achievements' pictures keep the gold. Tested as
the wreaths were, with the same results (`media/sheets/christmas/game_presents.png`).

**The snowed tops and ledges (part 1, built).** `snow_cap` and `snow_ledge` in `src/art/side_art.c` (the mock-up's code moved
whole; `tools/snowmock.c` draws the approved sheet from it, the same to the pixel) make `side_snow`: the stone and brick tops
snowed in three looks each (look 0 the sheet's; the others hang their icicles elsewhere, so a run of tops does not hang them in a
row) and the ledge. `draw/side.c` draws them for the tops and ledges while Christmas is on, the look by the cell. Tested as the
wreaths were (`media/sheets/christmas/game_snow.png`).

**The hats (part 1, built).** `crawl_xmas_hat` in `src/art/parts/christmas.c` (the mock-up's code moved whole; `tools/hatmock.c`
draws the approved sheet from it, the same to the pixel). In the crypt (`render_hat`, `hat_canvas` in `draw/sprites.c`): on the
skeleton, the skeleton guard and the Skeleton Knight (the Ill-Fated Knight too), pinned from the picture's eyes, drawn after the
body and before the eyes so they show over it, with room for 24 rows above the picture; the tail bouncing with the walking
frames. Struck, the hat leaves the head and drifts down over 1.6 s, rocking, the bag taut after its pompom, onto the top of the
bones, which keep it: a decoration has `hat` and `born` (`Deco`, set as a skeleton's bones are laid; nothing but the drawing reads
them, and nothing is saved); not drawn when you stand on the bones. A worn hat and one at rest are kept once drawn (24 shapes);
with the switch on a frame costs 2.4 ms for 2.1 (the bench). The merchant's hat is drawn into her picture each frame
(`build_cat`). In a side passage (`sd_draw_hat`, `draw/side.c`): the skeletons and the charnel rat (the small hat), halved as
their pictures are; none while one dies there. Tested as the rest (`media/sheets/christmas/game_hats.png`: a skeleton and a hat
at rest on bones, the merchant, a passage's skeleton and a rat); the fall itself seen only far off in the harness; the rat from a
passage made for the test (the built-in passages have none).

**Part 1 is built**, harness only: nobody has played it, nothing ran under Wine, and the Windows and browser builds have not been
compiled from this branch (CI builds main only).

**Part 2 (built, harness only; tested lightly at the owner's word).** The trees: `crawl_xmas_tree` in `src/art/parts/christmas.c`
(the mock-up's code moved whole; `tools/treemock.c` draws the approved sheet from it, the same to the pixel), as crawl sprites
`SP_XTREE` (two kinds, two frames) and the passages' 32 by 40 (`side_tree`). In the crypt (`game/christmas.c`): `xmas_tree` makes a
cell a pillar, stands the tree's picture in it and lights it, all on no dice; the World Editor lays them by hand as two light
styles, `DL_XTREE_OSSUARY` and `DL_XTREE_YEW` (core.js's LIGHT_STYLES; drawn.c lays them only while Christmas is on), and the
generator lays its own last of all on a level (`xmas_trees`, after the small life), two a level less those laid by hand, on cells
open all round, chosen by a hash of the run and the level; none in the shop, a pocket or a boss's level. In a side passage two new
lines (side_text.c, the World Editor's side.js and side_ui.js): `SNOW x y w h FALL|SKY`, drawn in any month, behind all that
stands (`sd_snow`: the approved flakes at three depths, the sky through the broken wall, full bright); and `TREE x y OSSUARY|YEW`,
dressing only, drawn and lit while Christmas is on. Tested: the dream's log with the switch off the build before's on seeds 3 and
11; with it on, the trees laid two a level; frames (`media/sheets/christmas/game_trees_snow.png`); the sanitizers over a dream and a
passage made for the test; the editor's test (`node tools/mapedit/test.js`). The balance not weighed on eight seeds
(docs/KNOWN-ISSUES.md has the two seeds run). Nothing played by hand; the Windows and browser builds not compiled from this branch.

## The snow (step 2, a sheet)

`tools/snowmock.c` (`media/sheets/christmas/snow_draft1.png`). In December the moss on the side passages' tops (`lip` in
`side_art.c`, on `ST_STONE_TOP` and `ST_BRICK_TOP`) becomes a cap of snow, lumped and wrapping every 16, in a cool white with a
blue glint on top and its lip in shadow, a few icicles under it (in the game better scattered by the cell's place than baked
into the tile, which repeats them); the ledges' timbers snowed too (the owner: yes). The falling-snow layer, for the World Editor to
lay in any month, in both kinds (the owner's choice): SNOWFALL, flakes drifting down over whatever back wall is there; OPEN SKY, the back wall broken
away raggedly onto a night sky (near black, a deep blue lower down, a few stars; full bright, so no torch darkens it) with the
snow coming through. The flakes are drawn each frame at three depths (far: small, dim, slow; middle; near: a cross, quick,
swaying), not baked, each column looping every 96 pixels.

## The switch (step 1, built)

`crawl_xmas` (`crawl.h`, kept in `crawl_art.c`) is the one flag the art and the game read. `xmas_refresh` (`game/input.c`) sets it
from HELP's choice, kept in the preferences (`SLOT_PREFS`, not a grave): IN DECEMBER (the default), ALWAYS or NEVER, a byte after
the lessons' (`PL_BYTES_XMAS`, 28 bytes; older preferences read as IN DECEMBER, and older builds ignore the byte). IN DECEMBER
asks the clock (`localtime`), unless `HVS_XMAS` (0 or 1) stands in for it; the harness sets `HVS_XMAS=0` unless given one, so
nothing it makes follows the calendar. It is worked out as CATACOMB starts (`crawl_enter`, before the art) and when HELP changes
it (`EVENT xmas <on> (help <choice>)` in the debug build). The title's HELP is a page of two rows: the lessons, and CHRISTMAS IN
THE CRYPT; W/S (the D-pad) chooses, E (A) changes, the row chosen in gold between marks. Nothing reads the flag yet.

Tested in the harness only: the dream's log (seeds 3 and 11, 600 s) the same as the build before line for line, but for the lines
that print a time taken; HELP scripted through all three choices; the sanitizers clean over that and a dream; `make smoke`.
The Windows and browser builds not compiled here (CI); touch's way through the two rows not tried.

## Open

- The hats approved ("Looks great!"), with the falling hat drawn taut and high (`media/sheets/christmas/hats_draft4.png`, `build/hatmock out.png`).
- Other creatures with a head and recorded eyes could take a hat the same way at no cost; only the skeletons, the rats and the
  merchant are asked for.

## Steps (proposed; each new piece of art as a sheet first)

0. The trees' and the hats' sheets approved (done).
1. The switch: the date's test, the HELP toggle, one flag the art and the game read (done).
2. Sheets: wreaths (each run's stone, lit and cold if events snuff them), presents by rank, snow tops and the snow layer.
3. The art in the game behind the flag; the dream's log unchanged with it off.
4. Trees in the generator (a budget, solid, lit) and in the World Editor (placed by hand, past the budget); side passages' trees.
5. The snow background layer in the World Editor and the side passages' text.
6. Checks: the sanitizers, the dream with the flag on, the browser and Windows builds.

## Log

- 28 November 2026: three tries at the trees on `claude/youthful-volta-ew4ys6` (`tools/treemock.c`): I and II plain (`first`),
  then III, the Ossuary Fir, and IV, the Mourning Yew, with more of the crypt; the owner liked the dressing but found the trees
  too geometric, so the third try keeps the dressing and gives the boughs ragged, clumped outlines. Waiting on the owner's look.
  Nothing in the game yet.
- 28 November 2026: the third try approved. The hats pinned from the eyes' record (`tools/hatmock.c`): every skeleton frame with a
  head, each rank's dressing, the rats, half size, the merchant, and the hat floating down after a fallen skeleton. Waiting on the
  owner's look.
- 28 November 2026: the owner turned down the first hats (they had a brim) and sent a photograph; the second try is a fur cuff, a
  slumping bag and a bouncing tail with its pompom, drawn as an overlay with room above the head. Waiting on the owner's look.
- 28 November 2026: the second hats approved; at the owner's word the falling hat's tail is now blown up above it until it lands
  (`hats_draft3.png`). Next: step 1, the switch.
- 28 November 2026: the lifted tail looked like a falling turkey (the owner); now the pompom goes higher and the whole bag follows it
  taut (`hats_draft4.png`).
- 28 November 2026: the falling hat approved ("Much, much better!"). Step 1 built: the switch, HELP's two rows, the harness
  pinned off the calendar. Next: step 2, the sheets for the wreaths, the presents and the snow.
- 28 November 2026: the wreaths' first sheet (`wreaths_draft1.png`). Waiting on the owner's look.
- 28 November 2026: at the owner's word the wreaths had a detail pass like the trees': rings of sprigs, ragged without
  (`wreaths_draft2.png`). Waiting on the owner's look, and on how the four are shared out.
- 28 November 2026: the wreaths approved ("Looks great"), shared out at random. The presents' first sheet
  (`presents_draft1.png`). Waiting on the owner's look.
- 28 November 2026: the presents' second sheet, more of the crypt (`presents_draft2.png`). Waiting on the owner's look.
- 28 November 2026: the presents approved ("Very well done!"). The snow's first sheet (`snow_draft1.png`). Waiting on the owner's
  look, and on which of the two layers (or both) and whether the ledges are snowed.
- 28 November 2026: the snow approved ("The above art looks incredible"): both layers, the ledges snowed. Every sheet of step 2 is
  approved: trees III and IV, the hats, the wreaths (at random), the presents, the snow. Next: step 3, the art in the game behind
  the switch, awaiting the owner's go-ahead on its order.
- 28 November 2026: step 3 in two parts (the owner). Part 1 begun: the wreaths in the game, harness only. Next: the presents.
- 28 November 2026: the presents in the game, harness only. Next: the snowed tops and ledges.
- 28 November 2026: the snowed tops and ledges in the game, harness only. Next: the hats.
- 28 November 2026: the hats in the game, harness only; part 1 of step 3 done. Next: part 2, the falling-snow layers and the trees.
- 28 November 2026: part 2 built (the trees in the crypt and the passages, both snow layers, the World Editor's side), tested lightly at
  the owner's word. Step 3 done. Left: the owner's hand on it, the balance weighed properly if wanted, a release.
- 29 November 2026: released as 1.0.0b21.14, "The Dead Keep Christmas", at the owner's word, with main's 1.0.0b21.13 merged in;
  CI built and smoke-tested the Windows and browser builds from the branch first.
- 29 November 2026: the World Editor republished (version 17) with Part 2's tools, its PLAY on a browser build of 1.0.0b21.14 (on the
  side passages' work branch, `claude/vibrant-knuth-bto34b`, merged from main). The tools not yet tried by the owner.
