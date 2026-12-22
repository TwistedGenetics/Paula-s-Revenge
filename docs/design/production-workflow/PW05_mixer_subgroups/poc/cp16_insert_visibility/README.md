# CP15 review s2 - insert visibility (PW Checkpoint 16)

`gui_audit <out> 22` with `GA_PW15=<prefix> GA_STILL=1 GA_SIZE=<w>x<h>`: `cp15_*` = Checkpoint 15's strips (3 inserts and `+5` at every
size: the rows scaled with the window, so a larger window showed the same 3); `cp16_*` = Checkpoint 16 - adaptive rows: all 8 inserts on
every strip in 1-8, 9-16 and ALL 16 at 1280 x 800, 1440 x 940, 2056 x 1224 and 2560 x 1440, G1-G8 kept under PAN (the returns' too),
the fader at least 45 units (ui2_test: 119 / 139 / 182 / 209 px shortest fader; rows 24 / 28 / 36 / 44 px); every strip's EQ key; METER
in the header (item 39). `cp16_groups_*`: the GROUPS view at the same sizes. `+n` remains for less room (A+ zoom, a short window).
Provisional pending owner review.
