# Paula's Revenge - bounce modes A / B / C (Production Workflow PW08, D4)

Owner PDF item 8 (PF-032); D4; CP12 review priority 2; CP13 review priority 1. Status at Checkpoint 14: **engine side implemented and
tested on Linux** (f8e1f4e, 45c5c4b); **GUI: POLAR proof of concept for review** (docs/design/production-workflow/PW08_bouncing/poc/),
not yet integrated in the app. Native: NOT RUN.

## 1. The three modes

| | A - processed, new instrument | B - raw + its processing, new instrument | C - replace in place |
|---|---|---|---|
| Rendered | the instrument's performance through its EQ, UTILITY and inserts (and what moves them) | its performance before its EQ, UTILITY and inserts | as B |
| Result | a new sample instrument, AS RECORDED (s3) | a new sample instrument, AS RECORDED, with the source's EQ, UTILITY, inserts (new effect ids; plug-in states copied) and MACRO knobs (routes aimed at its own inserts follow) | the instrument's slot becomes the raw bounce (AS RECORDED), keeping its EQ, UTILITY, inserts, MACROs, modulators and automation |
| Notes | unchanged (D4) | unchanged (D4) | the scope's notes of the instrument become one C-3 (s5); every other instrument's notes and every command stay |
| Original instrument | unchanged | unchanged | replaced (one undo step) - or, when it is used outside the scope, CLONE AND REMAP (s5) |
| Processing twice | never: nothing copied | never: the processing is only in the copy | never: the processing is only on the slot |

A hosted plug-in instrument is rendered into the sample; nothing makes it a second sound source (A / B: the source stays as it was, its
notes unchanged; C: the slot stops being a plug-in instrument).

## 2. What is bounced

- **Selected range**: a block, lines line0 .. line1, tracks track0 .. track1 (the highlight).
- **Instrument identity** (`onlyInstrument`): its notes only - a note on its tracks without a number counts as the instrument last set
  there. Another instrument's note on those tracks ends it there, as it does live (an OFF in the render).
- **A group** (`group`): the output of a group (after its inserts and fader), with every track routed into it, nested groups' too.
- **Scope**: the range's block. Song-wide scope is the scope check's job (s5), not a longer render.

## 3. Processing boundaries

| Stage | A | B / C render | Played back (AS RECORDED) |
|---|---|---|---|
| The voice (sample playback, the machine's voice model: 8-bit, stepped, band-limited steps) | in | in | **not again** |
| The Amiga side (L / R by Paula channel, SEP) | in | in | **not again** (centred; an instrument PAN still places it) |
| 8CH GRIT (a Paula channel's two tracks mixed into 8 bits) | in | in | **not again** |
| Instrument EQ, UTILITY | in | **out** | B / C: on the copy / slot |
| Instrument inserts (and what moves them) | in | **out** | B / C: on the copy / slot |
| Track strip (EQ, inserts, fader, sends), groups, returns, master | out unless "with the mixer" | out | applied live, as for any instrument |
| The machine's output stage (A500 / LED filter) | out | out | applied live once |

AS RECORDED (`Instrument::asRecorded`): set only by these modes. Its sample plays at full level, centred, straight (no 8-bit, stepped or
band-limited voice model, no 8CH GRIT, no 0.7 stereo law) and C-3 plays it at exactly its own rate. Without it, an ordinary sample instrument
would put the sides, the stereo law and the voice model on a second time (the planted control: 0.27 against the original). Saved in the
REQUIRED v43 chunk IREC, only when such an instrument exists (COMPAT-019).

## 4. Timing, tails, latency, automation

- **Render start**: the range's first line (C: the line of the instrument's first note in the scope - s5), with the tempo and speed in
  force there. **Render end**: the range's last line, then the tail until quiet (-90 dB for 1 s, at most 20 s; a cut tail is reported),
  then the quiet end trimmed (5 ms kept).
- **Plug-in latency trimming**: with the mixer, the stems are lined up with the master and the whole mixer's delay comes off the start;
  without, the plug-in instruments' delay on those tracks (unchanged since PR-AUD-025; bouncelive: first sound aligned, 0 difference).
- **Automation**: the block's lanes go into the render from the range's first line; a lane still moving at the range's end is followed
  to it (NEW-063). The lanes are read with the song's timing (NEW-062: legacy or corrected), offline as live.
- **Automation and modulation of the instrument's own effects** (`instrumentProcessingMoves`): A prints them; B does not copy them - they
  stay with the source and the copy's effects stay where they are set (listed before bouncing); C keeps them live on the slot, except a
  modulator started by the instrument's notes (ENV, MSEG, KEY, VELOCITY, a RETRIG LFO / STEPPER following its tracks): one note would start
  it once, so C reports it as a change (offer A instead).

## 5. C: the one note and the scope check

- **Where the note goes** (`oneNotePlace`): the line of the instrument's first note in the scope, on a track it plays on at that line where
  no other instrument has a note in the scope (nothing else cuts the bounce off). None: C can't keep the performance - A or B instead.
- **The replacement** (`replaceScopeWithOneNote`): its notes on that track go; on its other tracks they become OFFs (they cut what rang
  there, as its notes did); notes after the scope that took their instrument from one taken out get it written out (they keep playing it).
- **The scope check** (`instrumentOutsideScope`): notes in other blocks, elsewhere in this block, LAYER, PHRASES, other instruments'
  tables that play it, and how many song positions play the block; plus C's changes (s4). Anything found: CLONE AND REMAP (a new
  instrument for this range only - the original and the other parts untouched) or REPLACE EVERYWHERE with the parts listed.

## 6. Options

- **Normalisation**: OFF, or the peak to a level (e.g. -0.3 dBFS); the gain applied is reported.
- **Output sample rate**: the session's (no resampling on playback); **channel count**: stereo, mono when both sides match.
- **Progress and cancellation**: reported after each 1024-sample piece; CANCEL stops at once and makes nothing.
- **Rendering**: away from the playing sound (its own Player on a copy of the song).

## 7. Stems (whole-song export) - so nothing is imported twice

A track or group whose sound is also in a group's file says so in its name ("02 TRACK 2 - IN GROUP 1.wav", "21 GROUP 2 - IN GROUP 1.wav");
with any group's file, "00 STEMS GUIDE.txt" lists the files that add up to the mix (tested: summed against the master, 2.4e-7 on 24-bit
files) and those already inside a group (planted: adding them too doubles - caught). Songs without groups: names and files as before.

## 8. Validation (Linux, Checkpoint 14)

| Check | Result |
|---|---|
| One instrument alone on a mixed track = the song with the other's notes ending it | 0 |
| Raw = the instrument without its EQ / DRIVE | 0 |
| A / B / C in the whole song against the original (clean model) | 4.2e-5 / 1.3e-4 / 1.3e-4 (16-bit sample) |
| A / B / C (heritage: A500, 8-bit, 8CH GRIT) | 3.6e-5 / 3.0e-5 / 3.0e-5 |
| Planted: an ordinary sample (no AS RECORDED); B with the processing twice | 0.27; 0.75-0.79 - caught |
| Scope check, the one note's place, notes after the scope keep their instrument, what moves its effects | right |
| Group bounce (its fader in it); NORMALISE -0.3 dBFS; progress rising to 1; CANCEL | right; 0.9661; yes; nothing made |
| IREC: only when used, read back, played the same, older reader refuses, damaged 6 / 6 | yes |
| Heritage references | 152 / 152, 0 changed |

Not yet: the final GUI (after the POC's review), multi-lane export of a range to files, hosted plug-in instruments and high-latency effects
in the A / B / C comparisons (the engine paths are the bouncelive ones), save / reopen of a C replacement in the app (the file side is
COMPAT-019).
