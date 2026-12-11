# Paula's Revenge — Beta 3.1 checkpoint 11: the Test Build 3 independent review's work

**11 December 2026 · branch `b3.1/checkpoint-7` (builds nothing) · instructions: TASK.md (Test Build 3 independent
engineering review), all earlier instructions retained.** Engineering's report, for the independent review. Engineering
does not accept its own work. Nothing here changes the app: `Source/` is untouched; every code change is a test tool or a
study. No native build was made. The workflow change is **proposed, not applied** (s2).

## Summary

| # | Item | State |
|---|---|---|
| 1 | NEW-031: the Windows `ui2_test` stop | **Narrowed, cause not established.** The stop lies in a 4096-character window after the last visible line: the rest of ARRANGER (skin 22), SCROLLING, or the start of the AUDIO dropdown (PG-020) up to its first check. PG-021's section was not reached. The process did not end by `exit()` or a return. Linux ASan + UBSan: 822 / 822, no report. A run guard now reports an abnormal end, the stack and the resources (s1) |
| 2 | The workflow's `|| true` | **Reviewed; minimal change proposed for approval** (`NEW_031_WORKFLOW_PROPOSAL.diff`): PASSED / FAILED / INCOMPLETE, an explicit error, results kept (s2) |
| 3 | Native EQ and FX screenshots | **In the next scheduled native build, both platforms** (made by the POLAR run the step already runs; in the log only with s2) (s3) |
| 4 | `TablePage::playingRow` | **Confirmed by reading: a data race, display only. Registered as NEW-032**; correction proposed, not applied (s4) |
| 5 | Test Build 3 profile against DSP-Lab | **Reconciled** (s5). R16 (a)–(d) identical on all three platforms. Native matrix: macOS 1 missed block in 128 rows; Windows 10 157, mostly at 192 kHz (flood at 98–100 % of real time on average). Full outputs preserved. P-1 (median, p95) added |
| 6 | NEW-027 measurement | **Measured** (s6). Reverse is 12–33 dB dirtier than forward on the interpolating models. **New:** the band-limited-step path's reverse also differs from forward, which reaches the Amiga models' default playback |
| 7 | PF-013 design | **Written for review** (`PF_013_FX_THROWS_DESIGN.md`) (s7) |
| 8 | Unchanged | Experimental DSP off; NEW-029 experimental; the 152 heritage renders untouched (no `Source/` change); POLAR-only; incremental owner testing; no merge to main |

## 1. NEW-031: the Windows GUI run (Test Build 3, run 48665048347)

### 1.1 What the log shows

- The Windows "Native GUI checks" step started at 23:57:06. It built the test tools and ran `ui2_test.exe`. The
  `tail -20` of its output came at 00:19:51, then `gui_audit` ran normally (MEASURE lines at 00:20:01 and 00:20:10), and the
  step ended at 00:20:17. So `ui2_test` **ended by itself**: it did not hang, and the step's 60-minute limit was not reached.
- Its exit status was **discarded** by `|| true`. It is not in the log and cannot be recovered.
- The output ends mid-line: `... the highlight dragged by one of its rows to below row 2: both move (2` (ARRANGER, skin 22).

### 1.2 Where it can have stopped (not assumed from the last line)

`ui2_test` printed through stdio into a file, so its output was flushed in whole buffers: 4096 characters with MSVC's
runtime. Placed on the same text from the Linux run (s1.4), the visible output ends at character **36 863**. That is
9 × 4096 = 36 864 to within one character, which is to be expected from small platform differences in the text. So the cut
is the 9th flush, and whatever the program printed after it, under 4096 characters, was lost.
(`evidence/beta3_1_cp11_2026-12-11/ui2_windows_stop_window.txt` holds the arithmetic and the window's text.)

| Section | Starts after the cut | |
|---|---|---|
| the rest of A1 ARRANGER (skin 22): the SEQUENCE list, markers and names, PG-002, PG-005's menus, PF-006 | 0 | in the window |
| S. SCROLLING (PG-017) | 2 954 characters | in the window |
| T. THE AUDIO DROPDOWN (PG-020): its heading, `Rig (22)`, the first check | 3 949 characters | the 10th flush falls inside that first check |
| U. EQ AND FX IN THE WINDOW (PG-021), and everything later | 6 356 characters | **not reached** |

So the run stopped after the last visible ARRANGER check and **before the first PG-020 check finished printing**. PG-021 can
be ruled out as the place of the stop. The rest of ARRANGER, SCROLLING and the start of the AUDIO dropdown are where it
happened. The window does not say which of the three.

**How it ended.** Returning from `main` or calling `exit()` flushes stdio. The lost buffer therefore shows that the process
**did not end in an ordinary way**. A crash (an access violation, a stack overflow, an uncaught exception), `abort()`, a
fail-fast (heap corruption, `/GS`) or an external termination would each lose it. Which one it was is not known.

### 1.3 What differs on Windows in that window (by reading; not ranked, none assumed)

- SCROLLING has a Windows-only wheel constant (`notch = 60 / 256`) and one check that runs on Windows and Linux but not
  macOS. Linux runs the same check and passes it.
- Nothing in the window opens a native window or a modal loop: the right-click menus go through `menuHook`, the AUDIO menu
  is built as an object and not shown, and the name boxes are JUCE `TextEditor`s inside the editor.
- The window builds and destroys a `Rig` (a processor and an editor) for scrolling and another for the AUDIO dropdown.
- The hypotheses the next run can tell apart:
  - (a) a memory or handle limit reached on Windows only (the run guard's resource lines show this);
  - (b) a memory error in code the window runs that only shows on Windows: Linux ASan saw none (s1.4);
  - (c) a fail-fast;
  - (d) an external termination.

### 1.4 Linux, with AddressSanitizer and UndefinedBehaviorSanitizer

The same tests, from this branch, were built with clang 18 (`-fsanitize=address,undefined`, `-O1 -g`, a sanitizer error
stops the run) and run under Xvfb.
- **822 / 822 PASSED, no sanitizer report** (`linux/ui2_test_asan_ubsan.txt`, `…_stderr.txt`).
- One undefined behaviour was found first, in the **test's own code**: `Ui2Test::signature` hashed the cells in a signed
  `int64_t` that overflowed (UBSan, `ui2_test.cpp:305`). It is now unsigned, with the same bits and therefore the same
  comparisons. It is harmless with MSVC, which wraps, so it is not the Windows cause.
- Memory at the start of each section (the run guard's lines; ASan inflates every figure): from 41 MB resident to 865 MB,
  peak 1 010 MB. It flattens after `dpi` and does not keep climbing. No runaway growth on Linux.

### 1.5 The run guard (test tool only: `tools/gui_audit/run_guard.{h,cpp}`)

- **Windows:** an unhandled exception (with its code and, for an access violation, the address read or written), a
  stack overflow, an uncaught C++ exception, `abort()`, `std::terminate`, a CRT invalid parameter and a pure virtual call
  each print `ABNORMAL END`, the section, the last check printed and the **stack**. The stack gives function, file and line
  where `ui2_test.pdb` sits beside the exe. The test tools' Windows build now has debug information (`/Z7`, and
  `/DEBUG` for `ui2_test`; the shipped app is a separate build and is not affected). The process then ends with a non-zero
  status, with no error dialog. A fail-fast bypasses every handler: then the log has no `ABNORMAL END` line, which is itself
  a finding.
- **Every platform:** a `[run guard]` line at the start of each section: memory, plus on Windows the GDI, USER and handle
  counts. On macOS and Linux it adds no signal handlers, so it does not displace a sanitizer's own report.
- **Planted control:** `UI2_PLANT_END=access | abort | terminate` ends the program on purpose before any test runs. The
  real run never sets it.

What was run, and what was not:
- Compiled for Windows with MinGW-w64 g++ 13, and with g++ and clang on Linux.
- **Not yet run on Windows.** A Wine smoke test was tried; Wine failed to start on this machine, which proves nothing.
  The proposal (s2) runs the planted control natively first.
- On Linux the three planted ends: terminate gives `ABNORMAL END - std::terminate`; access gives ASan's SEGV report;
  abort exits with 134. The proposed verdict logic (s2) classifies all three as **INCOMPLETE**.

### 1.6 What the next scheduled native build will show (no separate build was made)

- the last line actually reached (unbuffered since `8033b81`);
- on Windows, the guard's exception code and stack, or its absence (a fail-fast);
- the resource lines;
- the 822 checks.

With the workflow change, it will also show the exit status, the planted control and Windows' own crash record.

## 2. The workflow's `|| true` (review, and a change proposed for approval)

**Findings** (`.github/workflows/build.yml`, the two "Native GUI checks" steps):

| Line | Effect |
|---|---|
| `ui2_test … > ui2_test.txt 2>&1 \|\| true` | The exit status is thrown away. A crash, a failure or a missing summary all continue as success |
| `grep -E "^  FAIL\|PASSED" … \|\| tail -20 …` | It prints, and nothing more. With no summary it prints the tail, but the step still succeeds |
| `continue-on-error: true` | Even a failing step leaves the job and the run green |
| `gui_audit … \| grep … \|\| true` (screenshots) | With `pipefail`, a crash of the screenshot tool is hidden too |
| test-tool build logs (`guibuild*.log`) | Written outside `native-gui/`, so they are not kept when the build fails |
| `if: always()` on "Keep the native GUI results" | Already keeps the results when a step fails: **no change needed** |

The other `|| true` uses were reviewed and left alone:
- the profile step: measurements, deliberately not a gate; ctest's own pass count stays in the log;
- the licence and screenshot copies into the package;
- the ASIO SDK probe.

**The change proposed** (`docs/engineering/NEW_031_WORKFLOW_PROPOSAL.diff`, 115 lines). Nothing is applied:
- `ui2_test`'s exit status is kept. The verdict is **PASSED** only with the `N / N PASSED` summary and status 0. With
  failures, or a summary and a non-zero status, it is **FAILED**. With no summary it is **INCOMPLETE** ("never a pass"),
  and the last 60 lines are printed.
- The verdict goes into `native-gui/ui2_verdict.txt`, the run's job summary and an `::error` annotation. The step then ends
  with a failure **after** taking the screenshots and keeping the results.
- `continue-on-error` stays, so the job stays green and the packages are unaffected. *Option B, for the owner or reviewer:*
  remove it, so that an incomplete GUI validation turns the whole run red.
- The test-tool build logs go into `native-gui/`, so a build failure keeps its log.
- **Windows only:** the run guard's planted control (an access violation on purpose) is checked before the real run.
  After an INCOMPLETE, Windows' own crash record (Application Error / WER events naming `ui2_test`) is printed. This also
  covers a fail-fast.
- The screenshot runs report their own status as a warning instead of `|| true`.
- The two PG-021 shots (s3) are copied into the log like the others.
- Cost: no new workflow, job, runner or build. The event-log query runs only after an INCOMPLETE. The Windows test-tool
  build with debug information links more slowly (not measured; expected to take minutes).

## 3. Native EQ and FX screenshots (PG-021)

`gui_audit`'s POLAR "after" run, which both native steps already make, now ends with **`p15_pg021_eq.png`** and
**`p16_pg021_fx.png`**. They use the same set-up as the existing `GA_PG021` mode (instrument 1 with a DELAY, a REVERB and an
EQ bell). They come last, so nothing in them can cost an earlier shot.
- So the next scheduled native build makes them on both platforms, inside the `native-gui-*` artifacts, with **no workflow
  change**.
- They reach the log, and so this repository's evidence, only with s2.
- Linux previews of the two: `evidence/beta3_1_cp11_2026-12-11/linux/gui_audit_p15_…png` and `…p16_…png`.

## 4. NEW-032: `TablePage::playingRow` (registered)

Confirmed by reading:
- **The race.** The editor's 60 Hz timer (`PluginEditor.cpp:1051` → `TablePage::tick`) and `paint` call `playingRow`. It
  reads `voices[t].tblInstr` and `voices[t].tblRow`: plain `int`s (`Player.h:328`), read through `tableRow`,
  `tableInstrument` and `previewTableRow` (`Player.h:174-178`), for every track and the preview voice. It takes no lock and
  uses no atomics. Meanwhile the audio thread writes those fields inside `processBlock` under the processor's lock
  (`PluginProcessor.cpp:673`; `Player.cpp:1102-1247`). That is a **data race: undefined behaviour in the C++ memory model**.
- **Consequence today: display only.** The values are compared, never used as an index, and `tableRow` re-checks
  `tblInstr`. A stale or mixed pair can only light the wrong row, or none, for a frame.
- **History.** It was there before the table-preview correction, and `app.tablepreview`'s TSan run does not cover it (that
  run has no editor).

**Proposed, not applied:** the player publishes each voice's displayed table row and instrument as relaxed atomics at the
end of the block (beside `tailStats`, already asserted lock-free), or the read moves into PR-AUD-001 stage 2's snapshot.
That comes with a TSan test and a planted control. Similar display reads (`voiceNote`, `voiceActive`) are to be counted
with PR-AUD-001 stage 1's tool, not assumed. NEW-032 is classed as "confirmed but outstanding".

## 5. Test Build 3's native profile, reconciled with DSP-Lab

DSP-Lab was read only, at `development/m2-advanced` `06d2e57`: `TWISTED_TRACKER_TB3_READINESS_R16.md` and
`TWISTED_TRACKER_CROSS_PLATFORM_REQUEST.md`. Nothing was repeated.

**Evidence preserved.** Each platform's complete profile-step output is now in the repository:
`evidence/beta3_1_tb3_2026-12-10/native/macos/lock-profile.txt` (633 lines) and `…/windows/lock-profile.txt` (683 lines).
They hold every timing, every row of the matrix and every missed deadline. The logs and artifacts on GitHub expire; these
files do not.

| DSP-Lab item | Test Build 3, natively | Reconciliation |
|---|---|---|
| R16 part 2 (a)–(d) (readiness rows 7–8) | (a) 3.73e-9 (−168.6 dB) at sample 1885; (b) differs from 1882 to 1977, 96 samples = the fade; (c) bit-identical in all five block patterns; (d) 0 allocations. The same on macOS, Windows and Linux | Agrees. (d)'s lock count stays Linux-only |
| Native 32 slots, four rates (rows 2–3, LIM-118) | 128 rows on each platform | Now measured natively. See below |
| Median and p95 (row 4, request **P-1**) | Not printed (mean, p99, worst only) | **Added now** (test-only), at the end of each row so the existing columns stay where they are. In the next scheduled native build |
| Missed deadlines (row 5) | `missed` per row | Below |
| Study setters synchronised (row 9, **P-2**) | No `Source/` caller outside the player calls a study setter (by search) | Holds. The app exposes none |
| Heritage at the build's commit (**P-3**) | 152 / 152 in the engine tests on macOS and Windows at `411fc73`, studies off | Done natively |
| P-4 (audition reclaim wiring), P-5 (slicer test-only) | Unchanged | Unchanged |

**The native matrix and DSP-Lab's indicative figures**:
- **macOS** (arm64 runner): 128 rows, **1 missed block** (192 kHz, 256 samples, 3 ms release: worst 144 %). The same
  load at 32, 128 and 512 samples missed none. At 192 kHz the mean ranges from about 8 % (study off) to 41 % (flood) of
  the block's time.
- **Windows** (x64 runner): **10 157 missed blocks** in 26 of the 128 rows.
  - At 192 kHz the **flood** load (16 keys a millisecond) takes **98–100 % of real time on average at every block size**
    (32 to 512), and the 400 ms tails take 64–67 %. Even study off misses a few blocks at 32 samples. Study off costs about
    20 % of real time there, against 8 % on macOS.
  - At 96 kHz the flood and tail loads miss too (up to 64 blocks).
  - At 44.1 kHz with 32-sample blocks there is one missed block each in flood and STOP.
- **DSP-Lab's indicative Linux figures** (192 kHz, 32 samples: 7 and 11 misses for tails and flood; 128 samples: none) are
  **not reproduced on the Windows runner**, which misses 208 and 981 blocks with 128 samples.
- On Windows this is cost, not only scheduling: a mean at the deadline means about half the blocks miss whatever the
  scheduler does.
- **For the review:** 192 kHz stays not accepted (as decided). The 32-slot flood at 192 kHz exceeds a Windows runner's
  budget. Runners are not the owner's machines, and no figure here is a claim about them.

**Not reconciled here** (stays open): DSP-Lab's cross-platform render comparison (OWNER-026). It needs DSP-Lab's drivers
and Python built inside both CI jobs, which is a workflow change. That is not proposed with NEW-031, so as to keep that
change minimal.

## 6. NEW-027: reverse against forward playback, measured

`Tests/ReverseStudy.cpp` (`prv_reverse_study`; ctest `profile.new027`, so in the next scheduled build's profile run). It
renders the engine as the app plays it: no study switch, nothing changed. The material is a looped sine (a seamless loop
both ways) at 1 kHz and 3.5 kHz, at C-1, C-2, C-3, G-3 and C-4, under each model. The measure is the residual (all
non-fundamental power) relative to the fundamental, forward against reverse, plus the level. Linux output:
`evidence/beta3_1_cp11_2026-12-11/linux/new027_reverse_study.txt`.

| Model (STEPPED as named) | Reverse residual − forward residual (dB), 1 kHz / 3.5 kHz | Note |
|---|---|---|
| CLEAN, STEPPED off (linear) | +26 / +14 | reverse 1.3 dB louder at 3.5 kHz (no interpolation roll-off) |
| A500 / A4000, STEPPED off, 8-bit | +20 to +23 / +12 to +20 | |
| A1200, STEPPED off, 8-bit | +23 to +24 / +13 to +15 | |
| S1000 | +26 to +33 / +14 to +18 | |
| S950 (stepped) | +0.5 to +4.5 at C-1–C-3, +11 to +28 at G-3 / C-4 / +0.5 to +20 | forward integrates the steps; reverse point-samples them |
| **CLEAN, A500, A1200 with STEPPED on** (the band-limited-step path; the Amiga models' default) | **1 kHz: ≤ +0.8 at C-1 / C-2, +0.6 to +8 at C-3, +22 to +43 at G-3 / C-4. 3.5 kHz: ≤ +0.6 at C-1 / C-2, +1.2 to +5.5 at C-3, +3.6 to +18 at G-3, +33 to +41 at C-4** | **new** |

**New finding (by reading, then measurement).** The register said the band-limited-step path reverses "as forward". It
does not:
- Forward places every change of level at its exact sub-sample time.
- Reverse sets **one level per output sample, at its start** (`Player.cpp`, `renderVoice`, the `usesBlep` branch).
- At low pitches the two agree. Once the sample's rate approaches the output rate (from about C-3 with these samples),
  reverse aliases and forward does not.

This reaches the Amiga models' default playback (STEPPED on). The register entry is corrected (NEW-027).

**Nothing is changed.** Heritage DSP Protection applies. Open for the review, the owner and DSP-Lab:
- whether nearest-frame reverse is intended on any model (S950's character): the owner's decision;
- listening;
- DSP-Lab's view of the method;
- the cost and file compatibility of any change;
- the native figures.

## 7. PF-013: design for review

`docs/engineering/PF_013_FX_THROWS_DESIGN.md`. Each point below was read in the source:
- **REVERB THROW `&xy`.** DUB THROW's rules on return A; DUB THROW unchanged, bit for bit; `&0y` reserved in the first
  version.
- **Ping-pong.** **DELAY already has a PING switch**. So the first option is a ready-made PING-PONG choice that is DELAY
  with PING on, with no file-format change. A new stereo-input type is the second option.
- **No third return.**
- **The format gate.** `&` is a new command code, so it **shares PF-007's v40 gate** and waits for it. PF-007 reserves code
  42 and `~`; PF-013 takes 43 and `&`.
- **Editing.** Real-time editing of `&` comes free through PF-012's command window (implemented).
- **Tails.** They ring on, because a throw closes its send, not its return.

Six questions are listed for the review and the owner. Nothing is implemented.

## 8. Commits and validation

Code: `d691120` (test tools and studies only). Docs: the commit carrying this report (`[skip ci]`).

| Change | Files | What it touches |
|---|---|---|
| Run guard, planted control, unsigned signature hash, section lines | `tools/gui_audit/run_guard.{h,cpp}`, `ui2_test.cpp`, `tools/gui_audit/CMakeLists.txt` (with `/Z7` and `/DEBUG` for the Windows test-tool build) | test tools only |
| PG-021 shots in the POLAR run | `tools/gui_audit/gui_audit.cpp` | test tool only |
| NEW-027 study | `Tests/ReverseStudy.cpp`, `CMakeLists.txt` (target, `profile.new027`) | study; profile label |
| Matrix median and p95 (P-1) | `Tests/ActiveTailStudy.cpp` | study output: two columns at the end of each row |
| NEW-032, NEW-031 and NEW-027 register entries | `register_data.py` → `ISSUE_REGISTER.md`, `STATUS_REGISTER.md`, `issues.json` (regenerated) | docs |
| PF-013: design noted, history line | `paula_beta_feedback.json` → `PAULA_BETA_FEEDBACK_REGISTER.md` (regenerated) | docs |
| Evidence, proposal, PF-013 design, this report | `docs/engineering/…` | docs |

**Validation on Linux** (clang 18, ASan + UBSan):
- `ui2_test` 822 / 822 with no report;
- the POLAR run makes its 20 shots, p15 and p16 included;
- `prv_reverse_study`'s invariants hold (both directions sound, at the same frequency);
- a short matrix run prints the new columns over all 128 rows;
- the main project configures with the new target and test (`profile.new027` registered).

**Compile-only on Windows:** the run guard, with MinGW-w64.

**Not run here:**
- anything native (the next scheduled build);
- the guard's Windows handlers;
- the engine and heritage suites. No engine source changed, so these are not affected.

## 9. Remaining risks

- **NEW-031's cause is unknown.** Until the next native run, PG-020 and PG-021 stay unvalidated on Windows, and **the
  Windows package of Test Build 3 is not for distribution** (as an owner-testing or release build).
- **If the guard's Windows code fails to compile under MSVC**, the test tools would not build and that run would have no
  GUI validation. It compiles with MinGW against the same Windows API, and `/W4` is not `/WX`. With s2 applied, such a
  build failure is reported as **NOT RUN**.
- **`/DEBUG` on the Windows test-tool build** lengthens that step. The time is not measured.
- **The 192 kHz cost on Windows runners** (s5) is a measurement of runners, not of users' machines.
- **NEW-027's new finding touches heritage playback.** No change without the owner.

## 10. Owner testing

- **macOS: Test Build 3 proceeds**, independently of NEW-031, with the 11 rows of `BETA_3_1_TEST_BUILD_3.md` s5.
- PG-020, PG-021, PB-002, NEW-030 and the table preview stay open until Jamie confirms them. Test Builds 1 and 2 are kept.
- **Windows:** the package is flagged and is not to be distributed.

## 11. Open, retained

- NEW-031 (priority), NEW-032, NEW-027, NEW-026, NEW-028, NEW-029 (experimental);
- PB-002, PB-008 (192 kHz not accepted), PB-009, PR-AUD-001;
- PF-007, PF-009, PF-013 (design for review), PF-020, PF-023, NEW-024;
- ASIO pinning, the end-guard rule, refineSliceOnsets, plug-in and instrument validation;
- DSP-Lab: OWNER-026, R16's remaining parts;
- everything STATUS.md lists. Nothing was closed.

## 12. For the next scheduled native build (its scope to be approved first; no build for NEW-031 alone)

- From this branch: the run guard and the section lines; the PG-021 shots; `profile.new027`; the matrix's median and p95.
  With them, the native NEW-031 evidence.
- If approved: the workflow change of s2.

---

**For Jamie:**
1. Approve, change or decline the workflow change (`NEW_031_WORKFLOW_PROPOSAL.diff`).
2. If approved: option A (the job stays green, the step and the run show the error) or option B (the run turns red).
