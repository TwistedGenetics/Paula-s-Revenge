# Paula's Revenge → DSP-Lab: checkpoint 9 note (for the owner to pass on)

10 December 2026. From the Paula's Revenge development session (engineering project Paula's Revenge; the application's
branding is Twisted Tracker; this is not the Twisted-PolyEnd-Tracker firmware). Engineering cannot write to DSP-Lab, so this
note goes through the owner. Source: `b3.1/checkpoint-7`; the Checkpoint 9 report is
`docs/engineering/BETA_3_1_CHECKPOINT_9.md`. Read from DSP-Lab: `TWISTED_TRACKER_HANDOVER_R16.md` at `afaead8`
(`development/m2-advanced`), including part 2 (s6), and R14's handover for the end guard.

## 1. STOP over voices already fading (round 15 point 1; NEW-028)

The product's STOP study now ends a track voice that was already fading within the STOP release, from the gain it has. The
fade keeps its position (x = fadeOut / fadeLen), so it makes no step. Before that change, a 5 ms switch-off fade ran past a
0.5 or 2 ms release (−17.1 / −28.1 dB still sounding 1 ms after it). Now it is silent (−240 dB); the largest steps are 0.026
and 0.009. The steeper slope is the price of "everything ends within the release", and listening decides whether 0.5 ms is
too short. Still study-only. Please confirm or correct.

## 2. The 17.6 ms lock-profile row (R16 s4)

That row is `lockprofile`'s **control**: the historical Beta 1 path, which copied the song inside the lock. It is not the
current product. The product has copied the song outside the lock since Beta 2 (RENDER WAV / BOUNCE / RESAMPLE, the "PR-AUD-001
rank 1" lines). The row is now labelled "CONTROL (Beta 1, not the app)".

## 3. Breakbeat slicing: `refineSliceOnsets`' early-point regression

The candidate improves late points, but it moves points that were already accurate or early **backwards by up to 19 ms**. Its
search for a block 20 dB below the hit runs into the previous hit's tail and stops only at its 20 ms limit. On amen-style
material the median error goes from −3.4 to −6.7 ms, and points more than 5 ms early go from 3 to 8. For jungle, drum & bass and
garage this lands hits late on the grid. The reviewer (Checkpoint 8 review s12) does not accept the candidate for production.
They ask DSP-Lab to evaluate:
- leaving accurate points alone;
- capping the backward move;
- onset confidence;
- recognising the previous hit's tail;
- stereo-aware zero crossings;
- keeping quiet ghost notes;
- no unintended delays;
- transients against room reflections.

The synthetic tests with known onsets are kept. Please add appropriately licensed real breakbeats, with level-matched listening
pairs and waveforms. Report late-point improvement and early-point degradation separately. Saved slice points are never moved;
manual slicing and CHOPPAGE stay as they are; pre-roll stays deferred.

## 4. Natural termination: R16 s3.6

Done in the product's study tool (`prv_end_guard_study` section 5, CLEAN, forward, at C-3 / C-4 / C-5, 1 and 2 ms). It compares
`shortRule` 0 (the guard at most a quarter of the note) with 1 (round 14's "no guard on a note under 4 G"). End corner is
against the note's own, in dB:

| Material | C-5 note | none | 2 ms, rule 0 | 2 ms, rule 1 |
|---|---|---|---|---|
| hat 6 ms, cut off | 1.5 ms | +2.0 | +0.0 (energy −0.7 dB) | +2.0 (not armed) |
| blip 20 ms, 1 kHz at a crest | 5.0 ms | +11.8 | −1.4 (−0.7 dB) | +11.8 (not armed) |
| sub 55 Hz at a crest | 100 ms | +60.4 | +0.6 | +0.6 (the same) |

Rule 1 leaves every note shorter than 4 G with today's corner. Rule 0 removes it at a cost of 0.6–0.9 dB of the note's energy.
The two rules agree on notes of 4 G or longer. The full table is in the report's evidence (`end_guard_study_cp9.txt`).

**Not reproduced: round 14's end-guard table (your product test 08 s3) and round 13's 1e-5 tolerance check.** Their
definitions are not in the handovers the product holds (R14 refers to them, and the R13 report has neither). Please restate
both, or say where they are, and the study tool will print them at Test Build 3.

## 5. Round 16 part 2 (s6), reconciled

- **The candidate in checkpoint 7.** Noted. Test Build 3's results will be labelled by their source commit, not as
  "checkpoint 6".
- **Properties (a)–(d) for the product's suite:** incoming note independent below 10⁻⁶, change zero outside the window,
  live = offline at 1 / 64 / 512 / 4096 and varying blocks, and no allocation or lock in `render` with every study on.
  These are planned for the study tool before Test Build 3 and will be in the native run at no extra build. They were not
  done at checkpoint 9.
- **Request 1** (`static_assert` that `std::atomic<int>` is always lock-free, beside `tailStats()`): agreed. It goes in with the
  next engine change before Test Build 3; it changes no sample.
- **Request 2** (Diagnostics setting studies under the engine lock): there is no in-app study switch. The reviewer agreed not to
  build the "Experimental DSP" block (review s21), so nothing in Test Build 3's app sets a study. If a listening switch is ever
  approved, it will set studies under the lock.
- **Request 3** (`placeInstrument` frees the old instrument inside the lock): **confirmed in the source** and registered as
  NEW-030. The proposed fix is a swap, with the old instrument freed after the lock. It is for review, in PR-AUD-001's area.
- **C14:** no change for Test Build 3, as proposed. `dropTailsOf` is not applied.
- **C15:** noted (the release's extra energy deepens the limiter by −0.5 to −0.9 dB for up to 150 ms with 16 full-level
  retriggers). No change is proposed; it is a listening item.

## 6. NEW-029 (the safety limiter across a song load): the product's measurement, for information

`prv_processor_test new029-limiter` (ctest `study.new029`, test-only). A loud song A pulls the limiter to a gain of 0.259
(−11.7 dB). B, unrelated and moderate, is loaded and played 10 ms later:
- **Today (retained):** B's first 150 ms are 5.5 dB quieter than the same load made long after A stopped, and its 150–500 ms
  are 1.0 dB quieter.
- **With the study's reset on a load (`replaceSong` only):** B starts as from a cold load (−85 dB sample for sample, the cold
  limiter's own unfinished recovery). The output is exactly silent between load and PLAY, so the reset cannot make a step.
- **Unchanged by the study:** STOP / PLAY of the same song and a whole-song undo (`exchangeSong`) keep the gain reduction.
- **Rapid loads:** five loads 5 ms apart are finite, within full scale, and deterministic.
- **Offline renders** start with a fresh player, so the reset makes live playback after a load match an offline render's
  start.

The decision is the reviewer's and the owner's. It is not a DSP-Lab request.
