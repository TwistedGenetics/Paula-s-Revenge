# Twisted Tracker — Beta 3.1 owner-testing build 3 (Paula's Revenge)

10 December 2026. **An owner-testing build, not a release candidate.** This is the single consolidated packaging run the
owner authorised on 10 Dec (docs/tasks/BETA_3_1_TB3_OWNER_APPROVAL.md). It was made under the Checkpoint 10 independent
engineering review (TASK.md, word for word). Written by engineering (Claude): nothing here is independently verified, and
nothing an owner reported is resolved until the owner says so. **Test Builds 1 and 2 stay available** (section 2).

## 1. Identification

| | |
|---|---|
| Version and label | **1.01.0-beta.3.1-test.3** (DIAGNOSTICS, the diagnostics report and About show it) |
| Source commit | **`411fc73`** on `integration/beta-3.1-test-3` (a new branch, made for this run only) and `b3.1/checkpoint-7`. It is Checkpoint 10's code (`b93777f`) + the build label (`d426563`) + the pre-build validation tests (`411fc73`, test-only). **No application source differs from `b93777f`** |
| Build | GitHub Actions run **[48665048347](https://github.com/TwistedGenetics/Paula-s-Revenge/actions/runs/48665048347)** (workflow "Build", push to `integration/beta-3.1-test-3`, started 22:41 UTC 10 Dec, finished 00:20 UTC 11 Dec 2026; **both jobs green**). Run once; no other run was started |
| Sound | Unchanged: no production DSP change. Every Player study is off in the app (the take-over, end guard, STOP release, limiter reset (NEW-029) and audition release). The drum correction stays at 3 ms; the held DSP stays off |
| Not in it | The ASIO pinning patch (not approved; `proposals/ASIO_PINNING_build_yml.patch` is untouched), the MUTATOR redesign, unused experimental controls, and any production limiter, DSP or format change |

## 2. Downloads

Every package is on the run's page, under **Artifacts**. A GitHub sign-in is needed, and they expire on **10 March 2027**.

Run page: https://github.com/TwistedGenetics/Paula-s-Revenge/actions/runs/48665048347 (scroll to **Artifacts**). Direct links (each downloads that artifact after sign-in):

| For | Artifact | Direct link | Size (as downloaded) | GitHub's SHA-256 of the download |
|---|---|---|---|---|
| **Mac — disk image** | TwistedTracker-macOS-DMG | https://github.com/TwistedGenetics/Paula-s-Revenge/actions/runs/48665048347/artifacts/16465791287 | 57 145 196 bytes | `891b0c39fd9dffc23e3f799b0ba2a549ec4569e7748567f0f91f948157a22c56` |
| Mac — zip (same app) | TwistedTracker-macOS | https://github.com/TwistedGenetics/Paula-s-Revenge/actions/runs/48665048347/artifacts/16466140987 | 53 909 926 bytes | `e8b719a5d4949d6da33b6d24378474e6fc24592c1c74265d85d83293b6a5e90a` |
| **Windows (flagged, see section 4)** | TwistedTracker-Windows | https://github.com/TwistedGenetics/Paula-s-Revenge/actions/runs/48665048347/artifacts/16470830527 | 22 395 696 bytes | `1ab1075fb0a7bb3b46126f83be9f7accf694a8c0c36a24183ab5cdf7f45d77c9` |

The build machine checked the DMG (`hdiutil verify`: checksum VALID). GitHub lists all three artifacts as present and not
expired. **Engineering has not downloaded or opened any of them:** the environment refuses artifact downloads. The first
download and opening is the owner's. GitHub delivers the DMG inside `TwistedTracker-macOS-DMG.zip`.

Installing is as for Test Builds 1 and 2 (BETA_3_1_TEST_BUILD_1.md section 3). On the Mac, open the DMG, drag Twisted
Tracker to Applications, then allow it once (System Settings > Privacy & Security > Open Anyway). It replaces build 2;
settings, songs and Feedback Notes are kept.

**Fallbacks, unchanged:** Test Build 2 (`1.01.0-beta.3.1-test.2`), run 48530277931, artifacts until 10 March 2027
(BETA_3_1_TEST_BUILD_2.md section 2). Test Build 1, run 48410084649, until 9 March 2027.

## 3. Pre-build validation (Checkpoint 10 independent review)

The review asked for lifetime, concurrency and regression evidence for both optional corrections before packaging. It
also said that allocation and free counts do not stand in for lock-duration or lifetime evidence. Either correction was
to be left out if its evidence fell short. **Both met the bar and both are in the build.**

Linux, 2 CPUs, clang 18. Three builds of the test programs: plain (-O2), ASan + UBSan, and TSan. The full outputs are in
`evidence/beta3_1_tb3_2026-12-10/linux/`. The new tests are test-only and run natively in this build (section 4).

### 3.1 NEW-030 (LOAD INSTRUMENT frees the old instrument after the lock)

**Lock duration** (`profile.new030holds`). This times the step inside the lock: `jamAllOff`, then the placement, statement
for statement as in `InstrumentPanel::loadInstrument`. The audio thread renders all the while. There are 50 repetitions
per case, each with a fresh old instrument. glibc's mmap threshold is fixed at 128 KB, so every sample buffer is mapped and
unmapped as macOS and Windows do. (glibc's default reuses the heap after the first large free, which makes frees
look free.)

| Old instrument | Placement | Hold, median | Hold, p90 | Hold, max | Freed after the lock (median) | Longest audio block |
|---|---|---|---|---|---|---|
| 1 s stereo | assignment (before) | 0.0014 ms | 0.0015 ms | 0.0160 ms | — | 0.080 ms |
| 1 s stereo | **swap (now)** | 0.0019 ms | 0.0020 ms | 0.0021 ms | 0.0003 ms | 0.078 ms |
| 10 s stereo | assignment (before) | 0.0593 ms | 0.0699 ms | 0.0863 ms | — | 0.138 ms |
| 10 s stereo | **swap (now)** | 0.0019 ms | 0.0021 ms | 0.0021 ms | 0.0577 ms | 0.097 ms |
| 60 s stereo | assignment (before) | 0.2231 ms | 0.2489 ms | 0.2872 ms | — | 0.339 ms |
| 60 s stereo | **swap (now)** | 0.0019 ms | 0.0021 ms | 0.0021 ms | 0.2257 ms | 0.118 ms |

With the swap, the hold stays at about 2 µs whatever the size of the instrument. The cost of the free has moved, whole,
to after the lock. The old hold grew with the sample (0.22 ms for 60 s on Linux). macOS and Windows hand large blocks
straight back to the system, and their figures come from this build's profile run (section 4). These are timing
measurements on a shared machine, not pass / fail checks.

**Object lifetime and concurrency** (`app.new030lifetime`). This calls the real `InstrumentPanel::loadInstrument` 24
times, alternating a 10 s stereo instrument (with an insert holding plug-in state and a named macro route) and a short
mono one. The loads go into a slot that track 0 retriggers every 2 lines and that MIDI jam notes play. An UNDO and a REDO
of the load follow every fourth load. The audio thread renders without pause throughout.

| Build | Result |
|---|---|
| plain | PASS: 24 / 24 loads landed, 6 / 6 undos and redos restored the slot, the audio thread never stalled, all samples finite, the loaded instrument sounds |
| ASan + UBSan | PASS, **no report** (24 loads, 50 649 blocks rendered against the changing slot) |
| TSan | PASS, **0 warnings** (16 loads) |
| ASan control (`PRV_PLANT_UAF=1`) | A pointer to the slot's sample data is kept across one load and read afterwards. ASan reports **heap-use-after-free**, freed at `Panels.cpp:1998` (`inf = InstrumentFile {}`, after the lock). So the old instrument really is freed by the load, after the lock, and a stale read of it would be caught |

Why no voice can be left holding the old instrument: voices refer to an instrument by its index (`Voice::instr`) and
read `song->instruments[...]` under the lock in each block. The swap happens inside the lock, so from the next block on
every voice reads the new one. Jam voices are stopped inside the lock (`jamAllOff`), as before. UNDO already swapped
(`History.cpp`, Kind::Instrument), so it frees nothing inside the lock either.

**Regression.** `app.new030` (inside the lock: 0 allocations, 0 frees; the song is byte for byte what the assignment
gave), `app.processor`, PB-002, PB-004 and NEW-022 all pass (ctest `app.*` 7 / 7, plain). The whole engine suite
(`prv_engine_test`, TABLES included) passed under ASan + UBSan with no report (`engine_suite_asan_summary.txt`). The
heritage renders and the engine suite also run natively in this build.

### 3.2 The table-preview correction (PR-AUD-001 `previewTable`)

**Regression by construction.** The preview's cell carries only a note and an instrument, with no `$xx`, so
`tableSource` returned `t.on && t.used() ? v.instr : -1`. With `on` forced true, the old code therefore computed
`t.used() ? v.instr : -1`, and that is exactly the new `ownTable` expression. `table.on`'s other reader, `jamNoteOn`
(Player.cpp:667), is not reached from `triggerNote`. Every other caller passes `ownTable = false` (the default), so the
song's own TABLE path is the old expression, unchanged. The engine test shows the preview rendering identically with the
switch on and off.

**Lifetime and concurrency** (`app.tablepreview`). This presses HOLD TO PLAY 120 times as `TablePage::play` does (under
the lock) while the song plays the same instrument. Between presses the message thread switches the TABLE on and off and
edits a row.

| Build | Result |
|---|---|
| plain | PASS: the switch read as the page left it after all 120 previews and renders (the player never wrote it); the table ran with the switch on (40 / 40) and off (80 / 80); letting go ended it 120 / 120 times |
| ASan + UBSan | PASS, no report |
| TSan | PASS, **0 warnings** (60 previews) |
| TSan control (`PRV_PLANT_RACE=1`) | The TABLE is switched without the lock while the song plays it. TSan reports the race at `Player::tableSource` (Player.cpp:1095), so this path is instrumented and a race on it would be seen |

**Not covered, and outside this change:** `TablePage::playingRow` reads the player's table row for display without the
lock. That was the case before the correction too. It is noted here, not changed.

### 3.3 Mandatory pre-build gates

| Gate (CHECKPOINT_9 s19; CP8 review s27; CP10 s5; CP10 review) | State |
|---|---|
| Checkpoint 9 independent review | Completed by ChatGPT (stated in the Checkpoint 10 review). Its text is not in the repository |
| Scope approved; one packaging run authorised | Owner, 10 Dec (docs/tasks/BETA_3_1_TB3_OWNER_APPROVAL.md); no further approval asked |
| NEW-030 and table preview: lifetime, concurrency, regression | Met (3.1, 3.2); both included |
| R16 part 2 (a)–(d); request 1's `static_assert` | Done (CHECKPOINT_10 s3); (d)'s lock count is Linux-only |
| Local regressions | ctest `app.*` 7 / 7 at `411fc73`. Checkpoint 10's ctest 20 / 20, heritage 152 / 152 and ui2_test 822 / 822 at `b93777f` still apply: no application source has changed since |
| Studies off in the app | No application source calls a study setter (re-checked at `411fc73`); NEW-029 stays an experimental study |
| ASIO | The pinning patch is excluded. Windows ASIO is checked in this run's log before the Windows package is passed on (section 4) |
| Running or queued jobs | None at 22:41 UTC (checked twice); one run started |
| Test Builds 1 and 2 | Artifacts present, not expired (until 9 and 10 March 2027) |

## 4. Native results from this build

Measured by the build machines (GitHub's macOS arm64 and Windows Server 2025 runners), not by a person at the app. Taken
from the job logs by filtered search. The native screenshots are in `evidence/beta3_1_tb3_2026-12-10/native/`.

| Check | macOS | Windows |
|---|---|---|
| Engine tests (ctest `-L engine`, 14: files, processor, PB-002, PB-004, NEW-022, **NEW-030**, **NEW-030 lifetime**, **table preview**, PB-008 SR study, instruments, journeys, drum re-hit, **heritage 152 renders**, engine) | **14 / 14 passed** | **14 / 14 passed** |
| `static_assert` (request 1: lock-free atomics) | compiled | compiled |
| GUI acceptance (`ui2_test`, PG-020 and PG-021 included) | **821 / 821 PASSED** (one check is Windows / Linux only, as before) | **Did not finish: no summary (NEW-031, below)** |
| Profile run (measurements; 8 incl. section P, `study.new029`, `profile.new030holds`) | 8 / 8 ran | 8 / 8 ran |
| App starts (macOS step); DMG `hdiutil verify` | passed; VALID | — (no such step on Windows) |
| ASIO | — | **on**: SDK 2.3.4 (2025-10-15); Steinberg's newest skipped (ASIOInt32); CMake `ASIO: on`; built |
| Version label in the build | `beta.3.1-test.3` | `beta.3.1-test.3` |

**NEW-030, native lock holds** (`profile.new030holds`, 30 repetitions, median; the longest audio block in brackets):

| Old instrument | macOS assignment → swap | Windows assignment → swap |
|---|---|---|
| 10 s stereo | 0.0015 → 0.0010 ms | 0.0017 → 0.0017 ms |
| 60 s stereo | **0.134 ms (max 0.479) → 0.0006 ms** (0.525 → 0.087 ms) | **0.599 ms (max 0.637) → 0.0018 ms** (0.759 → 0.289 ms) |

macOS and Windows free a 10 s buffer cheaply. A 60 s one costs 0.13 ms on macOS and 0.60 ms on Windows, and with the swap
that cost now falls after the lock (freed after it: 0.132 ms and 0.639 ms). One macOS outlier, a 7.5 ms longest block
in the 1 s assignment case, came with a hold of at most 0.005 ms. It is runner scheduling, not the lock.

**R16 section P natively:** property (a) on macOS gives 3.73e-9 (−168.6 dB), the same as Linux. The full profile output is in
the run's `engine-tests-*` artifacts and its log. Engineering has not compared the rest of it with DSP-Lab's figures.

**Windows ASIO, verified at build level:** the SDK step skipped Steinberg's newest SDK (its `ASIOInt32` interface does not
compile with JUCE 8.0.4) and took **2.3.4 (2025-10-15)**. Its header is the `long *` form. CMake reported `ASIO: on`,
and the build with `JUCE_ASIO=1` compiled. Not verified: that an ASIO driver opens on real hardware. That needs a
Windows machine with an ASIO interface.

**NEW-031 (new, open): the Windows GUI acceptance run stopped early.** `ui2_test.exe` printed no `PASSED` summary. Its
output, buffered to a file, ends mid-line in the ARRANGER section (skin 22). So the program stopped, and the step's
`|| true` kept the job green. Test Build 2's Windows run passed 778 / 778 on the same runner image and compiler. macOS
passes 821 / 821 here. Where it stopped and why are **not established**. The suspects, by position and by what changed
since Test Build 2: the rest of ARRANGER, scrolling, the AUDIO dropdown (PG-020) or EQ / FX in the window (PG-021).
ui2_test's output is now unbuffered on `b3.1/checkpoint-7`, so the next scheduled native build will show the last check
reached. No separate build has been made for it. **Until then PG-020 and PG-021 are not validated on Windows. Engineering
does not recommend passing the Windows package beyond the owner** (its engine tests and ASIO are fine; its GUI run is not).

**Native screenshots:** macOS has 7 (POLAR at 1440 × 940: normal and BIG VIEW with 16 banks, VIEW 1, MASTER 140, the menu,
and **the AUDIO dropdown (PG-020)** with its models, options and ticks; BIG VIEW at 1280 × 800). Windows has 2 (normal and
BIG VIEW). The native GUI step makes **no screenshot of the EQ / FX page (PG-021)**. Its native evidence is ui2_test's
PG-021 checks (macOS: passed) and the owner's rows 1–6.

## 5. Owner-testing checklist, Test Build 3 (POLAR only, incremental)

**What's new since Test Build 2:** EQ and FX open inside the window (PG-021); the AUDIO dropdown (PG-020); LOAD INSTRUMENT
no longer frees the old instrument while holding the audio (NEW-030); the TABLE page's preview no longer switches the
song's TABLE on and back (table preview). Rows 1–9 are CHECKPOINT_9 s19's; rows 10–11 are CHECKPOINT_10's. Anything not
listed (Test Build 2's accepted items) needs no retest unless something here affects it.

| # | What's new / still to test | Do this | Expected |
|---|---|---|---|
| 1 | EQ and FX in the window (PG-021) | Pick a sample instrument and press EQ/FX on the instruments panel | The EQ page sits where PARAMS does. SEQUENCE, BLOCK and INSTRUMENTS stay in view, with no CLOSE / BACK |
| 2 | ... while playing | Play the song and drag the EQ point, or its GAIN | Heard at once; playback never stops; UNDO puts it back |
| 3 | ... the inserts | Click insert 1 (an effect), then press Esc | The effect page in the same place; Esc returns to the EQ page |
| 4 | ... getting around | From EQ/FX press PARAMS, EDIT, Tab, then MIXER | Each page opens; MIXER shows the full mixer as before |
| 5 | ... another instrument | On the EQ page, click another instrument | The page shows that instrument's EQ and effects |
| 6 | ... sizes | Smallest window, then full screen | Nothing clipped or overlapping; keys readable |
| 7 | AUDIO dropdown (PG-020) | Open AUDIO; switch a model and an option (STEPPED / 8-BIT / 8CH GRIT / LED); reopen a saved song | The options are in the list with ticks; restrictions greyed per model; the song's settings come back |
| 8 | **PB-002 (still open, macOS)** | Select a position in SEQUENCE, then in the ARRANGER, then a BLOCK, and press Delete each time | Only what is selected in that section goes (BLOCK asks first); no note anywhere else is deleted |
| 9 | Sound unchanged | Play an existing project | Sounds exactly as in Test Build 2 |
| 10 | LOAD INSTRUMENT (NEW-030) | With the song playing, load a saved instrument (Load Instrument…) into a slot that holds a long sample; then UNDO | It loads with no dropout or click in the rest of the song; UNDO brings the old instrument back |
| 11 | TABLE preview | On an instrument whose TABLE is switched **off**, open TABLE, hold HOLD TO PLAY (or Space), let go, then play the song | The table plays while held, as before; afterwards the TABLE switch is still off and the song plays that instrument without its table |

For the **Mac** package (PB-002's test is macOS). The Windows package is flagged (NEW-031, section 4).

Not on it: MUTATOR (deferred), retro skins, and Test Build 2's accepted items unless something above affects them.
PG-020, PG-021, PB-002, NEW-030 and the table preview stay open until the owner confirms them natively.

## 6. Known limitations of this build

- **NEW-031:** the Windows GUI acceptance run stopped early. PG-020 and PG-021 are not validated on Windows (section 4).
- Not notarised (no Developer ID); Windows not code-signed.
- No anti-click protection is active (PB-008): no production duration is approved. PB-009, PR-AUD-001, NEW-026 stay
  open. NEW-029 stays an experimental study, off.
- Windows ASIO uses Steinberg's SDK 2.3.4 or 2.3.3, fetched at build time and **unpinned** (the pinning patch awaits
  provenance, licence, a trusted SHA-256 and approval).
- The Linux lock-hold figures (3.1) come from a shared 2-CPU machine. The native profile run's figures are the ones that
  count for macOS and Windows.
- Not in it: MP3 export (PF-020), the fade commands (PF-007), OctaMED models (PF-023), the MUTATOR redesign.
