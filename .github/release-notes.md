The Dead Keep Christmas: the fourteenth point release of the twenty-first beta of **HAUNTED.EXE**, a Halloween screensaver for Windows in real VGA modes: a possessed 486 PC (HAUNT.EXE) and a Wolfenstein-style crypt crawl (CATACOMB) that you can take over and play by holding **H**, or any button on a game controller, for three seconds.

Through December the crypt keeps Christmas, in its own way.

### Before you upgrade

Your saves carry over and still load; nothing in them changes. Your settings are as they were, with one more kept beside them: how Christmas comes (below). A copy of your saves costs a moment; from a Command Prompt:

```
reg export "HKCU\Software\HalloweenVGASaver" "%USERPROFILE%\Desktop\haunted-saves-backup.reg"
```

### New in this release

**Christmas in the crypt.** From the first of December to the last, by your computer's clock, CATACOMB is dressed for the season. It is an accent, not a new game: the dead are as they were, and so are the levels but for a tree or two.

- Every wall torch is a wreath with a candle burning in its middle, giving the same light: holly; yew threaded with finger bones and a little skull; iron and pine; or frosted and hung with bone beads, at random sconce by sconce. Events gutter and snuff them as they did the torches.
- The gold lies as presents, a pile for each rank of it, bigger and more of them as it rises, wrapped in the crypt's own papers and tied in ribbon, chain or black lace: coffins, a reliquary, wax seals pressed with a skull, a dark rose.
- The skeletons, their guards and the knights wear Santa hats. Struck down, a skeleton's hat floats down after it, its tail flying, and stays on its bones. The merchant wears one between her ears, and the rats in the side passages wear little ones.
- Two trees stand in each level's rooms, candlelit and solid: the Ossuary Fir, rising from a heap of skulls, and the Mourning Yew, cobwebbed in a carved reliquary. None in the shop, a pocket or a boss's level.
- In the side passages the moss on the blocks is snow, the ledges carry it, and icicles hang.

**When it comes.** On through December, off the rest of the year. To see it now, or never: the title screen's HELP has a second row, CHRISTMAS IN THE CRYPT, which goes IN DECEMBER, ALWAYS or NEVER (W and S choose the row, E changes it). The choice is kept.

**For the World Editor.** Trees can be laid by hand on a drawn level, as two more lights; they stand only while Christmas is on, and as many as you like. A side passage can have falling snow, over its back wall or through it broken onto a night sky, in any month, and trees of its own, which stand only at Christmas.

### What has been tested

Nobody has played this by hand. Everything is tested in the test harness only: nothing has been run under Wine, and the Windows and browser builds were compiled and smoke-tested by GitHub Actions and by nothing else.

Every picture is drawn by the same code that drew the sheets the author approved, and matches them to the pixel. With Christmas off, the game logs the same lines as the build before, to the line. With it on, nothing the dead or the dream do changes but for the trees, which are solid: the testing was kept light at the author's word, so how the trees bear on the dream was looked at on two seeds only, where it went about as far and died about as often as without them, which two seeds cannot tell apart from chance. It ran clean under AddressSanitizer and UBSan, with Christmas on, in the crypt and in a passage.
