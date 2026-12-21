# Items 46 and 11 (POLAR) - NOTES beside EDIT; one track name for the pattern and the mixer

Status: implemented on `pw/programme` (Checkpoint 6), Linux-tested. Native: NOT RUN. Owner testing pending.

## Item 46 (PG-041) - NOTES
- Before: `../items44_53_56/after_items44_53_56_1440x940.png` (Checkpoint 5): the sequence panel's lower row ends at EDIT.
- After: `after_item46_1440x940.png`, `after_item46_2056x1224.png` - NOTES beside EDIT. It opens SONG NOTES (PF-021: the same page as
  the main menu's SONG NOTES, kept in the song), lit while it is open; again closes it. BUGS & REQUESTS stays separate.
- Where the row has no room (1024 x 700), SONG NOTES leads EDIT's menu instead (tested).

## Item 11 (PG-030) - shared track names
- Before: `docs/engineering/evidence/tb4_2026-12-11/fu5/tb4_fu5_mixer_polar.png`: the strips say TRK 1, TRK 2...
- After: `after_item11_mixer_names_1440x940.png` - tracks 1, 2 and 4 named in the song show AMEN, REESE, STABS; the others TRK n.
- One name: the song's track name (the pattern header's). A click on a strip's name picks the track; a double-click types its name
  there (one undo; the pattern's header shows it at once); EQ opens the channel. MUTATOR and the retro skins: as before (a click opens
  the channel).

## Item 37 (PG-038) - the recording track
- Before: `../items44_53_56/after_items44_53_56_1440x940.png` - with EDIT on, only the pattern's edge and the cursor showed it.
- After: `after_item37_recording_1440x940.png` (steady, for the picture) - EDIT on, track 3 being recorded: a red outline round its
  header and column, over the edit-mode edge; flashing once a second unless set steady (right-click EDIT: RECORDING TRACK OUTLINE).
  Apart from the cursor (cyan), MUTE and SOLO; none in MUTATOR or the retro skins.
