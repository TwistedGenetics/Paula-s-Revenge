# Paula's Revenge - Production Workflow Checkpoint 20 (CP19 review: render-worker lifecycle; the Mac validation build)

22 December 2026. Branch `pw/programme`. Instruction: docs/tasks/PW_CP19_REVIEW_2026-12-22.md (ChatGPT's CP19 independent review and the
owner's authorisation of one Mac-only validation build), word for word. Engineering name Paula's Revenge; app branding Twisted Tracker; not
the Twisted-PolyEnd-Tracker firmware. Claude implemented this; it is not accepted by Claude. Nothing here is owner-accepted or DSP-Lab-verified.

## Summary

* **s2 (mandatory before the build) - done.** The render workers are never killed. `stopThread (10000)` is gone from BouncePanel and
  RangeExportPanel. Each render's thread and everything it touches now live in one `RenderJob` (Source/ui/RenderJob.*), destroyed only on
  the message thread and only after the thread ended by itself. A job let go while a plug-in still holds its thread (the window closing) is
  kept until it ends, never freed under it. CANCEL says STOPPING until the render has stopped; a plug-in stuck in one block for 2 s is named.
  One render at a time across the app. Quitting waits without freezing the window; for a stuck plug-in it says so, and a second quit saves
  and ends the process.
* **s3 - done.** Deterministic fault-injection tests 1 - 10 (ui2 "CP19 review s2 / s3") with a probe plug-in that stalls until the test
  releases it (at most 30 s per block - no permanently hung test), plus an ASan + UBSan / TSan harness with a planted use-after-free that
  both sanitizers report.
* **s4 - kept.** Rule 1, LINE UP and legacy compatibility unchanged; the DUB THROW restriction is documented in the owner checklist.
* **s5 / s6 - the Mac validation build: run 51175282633 FAILED its native GUI gate** - `ui2_test` printed **1874 / 1875 PASSED - 1
  FAILED** on macOS. The one failure is CP19's ducking check (its planted "slipped past" step: suspended, kept, named - NO); every CP20
  lifecycle check, every bounce / export check and the real VST3 / AU checks passed. Engine tests 19 / 19 and profile 13 / 13 passed; the
  app built, signed (ad hoc) and started; the DMG was made. As instructed, **stopped**: no fix, no retry, no other build. Reported for
  independent review (s5, s6). The DMG is **not a validated candidate**.
* **The limitation (s2's last paragraph):** an in-process plug-in that never returns can't be recovered safely - no in-process host can.
  The app names it, keeps everything it uses alive, starts nothing else, and lets you save and quit. No plug-in sandbox was introduced
  (out of scope). See s8.

## 1. What was wrong

`~Job() { stop = true; stopThread (10000); }` in both panels: a plug-in still inside a block after 10 s would have its thread killed by JUCE
("killing thread by force" - locks and the plug-in left in an undefined state), then the job's song copy and buffers freed, and the panel
then destroyed the plug-in instances the killed thread had been using. Also found while reviewing the lifecycle:

* `RangeExportPanel::open` reset the job on every open - **reopening RENDER THE RANGE during an export** stopped it with the same 10 s
  wait and kill, and released its plug-ins.
* The test gate pointer (`hold = &holdForTest`) pointed into the panel - a panel destroyed while the worker waited at the gate would
  leave the worker reading freed memory.
* CANCEL said "BOUNCE CANCELLED - NOTHING MADE" at once, while a stuck plug-in still had the thread (before: `render_cp20/stallbefore_1_*`).
* A range export CANCELled after its files were finished but before they were taken in reported "nothing written" while the files stayed.
* A bounce and a range export (or RENDER WAV) could run at once.

## 2. The lifecycle now (Source/ui/RenderJob.h has the rules at its top)

| Requirement (s2) | How |
|---|---|
| Cooperative cancellation | `requestStop()` sets the flag the render's progress callback returns after every block; the thread leaves at its next block |
| No forced termination | no timed `stopThread` anywhere in the render path; `~RenderJob` asserts the thread finished and waits only for its exit (microseconds) |
| Nothing destroyed while a worker may use it | the song copy, hosted plug-ins (`held`), buffers and result are the job's members; destroyed only once `finished()`; a job let go unfinished goes to the keeper (`RenderJob::release`: a 250 ms bounded wait, then kept), destroyed by the keeper's timer on the message thread when it ends |
| Message-thread plug-in creation / destruction | made and prepared in `startJob` / `startExport` (message thread); destroyed with the job, which is only ever destroyed on the message thread |
| Responsive cancellation | nothing waits on the message thread (worst message-loop turn 1.9 ms while a plug-in was stuck, test 2) |
| No second render while one is active or awaiting cleanup | `RenderJob::live()` counts every job not yet destroyed - running, ended but not taken in, or kept; BOUNCE, the highlighted notes, RESAMPLE, the range export and RENDER WAV refuse with the reason |
| Reopening the range export | `open` keeps a running or stopping export as it is; the editor shows it and says it is rendering |
| Window closing, shutdown | the panel's destructor releases its job (stop asked, bounded wait, else kept); quitting asks every render to stop and waits on a 100 ms timer (`QuitWait` + `PaulaApp::pollQuit`); `shutdown()` collects kept jobs before the processor goes; were one still running there, the song is saved and the process ends rather than freeing the plug-in host under it |
| An unresponsive plug-in said clearly | the held wrappers record which plug-in the thread is in and since when (two relaxed atomic stores per call); stopping: STOPPING; over 2 s in one block: NOT STOPPED: <NAME> ISN'T RESPONDING in amber (footer, status line, and in full at the top of WHAT HAPPENS / WHAT IT WRITES); rendering normally but over 5 s in one block: WAITING ON <NAME> |
| No unexplained message-thread freeze | the window keeps working; CLOSE puts a stopping dialog away; quitting says what it waits for and offers to quit at once |
| Song and undo history preserved | unchanged rules (nothing taken in from a cancelled job); checked byte for byte in test 2 |
| No misleading or partial files | a late CANCEL removes the folder the export made (never one that existed); a released job's own CANCEL path removes its temporaries |

The quit sequence: first Cmd+Q (or the window's close button) - every render asked to stop, "QUITTING: STOPPING THE RENDER FIRST"; the app
quits as soon as none is running. If a plug-in stays in one block for 2 s: "QUIT IS WAITING: <NAME> ISN'T RESPONDING IN THE RENDER. QUIT AGAIN
TO QUIT NOW - THE SONG IS SAVED FIRST, THAT PLUG-IN ISN'T CLOSED PROPERLY". A second quit then saves the plug-in state (the song), the audio
device state and the app settings, and ends the process (`juce::Process::terminate`) without tearing down - the only safe way out with a
thread still inside a plug-in. The autosave is left, so the next start also offers it.

## 3. Commits

| Commit | What |
|---|---|
| `7f13121` | RenderJob, both panels, the editor's refusals, the quit sequence, README, ui2 tests, GA_PW20S screenshots, the sanitizer harness (code) |
| `03ecbbc` | `integration/pw-cp19-mac`: label `beta.3.1-pw.2` and `[mac only]` on top of 7f13121 (CMakeLists label only) |
| (docs) | this report, the checklist, the owner walkthrough, the registers, ROADMAP, STATUS (`[skip ci]`) |

## 4. Tests (Linux, run idle, code at `7f13121`)

**Fault injection (ui2 "CP19 review s2 / s3"; stalled / slow probe "STUCK FX"; thresholds shortened to 0.3 / 0.6 s for the test):**

| s3 # | Case | Result |
|---|---|---|
| 1 | normal render completion | made; probe made and destroyed on the message thread; no job left |
| 2 | cancellation during rendering (probe stuck inside a block) | STOPPING, never CANCELLED, until released; named (status + amber footer); worst message-loop turn 1.9 ms; released: CANCELLED - NOTHING MADE, song bytes and undo count unchanged, probe freed after its last block returned, on the message thread |
| 3 | late cancellation before commit | bounce: CP18 review s8 (still passing); export: files written, CANCEL before taken in - the folder it made removed, a pre-existing "part LANES" folder and its file untouched |
| 4 | deliberately slow plug-in (4 ms a block) | completes; CANCEL mid-render stopped in 6 ms; nothing made |
| 5 | closing the interface during processing | CANCEL again while stopping closes the dialog; it is cleared up when the probe returns; the window (editor) destroyed while stuck: gone in 253 ms (the bounded wait) |
| 6 | starting another render | refused while stuck: BOUNCE, the highlighted notes, RESAMPLE, the range export, RENDER WAV - each says why; nothing written |
| 7 | reopening the range export | export kept (same folder, still rendering); released, it completes and reports EXPORTED |
| 8 | cleanup and destruction order | the job let go while stuck: kept (`kept() == 1`), probe alive, never freed while inside; released: destroyed by the keeper on the message thread, after its last block; then the processor |
| 9 | shutdown during rendering | `QuitWait`: a slow render asked to stop, QuitNow as soon as it has (nothing made); stuck: Wait, a second request before the notice still Wait, then the plug-in named, then ForceNow; released: QuitNow |
| 10 | preservation | song bytes, undo count, files (tests 2, 3) |
| planted | the check can fail | with the threshold raised, the same "isn't responding" check says nothing (the footer is quiet) |

**Sanitizers (tools/render_lifecycle_san/run.sh; g++ 13, -O1 -g):** ASan + UBSan: all 4 lifecycle cases pass, no report. TSan: the same, no
report. Planted (the plug-in freed while the thread is inside it - the old teardown): ASan "heap-use-after-free", TSan "heap-use-after-free"
(evidence/pw_2026-12-22/cp20/).

**Regression:** ui2_test **1864 / 1864** (1863 + the new check; productionWorkflow 173 / 173); ctest **41 / 41** (1 - 34, engine.all
438.9 s, 36 - 41); heritage **152 / 152**, 0 changed; `prv_file_test` ALL PASSED; legacy routing hash `3c4c1b36663f5659` unchanged. No
threshold weakened, no test removed, no heritage file touched. The CP17 / CP18 render tests (hosted plug-in lifecycle, song changed during
a render, the window closed while rendering, late CANCEL, frozen jobs) pass unchanged.

**Screenshots (GUI change, before / after):** `docs/design/production-workflow/PW05_mixer/render_cp20/` - `stallbefore_*` from the
CP19 code (2.6 s after CANCEL it still said RENDERING 0% - CANCEL STOPS AT ONCE, and the status line had already said CANCELLED), `stallafter_*`
(NOT STOPPED: STUCK FX ISN'T RESPONDING, in full in WHAT HAPPENS; CLOSE; the range export the same).

## 5. The Mac validation build

| | |
|---|---|
| Run | **51175282633** - https://github.com/TwistedGenetics/Paula-s-Revenge/actions/runs/51175282633 |
| Result | **failure** (the macOS job's Native GUI checks step; Windows skipped by `[mac only]`, as authorised) |
| Branch / commit | `integration/pw-cp19-mac` at **`03ecbbc`** = `7f13121` (CP19 source 39c9d86 + the CP20 correction) + the label commit |
| Version | 1.01.0-beta.3.1-pw.2 |
| Started / ended | 21:32:19Z - 22:21:15Z, 22 Dec 2026: **48 min 56 s** (Configure 1 min, Build 18 min 34 s, Engine tests 8 min 9 s, Lock profile 3 min 47 s, sign / start / package / DMG 22 s, Native GUI checks 16 min 27 s) |
| Cost / billing | **£0**: the repository is public (`gh api repos/...`: `"visibility":"public"`) and the job used the standard `macos-15` runner; GitHub's timing API reports **0 ms billable** for the macOS job (as for the CP13 build) |
| Artifacts (90 days, until 22 Mar 2027) | DMG `TwistedTracker-macOS-DMG` (59.7 MB): https://github.com/TwistedGenetics/Paula-s-Revenge/actions/runs/51175282633/artifacts/17599906119 · app zip `TwistedTracker-macOS` (56.1 MB): .../artifacts/17597899217 · `native-gui-macos` (88.1 MB): .../artifacts/17598444797 · `engine-tests-macos` (26 KB): .../artifacts/17600420401 |
| Opened or verified by engineering? | **No** - the session's proxy refuses artifact downloads; nothing here claims the DMG was opened |
| Fallbacks | unchanged and still downloadable: CP13 (run 50937740186) and Mac R3 (run 49445325025) |
| Retries / other builds | none (s5: no Windows, no extra packaging, no paid retry) |

**The DMG is not a validated candidate:** the run failed a mandatory macOS gate (CLAUDE.md: the Mac build is delivered when its own
mandatory gates pass). Whether it may be used for owner testing before the correction is for the independent review and the owner.

## 6. Native validation results (run 51175282633, macOS 15, hosted runner)

| Suite | Native result |
|---|---|
| Engine regression (`ctest -L engine`: 19 suites incl. engine.all, files.robustness, beta.journeys, heritage.baseline) | **19 / 19 passed** (engine.all 293.4 s) |
| Heritage audio | heritage.baseline **passed** natively; bit-exact judging applies only on the reference compiler / CPU - the test itself decides (NOT JUDGED with a same-machine check elsewhere); its detail is in the `engine-tests-macos` artifact, not readable from this session |
| File compatibility (`prv_file_test` in files.robustness: COMPAT-024 DKGR, EXPORT-001, earlier chunks) | **passed** (inside files.robustness) |
| Profile suites (`profile.*`, `study.*`) | **13 / 13 passed**; full output saved (evidence/pw_2026-12-22/cp20/mac_run51175282633_profile.txt). Against the CP13 build's native profile: median mean-cost ratio 0.93; blocks missed 805 (CP13: 1326), in 18 of 128 rows (CP13: 36) - all at 32-sample blocks, 96 / 192 kHz or the flood / long-tail stress rows; a hosted runner's scheduling counts, so these are environment-sensitive measurements, not a gate |
| Native GUI (`ui2_test`, real VST3 test plug-ins and Apple AU checks) | **1874 / 1875 PASSED - 1 FAILED** (summary printed; verdict FAILED, exit 1). The one failure: below. Every other check passed - including **CP19 review s2 / s3 (render lifecycle, all 10 parts)**, CP17 s6 / s7, CP18 s6 / s7 / s8 / s7-s9 (bounce, resample, plug-in safeguards, races, range export), the CP16 - CP19 mixer / EQ / modulation checks, and the real VST3 / AU checks (the step prints only FAIL lines and the summary; the per-check list is in the `native-gui-macos` artifact) |
| Subgroup ducking and PDC (engine) | passed natively inside engine.all (`duckgroups`, `ducktiming`, `duckpaths`, `graph`, `groupstrips`, `transitions`) |
| Bounce, resample, export, cancellation | passed natively (the GUI checks above; `bouncemodes`, `bouncelive` in engine.all) |
| App start | **passed** (Check the app starts); signed ad hoc (no Developer ID secrets in this repository - as every earlier build) |

**The failing check** - `CP18 review s2 / s3` (CP19's subgroup ducking GUI check), its last sub-step:

```
FAIL  CP18 review s2 / s3: G3 ducks the bass group in one key and one undo step yes; refused before changing anything, no undo step,
      the parts named: the kick into G3 yes, track 5 as a trigger yes; return A into G3 fine while the kick doesn't send there yes; then
      refused: the kick's send A raised yes, a paste setting it yes, a lane on it yes, a modulator's route on it yes; LINE UP one undo step
      yes; slipped past (planted): suspended, kept, named NO, then G3 turns it off in one step yes
1874 / 1875 PASSED - 1 FAILED
```

What it checks: the kick put straight into group 3 with the song's lock (as nothing in the app can) must be caught by the editor's safety
net - suspended, kept and named in the DUCK panel. It passes on Linux (CP19 and CP20).

Classification - **likely a test-timing defect, not confirmed**: the check printed only "NO", not the state (the suspended mask, the panel's
text), so the root cause can't be shown from this run (CLAUDE.md: a check that can fail natively prints the state needed to classify it -
this one doesn't; that is a finding in itself). From the code: the safety net runs in the editor's timer once every 16 ticks
(`(frame & 15) == 6`, about every 0.53 s at 30 Hz); the test waits at most `40 x pump (1)`, and on macOS `pump (1)` can return having run
nothing when JUCE's millisecond clock ticks over (the reason `settle()` exists, NEW-042) - so the wait can end long before the net's next turn.
The other steps of the same check, and `offAfter`, don't depend on that wait. The app's behaviour (suspension when a configuration slips
past) is therefore **not validated natively** by this run.

Proposed correction, **not applied** (s5: stop and report): wait for the condition with a real-time bound instead of a pump count, and print
the state on failure - in `tools/gui_audit/ui2_test.cpp`:

```diff
-                for (int i = 0; i < 40 && sd.mixer.duck.suspended == 0; ++i) pump (1);
+                // (the editor's safety net runs once every 16 timer ticks, ~0.53 s: wait for it by the clock - pump (1) can return
+                // having run nothing on macOS, NEW-042)
+                for (auto end = juce::Time::getMillisecondCounter() + 3000u; sd.mixer.duck.suspended == 0 && juce::Time::getMillisecondCounter() < end;)
+                    pump (5);
 ...
-                       + ", then G3 turns it off in one step " + (offAfter ? "yes" : "NO"));
+                       + (suspended ? juce::String() : " (suspended " + juce::String ((int) sd.mixer.duck.suspended) + ", groups "
+                                      + juce::String ((int) sd.mixer.duck.toGroups) + ", panel: " + mxd.duckWhyText() + ")")
+                       + ", then G3 turns it off in one step " + (offAfter ? "yes" : "NO"));
```

No assertion is weakened and no threshold changed. A native rerun would need the owner's authorisation (one more Mac-only build).

## 7. Roadmap

Unchanged at **33 of 52 implemented (63.5 %)**, 1 partial: this checkpoint is a reliability correction inside item 8. Not started: 6, 7,
16 + 50, 21, 23 + 49, 24, 25, 27, 28, 41, 45, 47, 57; audit / concept: 29, 32, 34, 42, 48; partial: 38. No new roadmap feature was added
before the build (s8).

## 8. Outstanding limitations and findings

1. **A plug-in that never returns** can't be recovered inside this process: its thread can't be killed safely and its memory can't be
   freed under it. The app stays usable, names it, refuses new renders, and offers save-and-quit. Recovering it needs plug-ins in a separate
   process - a major architecture change, not started (s2: not in this checkpoint). For independent review.
2. **Quitting with a stuck plug-in** ends the process without its normal teardown (after saving). A plug-in that writes files when it is
   closed won't get to. For independent review.
3. **RENDER WAV > SONG / STEMS** (the whole song) still renders on the message thread, as before this programme - not part of the render
   workers changed here. It is now refused while another render is live, but only after the file name is picked (checklist #64). A
   follow-up: refuse before the file chooser, and move it onto RenderJob.
4. **StemsJob** (STEMS separation, our own model code and model downloads, no third-party plug-in) still has `stopThread (30000)`. It was
   reviewed, not changed: no plug-in can hang it; a download can block up to its 20 s connection timeout. For review.
5. A job kept after its window closed that was already past rendering (writing its files) completes, and its files stay - complete, never
   partial (files are put in place only when all are good). Only reachable when the window closes during the final write.
6. DUB THROW restriction (CP19): kept provisionally (s4), documented in the owner checklist.
7. The VST3 detached-window finding stays open (unchanged).

## 9. Owner testing

PW_OWNER_WALKTHROUGH_PW2.md - the incremental walkthrough since pw.1 (sections 1 - 11, with the screenshots) - and PW_NATIVE_VALIDATION_CHECKLIST.md
tests 24 - 67 (63 - 67 new here; 45's wording and 49 replaced). Fallbacks: CP13 (run 50937740186) and Mac R3 (run 49445325025).

## 10. DSP-Lab

DSP_LAB_SUBMISSION_PW_MIXER_CP18.md: item 35 added (render lifecycle). External DSP-Lab verification: **NOT RUN**.

## Next

**Superseded by CHECKPOINT_20A** (CP20 review, docs/tasks/PW_CP20_REVIEW_2026-12-22.md): the failed check classified as a test
synchronisation defect on evidence, the test corrected, a focused audit, and the pw.3 Mac build. The text below is kept as written.

Stopped here (s5, s9): the build failed one native check. Waiting on: **ChatGPT's independent review** of this checkpoint and of the failure
(classification, the proposed test correction, and whether a corrected Mac-only rebuild should follow); **Jamie's decisions**: whether to
authorise that rebuild (one more Mac-only run, ~50 min, £0 billable as this one), and whether to try the unvalidated pw.2 DMG meanwhile
(PW_OWNER_WALKTHROUGH_PW2.md) or wait; DSP-Lab's verification (NOT RUN). Items 1 and 2 of s8 are for the independent review.
