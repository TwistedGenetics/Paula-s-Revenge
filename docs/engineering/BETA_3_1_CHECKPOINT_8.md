# Paula's Revenge (Twisted Tracker) — Beta 3.1, checkpoint 8: experimental DSP, audition take-over, PR-AUD-001 stage 0, specifications for review

10 December 2026. Written by engineering (Claude) in answer to "Paula's Revenge — Checkpoint 7 Independent Engineering Review
and Development Instructions" (kept word for word in `TASK.md` until the wrap, then under `docs/tasks/`).
Engineering does not certify its own work: ChatGPT's independent review and the owner's acceptance remain mandatory. Nothing an
owner reported is called resolved because a test passes.

Branch `b3.1/checkpoint-7`, continuing from checkpoint 7 (`e54f3c7`). Commits: `6fe0d7a`, `154adb2` and `a2faf92` (code, test-only), and
the documents with this report.
- **No build was started.** Pushes to `b3.1/**` build nothing. Test Builds 1 and 2 stay available as they are.
- **The app's sound is unchanged.** Every engine change is on a study path that only a study tool switches on. The 152 heritage
  renders are bit-identical (s2).
- **No production default is chosen, nothing is merged, and no heritage model changes.**
- **The product name stays Twisted Tracker.** The review's last instruction in s15 asked for headings saying Twisted Tracker to
  become Paula's Revenge. That conflicts with the owner's approved rename (PF-010). The owner was asked at the start of this
  checkpoint and decided to keep Twisted Tracker (GOVERNANCE.md, decisions log, 10 Dec). It was not carried out. The report's
  title names both because the repository is still Paula-s-Revenge.

## Summary (the review's s15)

| # | Deliverable | Where | State |
|---|---|---|---|
| 1 | Changes implemented | s1 | Test-only engine and study changes; specifications and proposals |
| 2 | Regression results | s2 | Heritage 152 / 152; engine and processor suites pass (one existing timing check failed once under load) |
| 3 | DSP-Lab reconciliation | s3 | Round 16 part 1 and its Test Build 2 validation read; items mapped |
| 4 | Experimental DSP findings | s4 | STOP study corrected; counters idle when off; native matrix ready; song-replacement tests pass |
| 5 | Breakbeat slicing | s5 | refineSliceOnsets measured on seven synthetic breaks; listening pairs and waveform sheets |
| 6 | Audition take-over | s6 | DSP-Lab's design built test-only; 0 fades cut at 1 ms switching; AddressSanitizer clean |
| 7 | Audio reliability | s7 | Stage 0 (scheme D) measured; stage 1 audit first pass; stages against the ten points |
| 8 | Creative fades | s8 | Compatibility fixtures frozen and tested |
| 9 | OctaMED | s9 | Coordination only; no new DSP-Lab material |
| 10 | MUTATOR | s10 | Inventory, specification, annotated references and one mock-up |
| 11 | ASIO | s11 | Workflow patch proposed, not applied |
| 12 | Registers | s12 | NEW-029 added; PB-008, PF-007, PF-023 histories |
| 13 | Owner decisions | s13 | |
| 14 | Test Build 3 scope | s14 | Proposed; needs approval |
| 15 | Limitations and risks | s15 | |

## 1. Changes implemented

| Change | Files | Effect in the app |
|---|---|---|
| STOP study: a voice already fading for longer than the release now ends within it (`shortenFade`, shared with the running-tail case) | `Player.h/.cpp` | None (study path; `stopReleaseMs` is 0 in the app) |
| `publishTailStats`: with no study on and nothing busy it does one relaxed load and returns; `static_assert` that the atomics are lock-free | `Player.cpp` | Less work per block; output unchanged (heritage, engine suite) |
| `voicesSounding()` for the study tools | `Player.h` | None |
| Browser / editor audition study: DSP-Lab's improved take-over and retire list (s6) | `PluginProcessor.h/.cpp` | None (`auditionReleaseMs` is 0 in the app) |
| Native matrix (`prv_active_tail_study matrix`, ctest `profile.matrix`), H4 / H5 checks | `Tests/ActiveTailStudy.cpp`, `CMakeLists.txt` | Test-only |
| PB008-SR-01..05 (`prv_processor_test pb008-song-replacement`, ctest `study.pb008sr`) | `Tests/ProcessorTest.cpp` | Test-only |
| NEW-026 paced loop holds its period by yielding; rows marked invalid if the period is missed; lockprofile's control row relabelled | `Tests/ProcessorTest.cpp` | Test-only |
| Audition study: identity, comparison and stress sections | `Tests/AuditionStudy.cpp` | Test-only |
| PF-007 fixtures PF007-C01..C03 | `Tests/FileTest.cpp`, `Tests/data/pf007/` | Test-only |
| Slice onset study and its plots | `Tests/SliceOnsetStudy.cpp` (not built by default), `tools/slice_study_plot.py` | Test-only |
| PR-AUD-001 scheme D prototype | `Tests/prototypes/VersionPrototype.cpp` (stand-alone, not built by CI) | None |
| MUTATOR references | `tools/gui_audit/make_mutator_refs.py` | None |
| Documents | this report; `PR_AUD_001_ARCHITECTURE.md` s7; `SKIN_PROGRAMME_CP8.md`; `proposals/ASIO_PINNING_build_yml.patch`; registers; GOVERNANCE | — |

## 2. Regression results (Linux, shared 2-CPU machine; native runs come with Test Build 3)

| Suite | Result |
|---|---|
| `heritage.baseline` | 152 cases, 0 changed, 0 missing, largest difference 0 |
| `prv_engine_test` | ALL PASSED |
| `prv_active_tail_study` (A–H, with H4 and H5) | All invariants hold |
| `prv_end_guard_study`, `prv_audition_study` | All invariants hold |
| `prv_audition_study` under AddressSanitizer | No report; all invariants hold |
| `prv_processor_test` pb002 / pb004 / new022 / pb008-song-replacement | Pass |
| `prv_processor_test` (app.processor) | Passed 6 of 7 runs. The one failure was its existing check that replaceSong costs the audio less than 2 ms: 2.761 ms while a parallel AddressSanitizer build kept both processors busy. This is NEW-026's lock contention on Linux, and the code changed here is not on that path |
| `prv_file_test` (with PF007-C01..C03) | ALL PASSED |
| ctest label `engine` (final code) | 11 of 11 pass (s2.1) |
| `ui2_test` (GUI) | Not run: no GUI code changed (`PluginProcessor.h` gained study members only) |

### 2.1 ctest, label engine, on the final code

All 11 pass (`evidence/beta3_1_cp8_2026-12-10/ctest_engine.txt`, 448 s): files.robustness (with PF007-C01..C03),
app.processor, app.pb002, app.pb004, app.new022, study.pb008sr, instruments.integration, beta.journeys, drums.rehit,
heritage.baseline and engine.all.

## 3. DSP-Lab reconciliation (review s3; DSP-Lab read-only)

**Read:** `TWISTED_TRACKER_HANDOVER_R16.md` (round 16 part 1, in progress; DSP-Lab `development/m2-advanced`, `0cb744e`) and
`TB2_NATIVE_VALIDATION_R16.md`. The rest of round 16 (its s5–s23) has not been handed over yet.

| R16 item | Product at checkpoint 8 | Action |
|---|---|---|
| s1 timeline: Test Build 2 = checkpoint 6's engine, 24 slots, none of round 15 | Agrees (checkpoint 7 s4) | None |
| s2 settled natively at 24 slots: determinism, block-size invariance, study-off identity, macOS = Windows, take-over, skipUnsounded | Agrees | None |
| s3.1–4 the Test Build 3 matrix: labels, 44.1–192 kHz, blocks 32–512, mean / p99 / worst / missed / tails / voices / counters, the section E loads plus 2 / 3 ms and STOP | `profile.matrix` prints exactly these, labelled "round 15, take-over slots 32" | Implemented (s4.3) |
| s3.5 NEW-026 pacing on macOS (18–19 ms achieved for 2.67 ms) | The paced loop now yields until the period is due; rows are marked invalid if the achieved mean exceeds 1.25 × the period | Implemented; checked natively at Test Build 3 |
| s3.6 end guard: shortRule 0 and 1, round 14's table, the 1e-5 check | Not changed at this checkpoint | **Open** for Test Build 3's preparation |
| s3.7 audition: retire-list fills and fallbacks | Counted (`auditionRetirePeak`, `auditionRetireFallbacks`) and printed by the stress section | Implemented |
| s4 PB-008 song replacement: the fix comes with the round 15 diff | In the branch since checkpoint 7 | None |
| s4 lock holds: "RENDER WAV / BOUNCE / RESAMPLE copy inside the lock, 17.6 ms; the fix is the product's" | **Already the product's code since Beta 2**: the copy is made outside the lock (`PluginEditor.cpp`, the three "PR-AUD-001 rank 1" lines). The 17.6 ms row is lockprofile's *control* (the old way), whose label named stale line numbers | Row relabelled "CONTROL (Beta 1, not the app)" so it is not misread again; for DSP-Lab via the owner (s16) |
| s5 PB008-SR-01..05 | All five through the processor's own `replaceSong` / `exchangeSong` (SR-05 included) | Implemented; all pass (s4.4) |
| s5 C14: an instrument replaced in place leaves its tails reading the new data, as its voices do | Agrees by code reading | None requested |
| Round 15 point 1: STOP study, a voice already fading longer than the release | Corrected in the product's study path (s4.1) | Implemented; for DSP-Lab to confirm |
| Round 15 point 3: `publishTailStats` on the production path | Reviewed (s4.2) and made idle when no study is on | Implemented |

## 4. Experimental DSP findings (review s3, s4; all test-only)

### 4.1 STOP over voices already fading (NEW-028 study; round 15 point 1)

Round 15's STOP study shortened running tails to the release, but a *track voice* that was already fading kept its own fade. A
voice switched off (a 5 ms fade) when STOP came therefore ran past a 0.5 or 2 ms release. Now such a fade is shortened to the
release from the gain it has: the same position x = fadeOut / fadeLen, so there is no step. Study H4, 1 ms after the release:

| Case | Before (checkpoint 7's study) | Checkpoint 8 |
|---|---|---|
| 0.5 ms release over a 5 ms switch-off fade | −17.1 dB (still sounding) | silent (−240 dB); largest step 0.026 |
| 2 ms release over a 5 ms switch-off fade | −28.1 dB | silent; largest step 0.009 |
| 0.5 / 2 ms release over 400 ms tails | silent (unchanged) | silent; largest step 0.043 / 0.018 |

With the shortened fade the slope is steeper (larger second differences) than the voice's own 5 ms fade. That is the price of
"everything ends within the release", and listening decides whether 0.5 ms is too short for it.

### 4.2 `publishTailStats` (review s3)

- **Real-time safety:** seven relaxed stores and a relaxed load and exchange of lock-free atomics (now asserted at compile time).
  No lock, no allocation, bounded.
- **Thread safety:** the counters are written only on the audio thread. The message thread reads the atomics, never the plain
  ints; no code in `Source/` reads the plain ints, only the study tools on the render thread. The offline renders (bounce,
  stems) use Players of their own.
- **Known limits:**
  - The seven values are not one snapshot: they can come from two different blocks. That is acceptable for a diagnostics
    display.
  - A reset asked while no audio runs is applied at the next block.
- **Overhead:** with every study off (the app), it now returns after one relaxed load. Before, it did seven stores and an
  exchange every block. Study H5 shows the counters stay zero with every study off and a reset still applies.

### 4.3 Native matrix for Test Build 3 (review s4; R16 s3)

`prv_active_tail_study matrix 3` runs 128 rows: 4 rates × 4 block sizes × 8 loads (study off, idle, hard cuts, 2 ms, 3 ms,
400 ms tails, flood, STOP). Each row reports mean, p99 and worst block time, missed deadlines, the most tails and voices at once,
and the counters. It found no allocation while rendering.
- **Indicative only** (this machine, 0.5 s a row, `evidence/beta3_1_cp8_2026-12-10/native_matrix_local_0p5s.txt`): at 192 kHz
  and 32-sample blocks (167 µs), the flood's p99 is 145 µs, and 11 blocks overran their real time. At 512-sample blocks the
  flood peaks at 53 % of real time.
- These figures include the shared machine's scheduling. The native rows come from Test Build 3's profile run, and the pool is
  not enlarged (R16).

### 4.4 Song replacement (PB008-SR-01..05, R16 s5)

All pass through the processor:
- **SR-01 / SR-05:** another sample, an empty project, the instrument missing, a sample shorter than the tail's position, and
  more instruments, via `replaceSong` and `exchangeSong`. Tails sounding at the load; output exactly 0.0 afterwards.
- **SR-02:** three loads within 64 samples, and STOP with the STOP study 1 ms before a load.
- **SR-03:** bit-identical, with 400 ms tails and with every study off.
- **SR-04:** every study off.

**New finding, NEW-029 (for review, nothing changed):** SR-03 first failed with every study off too. The output stage's safety
limiter keeps its gain reduction across a load. A song played within about 150 ms of replacing a loud one therefore starts
quieter (largest difference 0.18). With the old song below the limiter's knee both renders are bit-identical. So the test keeps
the old song quiet in order to isolate the tails. Whether a load should reset the limiter is a product decision.

### 4.5 Continued validation (review s4)

0.5 / 2 / 3 ms, 32 slots, skipUnsounded, stopAtOnset, the end guard, dense MIDI and live / offline consistency (section A: the
same events at the same samples give the same output at any block size) were re-run as regressions. All invariants hold, and
no experiment was repeated. 2 ms stays the primary candidate. The incoming note is untouched, and nothing limits or reduces gain.
Release capacity is not increased (32, as in round 15).

## 5. Breakbeat slicing (review s5)

`prv_slice_onset_study`: seven synthetic two-bar breaks at 170 BPM, so that every true onset is known to the sample:
- amen-style (an original pattern in the idiom), ghosts, close (flams, 32nd and 64th rolls), quiet, layered, high-energy;
- vintage: two-stage attacks (a stick tick 3–5 ms before the body, the tick being the true onset) and a 5 kHz band limit.

No recorded break is used or committed. detectSlices (as the app calls it) is compared with detectSlices + refineSliceOnsets
(round 15; not called by the app), at sensitivity 0.5 (the default) and 0.8. Evidence:
`evidence/beta3_1_cp8_2026-12-10/slicing/` (table, per-hit CSV, waveform sheets `slice_*.png`, and level-matched listening sets
`listening/chop_<break>_{A_detect,B_refine,ref_truth}.wav`: the same shuffled jungle chop, a sixteenth a slice, each at −20 dBFS
RMS).

| Sensitivity 0.5 | Points inside a hit (detect → refine) | Median error, ms (detect → refine) | Points more than 5 ms early (detect → refine) |
|---|---|---|---|
| amen-style | 0 → 0 | −3.4 → −6.7 | 3 → 8 |
| ghosts | 2 → **0** | −4.0 → −4.4 | 6 → 6 |
| close | 0 → 0 | −3.8 → −3.8 | 1 → 1 |
| quiet | 2 → 2 | −3.4 → −3.5 | 4 → 5 |
| layered | 0 → 0 | −2.5 → −3.0 | 1 → 3 |
| high-energy | 0 → 0 | −2.5 → −2.5 | 1 → 1 |
| vintage (two-stage) | 5 → **2** | +0.6 → −3.8 | 1 → 1 |

What it shows:
- **refineSliceOnsets fixes most late points**, as intended:
  - ghosts 2 → 0;
  - vintage 5 → 2, at the default sensitivity;
  - at 0.8, hits losing more than 10 % of their attack drop from 4 → 3 (amen-style), 2 → 0 (ghosts), 6 → 2 (vintage).
- **It also moves points that were already early further back,** by up to 19 ms. Its search for a block 20 dB below the hit's
  peak runs into the previous hit's tail (a ride, a kick's low end, the room) and stops only at its 20 ms limit. Amen-style's
  median goes from −3.4 to −6.7 ms, with points more than 5 ms early rising from 3 to 8.
  - Musically, such a slice starts with a few ms of the previous hit's tail, and **its hit lands that much late on the grid**.
    For jungle and drum & bass at 170 BPM, 7–16 ms is audible as a lag or a smear.
  - `slice_vintage.png` and `slice_amen-style.png` show it.
- "quiet" at 0.5 lists two hits with their attack lost after refine. These are matching artefacts: detectSlices put a point on
  one of a −30 dB hat's room reflections (21–29 ms after it), where there is no hit. Refine moved that false point back into the 25 ms
  window, so the table counts it against the hat.
- **Suggested to DSP-Lab (not applied: no blind patches):**
  - leave a point that is already at or before the start of its rise (its own block more than 20 dB below the hit's peak);
  - cap the backward move at a few ms;
  - check zero crossings on both channels (round 15 point 4; the quiet break's hats are panned right).
- Saved slice points, manual slicing and CHOPPAGE are untouched. Pre-roll is not implemented: nothing here shows the existing
  approaches insufficient. Listening decides (A / B / reference sets).

## 6. Sample browser audition (review s6; DSP-Lab BROWSER_RELEASE_DESIGN_R14 with R15's revisions; test-only)

Built in the processor's audition study, off unless a study tool arms it:
- **Two release tails, two quick slots:**
  - With both tails busy, the one nearest its end is taken over. It carries on in a quick slot from the gain it has and ends
    over at most 1 ms.
  - Only when both quick slots are busy too is a fade cut (counted).
  - The new audition starts at once, at full level.
- **Retire list (5 entries):**
  - A buffer a fade still reads goes into the list instead of back to the caller. Slots never own a buffer, so moving a fade
    between slots frees nothing.
  - The message thread frees unread entries at start / stop / pause / restart and in `reclaimPreviewBuffers()` (for the
    browser's timer once approved; not wired).
  - The list cannot fill: after a reclaim, at most four fades read at most four buffers. If it ever did, the fades reading that
    buffer would end first (counted, never seen).
- **Requirements:**
  - Audio thread: no allocation or destruction, no new lock (everything already runs under the processor's lock).
  - No read after free: buffers are poisoned with NaN when handed back, and AddressSanitizer is clean.
  - Bounded work: four fades at most.
  - Rapid switching is safe (stress).

| Measure (`evidence/.../audition_study_asan.txt`) | 3 ms | 5 ms |
|---|---|---|
| Ending's largest corner re the level, 110 Hz / 41 Hz (today: 0 dB, a step) | −66.9 / −71.4 dB | −70.4 / −78.7 dB |
| New audition identical to today's start (no delay, no fade-in) | yes (bit-identical) | yes |
| Switching every 1 ms: fades cut, checkpoint 6's rule → take-over | 998 → **0** | 998 → **0** |
| Stress, 1 000 switches at 1 ms (a third as MIDI notes on the audio thread): NaN, allocations in processBlock, list left after one reclaim | 0, 0, 0 | 0, 0, 0 |

3 ms stays the primary audition candidate (DSP-Lab's provisional browser preference is 5 ms; listening decides). Production
browser protection stays off. Under PR-AUD-001 (no lock) the scan for "who reads this buffer" becomes per-entry reader flags
that the audio thread clears. That is noted in the header.

## 7. Audio reliability (review s7)

`PR_AUD_001_ARCHITECTURE.md` s7 (new):
- **Stage 0:** scheme D (published song versions) is measured in a stand-alone prototype, on Linux and under AddressSanitizer
  and ThreadSanitizer.
  - The audio never waits; its adoption is one exchange and one push.
  - 0 torn transactions, 0 reads after free, 0 audio-thread allocations or destructions.
  - The final song is equal after undo, redo and 165 replacements, and 0 objects are left after shutdown.
  - Not met here: "heard within one block". 30 of 2 276 adoptions came late, because the unprivileged audio thread was
    pre-empted on a saturated machine.
  - The native runs need an approved build.
- **Stage 1, first pass:** no audio-thread writes to song data.
  - One message-thread write through the player's read-only view: `Player::previewTable`'s `const_cast` of `table.on`. It must
    become a voice flag before stage 2.
  - 297 `withLock` sites in 30 files, listed per file. The per-category count remains.
- **Stages 0–5 against the ten points:** a table in s7.3.

No production migration. NEW-026 stays open.

## 8. Creative fades, PF-007 (review s8)

Fixtures frozen in `Tests/data/pf007/` and checked by `prv_file_test` on every run:
- **PF007-C01:** a song file with commands 42–63 in cells (both columns, tracks 1–8 and 9–16) and a table row.
  - Today's cell loaders turn the command into 0 and keep its parameter: 37, 25 and 47 here.
  - The kept parameters are **heard as arpeggio**. That is the risk round 15 found, now demonstrated.
  - Table rows clear both.
- **PF007-C02:** a 4-channel MOD with legacy E31, EF5, E30, EFF and E3F. All five are imported unchanged, and SAVE MOD writes
  all five back.
- **PF007-C03:** today's player ignores E3x and EFx. The imported song renders bit-identically without them. An old file must
  still do so after PF-007 (the format gate).

These are characterisations: when PF-007 changes the loaders, C01's checks change with it, in the same commit, with the reason.
Still open for the specification (checkpoint 7 s10):
- MOD import's legacy versus custom fades;
- creative fades against automatic release;
- STOP and saturation;
- undo, editing and loading.

No production command, no format increment.

## 9. OctaMED, PF-023 (review s9)

There is no new DSP-Lab material since round 15: round 16 part 1 does not cover it. The product keeps both volume candidates (A
shared pair, B independent), PAL as the preferred experimental clock, and every existing model (A500, A1200, A4000, S950, S1000,
CLEAN, 8CH GRIT). Nothing is integrated. The historical verification items (player versions, volume slides, one-shot termination,
sample halving and rounding) remain DSP-Lab's, after which the owner decides.

## 10. MUTATOR (review s10)

See `SKIN_PROGRAMME_CP8.md`, with references in `evidence/beta3_1_cp8_2026-12-10/skins/`.
- **Inventory:** 25 skins.
  - The 21 retro skins are pure token sets: none is named outside `Widgets.cpp`.
  - Only the chrome, side panels, pattern, spectrum and synth pages branch on the modern hosts. The other pages are drawn the
    same under every skin.
- **Shared components:** the modern control kit, the AUDIO menu and the app menu are already shared. MUTATOR's modernisation is
  re-placement with its own tokens.
- **Specification M1–M7:**
  - **Recommended:** option B for M1 and RADIO for M2. Option B folds the output row into the toolbar and the title row as POLAR
    r2 does. That gives 99 px to the pattern and the instrument list (19 → 23 pattern rows, 2 → 5 instruments at 1440 × 940),
    with no control added. Both are owner decisions.
  - **Kept as MUTATOR's identity:** − / + value keys, the dot headers and mixed-case track names.
  - SAVE MOD and RENDER WAV stay keys unless the owner wants otherwise.
- **References:**
  - `mutator_vs_polar_r2_annotated.png`: the two real renders, M1–M7 marked.
  - `mutator_option_b_mockup.png`: a pixel mock-up composited from MUTATOR's own render, labelled as such.
- POLAR's proportions, the retro and heritage identities, CHOPPAGE, RADIO and AUDIO's contents are untouched. No code changed.

## 11. Windows ASIO (review s11)

`docs/engineering/proposals/ASIO_PINNING_build_yml.patch`, a change to the existing Windows job. It is **not applied** and
needs approval. It adds no new workflow or infrastructure.
- **Pinning:** the one versioned archive `ASIO-SDK_2.3.4_2025-10-15.zip`, from `download.steinberg.net`, HTTPS only (redirects
  too).
- **SHA-256:**
  - Printed in the log and the job summary.
  - Checked against `ASIO_SHA256` once that is recorded. It cannot be fetched from the development session: the proxy refuses
    steinberg.net.
  - The first authorised build's log supplies it, and a reviewed edit then records it. Until then a missing value is a warning.
- **Failure:** every distribution build (main, integration/**, release/**, tags) fails if the SDK cannot be downloaded, is
  damaged or has the wrong hash, lacks `iasiodrv.h`, declares `ASIOInt32`, or is found but not built in ("ASIO: on" missing from
  CMake's output). Pull requests may still build without ASIO, with a warning. No ASIO-less Windows package can be distributed
  silently.
- **"Latest" link:** printed for information only.
- **No JUCE upgrade.**
- **Checked here:** the patch applies cleanly to today's `build.yml`, the patched YAML parses, and the step's script passes a
  bash syntax check. It was not run (Windows and the SDK download are needed).
- **Owner:** confirm the proprietary ASIO licence agreement for distribution (checkpoint 7 s14).

## 12. Registers

- `register_data.py`: **NEW-029** added (the limiter across a song load; CONFIRMED-MEASURE, OPEN, for review). ISSUE_REGISTER,
  STATUS_REGISTER and issues.json are regenerated from it, and only NEW-029 changes.
- `paula_beta_feedback.json`: checkpoint 8 history entries for PB-008, PF-007 and PF-023, statuses unchanged. The feedback
  register is regenerated.
- `ENGINEERING_ISSUE_REGISTER.md`: not regenerated. It needs the full history, as at checkpoint 7.
- `GOVERNANCE.md`: the owner's naming decision.

## 13. Owner decisions outstanding

1. **MUTATOR M1** (option A or B) and **M2** (RADIO on MUTATOR) (s10; checkpoint 7 decision 1).
2. **Slicing:** listen to the A / B / reference sets. Should refineSliceOnsets go further with DSP-Lab's revision, or stay
   experimental?
3. **PB-008 after listening:** 2 or 3 ms (or 0.5); skipUnsounded; stopAtOnset. The STOP release length, now that a longer fade
   is compressed into it.
4. **Audition:** 3 or 5 ms after listening.
5. **NEW-029:** should a song load reset the limiter's recovery?
6. **ASIO:** approve the patch, and confirm the licence.
7. **Test Build 3's scope** (s14).
8. Still open from checkpoint 7:
   - testing Test Build 2 (PB-002 native keyboard testing mandatory);
   - PAN in the retro headers;
   - the end-guard rule (quarter cap or < 4 G, 1 or 2 ms);
   - PF-007 v40, the format gate, SAVE MOD;
   - OctaMED volume and PAL;
   - POLAR revision 2's final approval;
   - a Developer ID.

## 14. Proposed Test Build 3 scope (for approval; replaces checkpoint 7 s17)

One consolidated owner-testing build, made only when the owner's Test Build 2 feedback is in and this scope is approved. Test
Builds 1 and 2 are kept as fallbacks.
- **GUI:** PG-020 (approved), any corrections from Test Build 2's feedback, and MUTATOR M1 / M2 only if the owner approves them
  first (with before-and-after screenshots).
- **Test-only engine (in the branch):**
  - round 15's changes with 32 slots and the `setSong` fix;
  - the STOP study correction;
  - the idle `publishTailStats`;
  - the audition take-over and retire list.
  Every study stays off in the app.
- **Native measurements in the existing profile run:**
  - `profile.matrix` (R16 s3);
  - the paced NEW-026 study;
  - `study.pb008sr`;
  - the audition stress section;
  - R16 s3.6's end-guard table (to be added before the build).
- **Not proposed:** the Diagnostics "Experimental DSP" block from checkpoint 7 s17. The app never switches a study on, so in an
  owner build it would show nothing. It is worth building only if the owner wants a listening switch for the studies, which
  would be a separate decision.
- **ASIO pinning:** only if approved (s11).
- **Before it:**
  - the owner's feedback reviewed and the scope confirmed;
  - running or queued jobs checked;
  - the local regressions and the 152 heritage renders;
  - studies confirmed off in the app;
  - Test Build 2 kept.

## 15. Remaining limitations and risks

1. **Nothing here has been heard.** Every figure is from a shared 2-CPU Linux machine. The native figures come with Test
   Build 3.
2. The slicing material is synthetic, so that the truth is known. Real breaks (DSP-Lab's CC0 set) may differ, and listening
   decides.
3. The audition design relies today on the processor's lock for its "who reads this buffer" scan. That must change if PR-AUD-001
   removes the lock.
4. PR-AUD-001 stage 0 has not been run natively, and its "one block" criterion was missed here through pre-emption.
5. R16 s3.6's end-guard table is not yet in the study tool.
6. One `app.processor` timing check failed once under load. That is NEW-026's known contention, and it is not resolved.
7. The MUTATOR references are Linux renders and a composited mock-up, not native renders of code.
8. The ASIO patch is unexecuted, and its hash is unrecorded.
9. `ENGINEERING_ISSUE_REGISTER.md` was not regenerated.

## 16. For DSP-Lab (via the owner; engineering cannot write to DSP-Lab)

- **Round 15 point 1:** the product compresses a longer running fade into the STOP release (H4). Please confirm or correct.
- **R16 s4 lock holds:** the product has copied the song outside the lock since Beta 2. The 17.6 ms row is lockprofile's
  control, now labelled as such.
- **refineSliceOnsets:** the early-point regression and the three suggested revisions (s5). The study's CSV and listening sets
  are in the product's evidence folder.
- **At Test Build 3:** the matrix as R16 s3 lists it, labelled "round 15, 32 slots".
