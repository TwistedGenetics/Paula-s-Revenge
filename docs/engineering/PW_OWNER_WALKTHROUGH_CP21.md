# Owner walkthrough and checklist - CP21 (instrument workflow)

For the build that carries CP21 (pw.4, once it is authorised). Only what is new or changed; earlier items are not tested again.
Use POLAR. Each test: what to do, and what you should see. Mark PASS / FAIL / SKIP with a note.

## What's new

- **POLY / MONO** on PARAMS (the right of the VOL ENVELOPE heading): MONO stops an instrument's tails overlapping.
- **OUT** in VOLUME, beside VOL: the level leaving the instrument after its EQ and effects. VOL still drives the effects.
- **SOLO** beside LOOP in INSTRUMENTS: hear one instrument wherever it plays, without the mixer.
- **REPLACE - KEEP SETTINGS...** (an instrument's right-click and MORE): another sound in its place, its settings kept.
- **AUTO** note triggers: an effect's envelope or LFO on an instrument follows that instrument's notes, and the keys while you play it.

## Checklist

| # | Test | Expected result |
|---|---|---|
| 1 | Pick a bass with a long release on two tracks (or play two keys). PARAMS: click POLY | It reads MONO; each new note cuts the one before (a short fade, no click); POLY again: tails overlap as before; UNDO takes one step |
| 2 | Save, close and reopen a song with a MONO instrument | Still MONO |
| 3 | An instrument with a DRIVE or COMPRESSOR insert: set VOL to 10, then back, and set OUT to -12 DB instead | VOL changes how hard the effect works (the character); OUT turns the result down without changing it; the track meter follows OUT |
| 4 | OUT down to the bottom | -INF: silent (with 8CH GRIT on, a faint trace can stay on the track sharing its Paula channel - VOL 0 or ON off silences it) |
| 5 | Open an older song | Plays exactly as before (every OUT 0.0 DB) |
| 6 | Click SOLO on an instrument used on several tracks, with sends to a reverb | Only it is heard, on every track, with its reverb; the other rows are dimmed and its row says SOLO; no click |
| 7 | While soloed, play another instrument on the keys | Silent (soloed out); play the soloed one: heard |
| 8 | Click SOLO again; then CMD-click two instruments | SOLO off - everything back mid-note; CMD: both soloed |
| 9 | Solo track 3 in the mixer, then SOLO an instrument on track 5 | The instrument is heard (the mixer SOLO waits); SOLO it off: track 3 alone again |
| 10 | Right-click an instrument with EQ, effects and an envelope: REPLACE - KEEP SETTINGS... > A BUILT-IN SYNTH... > TG 101 | It is a TG 101 with the same VOL, OUT, envelopes, EQ and effects; the pattern still plays it; the status line says what didn't carry over |
| 11 | The same with A SAMPLE FILE... | The chooser opens where the old sample came from; the sample replaces the sound, settings kept |
| 12 | UNDO, then REDO | The old instrument back as it was; REDO replaces it again |
| 13 | An instrument with an automation lane on one of its synth's own controls: replace it with a sample | The lane is kept but BYPASSED (grey star), as the status line says |
| 14 | FX page of an instrument's insert: add ENV 1 to a control | Its trigger key reads AUTO: 01 |
| 15 | Play the instrument from the computer keyboard or MIDI | The envelope moves the control with each key (it didn't before) |
| 16 | Put the instrument on two tracks and play the song | Both tracks' notes trigger the envelope; another instrument's notes don't |
| 17 | Key menu WHOSE NOTES TRIGGER IT?: pick NOTES FROM TRACK 1 | As before: only track 1's notes; AUTO again from the same menu |
| 18 | Open a song saved before this build with an envelope on TRACK n or ANY TRACK | Plays exactly as before |
