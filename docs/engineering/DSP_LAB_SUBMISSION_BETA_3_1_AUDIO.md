# For DSP-Lab: Beta 3.1 audio evidence and design proposal, for independent evaluation

9 December 2026. From the Twisted Tracker development session, as instructed in the checkpoint 1 response: "Pass the
following evidence to DSP-Lab for independent evaluation."

**How this reaches DSP-Lab.** The development session works under a standing rule not to change other Twisted Genetics
repositories; DSP-Lab is read-only to it, and its own instructions say the same without explicit authorisation. This
document is therefore the hand-over: it is in the product repository, and the links below are public. To have it filed
inside the DSP-Lab repository as well, the owner needs to say so explicitly (which repository, which folder), or pass it on.

**DSP-Lab measures and reports; it does not decide. No DSP in the product was changed.**

## What is submitted

| Document | Branch | What it is |
|---|---|---|
| `docs/engineering/PHASE_B_AUDIO_EVIDENCE.md` | `b3.1/checkpoint-1` (and later) | Measurements for the three owner reports |
| `docs/engineering/ANTICLICK_DESIGN_PROPOSAL.md` | `b3.1/checkpoint-2` | Design and measurement plan: CLEAN anti-click, PF-007 per-step fade-out. Not implemented |
| `docs/engineering/DSP_LAB_SUBMISSION_DRUM_REHIT.md` | `release/private-beta-3` | The per-drum re-hit fade proposal. Still waiting |
| `docs/engineering/DSP_LAB_BETA_3_CROSS_PLATFORM.md` | `release/private-beta-3` | Cross-platform questions for the Beta 3 packages |

https://github.com/TwistedGenetics/Paula-s-Revenge/blob/b3.1/checkpoint-1/docs/engineering/PHASE_B_AUDIO_EVIDENCE.md

## The four things to investigate, and where each stands

| # | Subject | Engineering's evidence | Asked of DSP-Lab |
|---|---|---|---|
| 1 | Initial sample-trigger clicking | `prv_trigger_study`: no engine-added step on a sample starting at zero (0.87–1.22×); a sample starting away from zero carries its own step | Confirm with an independent measure; say whether the step measure is adequate for audibility |
| 2 | Abrupt termination of previous sample voices | Same tool: a note cutting a sounding note stops it dead, 9–36× the running step, in every model | Compare with hardware references for A500 / A1200 / S950 / S1000; evaluate proposal B for CLEAN |
| 3 | Remaining 808 and 909 transients | `prv_drum_click_test`: each drum's own attack against its worst re-hit; hand-off check 288 cases, worst 1.71×; rolls up to +4.7 dB | The six questions in the drum submission; whether any single-hit attack is itself a defect |
| 4 | Reported Amiga 8-bit deterioration | Player source byte-identical to Private Beta 1; 152 reference renders unchanged | An independent comparison of 8-bit Amiga playback between the Beta 1 and Beta 3 packages on one machine |

## Reproduce

```
git clone https://github.com/TwistedGenetics/Paula-s-Revenge && cd Paula-s-Revenge && git checkout b3.1/checkpoint-2
cmake -B build -DPRV_DEV_FAST=ON && cmake --build build --target prv_trigger_study prv_drum_click_test prv_heritage_test
./build/prv_trigger_study out_dir            # 48 WAVs and trigger_study.csv
./build/prv_drum_click_test study out_dir    # the drum study renders
./build/prv_heritage_test check Tests/data/heritage_reference
git diff --stat a9ab385 HEAD -- Source/engine Source/dsp
```

## Limits engineering knows about

- Every render is the product's own engine measured by the product's own tools. None of it is an independent reference.
- The owner's songs, samples and settings for the three reports were not available.
- Linux only. The Beta 3 macOS and Windows builds pass the heritage check within −100 dBFS; the exact figure is not logged.

## Addendum, checkpoint 3 (9 December 2026)

The owner's listening findings (Checkpoint 2 review) moved the question from the start of a sample to the end of the one
before it. New material for DSP-Lab, all on branch `b3.1/checkpoint-3`:

| Subject | Document | Tool | Evidence |
|---|---|---|---|
| Voice replacement and cuts: root cause, a study-only release tail, 0.1–5 ms, linear and raised cosine | `PB_008_VOICE_REPLACEMENT_EVIDENCE.md` | `prv_voice_replace_study DIR` | `evidence/beta3_1_cp3_2026-12-09/voice_replace_study.txt`, `.csv`, `listening/` (22 WAV) |
| Per-step fade command (PF-007): mapping and behaviour | `PF_007_FADE_COMMAND_SPEC.md` | — | — |
| Amiga 8-bit: device rates, settings, live against offline | register entry PB-009 | `prv_amiga8_study DIR` | `amiga8_study.txt`, `.csv` |
| 808 / 909: attack, termination, overlap, rapid retrigger | section 7 of the PB-008 document | `prv_drum_click_test study DIR` | as submitted before |

Asked of DSP-Lab, in order of use to the owner's decision:

1. Is the subtraction method sound (old note with and without the new one, so only the old sound's ending is measured)?
2. The build-up figures: are the worst cases chosen fairly (in-phase bass under a kick; a roll with close pairs)?
3. 0.5 ms against 1 ms; raised cosine against linear.
4. Should a tail exist at all on the STEPPED models (it moves the band-limited-step state with it), or CLEAN only?
5. An independent measurement of what Ableton Simpler does on a retrigger, if DSP-Lab has the means; engineering has not.

The production player is unchanged. The study switch (`Player::setTailStudy`) is off, is not connected to anything in the
app, and with it off the 152 heritage renders are unchanged. All material is synthetic; none of the owner's samples and no
real drum recordings were available.

```
git checkout b3.1/checkpoint-3
cmake -B build -DPRV_DEV_FAST=ON && cmake --build build --target prv_voice_replace_study prv_amiga8_study prv_edit_queue_prototype prv_heritage_test
./build/prv_voice_replace_study out_dir
./build/prv_amiga8_study out_dir
./build/prv_heritage_test check Tests/data/heritage_reference
```

## Addendum, checkpoint 4 (9 December 2026): the 0.5 ms outgoing release, first

As the Checkpoint 3 Review asked, DSP-Lab's first item is the **0.5 ms raised-cosine release of the outgoing sound**,
compared with 1 ms and the other lengths, with incoming drum transients and note timing preserved. Engineering's
evaluation is in `PB_008_VOICE_REPLACEMENT_EVIDENCE.md` section 9; output, CSV and listening pairs in
`evidence/beta3_1_cp4_2026-12-09/` (`half_ms_evaluation.*`, `listening_half_ms/`).

```
cmake --build build --target prv_voice_replace_study
./build/prv_voice_replace_study half out_dir
```

In short (engineering's own measurements, not verified):
- Exact in all 4 032 renders: the incoming note's samples and timing are today's.
- At 0.5 ms, kick and snare peaks are unchanged.
- The click is removed above about 200 Hz.
- A 41–55 Hz sub still ends 16–24 dB above its own edge (at 1 ms, 9–15 dB).
- A sound that peaks in its first samples (hi-hat, an in-phase retrigger) gains +5.5 dB of sample peak at every length.

Asked of DSP-Lab, in addition to the earlier questions:

6. Independent measurement of the same cases. In particular, is the click excess over the sound's own edge a fair measure?
   (The first run's absolute measure was wrong at 440 Hz and 1 kHz, and is kept as evidence.)
7. Is the sub-bass edge left at 0.5 ms acceptable? Or should the length follow the old sound's pitch?
8. Is the +5.5 dB sample peak for sounds that peak at once a concern for clipping, given that it is present at every length?

## Addendum, checkpoint 5 (9 December 2026)

DSP-Lab has its own consolidated instructions from the owner on these points. This is the product side, for coordination:
`PB_008_VOICE_REPLACEMENT_EVIDENCE.md` section 10. Evidence in `evidence/beta3_1_cp5_2026-12-09/`.

```
cmake --build build --target prv_voice_replace_study
./build/prv_voice_replace_study ends out_dir    # natural ends, note-off releases 0.5-20 ms, overlap: tail vs pre-roll
./build/prv_voice_replace_study half out_dir    # retrigger releases 0.25-3 ms, and the corrected listening files
```

- **The clicks the owner heard at the end of each listening file were the files':** they stopped while the sound
  played. Corrected files are provided; the measurements did not change. Please listen with the corrected files.
- **Natural termination, product today:**
  - CLEAN ends a one-shot on a hard step when its data stops away from zero (+20 to +40 dB over the sound's own edge);
  - A500 and S950 soften it to about +8 dB through their output filters;
  - two release methods were simulated: fade the end, or hold and fade after it.
- **A note-off with nothing following:** 5 ms removes the edge even at 41 Hz, with no overlap cost.
- **The +5.5 dB overlap peaks:**
  - they come from the first samples after the cut, at any fade length;
  - a **pre-roll** release (fade out over the N ms before the new note) removed them entirely in simulation, with the
    incoming note untouched;
  - it needs the sequencer to look ahead, and cannot serve live playing.

Asked of DSP-Lab, in addition: 9. independent measurement of the natural ends in each model; 10. pre-roll against a
tail after the cut, and whether a mix of the two (pre-roll for sequenced notes, a tail for live ones) is sound; 11. the
two natural-end methods.
