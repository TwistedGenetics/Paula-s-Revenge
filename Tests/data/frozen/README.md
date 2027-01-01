# Song files written by the delivered builds (NEW-014, PW.15)
Each was written on Linux by the `Source/SongFile.cpp` of the build itself, never by today's. `engine.pw15` reads each one and writes it again: the same song, the same bytes. Never written again; one is added when a build adds a song level.

| File | Written by | Holds |
|---|---|---|
| frozen_43.prv | PW.8 `f1d1951` | groups, sends, an insert, track names, notes, a VOL ENVELOPE |
| frozen_44.prv | PW.9 `8492a9e` | + FADE OUT, REVERB THROW |
| frozen_45.prv | PW.11 `7584661` | + late notes in the corrected timing, a Drum Lab |
| frozen_46.prv | PW.12 `48feb75` | + a one-bar pattern, a roll over several steps |
| frozen_47.prv | PW.13 `fdd1eb0` | + FOLLOW SONG GROOVE, a long fading roll |
| frozen_48.prv | PW.14 `cd074f5` | + ANTI-CLICK, 8CH GRIT corrected |
| frozen_49.prv | PW.15 | + NOTE RELEASE |

## Every older format (NEW-014, PW.16)
`old/v01.prv` to `old/v42.prv` (not 37): one song file for each format, written by the last commit of that format, compiled from this repository's history (commits: docs/engineering/evidence/pw16/old_formats.md). Beside each, `vNN.txt`: what that
build's own reader read back from it. `engine.pw16` opens each one with today's reader and compares every value, saves it, opens it again, and plays it. 38 to 42 hold what each was made for: track names, notes, the TABLE BANK, the new TABLE commands, the MORPH FILTER's LFO SHAPE. Format 37's is `golden_v37.prv`. Never written again.
