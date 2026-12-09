# Beta 3.1, Phase B — audio investigations: evidence for DSP-Lab and the owner

9 December 2026. Written by engineering (Claude). **No DSP was changed.** The drum re-hit correction stays at 3 ms. Nothing
here is independently verified. Engineering cannot write to the DSP-Lab repository; this document has to be passed to it.

The owner reported three things after testing Beta 3. Each is taken separately. For each: what was measured, what that
shows, what it does not show, and what is needed to go further. The songs, samples and settings the owner heard them with
were not passed on, so none of the three is confirmed as a defect.

## 1. "Clicking at the beginning of triggered samples" (PB-008)

**Tool:** `prv_trigger_study [DIR]` (new, `Tests/TriggerClickStudy.cpp`) — renders through the real player and measures
the largest step between two neighbouring output samples at the event, against the largest step while the same sample
is simply running. A ratio of 1 means the event adds nothing beyond the sample's own waveform. 48 kHz, one track, C-3,
full volume. Full table and CSV: `evidence/beta3_1_2026-12-09/trigger_study/`. The WAVs (48 files, 4.6 MB) are written by
the tool and are not in the repository.

| What happens | A500 8-bit (default) | A1200 8-bit | A500 16-bit | CLEAN 16-bit | S950 | S1000 |
|---|---|---|---|---|---|---|
| A sine that starts at zero, triggered from silence | 0.87× | 0.93× | 0.97× | 1.00× | 0.92× | 1.22× |
| A sine that starts at its peak (a sample cut mid-wave) | 8.8× | 8.9× | 12.8× | 36.9× | 11.2× | 23.8× |
| A sample with a DC offset | 3.6× | 3.6× | 5.6× | 15.4× | 4.7× | 10.1× |
| The zero-start sine triggered again while it still sounds | 8.7× | 8.9× | 12.7× | 36.0× | 10.9× | 23.4× |

**What this shows**
1. **The engine adds no click to a sample that starts at zero**, in any model.
2. **A sample that does not start at zero starts with a step**, as large as its first value. That step is in the sample.
   The Amiga and Akai models soften it with their own output filters (9–24×); CLEAN, having none, passes it whole (37×).
3. **A note triggered on a track whose last note is still sounding cuts the old note dead.** That is what Paula does, and
   this engine does it in every model, CLEAN included. It is about as large as case 2.

**What it does not show.** Which of these the owner heard. A break chopped into slices is case 2 at every slice that
isn't cut on a zero crossing, and case 3 at every hit; both are part of how a tracker sounds. A click the owner hears
that is *neither* — on a clean sample, on an empty track — would be a defect, and this study did not find one.

**Not measured:** CHOPPAGE's own slice playback, the instrument's attack setting, plug-in instruments, the 8CH GRIT mix.

**Questions for DSP-Lab**
- Is the measure (largest neighbouring-sample step against the running step) adequate for audibility, or should it be a
  short-window high-band energy measure?
- Do cases 2 and 3 match the hardware references closely enough to be called characteristic for A500 / A1200 / S950 /
  S1000? (The heritage policy protects them as they are.)

**Decision for the owner, after DSP-Lab — not taken.** Whether CLEAN, which is not a heritage model, should offer a short
fade where a note cuts another (off by default, or on). The Amiga, Akai and 8-bit models would not be touched.

**Needed from the owner:** one song or sample where it happens, the playback model lit on the bottom row, and whether it
is every hit or only where one note cuts another.

## 2. "Remaining transients on the 808 and 909" (PB-005 / PB-006)

**Tool:** `prv_drum_click_test` (existing; output in `evidence/beta3_1_2026-12-09/drum_rehit_test.txt`). Steps as a
fraction of full scale. *Own attack* is the largest step in the drum's first 3 ms on a single hit; *worst re-hit* is the
largest step anywhere when the drum is hit again while it rings, over the study's spacings.

| Drum | 808 own attack | 808 worst re-hit | 909 own attack | 909 worst re-hit |
|---|---|---|---|---|
| Kick | 0.024 | 0.029 | 0.175 | 0.180 |
| Snare | 0.090 | 0.117 | 0.101 | 0.130 |
| Rim shot | 0.104 | 0.104 | 0.182 | 0.217 |
| Low / mid / high tom | 0.007 / 0.010 / 0.015 | 0.012 / 0.013 / 0.021 | 0.016 / 0.023 / 0.033 | 0.024 / 0.024 / 0.044 |
| Closed / open hat | 0.530 / 0.531 | 0.398 / 0.405 | 0.480 / 0.481 | 0.379 / 0.386 |
| Cymbal · crash / ride | 0.242 | 0.270 | 0.342 / 0.587 | 0.303 / 0.718 |

**What this shows**
1. **Every drum has a transient of its own on a single hit**, by design: the 909 kick's attack click is 0.175 of full
   scale, seven times the 808 kick's. Single hits are bit-identical to Beta 2 (SHA-256 `2f3a7111…`).
2. **With the 3 ms correction a re-hit adds little beyond that**: the DSP-Lab hand-off check passes 288 cases, worst 1.71×
   (909 kick). The largest addition is the 909 ride (0.13).
3. **Fast rolls are louder**: up to +4.7 dB over a single hit, because the old hit's tail plays under the new one for 3 ms
   (`DSP_LAB_SUBMISSION_DRUM_REHIT.md`). The per-drum proposal brings that to +0.9 dB and is still waiting for DSP-Lab.

**What it does not show.** Whether the owner means (1) a drum's own attack, (2) what is left at a re-hit, or (3) the
level jump in rolls. They need different answers, and (1) is the instrument.

**Needed from the owner:** which drum, whether on single hits or only on repeats, and roughly how fast.

## 3. "Suspected deterioration in Amiga 8-bit playback" (PB-009)

**Not reproduced.**

1. **The playback code has not changed since Private Beta 1.** `git diff --stat a9ab385 HEAD -- Source/engine Source/dsp`
   lists seven files: `DrumSynth` (re-hit tails), `Mixer` (which effects are cleared when a song is opened), `Song.h`
   (track names) and `SongOps` (editing). The player and every sample path are byte-for-byte Beta 1's.
2. **The renders have not changed.** The 152 heritage reference renders (A500 / A1200 / A4000 / CLEAN with STEPPED,
   8-BIT, 8CH GRIT and the LED filter; S950 / S1000) were made on 1 December 2026. This branch reproduces all of them
   exactly on Linux; the Beta 3 macOS and Windows builds pass the same check within −100 dBFS.

**What it does not show.** That the owner's song sounds as it did. Things that change the sound without the engine
changing, none of which can be checked from here: the playback model and the STEPPED / 8-BIT / 8CH GRIT / LED keys; mixer
or master effects saved in the song; the audio device's sample rate; a different machine or output. The reference renders
are also the engine's own, made after Beta 1 — they show it has not moved, not that it is right.

**Questions for DSP-Lab**
- An independent comparison of 8-bit Amiga playback in the Beta 1 and Beta 3 packages on the same machine
  (`DSP_LAB_BETA_3_CROSS_PLATFORM.md`, question 2).

**Needed from the owner:** the song, the keys lit on the bottom row, and if possible a RENDER WAV of the same passage from
Beta 3 and from the beta that sounded right. Two renders can be compared sample by sample.

## Reproduce

```
cmake --build build --target prv_trigger_study prv_drum_click_test prv_heritage_test
./build/prv_trigger_study out_dir
./build/prv_drum_click_test
./build/prv_heritage_test check Tests/data/heritage_reference
git diff --stat a9ab385 HEAD -- Source/engine Source/dsp
```
