# Paula's Revenge — Test Build 6: owner testing checklist (incremental)

For the consolidated Test Build 6 candidate (`BETA_3_1_TB6_CANDIDATE.md`), once it has been reviewed and packaged. Only what is
new, changed or directly affected; what earlier builds' testing accepted is not repeated (owner policy, 10 Dec 2026). Test on the
Mac first; Windows only once its gates pass (NEW-043, ASIO). Keep Test Build 5 installed as the fallback. Each line: what to do,
then what you should hear or see. Mark PASS / FAIL / NOTE.

## What's new
TABLE: 18 new TABLE commands (per song: NEW CMDS), 512 factory tables and a preset browser. Effects: every built-in effect in the
same knob design (12 units); SMOOTH FX MOVES (modulated effects glide instead of stepping); new controls on COMP, CHORUS, FLANGER,
PHASER, FREQ SHIFTER; a GAIN REDUCTION meter; 512 factory FX presets and a browser. Modulation: 32 modulators (two banks of 16),
ENV and MSEG sources, more LFO / STEPPER settings, modulation sections inside each effect, BYPASS; the TREMOLO's rhythmic GATE.
Corrections: NEW-047, NEW-048.

## TABLE
1. **NEW CMDS on a new song.** New song, an instrument's TABLE: NEW CMDS is on. Row 1 `037`, row 2 `>01`; hold a note. →
   A fast arpeggio (note, +3, +7). Old song from Test Build 5 with a table: NEW CMDS off, the table sounds exactly as before.
2. **Glide and vibrato.** Row 1 NOTE 0, row 2 NOTE +12 with `G06`, row 3 `448`, `>03` beside it. → The note bends up an octave over
   six ticks, then a steady vibrato.
3. **NEW-048 (correction).** A table with a `G` (or `4xy` / `7xy`) row followed by plain rows. → After the bend the pitch stays
   steady: no jumping up and down on the following rows.
4. **Probability and random.** A row with `K40`; another with `X05`. → The K row plays about a quarter of the time; X05 moves the
   note within 5 semitones; the same song plays the same way each time it starts.
5. **TABLE presets.** TABLE page, PRESETS…: type "arp", pick a category, LOAD one. → The table appears and plays; UNDO puts the
   old one back. SAVE AS MINE, then find it under MINE; DELETE MINE removes it.
6. **Bank slot safety.** TABLE BANK view, a slot that already holds rows, PRESETS… → LOAD asks REPLACE first; an empty slot takes
   the preset and its name.
7. **NEW-047 (correction).** From the TABLE page open MIXER. → The mixer is drawn normally (not blank).

## Effects
8. **Knob design.** Open a few effects (FILTER, VAST, TAPE ECHO, TREMOLO). → Every effect's dials are the same size and layout style;
   nothing overlaps at 1440 x 940 or 1280 x 800.
9. **SMOOTH FX MOVES.** New song: an LFO (fast, square) on a FILTER's CUTOFF, then on a DELAY's MIX. → Smooth stepping, no zipper or
   clicks; turn SMOOTH FX MOVES off (under the modulators' list) → the older, steppier sound. A Test Build 5 song with modulated
   effects opens with it off and sounds as before.
10. **What must not change.** Modulate TAPE ECHO's TIME, WOW, WEAR and DRIVE's BITS / RATE. → Pitch bends, wobble and crunch exactly as
    before (character kept).
11. **COMP.** DETECT RMS, KNEE up, SC FILTER on a bass-heavy track. → The GAIN REDUCTION meter moves with the compression; SC FILTER
    on stops the bass pumping a quieter part.
12. **SYNC.** CHORUS, FLANGER, PHASER: SYNC on, RATE 1/4, change the song's BPM. → The sweep follows the tempo.
13. **RING CARRIER.** FREQ SHIFTER in RING, CARRIER SINE / TRIANGLE / SQUARE. → Sine smooth, triangle and square brighter; no harsh
    fizz on high notes.
14. **FX presets.** On an effect, PRESETS…: search "dub", AUDITION a few while the song plays, CLOSE. → Each is heard in place; CLOSE
    puts the slot back exactly. LOAD one marked +1 MODULATOR → it loads into a free modulator (the status line says which). With
    all 32 modulators in use → the effect loads, a notice says the movement was not added, nothing else changes.

## Modulation
15. **32 modulators.** MODULATION page: 1-16 / 17-32. → Each bank shows its own 16 and how many are in use; a modulator in 17-32
    saves and reloads.
16. **Effect modulation sections.** On an effect: LFO 1 / LFO 2 / ENV 1 / ENV 2 / FOLLOWER / STEP. → Each graph matches what you hear;
    BYPASS stops the movement and keeps the routes.
17. **ENV / MSEG.** ENV 1 on a FILTER (a track's notes), ADSR then MSEG with a drawn shape. → The filter follows each note's envelope.
18. **TREMOLO GATE.** TREMOLO, GATE LOOP, 16 steps, draw a pattern in GATE STEPS, SWING up. → A rhythmic chop in time; RETRIG
    restarts it on each note; SMOOTH softens the edges.

## Songs
19. **Compatibility.** Save a song that uses any of the above, then open it in Test Build 5. → Test Build 5 refuses it with its
    message (newer format). Save a song that uses none of it → Test Build 5 opens it.

Failures go into the beta feedback register with the step number.
