# PLAN-spellfx: the spells given some punch

The owner found the spells' particles dull and asked for ideas for each of the six elements; they approved all of them, a
shake of the view with a setting to take it away, and the ultimates too, and asked that testing be kept short.

## What was there

The charge by the hand was each element's own (`render_charge`, `draw/hand.c`). In flight a bolt was one sprite flipping
two frames; on a hit nearly everything made the same orange puff (`SP_BOOM1..3`), or nothing (frost, the spear, wisps).

## What each now does

| Element | In flight | Where it strikes | What it leaves |
|---|---|---|---|
| FLAME (Fire Bolt, Hellfire, Firewall's spirits) | embers falling off behind, now and then a spark | a star, a ring of embers arcing down and guttering on the floor, sparks; Hellfire twice over, a frame's flash and heat shimmering a second | soot on the stone, glowing a moment; Hellfire's on the floor |
| FROST (Frost Shard, Winter's Lance) | frost hanging where it passed, glittering | it shatters: a white star a frame, splinters that bounce once on the floor | rime feathered over the stone |
| LIGHT (Lightning, Amperage) | the orb's threads crackling | jagged sparks, forks off the bolt snapping off, the struck one picked out a frame or two; a frame's flash from the hand | a small burn, gold cracks fading |
| POISON (Blight Flask) | drips off the glass | the glass in pieces, heavy gobs falling slow and sticking; bubbles rising off its pools and popping | a stain on the floor |
| SPIRIT (Soul Drain, Seeker Wisps) | the wisps' ghost-trail, curling; the drain's motes drawn home along its thread | a puff, drifting up like smoke | |
| PHYSICAL (Bone Spear, the Ballista, splinters) | a tight pale wake, a little dust; the view kicks as it goes | chips that bounce, stone dust, a short sharp shake | the spear standing in the stone a second, shuddering, then crumbling; cracks |

The hand kicks as each leaves it, each element its own way (bone hard back, the flask a toss, lightning a jitter).

## How it is built

- `src/crawl/game/spellfx.c`: `SPX`, its particles (640, round and round), marks (24) and spears (6). `fx_watch`, called after
  `update_shots`, compares the shots, beams and splashes with the step before and so sees a cast, a hit, a pierce, a beam
  begun, the flask's burst. It writes only `SPX`, which nothing of the game reads and nothing saves, on its own random
  numbers. The game's simulation is not touched: the dream's log is the build before's, line for line (below).
- `src/crawl/draw/spellfx.c`: `render_spellfx` after the beams, kept behind walls by `zbuf`; marks as points on the wall's
  plane, kept to their own face; `fx_post` after the hand (the shimmer and the flash); `fx_shake_ang`, `fx_shake_up` into
  `crawl_render`'s angle and horizon. The hand's kick in `render_hand`; the struck one's `DR_BRIGHT | DR_EDGE` in
  `render_sprites`.
- The setting: HELP's third row, THE SPELLS' DISPLAY: FULL, GENTLE: NO FLASH, NO SHAKE (the particles and the hand's kick
  kept; no flash, star of white, shimmer, shake or struck one picked out), PLAIN: AS THEY WERE. `PL.fx`, byte 28 of the
  preferences (`PL_BYTES_FX` 29); an older build reads past it and writes 28, which comes back FULL. `HVS_SPELLFX=0..2`
  stands in for it in the harness.

## Testing (harness only)

- The dream, seeds 3 and 11, 600 s each, `CRAWL_RUNID=7`, against the build before in a worktree: the logs the same line for
  line (2,616 and 2,615 lines).
- Frames of each element cast by a scripted person (`CRAWL_LEVEL=3 CRAWL_GEAR=3 CRAWL_ALIGN=111111 CRAWL_MEET=0`, take over
  at 21.5 s, a spell's key, a click at 28 s), at a bat and down the corridor, and turned to the wall:
  `media/sheets/spellfx/`. The ultimates (`CRAWL_ALIGN=zczccz CRAWL_FREECAST=1`, the spell held 1.3 s): Firewall, Winter's Lance, Amperage, the Plague Pit, Soul Tether and the Ballista seen in frames (`ultimates.png`). Hellfire and the Seeker Wisps not yet (they are spells of their own, not in the slots `CRAWL_GEAR` fills).
- `make asan`, the dream for 300 s (seed 5, frames drawn twice a second), `ASAN_OPTIONS=detect_leaks=0`: clean.
- Not played by hand; not run under Wine; the HELP row not looked at in a frame.

## Log

- **Session 1 (29 November 2026).** Ideas put to the owner and all approved; built as above; first sheets made for the
  owner. Left: the owner's look and their refinements; frames of the ultimates; HELP's row seen; the README and the page at
  release.
- **Session 1, later.** The owner asked for them bigger and to see the ultimates. Particles drawn about two thirds larger
  (`0.03` of a cell's pixels, up to 4), each burst 1.6 times fuller (`FX_MORE`), trails 1.4 times thicker, streaks and stars
  longer, marks 1.6 times wider and denser, the shake 1.4 times; cracks kept thin (lightning's had filled to a gold blot).
  `CRAWL_FREECAST=1` (debug) added so the ultimates can be cast in the harness. The dream's log on seed 3 still the build
  before's. Sheets: `elements_bigger.png`, `ultimates.png`.
- **Session 1, end.** The owner approved the effects as they stand in `elements_bigger.png` and `ultimates.png` and asked
  that they stay on this branch for now: not on main, not released. Left: the owner's hand on them; Hellfire and the wisps
  seen in frames; HELP's row seen; at release, the README, the page and the notes.
