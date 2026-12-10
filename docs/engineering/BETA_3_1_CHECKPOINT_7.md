# Twisted Tracker — Beta 3.1, checkpoint 7: AUDIO dropdown (PG-020); DSP-Lab rounds 14 / 15 reconciled; plans for review

10 December 2026. Written by engineering (Claude) in answer to "Twisted Tracker — Checkpoint 7 Engineering Review and Next
Development Programme" (kept word for word in `TASK.md` until the wrap, then `docs/tasks/BETA_3_1_CP7_REVIEW.md`). Engineering does
not certify its own work: ChatGPT's independent review and the owner's acceptance remain mandatory. Nothing an owner reported is
called resolved because a test passes.

Branch `b3.1/checkpoint-7`, continuing from Test Build 2's checkpoint. Commits: `a4f7d90` (PG-020), `75c21d2` (registers),
`f741f1f` (DSP-Lab round 15 candidate, test-only), and this report.
- **No build was started.** Pushes to `b3.1/**` build nothing. Test Build 2 (`1.01.0-beta.3.1-test.2`, run 48530277931, `b341dba`)
  and Test Build 1 (run 48410084649) stay available as they are.
- **The app's sound is unchanged.** PG-020 is GUI only. The round 15 candidate is test-only: every study is off unless a study tool
  switches it on, and the app never does. The 152 heritage renders are bit-identical (section 6).
- **No production default is chosen**, nothing is merged, and no heritage model changes.

## Summary (the review's section 25)

| # | Deliverable | Where | State |
|---|---|---|---|
| 1 | AUDIO dropdown, screenshots, tests | s1; `evidence/beta3_1_cp7_2026-12-10/pg020/` | Implemented locally; ui2_test 794 / 794 (Linux) |
| 2 | Feedback register | s2 | PG-020 added; register sources back in line |
| 3 | Owner-testing checklist | s3 | Consolidated, with the review's status categories |
| 4 | DSP-Lab handover reconciliation | s4 | Rounds 14 and 15 compared with checkpoint 6; plan; round 15 integrated test-only |
| 5 | Native DSP measurements | s5 | Test Build 2's output analysed; no build requested |
| 6 | Anti-click findings | s6 | 24 against 32 slots; STOP; song replacement defect fixed (test-only path) |
| 7 | Pre-roll | s7 | Analysed; not recommended for implementation now |
| 8 | PF-007 | s10 | Reconciled with DSP-Lab's round 15 spec; one loader finding confirmed |
| 9 | OctaMED | s11 | Coordination only; nothing integrated |
| 10 | PR-AUD-001 | s12; `PR_AUD_001_ARCHITECTURE.md` s6 | Staged migration specification with acceptance criteria |
| 11 | Windows ASIO | s14 | Recommendation (no workflow change) |
| 12 | Roadmap | s16 | Updated |
| 13 | Decisions and limitations | s18, s19 | |
| 14 | Test Build 3 scope | s17 | Proposed; needs approval |

## 1. PG-020 — STEPPED, 8-BIT, 8CH GRIT and LED into the AUDIO dropdown (review s3)

**What changed (`a4f7d90`, GUI only).**
- **AUDIO's list has two groups.** PLAYBACK MODEL: A500, A1200, A4000, S950, S1000, CLEAN, one ticked. PLAYBACK OPTIONS:
  STEPPED, 8-BIT, 8CH GRIT and LED, each ticked as set.
- **Greyed where the model fixes the option, as the keys were.** S950: STEPPED on and fixed. S1000: STEPPED off and fixed.
  8-BIT and LED: off on both Akai models. 8CH GRIT: only on the Amiga models.
- **Each entry presses the window's own key, now hidden.** So the callbacks, LED's undo entry, the saved settings and the
  model restrictions are the ones the keys had. The list is built from the keys' state each time it opens. `refreshAll()` sets
  that state from the player and the song, so a loaded project or restored settings show correctly.
- **POLAR.** The four keys leave the bottom row: AUDIO, FOLLOW, BIG VIEW, PANELS, the skin, SPECTRUM, FX2, AUTOMATION, REC AUTO,
  RADIO, MORE. GROOVE and LIVE stay in MORE, and no row is added. The freed width is left empty. The keys stretch to the row's
  existing limit (1.12 of the approved widths), as before on wide windows: at 1440 × 940 they are about 12 % wider than in Test
  Build 2. Pattern height and every POLAR measurement are unchanged (10 of 10 at 1440 × 940 and at 1280 × 800).
- **MUTATOR** ("apply this design to the modernised skins"). Its output row becomes AUDIO and the L / R meter, replacing six
  model keys and four option keys. SEP / VOL and the view row are unchanged. Flagged for review: this is a visible change to
  MUTATOR.
- **Unchanged:** the 21 retro skins keep their keys, and POLAR's checkpoint 3 reference layout (tools only, for measurements)
  is kept.
- **OctaMED Standard / HQ (PF-023)** will be two more entries in the models' table once approved. Nothing else needs to change.

**Tests (Linux, headless):** ui2_test **794 / 794** (778 before + 16 new). Section T, for POLAR and MUTATOR, checks:
- the toolbar: no model or option key shown or in MORE;
- the list's groups and order;
- each model through the list (ticked, shown on AUDIO);
- each option switching only its own setting, with LED undoable;
- the S950 / S1000 / CLEAN restrictions, and options kept through a visit to an Akai model;
- a project with LED on loaded from disk, and saved settings restored (A1200, STEPPED off, 8-BIT on, 8CH GRIT off): the list
  ticks what is in use;
- the retro skins keep their keys and come back whole.

The existing POLAR revision 2 checks were updated: the bottom row at 1440 × 940 and at five sizes, and MUTATOR / WORKBENCH
after a visit to POLAR.

**Screenshots** (real application, Linux headless, 1× scale), in `evidence/beta3_1_cp7_2026-12-10/pg020/`:
- `pg020_comparison_sheet.jpg`;
- before / after of POLAR at 1440 × 940 and 1280 × 800, and of MUTATOR at 1440 × 940;
- the AUDIO list before and after, and the list under S950.

The native GUI step's images come with Test Build 3.

**For the owner and the reviewer:**
1. **The options' state is no longer visible without opening the list.** LED's lit key used to show the filter switching
   during playback (E0x commands). Whether a small indicator on the AUDIO key is wanted is a separate decision; nothing was added.
2. **MUTATOR's output row** (above).

## 2. Feedback register (review s21)

- **PG-020 registered:** "Automated validation complete" (local Linux), target Test Build 3, independent verification and owner
  confirmation pending.
- **The register's source had drifted from what was published.** PG-016 to PG-019's Test Build 2 updates were in
  `PAULA_BETA_FEEDBACK_REGISTER.md` but not in `paula_beta_feedback.json`. The JSON now holds them exactly as published, and
  regenerating reproduces the register (its summary counts are now correct too).
- **The engineering register had the same drift.** NEW-026 and PR-AUD-001's checkpoint 4 note were in `issues.json` only. Both
  are back in `register_data.py` as published: every existing item regenerates identically.
- **Added:** NEW-027 (s9) and NEW-028 (s9).
- **Not regenerated:** `ENGINEERING_ISSUE_REGISTER.md`. It reads the full commit history, and this session has a shallow clone;
  it does not yet list NEW-027 / NEW-028.

## 3. Owner-testing checklist (consolidated; review s4, s21)

Status of each item, in the review's terms:
- **Implemented**
- **Awaiting independent review** (ChatGPT)
- **Awaiting owner testing**
- **Experimentally validated** (measurements only)
- **Blocked**
- **Approved**
- **Resolved** (owner-confirmed only)

Mark each test **OK / NOT OK / NOT TESTED** with a note (Help > Feedback Notes keeps them with the build and skin).

| Item | Build | State |
|---|---|---|
| PG-016 RADIO, PG-017 scrolling, PG-018 / PG-019 track headers | Test Build 2 | Implemented; awaiting independent review and owner testing |
| PG-020 AUDIO dropdown | Test Build 3 (proposed) | Implemented locally; awaiting independent review; awaiting owner testing |
| PB-002 native keyboard testing | Test Builds 1 / 2 | Awaiting owner testing (mandatory) |
| PB-008 anti-click (studies) | test-only | Experimentally validated; no production duration approved |
| NEW-026 | Test Build 2 diagnostics | Not reproduced natively in Test Build 2; open |

**Test Build 2 — now (unchanged from its report, s7, plus the review's s4 additions):**

A. **RADIO** (POLAR):
- on the bottom row at the minimum window size, and with Interface Size larger;
- its light shows while the radio plays;
- it opens and closes the radio page;
- nothing overlaps.

B. **Scrolling** (ARRANGER, SEQUENCE, BLOCK), each with a conventional mouse wheel, a Magic Mouse, the trackpad and (Windows) a
precision touchpad:
- horizontal and vertical;
- a long arrangement;
- drag-and-drop edge scrolling;
- different window sizes and **full screen**;
- **new:** try a deliberate diagonal swipe in the ARRANGER. One axis is chosen per gesture. Does that get in the way of moving
  diagonally on purpose? Note it rather than expecting a change before your feedback.

C. **Track headers** (POLAR, then MUTATOR):
- no PAN;
- names in normal 8-track view;
- double-click renaming;
- names right in every bank (1–8, 9–16);
- long-name shortening;
- M / S;
- automation and activity indicators, and meters;
- BIG VIEW;
- an old song's panning and the mixer's PAN;
- the retro skins still have PAN in their headers: keep it that way?

D. **Sound:** listen for regressions only. Windows: the NEW-026 check (open a song while another plays).

**Test Build 3 — when it is made (s17), in addition:**

E. **PG-020 AUDIO** (POLAR, then MUTATOR):
- no STEPPED / 8-BIT / 8CH GRIT / LED keys on the bar;
- AUDIO's list shows PLAYBACK MODEL and PLAYBACK OPTIONS;
- the ticks match what you hear;
- switching each option sounds as the key did;
- under S950 / S1000 the fixed options are greyed;
- a saved project reopens with the right ticks;
- RADIO still on the bar; nothing overlaps at the smallest window;
- MUTATOR's output row: acceptable?

## 4. DSP-Lab rounds 14 and 15 against checkpoint 6 (review s6)

**Read:** `TWISTED_TRACKER_HANDOVER_R14.md` and its successor `TWISTED_TRACKER_HANDOVER_R15.md` (DSP-Lab `development/m2-advanced`,
`12dabca`, round 15 closed at `44fb623`), read-only. Round 15 is incremental on round 14. It is made against checkpoint 6's code
(`c4ec656`) and **keeps checkpoint 6's own work** (skipUnsounded, stopAtOnset, active tails, the end guard, the audition release,
NEW-026's diagnostics). It is one diff (`round15_candidate.diff`, 4 files, +145 / −13).

**Reviewed line by line before use, not applied blindly.** It applies cleanly to checkpoint 7 (whose engine is checkpoint 6's).

| Item | Product (checkpoint 6 / 7) | DSP-Lab | Overlap / conflict | Action |
|---|---|---|---|---|
| Fixed release 0.5 / 2 / 3 ms | `setTailStudy`, test-only | Same; listening decides | None | Unchanged |
| skipUnsounded | Product's proposal (cp 6) | **Supported**, independently verified | None | Kept in the candidate |
| stopAtOnset | Product's proposal (cp 6) | Keep study-only; trims only the worst case | None | Study-only |
| Quick take-over slots | 24; full-mask test shifts by `kQuickTails` | 32; `kQuickFull` avoids a shift by 32 (undefined behaviour) | Same mechanism; size and the UB fix differ | **Integrated test-only** (review s8 supports it provisionally) |
| Counters | Engine ints, read by study tools | `tailStats()`: seven relaxed atomics published once a block | Additive | Integrated; the Diagnostics UI block is for Test Build 3 (s17) |
| Song replaced while tails sound | **Defect** in cp 6's study path: tails read the new song (up to +8 dB with 400 ms tails) | `setSong` drops every tail | Fix in the shared path | **Integrated**; regression check in the product's study (s6, H1) |
| End guard: region ends | Always guarded (cp 6) | Switch, off by default (117 of 159 seamless joints dipped when on) | Behaviour of a study changes | Integrated as a switch; off |
| End guard: short notes | Quarter-length cap | Rule "no guard under 4 G" as an option | Two rules to compare | Integrated as `shortRule` (0 = cp 6's cap, the default) |
| STOP | Hard cut (NEW-028) | Study: release first, then `resetSwitches` | New | Integrated as `setStopReleaseStudy` (0 = off) |
| Slice onsets | `detectSlices` | `refineSliceOnsets` (not called by the app) | New | Integrated, not called (s8) |
| Browser release | 3 / 5 ms study, two slots, hard stop when both busy | 1 ms take-over moving buffer ownership; 5-entry retire list | Overlapping design; product's audition study is older | **Planned, not integrated** (s9) |
| PF-007 | Product spec s8–9 | `PF_007_RECONCILED_SPEC_R15.md` to replace them | Supersedes | s10 |
| OctaMED | Product research notes | `OCTAMED_PF023_R15.md` | Information | s11 |

**Points for DSP-Lab from the source review** (the specifications stay aligned; engineering did not change DSP-Lab's code):
1. **STOP study, a voice already fading** keeps its own fade (`fading`) even when that fade is longer than the release. So
   "everything ends within the release" holds only for fades shorter than it. The fix would be the shorter of the two; left as
   given, for DSP-Lab to confirm.
2. **The tails' render gate no longer needs `tailStudyMs > 0`** (the STOP study can start tails with it at 0). With every study
   off there is still nothing busy, so it is bit-identical. Confirmed by the heritage and engine suites (s6).
3. **`publishTailStats()` runs every block in the application too:** seven relaxed stores and one exchange, no lock and no
   allocation. That is a change to the production code path, with no output change. Flagged for the reviewer.
4. **`refineSliceOnsets` checks zero crossings on the left channel only.**
5. **A song replaced with the STOP study on still cuts:** tails cannot outlive their song. That is one of review s14's cases to
   evaluate.

**Incremental integration plan (proposed order; each step bit-identical with studies off):**
1. **Done at this checkpoint, test-only:** round 15's engine diff, plus the product's own regression checks (s6).
2. **Test Build 3, test-only, if approved:**
   - Diagnostics' "Experimental DSP" block (shown only while a study is on): `tailStats()`, audition fades and cuts, driver
     dropouts, worst block against its duration;
   - DSP-Lab's product test 09 s6 matrix in the study tool (44.1 / 48 / 96 / 192 kHz; blocks 32 / 256 / 512; seven loads).
3. **Browser audition:** DSP-Lab's 1 ms take-over and retire list in the product's audition study (s9). A message-thread /
   audio-thread ownership change, so it is reviewed on its own.
4. **After listening and approval only:** any production default. Nothing in this plan activates production DSP.

## 5. Test Build 2's native measurements (review s8, s13, s18)

From `evidence/beta3_1_tb2_2026-12-10/native/` (macOS ARM64 run 48522969000, Windows x64 run 48530277931; 2-vCPU CI runners).
**No further build is requested for these.**

**Active tails, cost per block at 48 kHz** (round 13 candidate, 24 slots; median / worst, % of the block's real time):

| Load | macOS 512 | macOS 32 | Windows 512 | Windows 128 | Windows 32 |
|---|---|---|---|---|---|
| 16 tracks + 4 keys, study off | 1.9 / 2.6 | 2.0 / 12.4 | 3.7 / 8.9 | 3.7 / 15.6 | 3.9 / 64.2 |
| Study on, nothing sounding | 1.9 / 6.0 | 2.0 / 11.1 | 3.7 / 5.6 | 3.7 / 8.6 | 3.9 / 29.9 |
| 400 ms tails, every tail busy | 6.4 / 18.0 | 6.0 / 16.5 | 13.0 / 44.3 | 12.5 / 37.3 | 12.2 / 76.1 |
| + 16-key bursts every 1 ms (saturated) | 11.4 / 13.4 | 12.0 / 42.3 | 21.7 / 40.9 | 21.4 / 81.1 | 22.0 / 97.4 |

**Findings:**
- **The study costs nothing while nothing sounds:** the medians are identical.
- **Saturation costs about 6× the median on both platforms** (macOS 1.9 → 11.4 %, Windows 3.7 → 21.7 %).
- **The worst blocks on Windows include the runner's scheduling.** With the study off they already reach 64 % at 32 samples, so
  the medians are the comparable figures.
- **192 kHz was not measured natively** (the study's section E runs at 48 kHz). The per-sample cost does not depend on the rate,
  so the share of real time scales with it: × 4 at 192 kHz. That projects a saturated median of about 46 % on macOS and 87 % on
  Windows on these runners, consistent with DSP-Lab's 98 % on shared Linux.
- **Conclusion:** at 192 kHz a saturated tail pool is not safe on Windows hardware of this class. Whether a bounded alternative
  (DSP-Lab product test 09 s6) is needed depends on native figures at 96 / 192 kHz. They come with Test Build 3's study matrix
  (s4 step 2), not a separate build. The pool is not enlarged.

**Active tails, behaviour (24 slots; macOS and Windows identical, deterministic):**
- Sequencer take-over without cuts at 2–400 ms (sections B, D3: 1 236 take-overs, 0 cut, at most 60 of 64 busy).
- Key bursts cut from 64 keys at one sample (29 cut).
- **With skipUnsounded, no burst cuts** at any size. The peak stays at today's +12.2 dB (four key voices in phase) instead of up
  to +23.6 dB.

**Audition release (identical on both platforms):**
- The ending's corner is −67 / −70 dB at 110 Hz (3 / 5 ms) and −71 / −79 dB at 41 Hz, against 0 dB today. That holds for stop,
  pause, switch, restart, seek and MIDI.
- **Rapid navigation:** at a new sample every 2 ms, 3 ms cuts none and 5 ms cuts 498 of 500. At every 1 ms both cut nearly all
  (998).
- This is why 3 ms is primary (review s13). DSP-Lab's take-over design (s9) removes the cuts at every rate; it is not in the
  product yet.

**End guard (identical on both platforms), relevant to s9:**
- CLEAN linear sub ending at a crest, C-1 to C-5: +88 … +60 dB → +35 … +8 dB (1 ms) and +23 … +1 dB (2 ms). Energy unchanged.
- **Very short samples (1 ms at a crest), forward:** +63 … +38 dB → +11 … +29 dB, **at a cost of about 1.5 dB of their energy**
  (the guard takes a quarter of the note).
- Heritage models are unchanged unless switched.

**NEW-026 (Windows, run 48530277931):**
- replaceSong mean 3.9 ms. Audio waits ≥ 2 ms: 0 of 100 rounds.
- An empty `withLock` while the audio runs: mean 0.8 ms, worst 25.4 ms.
- Paced audio (128 samples every 2.67 ms; achieved 2.76 ms mean, 6.09 worst): replaceSong 2.2 ms mean, the empty `withLock`
  0.007 ms mean.
- **Reading:** under realistic pacing the lock is almost always free. Unpaced, the message thread can still wait tens of
  milliseconds for a lock the audio takes every block, which is the lock-starvation mechanism found on Linux. The severe
  delays of Test Build 1 (0.06–10 s) did not reproduce. **That does not close NEW-026** (s13).

## 6. Anti-click findings at this checkpoint (review s7, s8)

Round 15's engine diff is integrated test-only (s4), in `f741f1f`. Evidence: `evidence/beta3_1_cp7_2026-12-10/linux/`
(the study before and after, heritage, engine, and ui2_test for PG-020).

**Regression (Linux, this checkpoint, same machine before and after):**
- **Heritage: 152 cases, 0 changed, largest difference 0**, before and after.
- `prv_engine_test`: ALL PASSED, before and after.
- `prv_active_tail_study`: all invariants hold, before and after. That includes no allocation while rendering, and the same
  output at every block size and on a second run.
- Its sections A (determinism, block sizes 1–2048, study off), B (sequencer take-over) and G (break flams) are **bit-identical
  between 24 and 32 slots**.
- No new compiler warning in the changed files.

**24 against 32 quick take-over slots** (`prv_active_tail_study`, CLEAN, 400 ms tails; Linux, shared 2-CPU machine, so the
medians are the comparable figures):

| Case | 24 slots (checkpoint 6) | 32 slots (round 15) |
|---|---|---|
| 16 tracks retrigger every line + 16-key bursts every 1 ms, 10 s | 16 120 cuts; at most 64 busy | **0 cuts**; at most 72 busy |
| ... cost, median, 512 / 128 / 32-sample blocks | 13.6 / 20.2 / 18.5 % | 13.5 / 13.5 / 13.2 % (within this machine's noise) |
| 16 tracks + 4 keys re-pressed on the same samples (D3) | 1 236 take-overs, 0 cut | the same |
| 64 keys at one sample (D1, kick) | 29 cut; peak +23.6 dB | 21 cut; peak +25.0 dB |
| 128 keys at one sample (D1) | 93 cut | 85 cut |
| The same bursts with skipUnsounded | 0 cut; +12.4 dB (as with no study) | 0 cut; +12.4 dB |
| Bound per sample | 84 voice renders | 92 voice renders |

**Reading:**
- **32 slots remove every sequencer-driven cut** in these loads.
- **Only key floods at a single sample still cut, and skipUnsounded removes those too:** a note replaced before it sounded
  leaves nothing to release.
- **The cost** of the 8 extra slots is not measurable here. Natively it is up to 92 renders a sample (+9.5 % over 84) at
  saturation; the 192 kHz question (s5) stands.
- **Abrupt termination is not eliminated:** a flood of more than 32 notes that have sounded, within 1 ms, can still cut. Cuts are
  counted (`tailStats().cut`).

**New checks in the product's own study (section H):**
- **H1, song replaced while 400 ms or 2 ms tails sound** (`replaceSong`'s order: stop, then the new song): 0 tails left,
  silence after. This is the regression check for round 15's defect (DSP-Lab measured up to +8 dB from tails reading the new
  song).
- **H2, STOP over a sustaining sub:**

  | | Largest step | Corner | 1 ms after the release | Releases |
  |---|---|---|---|---|
  | Today (hard cut) | 0.835 | 0.835 | silence | 0 |
  | 2 ms release | 0.014 | 0.0006 | silence | 4 |
  | 3 ms release | 0.010 | 0.0003 | silence | 4 |
  | A500 (study not applied: heritage) | 0.296 | | | 0, unchanged |

- **H3, counters:** the published `tailStats()` equal the engine's own after a 64-key burst over 16 tracks (500 taken over,
  20 cut, quick slots peak 32 of 32, tails peak 40). `resetTailStats()` clears them at the next block.

**Unchanged:** release candidates 0.5 / 2 / 3 ms (2 primary, 3 alternative). No limiting or gain reduction is added; the
overlap peak is reported, not hidden. Incoming attack, timing, pitch and level are untouched (the new note is never processed).
No production duration is approved.

**Still to validate (s7 of the review):**
- keyboard audition;
- sequencer retriggers with the other playback models;
- live against offline renders;
- sample rates other than 48 kHz and buffer sizes in the native matrix (Test Build 3, s17).

## 7. Pre-roll (review s9)

**What it would be:** the outgoing release ends **at** the scheduled onset of the new note instead of starting there, so the old
and new sounds never overlap.

**What it needs:** the onset known at least one release length (2–3 ms) ahead.
- For the sequencer, every onset is known at its tick. A pre-roll is a second, earlier pass over the next tick's notes:
  lookahead within the engine, no added output latency.
- For live keys and MIDI the onset is not known ahead. So pre-roll cannot replace their anti-click protection (review s9), and
  they keep the outgoing release.

**Against the review's criteria** (analysis from the existing measurements; no pre-roll prototype was built or measured):

| Criterion | Pre-roll | Outgoing release (today's candidate) |
|---|---|---|
| Overlap peaks | None: the old sound is gone at the onset | Up to +4 to +6 dB for 2–3 ms (DSP-Lab round 13); not hidden |
| Breakbeat flams | Removes the worst case (a chop exactly on the next hit): native G1 worst +4.3 dB at 3 ms, +1.7 at 2 ms | stopAtOnset brings the same worst case to +0.1 dB (native G1) without lookahead |
| Outgoing sample shortening | Every outgoing note loses its last 2–3 ms before the onset | stopAtOnset shortens only where the old sample has an onset inside the release (16 of 29 cuts in G1) |
| Bass continuity | A sustained bass is faded 2–3 ms early at every retrigger: a small gap | Overlap instead of gap |
| Delayed notes, retriggers | Must be scheduled from the delay and retrigger commands ahead of time; each a new path | Unchanged paths |
| Pattern boundaries, song loops | Lookahead must cross block, sequence and loop boundaries (and live LOOP SECT) | Nothing to do |
| Tempo changes | The lookahead is in samples; a tempo change at the next tick moves the onset after the fade was planned | Nothing to do |
| Live editing, pattern edits during playback | An edit inside the lookahead window can remove the note the fade was made for: a fade with no onset after it | Nothing to do |
| Live / offline consistency | Same engine, so the same if implemented in the engine; offline render must use the same lookahead | Already the same |

**Recommendation:**
- **Do not implement pre-roll now.** Its only measured advantage, the worst-case flam, is already reduced to +0.1 dB by
  stopAtOnset (study-only) without lookahead.
- Pre-roll adds a scheduling path that touches delayed notes, retriggers, loops, tempo changes and live edits, and it shortens
  every outgoing note.
- DSP-Lab round 15 reaches the same conclusion. Pre-roll cannot remove a ghost inside a slice, and DSP-Lab proposes fixing late
  slice points in the slicer instead (s8).
- If listening shows a remaining flam that stopAtOnset and the slicer refinement do not solve, a prototype would be the next
  step, measured against all the criteria above.

## 8. Breakbeat slicing accuracy (review s10)

- **Round 14:** 36 of 159 automatic points in the CC0 breaks fall inside a hit (median 7 ms late).
- **Round 15's `refineSliceOnsets`** moves such a point back to the start of its rise:
  - the end of the last 0.25 ms block more than 20 dB below the hit's peak;
  - at most 20 ms back, never within 2.5 ms of the previous point;
  - then to a zero crossing.
- It is in the engine now, **not called by the app**: saved slice points, manual slicing and CHOPPAGE are untouched.
- **Next (experimental):** a study comparing `detectSlices` alone against detect + refine on the repository's break fixture and
  licence-free breaks. It covers ghost notes, close hits, quiet and loud transients, and reports how far each point moved. The
  musical judgement is listening (DSP-Lab's A/B pair exists).
- Any use in the slicer stays experimental pending listening and owner approval.

## 9. Termination, reverse, audition, STOP (review s11–s14)

**Natural termination (s11).** Both rules can now be compared in-engine (`setEndGuardStudyOptions`):
- the quarter-length cap (checkpoint 6's, the default);
- DSP-Lab's "no guard on notes under 4 G".

The native figures in s5 show the trade-off on very short samples. The cap removes 52, 41 and 30 dB of the end click on a 1 ms sample
at C-1 to C-3 but takes about 1.5 dB of its energy. The 4 G rule leaves such samples exactly as they are, clicks included.

Listening decides, with G at 1 or 2 ms. The provisional thresholds are not acceptance criteria. Kept as required:
- output-time, non-destructive, gain after quantisation, common stereo gain;
- off on valid loops; region ends off by default; heritage off by default.

Still to measure: pitch slides and vibrato (one case each in the native table), arpeggios, START / END offsets, band-limited
settling, A500 at low pitch (known: −25 to −34 dB at C-1 / C-2), stereo with different endings, and gapped slice ends.

**CLEAN reverse (s12): registered as NEW-027.** The reverse branch outside the band-limited-step path reads the nearest frame,
while forward playback there interpolates. That path is CLEAN or the Amiga models with STEPPED off, and S950 / S1000.
- The registration covers: forward and reverse per model; intent (S950's sample-and-hold may be intended, CLEAN's probably not);
  audible effect; cost; project compatibility; tests.
- **Nothing changed**, and nothing will without review and approval.

**Audition (s13).**
- 3 ms primary, 5 ms comparison, as now.
- DSP-Lab's design (two preview tails, a 1 ms take-over that moves the buffer's ownership with the fade, a retire list of 5
  so a buffer is freed on the message thread only after its tail ends) answers the review's list:
  - rapid switching, both slots busy, buffer lifetime, deferred reclamation, read-after-free;
  - no allocation or destruction on the audio thread;
  - new auditions start at once at their level.
- **It changes buffer ownership across threads,** so it is the next audition step (s4 step 3), reviewed on its own, with
  AddressSanitizer and 1 000 switches at 1 ms. No production activation.

**STOP (s14): registered as NEW-028.**
- The round 15 study is integrated, off by default.
- **Measured here** (s6, H2), on CLEAN with 2 or 3 ms: the step at STOP falls from 0.835 to 0.014 / 0.010, and there is
  silence 1 ms after the release. Heritage models keep the hard cut unless switched.
- **By DSP-Lab's design, not yet checked here:** delayed notes never start, and running tails finish within the release (with
  the caveat in s4 point 1).
- Still to evaluate: breakbeats, long creative fades, repeated STOP, rapid STOP / PLAY, song replacement (still a cut: s4
  point 5) and audition playback.

## 10. PF-007 creative fades (review s15)

DSP-Lab's `PF_007_RECONCILED_SPEC_R15.md` is written to replace sections 8 and 9 of the product's specification. It keeps
every item the review retains:
- the EFx table 1, 2, 3, 4, 5, 8, 12, 20, 30, 50, 75, 100, 150, 250, 400 ms, and the E3x tempo mapping;
- EF0 as a no-operation, and E30 as the rest of the step fixed at activation;
- the format gate and v40, pre-save warnings, a one-time backup, MOD export reporting.

**Confirmed in the product's source (round 15's finding):** the loaders treat an unknown command differently.
- `SongFile.cpp` lines 803–804 and 1344–1345 set it to 0 **but keep its parameter**. Line 1409 clears both.
- Command 0 is arpeggio. So a legacy `~EFx` re-coded as command 42 and read by a loader that does not know it would play as an
  arpeggio.
- The inert encoding therefore needs every loader path changed together, with tests for old files read by new loaders and the
  reverse (the round trip the review asks for).

**Still open for the specification:**
- distinguishing legacy E3x / EFx from custom fades on MOD import;
- MOD round-trip;
- creative fades against automatic release protection (a step's fade replaces it for that event);
- STOP (s9) and long-fade saturation (s6);
- undo / redo, pattern editing and project loading.

A song with no new fade commands keeps its playback exactly. **No production commands until the specification and the owner's
decisions are approved.**

## 11. PF-023 OctaMED Standard / HQ (review s16)

Coordination only; nothing integrated. DSP-Lab round 15 (`OCTAMED_PF023_R15.md`):
- PAL provisional (15 625 Hz Standard, 28 604 Hz HQ);
- volume approach A (shared pair register, authentic) and B (independent, a documented departure) both kept, neither a default;
- not proposed for integration.

The product side is ready to list them in AUDIO (s1). A500, A1200, A4000, S950, S1000, CLEAN and 8CH GRIT stay as they are. The
remaining items (player versions, volume slides, one-shot termination, sample halving and rounding) are DSP-Lab's validation.
Final volume behaviour and clock defaults are owner decisions.

## 12. PR-AUD-001 (review s17)

`PR_AUD_001_ARCHITECTURE.md` section 6 (new) is the staged migration specification, with measurable acceptance criteria per
stage (0 to 5) and four rules that hold throughout:
- only the message thread counts references or destroys;
- no audio-thread allocation (counted);
- no retry loops on the audio side;
- no partial song states.

It covers every item of the review's list: immutable states, atomic publication, copy on write, reclamation, transactions,
undo / redo, replacement, sample ownership, lifetime, queue saturation, reference counting, memory, worst-case latency, loading
during playback, shutdown and regression compatibility. The try-lock stays rejected, and nothing in `Source/` changes for it.

## 13. NEW-026 (review s18)

Analysis in s5. It stays open, the diagnostics stay in every build, and no dedicated build is made.

What would establish the mechanism on Windows:
- the paced study under CPU contention (busy threads) natively;
- `timeBeginPeriod` timer resolution against the default;
- large projects with long undo histories;
- buffer sizes of 32 to 512.

These are study-tool parameters for Test Build 3, not a separate build. PR-AUD-001 stage 4 (s12) removes the mechanism by
design.

## 14. Windows ASIO and build reproducibility (review s19)

**Today:** the Windows job tries Steinberg's "latest" link, then the versioned 2.3.4 and 2.3.3 archives. It skips an SDK whose
`iasiodrv.h` uses `ASIOInt32` (JUCE 8.0.4 does not compile it). If none works, the build continues **without ASIO**, with only a
warning. Nothing checks the archive's integrity, and the SDK version is only in the log.

**Licensing:** since 15 October 2025 the ASIO SDK is dual-licensed: Steinberg's proprietary licence (royalty-free) or GPLv3. A
closed-source application uses the proprietary licence. Steinberg's FAQ asks for the current SDK package in new releases. The SDK
is fetched at build time and not kept in the repository, which should stay so unless the owner confirms the licence permits it.

**Recommendation** (a change to the existing workflow, for approval; no new workflow or infrastructure):
1. **Pin the input.** Fetch the versioned `ASIO-SDK_2.3.4_2025-10-15.zip` as the only source. Verify its SHA-256 against a value
   recorded in the workflow. The value is taken from the next authorised build's log, which should print it; it cannot be fetched
   from here.
2. **Fail clearly where it matters.** For owner-testing and release builds, a missing or mismatched SDK fails the Windows job
   with a plain message instead of producing an ASIO-less build. Other pushes may keep the warning.
3. **Report the version.** Print the SDK version and hash in the build summary and Diagnostics' report.
4. **Watch, don't follow.** Keep probing "latest" for information only. A newer SDK is adopted by a deliberate change together
   with a JUCE that supports it. No JUCE upgrade is proposed for that alone.
5. **Owner:** confirm that the proprietary ASIO licence agreement is in place for distribution.

## 15. Outstanding product features (review s20)

Unchanged and kept: PF-009 (MUTATOR shared DSP engine, under the Shared Development Architecture programme; no unapproved
shared-core dependency), PF-013 (creative delay / reverb throws), PF-020 (MP3, pending licensing), NEW-024 (exact-end loop),
skin modernisation (s16), plug-in hosting and instrument workflow validation, PB-009, and the remaining Beta 3.1 owner reports.
None was closed or deprioritised.

## 16. Roadmap (review s22; proposed work packages, not commitments)

| Stage | Content | Depends on | Can run in parallel with |
|---|---|---|---|
| **Beta 3.1** (now) | Owner feedback on Test Build 2; PG-020; POLAR acceptance; NEW-026 / PB-009 investigations; experimental DSP validation; Test Build 3 | Owner testing; ChatGPT review | Everything below in design only |
| **Beta 4** (proposed) | Approved anti-click protection (PB-008 durations after listening; skipUnsounded; 32 slots or a bounded alternative after native 192 kHz figures); creative fades (PF-007, after spec approval); OctaMED Standard / HQ (PF-023, after DSP-Lab validation); delay / reverb throws (PF-013); MP3 (PF-020, licensing) | Listening; spec approvals; DSP-Lab | PF-007 spec, PF-023 research, PF-013 design run now |
| **Beta 5** (proposed) | MUTATOR modernisation; original skin modernisation; heritage skin programme | POLAR acceptance; MUTATOR spec (below) | Inventory and specs now |
| **Beta 6** (proposed) | PR-AUD-001 migration (stages 0–5); shared DSP integration (PF-009); performance; extended compatibility | Architecture approval | Stage 0 (prototype scheme D) and stage 1 (audit) need no product change |
| **Release candidate** | Feature freeze; regression; installation and documentation; project compatibility; owner acceptance; packaging | All above | |

**Independent tasks that need no decision first:** PR-AUD-001 stage 0 (prototype), the slicer refinement study (s8), the
reverse-interpolation measurement (NEW-027), the end-guard rule comparison, and the skin inventory.

**Skin modernisation (review s5), inventory to prepare next:**
- what POLAR revision 2 and MUTATOR share (the modern chrome, `ModernTheme`, `fitRow`, the AUDIO dropdown);
- what each retro skin draws itself;
- the pages still on the UI-2 style (mixer, synth pages);
- outstanding approvals: POLAR final acceptance after native testing; retro headers' PAN (s3 C); MUTATOR's output row (s1).

A MUTATOR specification with visual references follows that inventory. No redesign of all skins is started.

## 17. Proposed Test Build 3 scope (review s23; for approval)

No build is requested yet. Proposed when the owner's Test Build 2 feedback is in and there is a meaningful set:
- **PG-020** and any GUI corrections from Test Build 2 feedback;
- **round 15's test-only engine changes** (in place), the Diagnostics "Experimental DSP" block, and the study matrix at
  44.1 / 48 / 96 / 192 kHz with small and normal buffers (s4 step 2, s5);
- **NEW-026** diagnostics as now, plus the study parameters in s13;
- the **ASIO pinning**, if approved (s14).

Before it:
- review owner feedback and confirm the scope;
- check running / queued jobs;
- local regressions;
- the 152 heritage renders;
- experimental DSP confirmed off in the app;
- Test Build 2 kept as the fallback.

## 18. Decisions for the owner

1. **PG-020:** MUTATOR's output row with AUDIO (s1). An indicator for the options on the AUDIO key, or not.
2. Unchanged from Test Build 2: testing it (PB-002 keyboard testing mandatory); PAN in the retro skins' headers.
3. **PB-008, after listening:** 2 or 3 ms (or 0.5); skipUnsounded; stopAtOnset at slice points.
4. **Natural termination:** quarter-length cap or the 4 G rule (s9); G 1 or 2 ms.
5. **PF-007:** v40, the format gate, SAVE MOD's legacy commands (round 15 spec).
6. **OctaMED:** pair volume A or B; PAL default.
7. **ASIO:** the pinning recommendation and the licence confirmation (s14).
8. **Test Build 3's scope** (s17), when you want it.
9. Still open: POLAR revision 2's final approval after native testing; a Developer ID.

## 19. Remaining limitations

1. **Nothing here has been heard,** and every GUI image is a Linux headless render. Native GUI images and sound come with Test
   Build 3.
2. **One shared 2-CPU Linux machine** for every local figure in s6. The native figures in s5 are from Test Build 2's CI runners.
3. **192 kHz has not been measured natively;** s5's figure is a projection.
4. **Abrupt tail termination is not eliminated.** With 32 slots, key floods (41 or more keys within 1 ms) can still cut. Cuts
   are counted.
5. The browser's improved take-over, NEW-027's measurement and the slicer study are planned, not done.
6. `ENGINEERING_ISSUE_REGISTER.md` was not regenerated (s2).

## 20. For DSP-Lab (via the owner; engineering cannot write to DSP-Lab)

- Round 15's diff is integrated test-only as given, with the product's own regression checks (s6 H1–H3).
- The five points in s4, in particular the STOP study's handling of a voice already fading with a longer fade.
- At Test Build 3: product test 09 s6's matrix natively, the end-guard table, and the 1e-5 tolerance check.
