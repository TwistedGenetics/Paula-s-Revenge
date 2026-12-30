# Reliability engineering — Private Beta 2 (workstream E)

Branch `reliability/beta-2`, from `912c97e`. Scope (owner's priorities, in order): missing regression evidence; project save and
recovery; PR-AUD-001 lock holders (investigate and propose only); confirmed defects, fixed only with a regression test.
Heritage DSP untouched: no change to Amiga / Akai playback, interpolation, quantisation or any character DSP; `PRV_DSP_BLEP_OSC`,
`PRV_DSP_CRAFTY_SRC`, `PRV_DSP_DRIVE_OS4` off; `heritage.baseline` passes unchanged. No change to the project file format, parameter
ids, automation ids or presets. The real-time soak was **not** run (it needs a quiet machine; the integration authority runs it).

Machine: Linux cloud VM, 2 vCPUs shared with another engineer, Release build (`-DPRV_DEV_FAST=ON -DPRV_STEMS=OFF`), JUCE 8.
Evidence files: [`evidence/reliability_beta2_2026-12-02/`](evidence/reliability_beta2_2026-12-02/).

## 1. Regression evidence — what existed, what was added

Every added test observes; none changes sound.

| Area | Already covered (before this work) | Gap | Added (test → what it proves) |
|---|---|---|---|
| Plug-in latency compensation reporting | `engine.all` / `engine.audit`: `testLatency` (EngineTest.cpp:1699 — tracks, sends, a plug-in instrument's delay, MIDI-out), `testLatencyOverLimit` (PR-AUD-008), `testAuditLatency`, `testAuditSynthLatency`, `testAuditBounceAlign` | all with stand-in `Effect` / `PluginSynth` objects: never through the real host wrappers, and never a latency that changes after loading | **`app.processor` LAT-HOST**: a plug-in *format* registered with a real `PluginHost`, loaded through `PluginHost::create` / `createSynth` (scan list, `findDescription`, `wrap`). A 100-sample insert: `PluginEffect::latency()` = 100, `Player::latencySamples()` = 100, track 2's click 100 samples later. The plug-in changes its latency to 300 while playing: reported 300 from the next block, the click 300 later. Over the limit (16 384): counted, warning text non-empty. A 64-sample plug-in instrument: samples wait 64, its own note lines up with them. |
| Plug-in instrument undo / redo | none (`SoakTest` undoes sample-instrument steps only; not in ctest) | — | **`app.processor` UNDO-PLUG** (real `PaulaProcessor`, real `History`): a tweak in the plug-in's window (the step `PluginUndoWatch` records) undone 0.80 → 0.25 and redone; the instrument replaced by another plug-in instrument (as `SynthPage::choose`: settings captured first), undone → the same plug-in back with 0.80, redone, undone again; the earlier tweak step still applies to the instance that came back; the song's `pluginState` after capture is the plug-in's. **Found NEW-022** (§4). |
| Sample playback boundaries | `testRangeCentsSync` (START / END, 9xx past END), `testExtendedCommands` (Uxx reverse, Sxx slice), `testPingPong`, `files.robustness` NEW-017 (loop overflow) and CRASH-001 (damaged files played) | no systematic sweep of the edges, and none across the playback models | **`engine.all` `testSampleBoundaries`** (`PRV_ONLY=reliability`): 33 cases × 7 models (A500, A1200, A4000, CLEAN stepped, CLEAN interpolated, S950, S1000) = 231 runs: empty sample (with loop / START / END / 9xx / Uxx / Sxx set), one frame (plain, reversed, 9x01 past it, S0F, loop of 1), 4- / 5- / 8-frame loops ending at END (plain, reversed, highest note, ping-pong), a loop past the data, whole-sample loops, 9xx onto the last frame / past the end (one-shot and looped, reversed), START on the last frame, START past the data with END before it, a right side shorter than the left. Each: finite, peak < 4, and sounds / falls silent / sustains as it must. 231 / 231 as expected. **Found NEW-024** (§4, recorded, not changed: heritage playback). |
| CHOPPAGE transport and tempo | `instruments.integration` P1–P7 (no play head at all), `beta.journeys` (JUNGLE 170 plays CHOPPAGE with Uxy / Sxx), PR-AUD-019 / -022 (`HostPlayHead` values) | the host's transport and tempo moving under a playing break | **`instruments.integration` P8**: a scripted host play head under a held break: stopped, started, jumped back to 0 and forward 64 beats, 170 → 90 → 300 BPM, a tempo change every block, stopped mid-play, started mid-bar, no tempo from the host, 1 BPM and 999 BPM, a jump every block; host blocks 32..512 changing every block. Finite, peak 1.001, 12 / 12 phases sounding, silent after the release. **`app.processor` CHOP-TRANSPORT**: CHOPPAGE as a song's instrument through the real processor, song tempo commands (F5A / F8C / FC8 / FAA) mid-play and 64 message-thread actions (song / block play from random positions, stop, TEMPO 60..259 and SPEED 2..11 as the settings page sets them), host blocks 16..2015: finite, peak 0.747, plays. |
| Offline render consistency | `beta.journeys`: each genre fixture rendered twice through `renderSongToWav` → byte-identical files | render through blocks other than 4096 never compared (OFFLINE_RENDER_VALIDATION "not verified") | **`engine.all` `testRenderBlockSizes`**: a song with looped / stereo samples, 9xx, Uxx, E9x, vibrato, tempo changes, SUB, REESE, CRAFTY, a built-in effect on each of six tracks and sends; set up as `renderSongToWav` does; 6 s rendered with blocks of 4096, 512, 64, 1 and random 1..4096, and twice at 4096 in fresh players; A500 (default), CLEAN interpolated, S1000. Every comparison: **bit-identical** (largest difference 0). Limitation: no hosted plug-in / CHOPPAGE in this one (the engine test has no plug-in host); CHOPPAGE's own block-size consistency is P6 / C6 territory. |

Also added (task 2): **`app.processor` COEXIST-RECOVERY** — a crashed Beta 2 session (its flag and autosave in `Autosave/beta.2`) is
not offered by the unlabelled / Beta 1 build, whose own session starts, autosaves and quits meanwhile; Beta 2 then finds its crash and
offers its own autosave, which loads.

## 2. Project save and recovery

Read end to end: `AutosaveFile.h` (`writeAutosave`, `recoveryCandidates`, `saveSongFile`), `Autosave.h`, `PluginEditor::startSaving` /
`recoverAutosave`. Temp file + rename, read-back with shape check, spare rotation, crash flag, per-build folders: covered by
`files.robustness` (PR-SW-004, NEW-011 / -012 / -019 / -020 / -021) and `app.processor` (NEW-011 / -013, BETA-COEXIST). One path was
found where an interrupted or refused step could still lose data: **NEW-023** (§4), corrected with its test.

Observations (no change made; for the reviewer):
- A save whose final rename was refused keeps `.<name>.saving` beside the song (NEW-019: "recoverable by hand"). Nothing offers it at
  the next start, and the next successful save removes it (correctly — it then holds older work). Documenting it for users is enough.
- `writeWhole` syncs the file (`FileOutputStream::flush` → `fsync` on POSIX); the folder is not synced after the renames. On a power
  cut right after an autosave, the rename may not be on the disk yet: the previous autosave is then what recovery finds. Old or new,
  never missing — acceptable; noted.
- `renderSongToWav` deletes the target WAV first and does not check the writer's return values: a full disk gives a short WAV reported
  as rendered. Not project data; recorded as an observation for the render owner.

## 3. PR-AUD-001 — the message thread's longest holds of the audio lock (investigation; nothing changed)

Method: a static scan of all 297 locked sections (`tools/lock_audit.py`: 287 `withLock`, 10 `ScopedLockType`; ranks bodies by loops,
allocation, copies of samples / songs, plug-in calls, file work, frees), then the top message-thread sections measured
(`prv_processor_test lockprofile 7`: a 184 MB song — 16 instruments of 30 s stereo — playing on an audio thread of 128-sample blocks;
the hold timed inside the lock, and DIAGNOSTICS' own longest audio-thread wait). Sections in UI files that the test can't call are
reproduced statement for statement, next to the proposed narrowed form. Figures are from this shared 2-vCPU VM and indicate order of
magnitude only. `processBlock` (the audio side) and `prepareToPlay` (device start, audio stopped) are excluded.

| Rank | Section | Where | Hold, ms (p50 / max of 7; run 1 · run 2) | Audio wait, ms (p50 / max) | Proposed narrowing (lock design unchanged) |
|---|---|---|---|---|---|
| 1 | RENDER WAV / BOUNCE / RESAMPLE take their copy of the whole song **inside** the lock | `PluginEditor.cpp:2613`, `:2751`, `:3062` (`copy = proc.song` in `withLock`) | **20.7 / 56.7 · 35.5 / 51.7** | **20.5 / 56.6 · 35.5 / 51.6** | Copy the song outside the lock (the message thread is the song's only writer — PR-SW-005, as Save and the autosave already do); keep only `opts = player.options` inside. Measured: 0.000 / 0.001. Playback is not stopped for these, so today a big project clicks or drops out when one is started while it plays. |
| 2 | `replaceSong` (open / recover a song): swap, mixer reset (every effect's state cleared), effects and synths swapped in | `PluginProcessor.cpp:277` | (whole call 7.0 / 13.8 · 13.7 / 21.0) | 2.2 / 3.0 · 3.6 / 6.2 | Playback is stopped by it, so the wait is heard only as the preview / monitor / radio pausing. If wanted: reset the incoming effects before taking the lock (they are new objects, not yet heard) and leave only the swap and the old effects' release inside. Low priority. |
| 3 | GET SAMPLE FROM THE S950 / S1000: `in.data = received` (a copy of the whole sample, and the old sample freed) inside | `AkaiPanel.cpp:235` | 0.78 / 1.22 · 0.58 / 0.61 (2 M frames) | 0 / 0 · 0 / 2.8 * | Copy outside, `std::swap` inside, the old sample freed after the lock. Measured: 0.001. Rare action. |
| 4 | Instrument replaced in place (`in = Instrument {}`): the old sample, its STRETCH source, slices and phrases freed inside | `SynthPage.cpp:208`, `PluginEditor.cpp:1601` (CHOPPAGE), `MidiOutPage.cpp:165` | 0.004 / 0.005 · 0.003 / 0.004 (5.8 MB sample) | 0 | Build the fresh instrument outside, swap it in, destroy the old one after the lock (as CLEAR INSTRUMENT already does). Cheap here because glibc returns a large block with one `munmap`; other allocators (macOS, Windows heaps) and page-touching frees may cost more — not measured there. |
| 5 | STRETCH off / kept: `stretch::restore` / `bake` free the stretched data or the source inside | `PluginProcessor.cpp:231`, `:238` | 0.003 / 0.003 · 0.002 / 0.003 | 0 | Swap the parts to be freed into locals inside; free after. Same allocator caveat as 4. |
| 6 | Undo of an instrument step / a mixer step; `updateMixerEffects` | `History.cpp:168`, `:179`; `PluginProcessor.cpp:213` | whole calls 1.05 / 1.69, 0.08 / 0.40, 0.04 / 0.40 · 1.36 / 5.04, 0.18 / 2.33, 0.14 / 0.42 (the capture / plan, outside the lock, dominates) | 0 | Already swap-only inside. Nothing to do. |
| — | a pattern cell typed (baseline) | `PatternEditor.cpp` | 0.000 | 0 | — |

\* the audio thread in the harness sleeps 200 µs between blocks, so a hold under ~1 ms rarely overlaps a block: for short holds the
hold column is the one to read. Run 2 had the other engineer's build running on the same two vCPUs: its larger figures show what
pre-emption adds, not a change in the code. Both runs are in `lockprofile.txt`.

Also read and judged small (O(edit) — a selection, one block, the automation points under the mouse): `BreakPage.cpp:381` (4 VARIATIONS:
4 block copies + a vector `push_back`), `PatternEditor.cpp:1742` (move notes), `:2545` (pattern tools), `AutomationPanel.cpp:499`
(painting), `Panels.cpp:969` (DELETE BLOCK: an erase in the block list), `PluginEditor.cpp:1802` (CAPTURE), `PluginEditor.cpp:2670`
(MAKE IT GRANULAR: the sample is moved, not copied). `getStateInformation` from a thread other than the message thread copies the song
under the lock (`PluginProcessor.cpp:728`) — same cost as rank 1, but the standalone app always asks from the message thread.

**Reading.** Rank 1 is the one hold that grows with the project and is reachable while the music plays: three one-line moves out of the
lock (in `PluginEditor.cpp`, the integration authority's file) remove the largest measured hold in the app. The rest are either already
swap-only or rare. PR-AUD-001 stays **Open**: the shared lock is unchanged, and pre-emption of a short holder (REALTIME_SAFETY_REPORT
§4) is not addressed by any of this.

## 4. Defects found

### NEW-023 (proposed) — an autosave's label could name another song's file; SAVE after recovery would overwrite that song — **corrected**
- **Severity:** H impact (silent overwrite of a different song file), low likelihood (needs a refused rename of `autosave.txt` — a file
  locked by a sync client / scanner — or the app stopping in the moment between two renames). Proposed P2.
- **Where:** `Source/AutosaveFile.h` `writeAutosave` steps 2, 4, 5.
- **What:** the song went in place (rename), then its label (`autosave.txt`: `from=` the song's own file); the label rename's result was
  ignored ("only a label"). But recovery binds the recovered song to that label (`PluginEditor::recoverAutosave` →
  `fileToBindAfterRecovery`, and renames the song after it): with the old label beside the new song, SAVE writes song B over song A's
  file. The same for the spare's label in the rotation and when finishing a half-rotated spare.
- **Fix:** `autosave_detail::replaceLabelled` — the old label is removed first (kept in memory; put back, written aside and renamed in,
  if the song can't go in), then the song (one rename), then its label (one rename). Stopped anywhere, a song has its own label or none;
  one with none is recovered as an unsaved song (SAVE asks where). Two inert fault-injection points (`ReplaceLabel`,
  `ReplaceSpareLabel`) were added for the test. Trade-off, stated: if the old label can't even be removed (a file locked for good),
  the write now fails and is retried and reported (NEW-011) with the newest autosave and its label intact, where before it "succeeded"
  with the wrong label.
- **Regression test:** `files.robustness` NEW-023 (three cases: the newest's label refused; the spare's label refused in the rotation;
  a half-rotated spare finished with its label refused). Before: song B bound to `/songs/a.prv`, spare B → a, spare C → a ("candidates
  bound to another song's file: 3"), plus a stray `autosave.txt.tmp`; 4 checks failed (`new023_before.txt`). After: bound to `""` in
  all three, 0 leftovers, all of `files.robustness` passes (`new023_after.txt`). The existing NEW-011 / -012 fault tests (label kept
  when the song itself can't go in) still pass.

### NEW-022 (proposed) — UNDO of BACK TO A SAMPLE / CLEAR INSTRUMENT brings a plug-in instrument back with stale settings — **corrected by the integration authority (`0c8cba8`): see the end of this section**
- **Severity:** M (the user's tweaks in the plug-in's window since the last capture are lost on undo; bounded by the autosave interval,
  as each autosave captures). Proposed P2.
- **Where:** `History::capture` (`Source/History.cpp:26`) copies the instrument's `pluginState` as stored in the song; only some callers
  run `capturePluginStates()` first (`SynthPage::choose`, `makeChoppage` do; `SynthPage` BACK TO A SAMPLE (`SynthPage.cpp:106`),
  `InstrumentPanel::clearInstrument` (`Panels.cpp:1335`) and LOAD INSTRUMENT (`Panels.cpp:1593`) don't).
- **Reproduction:** `prv_processor_test defect-new-022` (exit 1 while present): last capture 0.80, then a tweak to 0.60, then the
  step and UNDO → "the plug-in is back with 0.80" for both BACK TO A SAMPLE and CLEAR INSTRUMENT (`new022_repro.txt`). Not in ctest:
  it fails until corrected, and the correction is outside this workstream's files.
- **Proposed fix (for the integration authority):** in `History::capture`, `Kind::Instrument`: when `proc.synthAt (index)` is running,
  set `e.inst->pluginState = synthAt (index)->state()` (message thread, as plug-ins expect); likewise for `Kind::Mixer`, each plug-in
  slot's `pluginState` from `pluginAt (slot)->state()`. One place instead of every caller. Then add `defect-new-022` to UNDO-PLUG in
  ctest.

### NEW-024 (proposed) — a loop of exactly 4 frames ending at END plays once — **recorded, not changed (heritage playback; owner decision)**
- **Where:** `Source/engine/Player.cpp:1809`: `looped = in.isLooped() && in.loopStart < re - 4` — the voice takes a loop only when it
  starts *more than* 4 frames before END, while `Instrument::isLooped()` accepts `loopLength >= 4`. A 4-frame loop that ends at END
  (a MOD's smallest loop, replen 2 words, at the end of its sample — `ModuleIO.cpp:123` keeps it) plays once and stops; a 5-frame one
  sustains. `testSampleBoundaries` records today's behaviour (all seven models) with this note.
- **Severity:** L–M (only that exact loop; likely in some chip MODs). Changing it changes how such a sample plays, so it is the owner's
  call under the heritage policy (§5 "deviation from the documented model" vs. the approved renders); the heritage reference set has no
  such loop, so `heritage.baseline` would not move. Proposed fix if accepted: `in.loopStart <= re - 4`.

### Proposed register entries (append-only; for the integration authority to enter in `register_data.py`)

| Id | Title | Prio | Where | Disposition | Status |
|---|---|---|---|---|---|
| NEW-022 | Undo of an instrument step restores a plug-in instrument with the settings of the last capture, not those at the step | M | `Source/History.cpp:26` capture (callers without `capturePluginStates`) | CONFIRMED (repro `prv_processor_test defect-new-022`) | OPEN |
| NEW-023 | An autosave's label (from=) could name the previous song's file after a refused / interrupted label rename: SAVE after recovery overwrote that song | H | `Source/AutosaveFile.h` writeAutosave | CONFIRMED | FIXED (`files.robustness` NEW-023, before / after) |
| NEW-024 | A 4-frame loop ending at END is not looped by the voice (`loopStart < re - 4`) | L | `Source/engine/Player.cpp:1809` | CONFIRMED (heritage: owner decision) | OPEN |

## 5. ctest at the last commit

Full `ctest` (14 tests) on this branch's build: **14 / 14 passed** at `303e732` (code) — `ctest_final.txt`. One earlier full
run (`ctest_final_run1.txt`) had `app.processor` fail **PR-AUD-018**'s timing check (`ProcessorTest.cpp:675`: replaceSong's audio wait
2.104 ms against a 2.0 ms limit) while the VM was loaded right after an environment restart; in the same run the *control* (113 ms of
frees inside the lock) showed an audio wait of 0.000 ms, i.e. the audio thread was not even scheduled to contend - pre-emption, not the
code (this branch does not touch `replaceSong`). Three immediate re-runs of `prv_processor_test`: 0.000 ms, ALL PASSED. Recorded as a
load-sensitive timing check (not relaxed, not hidden); it is the integration authority's to judge whether to widen it.

## 6. Not done, and why
- The real-time soak (`prv_soak_test`): not run, by instruction (needs a quiet machine).
- NEW-022 and the PR-AUD-001 narrowings: in `History.cpp` / `PluginEditor.cpp` / `Source/ui/**`, outside this workstream's files.
  Later done by the integration authority (`0c8cba8`): NEW-022 corrected; PR-AUD-001 **rank 1 only** (RENDER WAV / BOUNCE / RESAMPLE
  copy the song outside the lock, under the PR-SW-005 rule Save and the autosave already use). Ranks 2-4 still proposed only.
  PR-AUD-001 stays OUTSTANDING.
- NEW-024: heritage playback; owner decision.
- `register_data.py` not edited: the three entries are proposed above, to avoid two workstreams editing the register at once.
- Lock-hold figures on macOS / Windows (other allocators): not measurable here; `prv_processor_test lockprofile` runs anywhere.

## 7. Review checkpoint 1 follow-up (2 December 2026)

### PR-AUD-018 — the load-sensitive failure (threshold kept at 2.0 ms)

`prv_processor_test aud018-study [rounds] [busy threads]` repeats the PR-AUD-018 scenario and, beside each round, a control in which
**nothing holds the lock** (`aud018_study.txt`, 150 rounds each, this 2-vCPU VM):

| Busy threads | replaceSong, mean | rounds with a recorded audio wait ≥ 2.0 ms | wait longer than the whole replaceSong | control (no holder): wait ≥ 2.0 ms |
|---|---|---|---|---|
| 0 | 0.79 ms | 0 / 150 | 0 | 0 |
| 2 | 245 ms | 15 / 150 (worst 4.0 ms) | 0 | 0 |
| 4 | 474 ms | 73 / 150 (worst 13.6 ms) | 1 | 1 (8.0 ms) |

Two mechanisms, neither in replaceSong's code:
1. **Lock-holder preemption.** With the CPUs saturated, a 0.8 ms load takes 245–474 ms: the message thread is descheduled, sometimes
   *while holding the spin lock*, and the audio thread waits for it to be scheduled again. This is the PR-AUD-001 design risk itself
   (one lock shared by the audio and message threads), shown under contention.
2. **Waiter preemption.** The recorded "wait" is the time from asking for the lock to having it; if the audio thread is descheduled
   in between, that time counts even with no holder (the control's 8.0 ms with nothing holding the lock, and the original failure:
   2.104 ms recorded against a 0.8 ms load).

The earlier failure (2.104 ms, `ctest_final_run1.txt`) matches mechanism 2 on a loaded VM. On native machines the audio thread runs at
real-time priority (CoreAudio / WASAPI), which makes mechanism 2 rare; mechanism 1 (a normal-priority holder) is not removed by
priority. The 2.0 ms check is **kept unchanged**: it passed in every CI run on macOS and Windows. CI now records the study natively
(`profile.aud018`, below).

### PR-AUD-001 — rank 1 natively, and rank 2 corrected

- **Native measurement:** ctest label `profile` (not pass / fail): `profile.lockholds` (`lockprofile 3`: every ranked section, the
  old form and the narrowed one, on a 184 MB song) and `profile.aud018`. CI runs them on macOS and Windows at integration checkpoints
  and keeps the output as an artifact, so rank 1 and the rest are measured on native schedulers and allocators.
- **Rank 1 (render / bounce / resample copy), here:** inside the lock, hold 19.6 ms median / 87.3 ms max with the audio waiting as
  long; outside (the correction), 0.000 ms (`lockprofile_before_rank2.txt`).
- **Rank 2 — opening a song:** the audio thread still waited **2.6–2.8 ms** (over a 128-sample block) while `replaceSong` held the
  lock. Statement timing (a temporary build, not committed): `player.mixer().reset()` took 0.2–5.8 ms; everything else under 0.2 ms.
  It cleared the delay / reverb memory of the *old* song's effects, which `apply()` swaps out on the next line for freshly prepared
  ones. Correction: `MixerEngine::resetExcept (changes)` resets everything but the slots being replaced (`replaceSong` reloads
  every slot). After: the audio wait **below the 1 ms recording threshold** in two runs (recorded 0.000), the whole load 25 → 9 ms
  (`lockprofile_after_rank2.txt`). No change to sound: the new effects are freshly prepared, as before; `beta.journeys`' renders and
  `engine.all` unchanged (ctest below).
- **Not resolved:** PR-AUD-001 stays OUTSTANDING — the shared spin lock remains, and mechanism 1 above is its general risk. Ranks 3–4
  (Akai receive, in-place instrument replacement: 0.6 ms and below here) proposed only.

## PW.13 (29-30 Dec 2026): measured again, nothing rewritten

- **The studio song** (16 tracks, 43 effects, 28 modulation banks, 174 routes) on this Linux VM, 48 kHz / 256: 1.48 ms of 5.33 a block (27.8 % of a core), longest 2.01; no late block, no allocation. Its modulation costs 3.5 % of a core.
- **Where the time goes** (callgrind): spread over the synths, voices and effects. The largest single function is SUB's oscillator at 8 %. No hot spot worth a rewrite.
- **The first time** (`Tests/FirstUseStudy.cpp`, `engine.firstuse`): every built-in instrument and effect made and played, each in its own process. None asks for memory on its first note or any after. Found: the first GRANULAR held the **window** for 0.36 s
  (its own sounds worked out; never on the audio thread). Now worked out beside the start (PB-045). HELIX takes 0.09 s; left.
- **PR-AUD-001:** the five ranked holds of the table above are all corrected in the code by now (copied outside, swapped inside, freed after). The shared lock itself is unchanged, so the finding stays OUTSTANDING. No fault in the owner's use points to it now: he passed "audio stability and dropouts" in PW.11. A new design
  isn't proposed without evidence from his own Mac.
- **A song's late effects and the Drum Lab** (PB-046): corrected, see PW13_REPORT.md s2.

## PW.14 (30 Dec 2026): the whole processor under use

Linux VM, 2 cores, 48 kHz / 256 (5333 us a buffer). Not native. Files: evidence/pw14_2026-12-30/.

- **A large song played while things are done to it** (`prv_reliability_study`: notes, UNDO, an instrument replaced, effects in and out, routing, SAVE, another large song opened): 18,619 buffers, no silent one, no bad number, no lock wait recorded.
  Late: 1, in the control, with nothing being done (10.5 ms of CPU: the machine). The window was held 29.6 ms at most, by SAVE.
- **Soak, 12 minutes** (`prv_soak_test`, 270,006 buffers, 14,336 edits, 23 autosaves): passed. 36 late buffers (of 128 samples, 2667 us), none with a lock wait. Run again with the machine idle: 52, so other work wasn't the cause. A third run timed a fixed calculation beside each buffer: 23 late in 202,514; beside 12 of them the calculation itself slowed, up to 70 times. No slow place came back in another run, and 3,000 edits replayed without pauses gave 1 slow buffer in 57,000. That points to this virtual machine, not the app; **only his Mac can confirm it.** Memory 112.6 to 121.9 MB.
- **The studio song:** 29 % of a core, 34 % with 28 modulation banks; no allocation on the audio thread.
- **Live against the WAV:** the same without moving controls; different with them, by the size of the sound card's buffer (NEW-108).
- **PR-AUD-001 stays OUTSTANDING.** Nothing measured here asks for a rewrite of the shared lock. The missing evidence is Jamie's largest project on his Mac.
