# Paula's Revenge - Production Workflow Checkpoint 20A (CP20 review: the failed native check; test synchronisation; the pw.3 Mac build)

22 December 2026. Branch `pw/programme`. Instruction: docs/tasks/PW_CP20_REVIEW_2026-12-22.md (ChatGPT's CP20A review and the owner's
authorisation of one more Mac-only validation run), word for word. Follows PRODUCTION_WORKFLOW_CHECKPOINT_20.md. Engineering name Paula's
Revenge; app branding Twisted Tracker. Claude implemented this; it is not accepted by Claude. Nothing here is owner-accepted or
DSP-Lab-verified.

## Summary

* **The original failure** (run 51175282633: `CP18 review s2 / s3 ... slipped past (planted): suspended, kept, named NO`) is classified
  as a **test synchronisation defect**, on evidence: the editor's safety net runs about every 267 ms; the old test waited 15 - 46 ms and,
  measured at all 16 timer phases, saw the net in only 2 of 16 (10 runs out of 10, Linux). The safety net itself suspended, kept and named
  the planted configuration at **all 16 phases in every run (160 / 160)**, through the real timer path. A negative control (the editor's
  timer stopped) shows the corrected check fails when the net doesn't run. **No production code changed** in CP20A; nothing in the ducking
  DSP changed.
* **The test corrected** as the review asked: a bounded monotonic-clock wait, the timing verified from the source, the state captured
  before G3 is cleared, every original assertion kept, the real safety-net path only, the failed run's evidence kept.
* **Focused audit** of platform-sensitive GUI tests: count-bounded waits on background renders and PW-added click checks corrected
  (s4); nothing weakened, unrelated tests not rewritten.
* **Regression (Linux, idle):** the affected group 10 times in a row - 174 / 174 each; then ui2_test **1865 / 1865**, ctest **41 / 41**,
  heritage 152 / 152.
* **The pw.3 Mac build - run 51194705217 PASSED every mandatory native gate:** built and packaged (DMG), engine 19 / 19, profile 13 / 13,
  **ui2_test 1876 / 1876 PASSED** (exit 0, summary present) - the safety-net check, the render lifecycle, bounce, resample and export checks
  and the real VST3 / AU checks among them; heritage passed; the app starts. DMG: https://github.com/TwistedGenetics/Paula-s-Revenge/actions/runs/51194705217/artifacts/17608605900.

## 1. The original failure, explained

The failing step plants a configuration nothing in the app can make: the kick put straight into the ducked group 3 under the song's
lock. The editor's safety net must then suspend group 3's duck, keep it, and name it in the DUCK panel.

**Timing, from the source:** `PaulaEditor` starts its timer with `startTimerHz (60)` (PluginEditor.cpp, the constructor). Its
`timerCallback` runs the net when `(frame & 15) == 6`, tested before `++frame`, and nothing returns early before that increment - so the net
runs on one tick in 16: about every **266.7 ms**, at a phase that depends on when the test plants relative to the counter.

**The old wait:** `for (int i = 0; i < 40 && sd.mixer.duck.suspended == 0; ++i) pump (1);` - 40 turns of the message loop of up to 1 ms
each. On macOS `pump (1)` can return having run nothing (JUCE's loop stops when its millisecond clock ticks over - the reason `settle()`
exists, NEW-042). So the wait bounded nothing in time.

**Evidence:**

| Measurement (Linux, idle, 10 runs) | Result |
|---|---|
| How long the old wait lasted, timed at each of the 16 phases | **15 - 46 ms** (every run) |
| Phases in which the old wait saw the net act | **2 of 16** (every run) - only when the net was one or two ticks away |
| The net, planted at each of the 16 phases, waited for by the clock (up to 3 s) | suspended, kept, named **16 / 16** every run (160 / 160); slowest 245 - 251 ms - inside one 267 ms period |
| Negative control: the editor's timer stopped, the same 3 s wait | nothing suspended after 3003 ms - the check fails when the net doesn't run, and the suspension comes only from the timer path (not from `refresh()` or anything else the test calls) |
| Undo steps from 16 plantings | none (the net adds none, as designed) |

Consistent with it passing on Linux before (not measured separately): in the original sequence the plant always came after the same deterministic run of pumps, so it met the
counter at the same phase each time - one of the two in which a 15 - 46 ms wait sees the net. On the hosted Mac the phase differs. The run
51175282633 printed no state (CHECKPOINT_20 s6 notes this), so the Mac's own figures come from the pw.3 run, which now prints them
(the old wait's duration and phases are measured there too, not asserted).

**Classification:** a test defect - the wait ended before the behaviour it waited for could happen. No evidence of an application defect:
the behaviour works at every phase and stops when its mechanism is stopped. Production ducking code is unchanged.

## 2. The corrected test (tools/gui_audit/ui2_test.cpp, the subgroup ducking check)

* **Wait:** `std::chrono::steady_clock` (monotonic), until `suspended != 0` or 3000 ms - over 11 periods of the net. Turns of 5 ms.
* **State captured before G3 is touched** (the review's point: CP20's proposed print read the state after `toggleDuckGroup (2)` had
  cleared it): the suspension mask, the configured group mask (`toGroups`), the effective mask (`groupsNow()`), track 1's destination,
  the DUCK panel's text and the elapsed time - printed on failure, for the sweep, the control and the original step alike.
* **All 16 phases:** before each plant the test waits for `(edd.frame & 15) == k`, k = 0 - 15, then plants, waits, captures, and puts the
  fixture back (kick to the master, the net's mark and note cleared - G3 stays ducked).
* **Negative control:** `edd.stopTimer()`, plant, the same wait; it must end at the bound with nothing suspended; the timer restarted.
* **The original step kept**, in its place and with all its assertions (suspended == group 3's bit, configured == group 3, effective
  == none, the panel names GROUP 3 (BASS)'S DUCK IS SUSPENDED and TRACK 1; then G3 turns it off in one undo step), now with the clock wait
  and the captured state.
* **The real path only:** the test never calls `suspendConflicts` itself; only the editor's timer does.
* A new check line, `CP20 review s2 / s3: the ducking safety net ...`, reports the sweep, the control and the measured old wait. The
  original check line is unchanged apart from the state it prints when it fails.
* The failed run's evidence is kept: CHECKPOINT_20 s5 / s6 and evidence/pw_2026-12-22/cp20/mac_run51175282633_*.

## 3. Repetition

The productionWorkflow group run 10 times in a row, idle (34 s each): **174 / 174 every time**; the sweep 16 / 16 every time, slowest
245 - 251 ms; the control correct every time; the old wait 15 - 46 ms, 2 / 16 phases every time
(evidence/pw_2026-12-22/cp20a/safety_net_repeats_linux.txt).

## 4. Focused audit of platform-sensitive GUI tests (NEW-042)

| Where (added by) | Pattern | Risk | Action |
|---|---|---|---|
| Subgroup ducking safety net (CP19) | 40 x `pump (1)` for a timer duty every 267 ms | **failed natively**; 2 / 16 phases on Linux | corrected (s2) |
| BOUNCE dialog waits - `waitDone` (CP16 - CP20 checks) | 6000 x `pump (1)` for a background render to be taken in | a count bounds no time on macOS: on a slow runner the wait could end before the render | `waitUntil` by the clock, 60 s |
| RENDER THE RANGE waits - `waitRange`, the CP18 s7 / s9 loop, CP20's export waits | the same | the same | the same |
| CP20 lifecycle waits (the probe entered, the keeper emptied, QuitWait polls) | counted loops with sleeps (a time floor, no clock) | low; made uniform | `waitUntil` by the clock (5 s / 3 s / 4 s bounds) |
| CP20 "named" step | a fixed 700 ms, then the panel timer's notice read | timer-driven notice on a slow runner | the 700 ms kept (it measures the interface's turns); the notice now waited for by condition, 5 s |
| PW-added clicks checked after `pump (2 - 3)`: item 46 NOTES (2), arranger delete / move (2), MORE (2), insert slot, track key, mixer key, G1 - G8 keys (4) | `triggerClick()` is delivered as a message | NEW-042 | `settle()` added before the original pump (the pump kept): 13 lines |
| "The interface keeps running" loops (CP17 / CP18, 20 x `pump (2)`) | not a wait for a condition - the render is held at its gate | none | unchanged |
| Checks of the editor's other periodic duties (activity, TRK, meters) | call `tickActivity()` / `tickModern()` / `refreshMeters()` directly | deterministic | unchanged |
| Older clicks checked after a fixed pump (before the programme: lines 162 - 291, 1849 / 1873, TB6 2762 - 2764, TB4 3187) | NEW-042 pattern | they have passed in every native run | recorded, **not rewritten** (s3: no unrelated rewrites) - for a later clean-up if the review wants it |

`waitUntil` (new, next to `settle()`): `std::chrono::steady_clock`, 5 ms turns, a limit that only turns a condition that never comes into a
failure. No assertion was changed or removed and no threshold weakened.

## 5. Regression (Linux, idle; code `d83f759`)

| Suite | Result |
|---|---|
| productionWorkflow x 10 | 174 / 174 each |
| ui2_test full | **1865 / 1865** (1864 + the new safety-net check) |
| ctest 1 - 34, engine.all, 36 - 41 | **41 / 41** |
| heritage | **152 / 152**, 0 changed |
| Production code | unchanged since `7f13121` (CP20): CP20A touched only `tools/gui_audit/ui2_test.cpp` and docs |

CP20's corrections are all kept (s4 of the review): cooperative render cancellation, RenderJob lifetimes, hosted plug-in ownership,
late cancellation, one render at a time, rule 1, LINE UP and legacy compatibility, the POLAR dialogs.

## 6. The pw.3 Mac validation build

| | |
|---|---|
| Run | **51194705217** - https://github.com/TwistedGenetics/Paula-s-Revenge/actions/runs/51194705217 |
| Result | **success** - macOS job passed; Windows and Release skipped (`[mac only]`, as authorised) |
| Branch / commits | `integration/pw-cp20a-mac` at **`51fbd4b`** = **`d83f759`** (the CP20A correction on `pw/programme`, on CP20's `7f13121`) + the label commit |
| Version | 1.01.0-beta.3.1-pw.3 |
| Started / ended | 23:11:32Z, 22 Dec - 00:06:53Z, 23 Dec 2026: **55 min 21 s** (Configure 1 min, Build 23 min 30 s, Engine tests 8 min 44 s, Lock profile 3 min 57 s, sign / start / package / DMG 29 s, Native GUI checks 16 min 40 s) |
| Cost / billing | **£0**: public repository, standard `macos-15` runner; GitHub's timing API: **0 ms billable** (macOS, Ubuntu, Windows) |
| **Mac DMG** | `TwistedTracker-macOS-DMG` (59.5 MB, kept until 22 Mar 2027): **https://github.com/TwistedGenetics/Paula-s-Revenge/actions/runs/51194705217/artifacts/17608605900** |
| Other artifacts | app zip `TwistedTracker-macOS`: https://github.com/TwistedGenetics/Paula-s-Revenge/actions/runs/51194705217/artifacts/17607238023 · `native-gui-macos`: https://github.com/TwistedGenetics/Paula-s-Revenge/actions/runs/51194705217/artifacts/17609530861 · `engine-tests-macos`: https://github.com/TwistedGenetics/Paula-s-Revenge/actions/runs/51194705217/artifacts/17608421406 |
| Opened or verified by engineering? | **No** - artifact downloads are refused by this session's proxy; the gates below are the workflow's own native checks |
| Kept | pw.2 (run 51175282633), pw.1 / CP13 (run 50937740186), Mac R3 (run 49445325025) - all still downloadable; nothing merged, no release overwritten |
| Retries / other builds | none |

**Mandatory native gates (review s6):**

| Gate | Native result |
|---|---|
| Application compiles and packages | **passed** - Build, Package, Disk image (signed ad hoc: no Developer ID secrets in this repository, as every earlier build) |
| Required native engine suites | **19 / 19 passed** (`ctest -L engine`, engine.all 323.6 s) and profile / study **13 / 13** |
| Complete native GUI suite | **1876 / 1876 PASSED, exit status 0** - summary present (1875 at pw.2 + the new safety-net check) |
| Real VST3 and Apple AU checks | **passed** - part of the 1876 (no FAIL line; the per-check list is in `native-gui-macos`) |
| Subgroup ducking safety-net check | **passed** - both the original check and the new 16-phase check with its negative control are in the 1876. Their measured figures (the Mac's slowest phase, the old wait's duration) are printed only into the artifact, not the step's log, so they can't be quoted from here |
| Render lifecycle, cancellation, bounce and export checks | **passed** (CP19 review s2 / s3; CP17 s6 / s7; CP18 s6 / s7 / s8 / s7-s9; in the 1876) |
| No heritage regressions | heritage.baseline **passed** natively (bit-exact judging only on the reference machine; the test itself decides elsewhere - detail in `engine-tests-macos`) |
| Native test summaries present and retained | yes - evidence/pw_2026-12-22/cp20a/mac_run51194705217_gui_summary.txt, _engine.txt, _profile.txt |

Profile (environment-sensitive, not a gate): 128 rows; 518 blocks missed in 25 rows (pw.2: 805 in 18; CP13: 1326 in 36), all at
32-sample blocks, 96 / 192 kHz or the flood / long-tail stress rows; median mean cost 1.10 x CP13's - hosted runners vary.

This is the build for Jamie's studio testing: PW_OWNER_WALKTHROUGH_PW2.md (it covers pw.3) and PW_NATIVE_VALIDATION_CHECKLIST.md 24 - 67.

## 7. Outstanding limitations (unchanged from CHECKPOINT_20 s8, no architectural work added)

1. A plug-in that never returns can't be recovered in-process (no plug-in sandbox - not introduced).
2. Quitting with a stuck plug-in ends the process without its teardown (after saving).
3. RENDER WAV (whole song) still renders on the message thread; refused while another render is live only after the file is picked.
4. StemsJob keeps its 30 s stop (no third-party plug-in involved).
5. Older pre-programme GUI checks with a fixed pump after a click (s4, last row) - recorded, not rewritten.
6. The DUB THROW restriction (CP19) - kept provisionally.
7. The VST3 detached-window finding - open.

## Next

Stopped after the build and the handover (review s7). Waiting on: ChatGPT's review of CP20A and of the pw.3 run; Jamie's owner testing of
pw.3 (PW_OWNER_WALKTHROUGH_PW2.md, checklist 24 - 67); DSP-Lab (NOT RUN). Owner decisions asked: none.
