# Sample anti-click: design proposal for review (CLEAN playback, and PF-007 per-step fade-out)

9 December 2026. Written by engineering (Claude), as asked in the checkpoint 1 response: "Evaluate an optional anti-click
envelope for CLEAN playback and the existing PF-007 per-step sample fade-out request. Do not introduce these DSP changes
until the design and measurements have been independently reviewed."

**Nothing in this document is implemented. No DSP was changed.** It is a design and a measurement plan for DSP-Lab and
ChatGPT to review, and for the owner to decide. The drum correction stays at 3 ms. Evidence it rests on:
`PHASE_B_AUDIO_EVIDENCE.md`.

## 1. What the evidence says needs addressing, and what does not

| Case | Measured | Proposed |
|---|---|---|
| A sample that starts at zero | No click from the engine in any model (0.87–1.22× its running step) | Nothing |
| A sample that starts away from zero (cut mid-wave, DC offset) | A step as large as its first value: 9–24× on Amiga / Akai models, 37× on CLEAN | CLEAN only, optional: a short fade-in (A) |
| A note that cuts a note still sounding on its track | The old note stops dead: 9–36× | CLEAN only, optional: the old note fades under the new one (B). Any model, per note, by command: PF-007 (C) |
| The end of a one-shot sample that stops away from zero | Not measured yet | In the measurement plan |

The Amiga models (A500, A1200, A4000 with STEPPED / 8-BIT / 8CH GRIT / LED) and the Akai models (S950, S1000) **are not
changed by A or B.** A real Paula starts and cuts a sample at once; those steps are part of the sound the heritage policy
protects, and the 152 reference renders must stay as they are.

## 2. How the player works today (the constraint)

- One sample voice per track. A new note reuses that voice: the old sample's position is simply replaced.
- A fade-out exists already (5 ms, linear), used when playback stops or an instrument is switched off. It cannot be used
  for a cut by a new note, because the voice is needed for the new note at that same moment.
- So fading the old note under a new one needs **a second, short-lived "tail" voice per track** that carries on reading
  the old sample for the length of the fade. The drum synth's re-hit tails (Beta 3) are the same idea.

## 3. The proposal

### A. CLEAN: fade-in at a trigger (optional)

- A linear or raised-cosine ramp from 0 over **N₁** milliseconds on the new note. Candidates to measure: 0.5, 1, 2 ms.
- Cost: softens the first N₁ of every sample, including drum hits. A kick's attack is in its first few milliseconds, so
  this is audible on percussive material at the longer values. That is the reason it must be optional and measured.
- Alternative to measure against it: **apply the ramp only when the sample's first value is away from zero** (above a
  threshold, for example −40 dBFS). Clean one-shots are then untouched.

### B. CLEAN: the cut note fades under the new one (optional)

- On a trigger over a sounding note, the old note's state is copied to the track's tail voice, which fades to 0 over
  **N₂** milliseconds. Candidates: 1, 2, 3, 5 ms.
- Cost: for N₂ the two overlap, so the level can rise (the drum study measured +4.7 dB in fast rolls at 3 ms). A raised
  cosine pair that sums to constant power, or a fade short enough to end before the new note's first peak, limits it.
  The same per-material trade-off the drum proposal met.
- Memory and time: 16 tail voices, no allocation on the audio thread, the same resampler path as the main voice.

### C. PF-007: per-step fade-out, any model, written in the pattern (non-destructive)

The request as registered: "Non-destructive sequencer sample fade-out and retrigger anti-click functionality." Proposed
as a **pattern command**, so it is a musical choice saved in the song, off unless written, and visible where it acts:

- **Fade-out command** on a step: the note sounding on that track fades to silence over the command's value, in ticks or
  milliseconds (to be decided: ticks follow tempo; milliseconds are what an anti-click needs). The sample data is not
  touched. With no new note on the step it is a gate; with a new note it is B, per note.
- Because it is written by the user, it may be used with the Amiga and Akai models too without breaking the heritage
  rule: a song with no such command renders exactly as now. This must be proved by the 152 reference renders and a new
  render set with the command absent.
- It needs a free command letter or an extended-command slot, a song-file check (no format change if it fits the existing
  command range) and HELP text. Which command: for the owner, with the command list in front of them.

### Where the switches live

- A and B: one CLEAN-only setting, **ANTI-CLICK: OFF / ON**, off by default, saved with the song so a song always renders
  the same. Hidden or disabled on the other models, with the reason in its tip.
- C: nothing global. The command.

## 4. Measurement plan (before any of it is switched on)

Built first as **test-only code paths**, as the drum study was (`DrumSynth::setRehitStudy`), so the product is unchanged
while DSP-Lab measures.

1. **Step at the event** (the `prv_trigger_study` measure) for every candidate N₁, N₂, on the four study samples plus a
   real chopped break and a sub bass supplied by the owner (not committed).
2. **Attack preserved:** for each candidate, the first 5 ms of a kick, a snare and a hat against the unprocessed render —
   peak, rise time, and energy above 2 kHz. The fade-in is rejected at any value where a clean one-shot's attack moves by
   more than DSP-Lab's threshold.
3. **Level through fast retriggers:** peak and RMS against a single hit, at retrigger spacings from 5 to 100 ms. The limit
   DSP-Lab set for drums (repeat / first < 3) applied here too.
4. **No change when off:** the 152 heritage renders bit-identical; a CLEAN render set with ANTI-CLICK off bit-identical to
   Beta 3; a song without the fade command bit-identical in every model.
5. **End of a one-shot** that stops away from zero: measure the step, decide whether B's tail should also cover it.
6. **Real time:** no allocation, no lock, block-size independence (32 / 128 / 1024), as the drum test checks.
7. **Listening**, by the owner, last: measurements pick the candidates, ears pick among them.

## 5. Questions for the review

1. Is the step measure adequate, or should audibility be judged by short-window high-band energy?
2. Fade shapes: linear, raised cosine, or equal-power pair for B?
3. Should A exist at all, or only the "starts away from zero" variant?
4. For C: ticks or milliseconds; and is a pattern command the right home, or an instrument setting (a fade applied to
   every note of that instrument)?
5. Should B's tail and the drum re-hit tail share one implementation once both are approved?

## 6. What is needed from the owner

- A song or sample where the click is heard, and which playback model was lit (as asked in the evidence document).
- Whether an off-by-default ANTI-CLICK for CLEAN is wanted at all, once DSP-Lab has reported.
- For PF-007: whether it should be a pattern command, an instrument setting, or both.
