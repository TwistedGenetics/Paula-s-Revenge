# Item 51 (PG-042, POLAR) - long track names in 16 CH

Status: implemented on `pw/programme` (after Checkpoint 6), Linux-tested. Native: NOT RUN. Owner testing pending.

- Before: the owner's picture `../../original/p17_51_16_channel_track_names.png` - in 16 CH a name that didn't fit whole was left out
  (only the track's number showed).
- After: `after_item51_16ch_2560x1440.png`, `after_item51_16ch_1440x940.png` - names of their own: the selected track's (and a hovered
  track's) long name scrolls - a pause at its start, slowly (28 units a second) to its end, a pause, its start again - the others show
  their start cut with ".." where at least two letters fit (at 1440 x 940 a 16 CH name row holds about two or three, so there most stay
  left out, as before). Names that fit, and "TRACK n", as before. The header's tooltip has the whole name. Only the header is redrawn,
  and only while a name scrolls (no continuous animation of every name). Other views and skins: as before.
