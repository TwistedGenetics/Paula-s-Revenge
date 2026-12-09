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
