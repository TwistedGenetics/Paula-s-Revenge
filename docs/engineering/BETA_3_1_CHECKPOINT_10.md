# Paula's Revenge — Beta 3.1 checkpoint 10: Test Build 3 pre-build work

10 December 2026. Written by engineering (Claude); nothing here is independently reviewed or owner-confirmed. Branch
`b3.1/checkpoint-7`; code commit `b93777f` on top of checkpoint 9 (BETA_3_1_CHECKPOINT_9.md, whose s19 is the scope this
answers).

**Instruction:** the owner's approval of 10 Dec (TASK.md, word for word): Test Build 3's consolidated scope approved; one
native packaging run once every mandatory pre-build check has passed; further validation of NEW-029; development and
validation of NEW-030 and of the table-preview correction; no experimental DSP in production.

## Summary

| # | Item | State |
|---|---|---|
| 1 | NEW-030: LOAD INSTRUMENT freed the old instrument inside the audio lock | **Fix applied** (swap; freed after the lock); `app.new030` passes |
| 2 | Table-preview correction (PR-AUD-001 `previewTable`) | **Applied** as prepared at checkpoint 9; engine test passes |
| 3 | DSP-Lab R16 part 2, properties (a)–(d) | **In the study tool** (section P); all hold on Linux; in the native profile run |
| 4 | R16 part 2, request 1 (`static_assert`) | **In** `Player.h`; changes no sample |
| 5 | NEW-029 further validation | **Five more checks**, all pass (test-only); `study.new029` now runs natively |
| 6 | Local regressions | ctest 20 / 20 (every non-profile test), heritage 152 / 152 unchanged, ui2_test 822 / 822 |
| 7 | Pre-build conditions | All met except **the independent review of checkpoint 9** (s5) |

## 1. NEW-030 (DSP-Lab R16 part 2, request 3)

`placeInstrument` move-assigned the loaded instrument over the old one inside `InstrumentPanel::loadInstrument`'s
`withLock`, so the old sample data and its inserts' plug-in state were freed while the audio thread could be waiting.

- **Change:** `prepareInstrument` (the instrument's own slot references, which allocate) now runs before the lock.
  `placeInstrument` swaps the instrument, its three inserts and its macros into the caller's `InstrumentFile`, which is
  emptied after the lock. The song ends up exactly as before.
- **Test** `app.new030` (`prv_processor_test defect-new-030`; labels engine, quick): the real call sequence with 10 s of
  stereo sample, an insert with plug-in state and a named macro route in the slot.

  | Inside the lock | Before (the assignment) | Now |
  |---|---|---|
  | Frees | 3 | **0** |
  | Allocations | — | **0** |
  | Song afterwards | — | byte for byte the assignment's (instrument and whole song) |
  | The old instrument | freed in the lock | handed back to the caller, freed after |

- Native check: in Test Build 3's engine run (macOS, Windows). Owner check: s4 row 10.

## 2. The table-preview correction (PR-AUD-001)

`docs/engineering/proposals/PR_AUD_001_previewTable.patch` is applied unchanged.

- **What it does:** `Player::previewTable` no longer switches the song's TABLE on and back around `triggerNote`. Instead,
  `triggerNote (…, ownTable = true)` makes the note use its own instrument's table directly. The player no longer writes
  the song.
- **Why it is equivalent:** `tableSource` was the only reader of the switch on that path (the only other reader, `jamNoteOn`, is not on
  the preview's path).
- **Test:** the engine test's check passes. The preview renders identically with the table on and off, and the switch is
  untouched.

This is a prerequisite of stage 2, not a migration. Owner check: s4 row 11.

## 3. DSP-Lab R16 part 2: properties (a)–(d) and request 1

**Section P** of `prv_active_tail_study` (also `prv_active_tail_study properties`) runs with **every Player study on**:
- the take-over at 2 ms, skipUnsounded and stopAtOnset;
- the end guard at 2 ms, regions, rule 0;
- the STOP release at 3 ms;
- the limiter reset.

The model is CLEAN at 48 kHz. Section P is part of `profile.activetail`, so the native run needs no change.

| Property | How | Linux result |
|---|---|---|
| (a) incoming note independent, < 1e-6 | A looped sub taken over by a kick on another instrument. The incoming part is (out(+B) − out(−B)) / 2, compared with B alone; peak 0.235, below the limiter | **3.7e-9** (−168.6 dB) |
| (b) change zero outside the window | Every study on, against every study off. T is where the study-off engine cuts the outgoing note | Differs from T = 1882 to 1977: **96 samples, exactly the 2 ms fade**; zero elsewhere |
| (c) live = offline | 12 tracks (8 retriggering every line, 4 sustained). Offline as Bounce.cpp renders it (blocks of 1024), against live blocks of 1, 64, 512, 4096 and a varying 1 / 37 / 512 / 3 / 4096 / 128 / 900 | **bit-identical** in all five |
| (d) no allocation or lock in `render` | Every render above counted | **0 allocations, 0 mutex locks.** The counter is shown to see a `std::mutex` |

On (d):
- Mutexes are counted where glibc allows `pthread_mutex_lock` to be stood in for. The native macOS and Windows runs count
  allocations only, and say so.
- The processor's own `juce::SpinLock` is outside `render`.

**Request 1:** a `static_assert` that `std::atomic<int>` and `std::atomic<bool>` are always lock-free, beside the
published counters. It compiles on Linux; macOS and Windows confirm it at build time.

## 4. NEW-029: further validation (test-only; nothing in the app sets the study)

Added to `prv_processor_test new029-limiter`. Checkpoint 9's checks are unchanged and still pass.

| Check | Result |
|---|---|
| Reset load against a processor that never played A (what an offline render starts from) | **Identical** (largest difference 0). Retained: 0.19 |
| Reset load at blocks of 512 against 48 | **Identical**; silent between load and PLAY |
| A load while A plays with the PB-008 take-over study on (2 ms, skipUnsounded, stopAtOnset) | 0 tails after the load (retained and reset); with the reset, B is **identical** to a fresh processor with the same study |
| Whole-song undo then redo (`exchangeSong` both ways), study on | Gain kept (0.259) both times: never a reset |
| B with its master at +12 dB, so B limits itself | Reset and cold reach the same gain (0.878); largest difference 0.0002 (−74 dB, the cold limiter's unfinished recovery). The reset leaves the master settings alone |

**A slip, corrected.** The first run of the take-over check compared B with the study on against B with it off. That is a
different render, because B's own kicks retrigger through 2 ms tails. It failed for that reason alone. The reference is
now a fresh processor with the same study on, and the tolerance is unchanged.

**A gap, closed.** `study.new029` had no ctest label, so neither CI run (`-L engine`, `-L profile`) ran it, although
checkpoint 9 s19 placed it in the native profile run. It now carries the label `profile`.

**Unchanged:** no production change. Thresholds, release, master level and heritage are untouched. The decision is still
the reviewer's and the owner's (CHECKPOINT_9 s21.2).

## 5. Test Build 3: final scope and the pre-build conditions

**Scope** (CHECKPOINT_9 s19 as approved, plus the two items approved since):
- **Owner-facing (POLAR):** PG-020 (AUDIO dropdown), PG-021 (EQ and FX in the window).
- **Engineering, in the app:** NEW-030's fix; the table-preview correction. Neither changes a sample in normal playback.
- **In the build, every study off in the app:** round 15 with 32 slots, the STOP correction, the idle `publishTailStats`,
  the audition take-over and retire list, the NEW-029 study switch.
- **Native measurements in the existing profile run:** `profile.matrix`, `study.pb008sr` (engine run), `study.new029`
  (now labelled), the audition stress section, `profile.endguard` with R16 s3.6, the paced NEW-026 study, section P.
- **Not in it:** the ASIO patch (not approved), the MUTATOR redesign, unused experimental controls, and any production
  limiter, DSP or format change.

| Pre-build condition (CHECKPOINT_9 s19; CP8 review s27) | State |
|---|---|
| R16 part 2 (a)–(d) in the study tool | Done (s3) |
| Request 1's `static_assert` | Done (s3) |
| **The independent review of checkpoint 9** | **Not in the repository** (`docs/tasks/` ends at the CP8 review); asked of the owner |
| Scope approved | Owner, 10 Dec (TASK.md) |
| Running or queued jobs checked | None (the only recent run was main's scheduled "Instrument updates") |
| Local regressions | ctest 20 / 20; ui2_test 822 / 822 |
| 152 heritage renders | 152 cases, 0 changed, largest difference 0 |
| Studies off in the app | No application source calls a study setter (`setTailStudy`, `setEndGuardStudy`, `setStopReleaseStudy`, `setLimiterResetStudy`, `setAuditionReleaseStudy`, `setRehitStudy`) |
| Test Builds 1 and 2 kept | Their runs and artifacts stay (until 9 and 10 March 2027) |
| Approved patches only | The table preview and NEW-030 approved; ASIO excluded |

ui2_test (both modern skins, Linux, at `b93777f`): **822 / 822 passed**.

## 6. Incremental owner checklist, Test Build 3 (POLAR only)

Rows 1–9 are CHECKPOINT_9 s19's, unchanged. Rows 10–11 are new because of this checkpoint.

| # | What's new / still to test | Do this | Expected |
|---|---|---|---|
| 1 | EQ and FX in the window (PG-021) | Pick a sample instrument and press EQ/FX on the instruments panel | The EQ page sits where PARAMS does. SEQUENCE, BLOCK and INSTRUMENTS stay in view, with no CLOSE / BACK |
| 2 | ... while playing | Play the song and drag the EQ point, or its GAIN | Heard at once; playback never stops; UNDO puts it back |
| 3 | ... the inserts | Click insert 1 (an effect), then press Esc | The effect page in the same place; Esc returns to the EQ page |
| 4 | ... getting around | From EQ/FX press PARAMS, EDIT, Tab, then MIXER | Each page opens; MIXER shows the full mixer as before |
| 5 | ... another instrument | On the EQ page, click another instrument | The page shows that instrument's EQ and effects |
| 6 | ... sizes | Smallest window, then full screen | Nothing clipped or overlapping; keys readable |
| 7 | AUDIO dropdown (PG-020) | Open AUDIO; switch a model and an option (STEPPED / 8-BIT / 8CH GRIT / LED); reopen a saved song | The options are in the list with ticks; restrictions greyed per model; the song's settings come back |
| 8 | **PB-002 (outstanding, macOS)** | Select a position in SEQUENCE, then in the ARRANGER, then a BLOCK, and press Delete each time | Only what is selected in that section goes (BLOCK asks first); no note anywhere else is deleted |
| 9 | Sound unchanged | Play an existing project | Sounds exactly as in Test Build 2 |
| 10 | LOAD INSTRUMENT (NEW-030) | With the song playing, load a saved instrument (Load Instrument…) into a slot that holds a long sample; then UNDO | It loads with no dropout or click in the rest of the song; UNDO brings the old instrument back |
| 11 | TABLE preview | On an instrument whose TABLE is switched **off**, open TABLE, hold HOLD TO PLAY (or Space), let go, then play the song | The table plays while held, as before; afterwards the TABLE switch is still off and the song plays that instrument without its table |

Not on it: MUTATOR (deferred), and Test Build 2's accepted items unless something above affects them.

## 7. Limitations

1. Everything here is from a shared 2-CPU Linux machine; nothing has been seen natively or heard.
2. (d)'s lock count runs on Linux only.
3. NEW-030's hold time was not measured before or after. The test counts frees and allocations, not milliseconds.
4. The table-preview and NEW-030 changes are owner-approved and not independently reviewed.
