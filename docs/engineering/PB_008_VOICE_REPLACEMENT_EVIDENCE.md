# PB-008 — sample clicks when a sound is stopped or replaced: root cause, measurements, study prototype

9 December 2026 (Beta 3.1, checkpoint 3). Written by engineering (Claude). **Nothing in the app's sound has been changed.**
The release tail measured here exists in the player only as a study switch that is off, is not reachable from the app, and
leaves the 152 heritage reference renders unchanged (checked: 152 cases, 0 changed). Whether any of it goes into the product
is for DSP-Lab's review and the owner's decision. Engineering's measurements are not a verification of themselves.

The owner's findings this answers (Checkpoint 2 review): clicks when stopping or changing samples while auditioning;
switching the instrument envelope on removes the audition click; clicks when samples overlap or retrigger on one sequencer
channel **even with the envelope on**; none of it in Ableton. Instruction: *do not assume that the incoming sample attack is
the cause.*

## 1. Root cause

The owner's reading is right: **the click is the old sound ending, not the new one starting.**

| Where | What the code does today | Envelope ON helps? |
|---|---|---|
| Sequencer: a note on a track whose sample still sounds | The track has one sample voice. The new note takes it over at once: the old sample stops at whatever value it had, with no release. The amp envelope is restarted from zero for the new note. | **No.** The envelope belongs to the voice; restarting it is part of the cut. Measured identical with it on or off. |
| Sequencer: note-off | Envelope OFF: the voice is switched off on the spot ("classic tracker: OFF cuts"). Envelope ON: its release runs. | Yes (clean with it on). |
| Sequencer: ECx cut, STOP, all-notes-off | Volume to 0 / voice off on the spot. | No. |
| Playing an instrument from the keyboard (audition), key released | As note-off: cut when the envelope is off, release when on. | **Yes** — this is the owner's "enabling the envelope removes the audition click". |
| Keyboard audition, more notes than the 4 audition voices | The oldest voice is wiped and reused. | No. |
| Sample browser and sample editor audition: stop, another sample, pause | A separate small player with no instrument and no envelope. It stops, or swaps to the new sample, on the spot. **There is no fade anywhere on this path.** | Not applicable: there is no envelope there. |
| Instrument switched off while sounding | The one place with a fade already: 5 ms, linear. | — |

So the sequencer **does** forcibly replace an active sample voice without letting a release finish — in every model,
CLEAN included — and the envelope cannot prevent it. Ableton's Simpler, by contrast, fades a voice it takes over; that is
the difference the owner hears. (That statement about Simpler is from general knowledge of how it behaves, not from a
measurement here: see section 6.)

On the Amiga and Akai models a hard cut on retrigger is what the machines did, and is part of the protected heritage
playback. CLEAN is not a heritage model.

## 2. Source findings

`Source/engine/Player.cpp` / `Player.h` (unchanged since Private Beta 1 in these paths):

- `voices[kVoices]`, `kVoices = kMaxTracks + kJamVoices (4)`: **one sample voice per track**, four for keyboard audition.
- `triggerNoteInner`: reuses the track's voice for the new note; `startShaping` puts the amp envelope back to stage 1, level 0.
- `releaseVoice`: `if (! in.volEnv.on) { v.active = false; return; }   // classic tracker: OFF cuts` — otherwise the release stage.
- `jamNoteOn`: round-robin over the four audition voices, `v = Voice{}` (a wiped voice: a hard steal).
- `jamAllOff`, `stop()`: `active = false`.
- `fadeOut / fadeLen`: a 5 ms linear fade, used only when an instrument is switched off.
- STEPPED Paula models render every level change as a band-limited step (`blepCh`), so a cut there is a band-limited
  step, not a raw one: smaller than CLEAN's, still a step.

`Source/PluginProcessor.cpp`: `startPreview / stopPreview / pausePreview / restartPreview / renderPreview` — the browser
and sample-editor player. `stopPreview` takes the buffer away from the audio thread and hands it back for freeing; nothing
fades.

## 3. The study prototype (not in the product)

A **release tail**: when a sounding sample is about to be taken over or cut, a copy of the voice carries on for a few
milliseconds in a spare slot, fading to silence, while the new note starts in the track's voice exactly as it does today.

- Preallocated: 2 tail slots per voice, inside the player. No allocation, no lock on the audio thread (checked by counting).
- The incoming note is not touched: no fade-in, no delay.
- Bounded: a tail lasts its fade and no longer. If a third cut arrives while both slots are busy the oldest is taken over.
- STEPPED models: the track's band-limited-step channel moves with the tail, so the old sound continues without a step.
- Switch: `Player::setTailStudy (ms, raisedCosine, onNoteOff)`. Default 0 = off = today's code path.

Tool: `prv_voice_replace_study [DIR]` (`Tests/VoiceReplaceStudy.cpp`). It renders each case twice — with the old note
and without — and subtracts, so **only the old sound's ending is measured**; the new note's own attack cannot be mistaken
for the click.

## 4. Measurements

Full output: `evidence/beta3_1_cp3_2026-12-09/voice_replace_study.txt` and `.csv`. 48 kHz. "Step" = the largest
sample-to-sample jump at the cut, as a multiple of the sound's own largest running step (1.0 = no more edge than the sound
itself has). "Click" = level of what the cut adds, above 2 kHz.

**Sustained bass retriggered on its own track, CLEAN:**

| Old sound's ending | Step | Click | Change |
|---|---|---|---|
| Today, envelope OFF | 138× | −30.1 dB | |
| Today, envelope ON | 138× | −30.1 dB | none: the envelope does not help |
| Tail 0.1 ms, raised cosine | 42.7× | −44.5 dB | −14.4 dB |
| Tail 0.25 ms, raised cosine | 17.9× | −55.1 dB | −25.0 dB |
| Tail 0.5 ms | 9.0× | −63.9 dB | −33.8 dB |
| Tail 1 ms | 4.5× | −72.9 dB | −42.7 dB |
| Tail 1 ms, linear | 2.96× | −64.1 dB | −34.0 dB |
| Tail 2 ms | 2.3× | −81.8 dB | −51.6 dB |
| Tail 3 ms | 1.58× | −86.6 dB | −56.4 dB |
| Tail 5 ms (reference) | 1.09× | −90.9 dB | −60.8 dB |

Raised cosine beats linear at the same length on the click level (it has no corner at either end); linear has the smaller
single step. 0.1 ms still leaves a step 43 times the sound's own.

**The rules the review set, measured:**

| Requirement | Result |
|---|---|
| Incoming transient and punch preserved; no blanket fade-in | (with tail − today) equals (old note alone × fade) to within 3e-8 in every case: the new note's samples are the same |
| No timing change | The new note starts on the same sample |
| No level build-up | Kick over an in-phase bass, peak against today: 0 dB up to 0.5 ms; +0.95 dB at 1 ms (cosine), +0.69 dB (linear); +3.2 dB at 2 ms; +4.8 dB at 5 ms. This is the worst case (old and new in phase and both at full level) |
| Rapid retriggers | 16-hit roll with close pairs: peak 0 dB up to 2 ms, +1.44 dB at 3 ms, +4.42 dB at 5 ms |
| Interrupted before a tail completes | Tails taken over early: 0 for every length up to 5 ms in the roll; 18 in a forced 30 ms case — bounded, the oldest fades are replaced, nothing accumulates |
| No allocation, no lock on the audio thread | 0 allocations while rendering |
| No unbounded tails | A tail ends with its fade; none left at the end of any render |
| Live and offline the same | Block size 32 against 1024: 0 of 18 renders differ |
| Heritage renders unchanged with it off | 152 cases, 0 changed |

**Other models (for information; they are not proposed for a change):** A500 STEPPED 8-BIT today 26.5×, −43.9 dB; with a
tail 0.5 ms 5.9× / −61.8 dB, 1 ms 3.08× / −66.4 dB, 2 ms 1.64× / −69.5 dB. S950 is in the full output.

**Note-off:** envelope OFF — cut, 138×, the same tail figures apply. Envelope ON — already clean (0.92×, −93.5 dB).

**Keyboard audition, key released:** envelope OFF 20.4× / −49.4 dB today → 1.25× with a 1 ms tail. Envelope ON 1.00×.
This matches what the owner found.

**Browser / sample-editor audition (stop, another sample, pause):** 104×, −28.1 dB. The study tail does not cover this
path (it is a different player); see section 5.

### Which length

The shortest length that removes the click is a judgement for ears and for DSP-Lab, not for this table. What the numbers
say: **0.5 ms** is the longest with no build-up at all and takes 34 dB off the click; **1 ms** takes 43 dB off at a cost of
under 1 dB of peak in the worst in-phase case; from 2 ms up the build-up (3 dB and more) is the larger problem. Engineering's
candidate for review is **1 ms, raised cosine**, with 0.5 ms as the alternative if no build-up at all is required. The drum
synth's own re-hit correction stays at 3 ms: it is a different mechanism (a synth voice's tail, measured separately) and
was not touched.

## 5. Audition smoothing (kept separate, as instructed)

- **Keyboard audition** uses the player's voices, so whatever is decided for the tail applies to it — but it would have to
  be decided separately for the heritage models: an audition fade there changes nothing in a song's playback or render, but
  it does change what the owner hears while choosing sounds on an Amiga model. Proposal for review: audition fades are a
  listening aid, on in every model, and never in a render.
- **Browser / sample-editor audition** is not model playback at all (it plays the file as it is). Proposed design, not
  built: on stop, pause or a new sample the audio thread fades the current preview over 1–2 ms and only then reports it
  finished; the message thread frees the buffer after that report (today it takes the buffer away at once, which is why
  nothing can fade). A new sample starts in a second, preallocated slot while the old one fades. No heritage path is
  involved; no song render is affected.

## 6. Listening files, and what is still missing

`evidence/beta3_1_cp3_2026-12-09/listening/` — 22 WAV files, 16-bit, 48 kHz, each a pair or a set: `…_today.wav` against
`…_tail_1p0ms_cosine.wav` (and 0.5 / 2 / 5 ms for the bass). Bass retriggered, kick over bass, snare over a sine, note-off,
keyboard audition with the envelope off and on, the three browser cases, the roll.

Limitations — stated so they are not mistaken for done:

1. **All the material is synthetic** (sine and harmonic bass, a swept kick, a noise snare). The review asked for real
   percussion, chopped breaks and sustained bass. Engineering has none it may use or distribute. The tool takes any WAV;
   what is needed is a few of the owner's own samples, used locally and not committed.
2. **No Ableton Simpler comparison.** There is no Ableton here. Needed from the owner: the same two samples retriggered in
   Simpler and rendered, to measure the fade it applies.
3. **The owner has not heard any of this.** The files above are for that.
4. The STEPPED models' tail moves the band-limited-step state with it; that is new code and has been measured, not reviewed.
5. Nothing here is in the app. No setting, no command, no change to any render.

## 7. 808 / 909 — which clicks are which

No change; the correction stays at 3 ms. The existing roll study (`prv_drum_click_test study`, DSP_LAB_SUBMISSION_DRUM_REHIT.md)
separates the four things the review listed:

| | What it is | Evidence | Position |
|---|---|---|---|
| Intentional attack | The drum's own first step (808 kick 0.024, 909 kick 0.175, 808 rim shot 0.104 of full scale) | "own attack step" per drum | Part of the sound. Not to be smoothed. A re-hit's first 4 ms correlates 0.83–1.00 with a single hit's under the 3 ms correction at spacings of 5.5 ms and more |
| Termination discontinuity | The previous hit's tail cut where it was (before Beta 3: 808 low tom 24.7× its own attack step, 808 kick 7.7×) | HARD column | What the 3 ms correction removes (0.6–1.7× after) |
| Overlap level | Peak of old tail + new hit | "peak" column: mostly 0–0.5 dB at 44 ms and more; up to +4.7 dB at 5–22 ms (909 kick), +6.8 dB at 1 ms (808 kick) | The price of a tail. Open question for DSP-Lab: accept, or shorten the tail for hits closer than about 20 ms |
| Rapid-retrigger artefacts | Uneven hit levels and low-end change in rolls faster than about 5 ms | "even" and "low" columns | Present before and after; at those spacings the drum is being played faster than its own circuit model settles |

## 8. For DSP-Lab

DSP-Lab is a separate repository that engineering may not change without authorisation; this document and the evidence
folder are the submission. Requested: an independent check of sections 1 and 4 (in particular the subtraction method and
the build-up figures), a view on raised cosine against linear, on 0.5 against 1 ms, and on whether the STEPPED models'
tail is acceptable as an option or should not exist at all.

## 9. Checkpoint 4 (9 December 2026): the 0.5 ms outgoing release, evaluated first

The Checkpoint 3 review asked for the 0.5 ms raised-cosine release of the **outgoing** sound to be evaluated first and
compared with 1 ms and the other lengths, preserving incoming drum transients and note timing. Still the study switch only:
nothing in the app's sound changed.

Tool: `prv_voice_replace_study half DIR`. CLEAN 16-bit, 48 kHz. The old sound is a sustained tone at 41, 55, 110, 220, 440
or 1 000 Hz, **cut at 24 points of its cycle**, under a kick, a snare, a hi-hat, or its own retrigger: 576 renders for
each length. Output: `evidence/beta3_1_cp4_2026-12-09/half_ms_evaluation.txt` and `.csv`; listening pairs in
`listening_half_ms/`.

### Measures, and a correction to the first run

The first run of this tool used three measures that turned out to be wrong, found before anything was reported. Its output
is kept (`half_ms_evaluation_first_run_flawed_metrics.txt`):
- an "onset moved" check flagged 300 renders. It compared the first sample that differs from the old sound alone. A kick
  or snare starts at zero, so with a fade the first sample equals the old sound's own value and the check moved, though
  no sample of the incoming note had. It has been replaced by an exact test (below);
- the click level was absolute, so at 440 Hz and 1 kHz it counted the tone's own high-frequency content during the fade
  (longer fades looked worse). It is now the **excess** over the old sound's own edge in the same window;
- "peak" compared against today's output after the cut, which is lower than the old sound when the incoming sound is
  quieter (the hi-hat). It now compares against the **louder of the two sounds on their own**, and a 2 ms level is given
  beside the sample peak.

### Exact properties: hold in every one of the 4 032 renders, at every length

- Identical to today, sample for sample, before the cut.
- Identical to today (within 4e-7) once the fade is over.
- In between, the output differs from today by **exactly the old sound times a gain that only falls, from 1 to 0**. So
  every sample of the incoming note, and the sample it starts on, is today's: no fade-in, no timing change.

### Click: the edge the ending adds, over the sound's own (dB; worst / median over the 24 phases)

| Old sound | Today (cut) | 0.25 ms cos | **0.5 ms cos** | 0.5 ms lin | 1 ms cos | 2 ms cos | 3 ms cos |
|---|---|---|---|---|---|---|---|
| 41 Hz | +57.4 / +54.9 | +32.4 / +30.4 | **+23.7 / +21.2** | +29.7 / +27.2 | +15.0 / +12.8 | +7.0 / +5.2 | +3.3 / +2.1 |
| 55 Hz | +51.9 / +49.5 | +26.8 / +25.2 | **+18.0 / +15.9** | +23.9 / +21.8 | +9.4 / +8.1 | +2.2 / +1.6 | −0.4 / −0.8 |
| 110 Hz | +40.4 / +37.6 | +15.4 / +13.5 | **+6.9 / +4.8** | +12.1 / +10.0 | −0.4 / −1.6 | −4.1 / −4.7 | −4.4 / −4.9 |
| 220 Hz | +28.0 / +25.3 | +3.6 / +2.1 | **−3.3 / −4.4** | −0.9 / −1.4 | −6.8 / −7.6 | −6.9 / −7.4 | −6.0 / −6.4 |
| 440 Hz | +16.4 / +14.2 | −5.8 / −7.4 | **−9.4 / −10.4** | −9.0 / −10.3 | −9.5 / −10.4 | −8.0 / −8.3 | −6.6 / −7.0 |
| 1 kHz | +2.2 / 0.0 | −13.6 / −14.2 | **−13.1 / −13.5** | −13.6 / −14.1 | −11.0 / −11.3 | −8.6 / −8.7 | −7.0 / −7.1 |

Below 0 dB the ending adds no more edge than the sound already had. The lower the old sound, the longer a fade it needs: a
fade shorter than a fraction of the old sound's cycle is still nearly a step. **0.5 ms removes the click above about 200 Hz
and reduces it by 31–34 dB below that, but leaves a sub-bass (41–55 Hz) ending about 16–24 dB above the sound's own edge.**
1 ms leaves 9–15 dB there; 2 ms 2–7 dB. Raised cosine beats linear by 2–6 dB at 0.5 ms at 220 Hz and below.

### Incoming transients and level (worst over the six pitches)

Sample peak against the louder sound alone / level over the first 2 ms:

| Incoming | 0.25 ms cos | **0.5 ms cos** | 0.5 ms lin | 1 ms cos | 2 ms cos | 3 ms cos |
|---|---|---|---|---|---|---|
| Kick | 0.00 / +0.34 dB | **0.00 / +0.77** | 0.00 / +0.75 | +0.71 / +1.78 | +3.19 / +3.62 | +4.18 / +4.76 |
| Snare | 0.00 / +0.61 | **0.00 / +1.18** | 0.00 / +1.15 | +2.89 / +3.00 | +4.65 / +4.92 | +5.05 / +5.51 |
| Hi-hat | +5.45 / +0.92 | **+5.45 / +1.86** | +5.45 / +1.73 | +5.45 / +3.24 | +5.45 / +4.96 | +5.45 / +5.85 |
| Same note, in phase | +5.62 / +1.95 | **+5.62 / +3.31** | +5.62 / +3.21 | +5.62 / +5.10 | +5.62 / +6.85 | +5.62 / +7.62 |

- **Kick and snare transients are untouched at 0.5 ms**: their peak is not raised at all (0.00 dB), and the level over the
  first 2 ms rises by under 1.2 dB. At 1 ms the snare's peak rises by 2.9 dB.
- A hi-hat, or the same note retriggered in phase, peaks in its first samples, where any fade still carries the old sound
  at almost full level: +5.5 dB of sample peak at **every** length, 0.25 ms included. That is the cost of not cutting, not
  of the length chosen. What the length changes is how long the overlap lasts: +1.9 / +3.3 dB over 2 ms at 0.5 ms,
  against +3.2 / +5.1 dB at 1 ms.
- Retrigger limitation: old and new are the same sample, so their relative phase at the cut is set by the pitch and the
  note's length (240 ms), not by the 24-phase sweep. 1 kHz lands exactly in phase (the worst case) and 41 Hz nearly so;
  other relations are covered by the other pitches, not swept.

### What this says about 0.5 ms against 1 ms

- **0.5 ms raised cosine** is the length that keeps kick and snare peaks exactly as they are and adds the least overlap,
  and it removes the click wherever the old sound is above about 200 Hz. It leaves an audible edge, reduced by about
  34 dB, when a sub-bass is cut.
- **1 ms** removes more of the sub-bass edge (a further 9 dB) at the cost of +0.7 dB on a kick's peak, +2.9 dB on a
  snare's, and longer overlap.
- Nothing here measures what is heard. Whether the sub-bass edge left at 0.5 ms is audible in a jungle mix (Reese and sub
  basses cut by drums on the same track) is exactly what the owner's listening and DSP-Lab are for. A possibility for
  DSP-Lab to consider, not built: a length that follows the old sound's pitch (0.5 ms above about 200 Hz, up to 2 ms for a
  sub), which the player knows at the moment of the cut.

Still not done: real drums, breaks and basses (none here may be used); an Ableton Simpler comparison; the owner's
listening; DSP-Lab's review. The keyboard-audition and browser-audition paths are as section 5 describes (the browser path
has no fade at all and needs its own design).
