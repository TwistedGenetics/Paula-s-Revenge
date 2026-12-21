# Item 10 - 8 inserts per mixer channel, 4 per instrument (mixer stage 6) - and group SOLO (stage 9)

Status: implemented on `pw/programme` (Checkpoint 11), Linux-tested. Native: NOT RUN. Owner testing pending. POLAR.

Before: `../groups/after_mixer_with_key_*.png` and `../groups/after_groups_page_*.png` (Checkpoint 9 - 3 inserts, no group inserts or SOLO).

The scene: the stage-5 song (AMEN and KICK into DRUMS, DRUMS into BUS, REESE into BASS, muted) playing, with effects in the new slots -
track 1 (AMEN) inserts 1, 2, 5 and 8 (8 automated: **A**; 2 modulated: **M**), track 2 (KICK) all 8, DRUMS inserts 1 and 6, return A insert 4,
master insert 7, instrument 01 insert 4.

- `after_1_mixer_*.png` (1280 x 800, 1440 x 940, 1920 x 1200, 2560 x 1440): each strip shows as many inserts as fit with a fader at least
  5 rows tall (5 at 1440 x 940, 6 at 2560 x 1440, 4 at 1920 x 1200), then **+n** - lit, with the count, when hidden inserts hold effects
  (AMEN "+3 (1)": its 8th). A window tall enough shows all 8 and no key (1440 x 1500 in the tests).
- `after_2_mixer_all8_*.png`: **+n** pressed - every strip shows all 8 together (the faders stay level); the sends and pan step aside
  where the fader would otherwise vanish; **LESS** folds them.
- `after_3_groups_*.png`: the GROUPS page - each group's inserts in a column beside its fader (as many as fit, and +n), MUTE | SOLO
  (stage 9; DRUMS soloed here: AMEN and KICK heard, REESE not - BASS's meter dark, BUS's lit).
- `after_4_groups_all8_*.png`: +n pressed - all 8 on every group strip, the balance and sends stepping aside; LESS folds them.
- `after_5_channel_trk1_*.png`: a track's channel page - its 8 inserts (two columns where 8 rows don't fit), A / M marks.
- `after_6_instrument_fx4_*.png`: an instrument's effect page on its 4th insert.

Every insert key: click opens its effect, SHIFT-click bypasses, right-click the shared FX-slot menu (copy / cut / paste / duplicate /
presets / clear its automation or modulation). The marks: **A** automated (a lane or an AUTO knob on that effect), **M** modulated.
