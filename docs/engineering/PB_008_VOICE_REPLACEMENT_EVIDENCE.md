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

## 10. Checkpoint 5 (9 December 2026): the clicks heard at the end of the listening files, natural ends, longer releases, overlap peaks

Nothing in the app's sound changed. Everything below is measured through the real player or, where marked, simulated
from its output. Evidence: `evidence/beta3_1_cp5_2026-12-09/`. Tools: `prv_voice_replace_study ends DIR` (new) and
`prv_voice_replace_study half DIR`.

### 10.1 The click at the end of each listening file: the files were at fault

The owner heard a click at the end of each sample in the listening examples. Measured:
- many of the files **ended while the sound was still playing**: the bass retriggers at +0.29 of full scale, the browser
  "change" file at −0.64, the rolls at about +0.4;
- the checkpoint 4 drum files ended with the drum still sounding (small) and **began** at +0.37.

So whatever played them stopped (or started) on a step there. That is a fault in how the study wrote its listening files,
not a measurement of the product, and not in any of the figures (re-run: identical). Also, the checkpoint 4 names said
"cut at crest", but the tone *started* at its crest and was cut about 0.4 of a cycle later.

Corrected:
- every file now fades in over 10 ms and out over its last 50 ms, on a copy, after every measurement (64 of 64 files start
  and end at silence);
- the event under test is in the middle;
- the tone's phase is chosen so the cut really is at the crest;
- sub-bass pairs (41 and 55 Hz) are added.

The old files are kept, marked superseded. **The owner's listening should be repeated with the new files**, because the
earlier impression was dominated by the file edges.

That does not mean the product has no end clicks: 10.2 measures the product's own.

### 10.2 Natural termination: the product's own end click (today, measured)

A one-shot sample that reaches its last frame stops there. Click excess at the end (as in section 9) and step / the
sound's own, at the moment the sample runs out:

| Sample ends at (of full scale) | CLEAN | A500 STEPPED 8-BIT | S950 |
|---|---|---|---|
| 110 Hz tone, at 0 | −5.5 dB, 1.00× | −11.4 dB, 0.95× | −13.6 dB, 0.75× |
| 110 Hz tone, at 0.10 | **+20.6 dB, 4.4×** | −8.6 dB, 1.18× | −6.0 dB, 1.59× |
| 110 Hz tone, at 0.30 | **+29.2 dB, 12.9×** | −0.1 dB, 3.45× | +1.1 dB, 4.20× |
| 110 Hz tone, at 0.80 | **+40.5 dB, 34.7×** | +8.2 dB, 8.8× | +8.6 dB, 10.5× |
| Chopped break (body + noise), at 0 / 0.10 / 0.30 | −17.7 / −13.1 / −4.1 dB | −16.2 / −18.5 / −13.0 dB | −16.5 / −17.7 / −10.5 dB |

- **CLEAN ends a sample on a hard step** whenever the sample's data stops away from zero: +20 to +40 dB above the sound's
  own edge.
- The A500 and S950 output filters soften the same step to about +8 dB at 0.8.
- A noisy sample (a chopped break) mostly masks its own end in every model.
- On the heritage models this is how the machines behaved; nothing is proposed for them that isn't optional and off.

Two ways a release could remove it in CLEAN, **simulated** (CLEAN, 110 Hz tone; excess at the end):

| Release | Ends at 0.10 | at 0.30 | at 0.80 | Cost |
|---|---|---|---|---|
| Fade the sample's last 2 ms | +1.5 dB | +2.2 dB | +0.7 dB | the last 2 ms of the sample are quieter |
| Fade the sample's last 5 ms | −1.3 dB | −1.1 dB | +0.1 dB | the last 5 ms |
| Hold the last value, fade it over 2 ms after the end | +1.7 dB | −1.5 dB | −11.2 dB | 2 ms longer; leaves a corner when the sample ends mid-slope |
| Hold and fade over 5 ms | +1.7 dB | −1.6 dB | −22.9 dB | 5 ms longer |

No single method wins everywhere. Fading the end works at any level but shortens the sample. Holding works best when the
sample ends near a peak, and worst when it ends mid-slope. For DSP-Lab.

### 10.3 A note-off with nothing following: longer releases cost nothing in overlap

Envelope OFF (the note is cut), no incoming note; the study tail through the player; 24 cut phases; worst / mean excess:

| Tone | Today | 0.5 ms | 1 ms | 2 ms | **5 ms** | 10 ms | 20 ms |
|---|---|---|---|---|---|---|---|
| 41 Hz | +57.4 / +51.6 | +23.7 / +18.8 | +15.0 / +11.2 | +7.0 / +4.6 | **+0.6 / −0.4** | 0.0 / −0.9 | −0.1 / −0.4 |
| 55 Hz | +51.9 / +46.8 | +18.0 / +14.2 | +9.4 / +7.0 | +2.2 / +1.2 | **−1.6 / −2.1** | −0.9 / −1.4 | −0.3 / −0.5 |
| 110 Hz | +40.4 / +33.7 | +6.9 / +3.8 | −0.4 / −1.9 | −4.1 / −4.8 | **−3.8 / −4.1** | −1.8 / −1.9 | −0.5 / −0.6 |

Identical to today before the note-off in every render. With nothing following, there is no overlap to pay for:
**5 ms removes the edge even from a 41 Hz sub.** A release for a note-off can therefore be longer than one for a
retrigger. Keyboard audition with the envelope OFF is this same case: its key release is a note-off.

### 10.4 The overlap peaks (+5.5 dB), and a release that avoids them

Worst cut phase for each case; CLEAN:

| Case | Today (cut) | 0.5 ms tail after the cut | 1 ms tail after | **0.5 ms pre-roll** | **1 ms pre-roll** | 2 ms pre-roll |
|---|---|---|---|---|---|---|
| Hi-hat over a 110 Hz tone: peak / old sound's edge | −1.2 dB / +40.4 | **+5.5 dB** / +6.7 | **+5.5 dB** / −1.0 | **−1.2 dB / +6.3** | **−1.2 dB / −1.8** | −1.2 dB / −4.9 |
| The same 1 kHz note retriggered in phase | −0.1 dB / −6.4 | +5.0 dB / −14.2 | +5.4 dB / −11.7 | −0.1 dB / −13.3 | −0.1 dB / −10.9 | −0.1 dB / −8.9 |
| Kick over a 41 Hz sub | 0.0 dB / +56.5 | 0.0 dB / +23.3 | 0.0 dB / +14.9 | 0.0 dB / +22.1 | 0.0 dB / +12.8 | 0.0 dB / +3.9 |

Peak = sample peak in the 10 ms from the cut against the louder sound alone; edge = the old sound's ending, as in section 9.

- **Where the +5.5 dB comes from.** Any fade that begins at the cut still has the old sound at almost full level in its
  first samples. A sound that peaks in its very first samples (a hi-hat, the same note retriggered in phase) adds to it
  there. That is why the figure does not depend on the fade's length. Limiting or fading in the new note would hide it;
  both are ruled out, and neither was tried.
- **A pre-roll release** fades the old sound out over the N ms **before** the new note and is silent when it starts:
  - **no overlap at all** (peak and level exactly today's);
  - the same reduction of the edge as a tail of the same length, or 1–2 dB better (hi-hat 1 ms: −1.8 against −1.0 dB;
    sub 1 ms: +12.8 against +14.9 dB);
  - the incoming note untouched, its timing exact.

  Its costs: the old note ends N ms early; the player must know N ms in advance that a note is coming. It does, for
  notes from the pattern (they are on known lines and ticks), but not for a note played live, which still needs the
  tail after the cut. **This is simulated** from the player's own output (old note × a fade ending at the cut, plus the
  incoming note alone). Building it means the sequencer looking ahead, which is design work for DSP-Lab's and the
  reviewer's opinion first.
- **The in-phase retrigger is seamless today:** the sample restarts at the same point of its cycle, so the cut has no
  edge. A tail after the cut only adds overlap there.

### 10.5 Where this leaves the choice of length (no universal length is proposed)

| Situation | What the measurements point to |
|---|---|
| A new note replaces a sounding one (sequencer) | 0.5 ms keeps drums intact but leaves sub-bass edges; 1–2 ms removes more at a cost in overlap. A **pre-roll** of 1–2 ms would remove the overlap cost; it needs look-ahead |
| A note-off, ECx or STOP with nothing following | Longer is free: **5 ms** removes the edge even at 41 Hz |
| A sample that runs out of data (CLEAN) | 2–5 ms, by fading its end or holding its last value; neither wins everywhere |
| Keyboard audition release | The note-off case |
| Sample browser stop / change / pause | Still no fade at all on that path; designed (section 5), not built |
| Heritage models (Amiga, Akai) | Unchanged. Anything for them only optional and off by default |

For DSP-Lab, which has its own consolidated instructions on these points: an independent measurement of 10.2–10.4; a
view on pre-roll against a tail after the cut; whether a release length should follow the old sound's pitch; and
listening with the corrected files.
