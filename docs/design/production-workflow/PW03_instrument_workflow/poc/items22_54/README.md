# Items 22 + 54 - instrument usage and activity (POLAR proof of concept)

Status: implemented on `pw/programme` (Checkpoint 6), Linux-tested. **Owner approval before final integration** (the brief asks for a
POLAR proof first). Native: NOT RUN.

## Before
`../../../PW02_polar_interface/poc/items44_53_56/after_items44_53_56_1440x940.png` (Checkpoint 5, the same song and window): the
INSTRUMENTS rows show the number, name and waveform only; no track header is marked.

## After
- `after_items22_54_1440x940.png`, `after_items22_54_2056x1224.png`: instrument 01 selected while the song plays.
- `after_items22_54_banks_1440x940.png`: 16 tracks, 01 also on track 12 - the bank 9-16 is outlined.

## The five states (concept D; PW CP2 review s9), kept apart
| State | Where | How it shows |
|---|---|---|
| Selected | the row | the raised row, as before |
| Used anywhere in the song | the row's numbers; the headers | the tracks that play it (every block, as PURGE UNUSED INSTRUMENTS counts); "-" when none. The selected instrument's track headers - and with banks, the banks holding them - are outlined in the accent colour |
| Used in this block | the row's numbers | the numbers of this block's tracks bright, the others dim |
| Triggered | the lamp | a ring in the hot colour for 120 ms after a note of it starts (a muted track's or a volume-0 note too) |
| Sounding | the lamp | filled in the accent while its sound comes out on a heard track, as you hear it (VDC clock) |

"Sounding" is measured on what the Player renders for that instrument (above -70 dBFS, after the mute) - never counted from note-ons:
a volume-0 note, a muted track, a finished one-shot and a release tail are told apart. A plug-in instrument sounds by its own output.
The tooltip of each row spells it out. Other skins: unchanged (no status zone, no outline, no tooltip).

## Tests
- Engine `PRV_ONLY=activity`: usage (song / block / TABLE command / LAYER), triggered vs sounding (looped note to its OFF, one-shot
  end, volume 0, muted track, built-in synth, keys), a reader on another thread while it renders (also under ASan and TSan).
  Planted control `PRV_PLANT_ACTIVITY=counter` (SOUNDING from note-ons) fails 4 checks.
- ui2_test PW: outline on track 1's header and not on track 3's (pixels), the bank 9-16 outlined (pixels), the rows' tooltips, the
  states while playing, MUTATOR unchanged.
