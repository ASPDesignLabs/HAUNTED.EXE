Where Am I: the thirteenth point release of the twenty-first beta of **HAUNTED.EXE**, a Halloween screensaver for Windows in real VGA modes: a possessed 486 PC (HAUNT.EXE) and a Wolfenstein-style crypt crawl (CATACOMB) that you can take over and play by holding **H**, or any button on a game controller, for three seconds.

The first side passage is in the crypt, and the passages have panels of their own.

### Before you upgrade

Your saves carry over and still load. The ledger gains a section for three new kinds of the dead; an older save reads as having met none of them. The settings are as they were. A copy of your saves costs a moment; from a Command Prompt:

```
reg export "HKCU\Software\HalloweenVGASaver" "%USERPROFILE%\Desktop\haunted-saves-backup.reg"
```

### New in this release

**A side passage in the crypt.** Level 2 of the first run is redrawn: wider, with a back room behind a barred door that opens from the inside, a second secret east of the ice and eight lights hung. Two doorways in it lead into *WhereAmI*, a passage drawn by the author: the way in is in the secret's alcove, its first goal lets you out into the back room, and its second, in a sealed room of chests, brings you out where you went in.

**The passage's own panels.** A passage no longer has the crypt's bar along the bottom. Panels float over the top of the view instead. At the left are your class, your figure's face, your lives, the spell in hand and your gold, then health in red (what you just lost shows darker red behind it, fading slowly), spirit, and experience, purple filling yellow. At the right, mirrored, is whatever of the dead you are looking at, have struck or were struck by: its name, its face and its health.

**For the passages to come.** None of these is in a level yet. Each can be walked in the browser at [play/?side=0](https://aspdesignlabs.github.io/HAUNTED.EXE/play/?side=0) to `?side=6`, `?side=6` being the builder's kit, and the World Editor can draw all of them:

- Slopes at four grades, on floors and hanging from roofs. They are slower uphill and quicker down; you slide if you stand still on the steeper ones.
- Spikes pointing down, left and right, and a spiked block that hurts from every side.
- Rats, and spiderlings that keep to the stone round every corner and drop from roofs.
- Three new kinds of the dead: the skull hopper, the bile leech under its pool, and the coin crab, which lies as a coin until you come near and then runs for it, caught for its gold.
- The builder's kit: wet slate, cobweb, chains, springboards, cracked masonry, bell stones and their bell, ghost stone, presses, sarcophagi and belts.

### What has been tested

Nobody has played this by hand. Everything is tested in the test harness only: nothing has been run under Wine, and the Windows build was compiled and smoke-tested by GitHub Actions and by nothing else. The browser build was also run in a headless Chromium.

In the harness the dream went through *WhereAmI* on sixteen seeds, never hurt and never losing a life. A scripted person walked every slope and was hurt by every kind of spike, and tried each piece of the kit. Rats and spiderlings ran the slopes, and the crab ran and was caught in a passage and in the crypt. The crypt's own dream through the redrawn level 2, on eight seeds, died twice where the build before died nine times, both deaths on later levels where chance has more to do with it than the change. The dream does not find *WhereAmI*, because both doorways are behind things it does not open, and it has not been taught the kit. A spiked block two tiles high stops it. Where none of this is, the game logged the same lines as the build before, to the line, and ran clean under AddressSanitizer and UBSan.
