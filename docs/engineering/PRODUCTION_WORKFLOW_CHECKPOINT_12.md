# Paula's Revenge - Production Workflow Programme, Checkpoint 12

21 Dec 2026. After the **Checkpoint 11 independent review** (docs/tasks/PW_CP11_INDEPENDENT_REVIEW.md; Checkpoint 11 provisionally
accepted): the two **mandatory corrections** (A: routing and latency transitions during playback; B: meter synchronisation during latency
changes), then **priority 1, D8** (modulator-to-modulator routing). Single development stream, no subagents. **Linux only - nothing here
is native validation. No GitHub Actions build started; nothing merged to main; TASK.md untouched; the deferred appearance programme
untouched; POLAR the only interface target.**

## 1. Correction A - routing and latency transitions during playback (NEW-057, NEW-059)

Investigated with a new full-capture test (`PRV_ONLY=transitions`): every change below made **while audio flows**, the whole output
captured and analysed - no sample discarded. The behaviour before the correction (every line switching its delay or destination at once)
is kept as the planted control.

**Found (before):** steps of 0.21 - 0.90 on a 0.25-level tone in 8 of 11 scenarios (clicks); audio already in flight could be played
again, sent stale into another destination, or dropped; an effect inserted, removed or replaced, or taken out by PERFORMANCE, switched at
once; a latent effect's BYPASS line held stale audio. While testing correction B a third defect appeared (**NEW-059**): the Player skipped
the mixer as soon as the settings alone no longer needed it, so switching routing off (or removing a latent effect) cut the audio still
on its way and a group's or return's ringing tail.

**Corrected** (defined in **docs/engineering/MIXER_TRANSITIONS.md**):
- Every compensation line is an `XLine` (DelayLine.h): steady, exactly the old delay line (bit for bit); it reads through up to four taps
  with 256-sample raised-cosine edges, so each input sample comes out once in total weight.
- **A latency change** pauses (longer) or skips (shorter) the whole mix, crossfaded. **A routing change** hands each route line over where
  the audio already on its way has passed it: everything before finishes the way it was going (old destination, old delay), everything
  after takes the new way, crossfaded - no duplication, nothing lost; seamless where the total latency is unchanged.
- A group's own effects keep their in-flight audio going its old way; a group left unfed rings out. Two nested groups that swap places:
  the new delivery waits until the old one has finished (no circle, no stale loop).
- **Effects inserted / removed / replaced while playing, PERFORMANCE out / back:** the slot's old output fades out as the new one fades in,
  the new effect starting when its own latency has passed (a pause / skip in step with the other paths); removed or replaced effects are
  kept alive until faded, then freed on the message thread (`collectFaded` / `collectFadedEffects`, editor timer) - nothing allocated,
  locked or destroyed on the audio thread. PERFORMANCE's return resets the effect first (on the audio thread, as the non-finite containment
  already does).
- **BYPASS on a latent effect:** its line hears everything the effect hears, and while bypassed the effect keeps running on a copy - either
  switch continues from the audio just played. BYPASS on an effect without latency is unchanged (legacy).
- The routed path drains before switching back to the direct sum, starts afresh (from the direct path's place) when routing returns, and
  the Player keeps running the mixer while it still holds audio (`holdsAudio`: in flight, a transition, a fade, a tail above -120 dB).
- No unnecessary latency: nothing is added in steady playback; legacy render hash `3c4c1b36663f5659` unchanged; 152 heritage renders
  unchanged.

**Measurements (Linux; `PRV_ONLY=transitions`; full output and every impulse's landing places in the evidence files):**

| Case | Impulses (one run each) | Steady: exact | At the change: whole / split / skipped | Dup / stale / missing | Tone: largest step (allowed) | Planted hard switch |
|---|---|---|---|---|---|---|
| 1 a track moves G1 (100) -> G2 (400) -> G1 | 34 | 14 / 14 | 34 / 0 / 0 | 0 / 0 / 0 | 0.0216 (0.0524) | the same: nothing to switch |
| 2 a track moves G1 (100) -> master -> G1 | 34 | 14 / 14 | 34 / 0 / 0 | 0 / 0 / 0 | 0.0216 (0.0524) | 0.2095 caught |
| 3 a group moves between parents | 34 | 14 / 14 | 28 / 6 / 0 | 0 / 0 / 0 | 0.0221 (0.0524) | 0.3751 caught |
| 4 nested pair reversed, and back | 34 | 14 / 14 | 29 / 5 / 0 | 0 / 0 / 0 | 0.0259 (0.0524) | 0.5731 caught |
| 5 a plug-in's latency rises 100 -> 700 | 25 | 15 / 15 | 21 / 4 / 0 | 0 / 0 / 0 | 0.0144 (0.0349) | 0.3002 caught |
| 6 a plug-in's latency falls 700 -> 100 | 25 | 15 / 15 | 18 / 0 / 7 (defined skip) | 0 / 0 / 0 | 0.0144 (0.0349) | 0.2836 caught |
| 7 plug-in inserted, replaced, removed | 43 | 12 / 12 | 32 / 3 / 8 (defined skip) | 0 / 0 / 0 | 0.0145 (0.0349) | 0.9025 caught |
| 8 PERFORMANCE out, back | 34 | 14 / 14 | 25 / 3 / 6 (defined skip) | 0 / 0 / 0 | 0.0144 (0.0349) | 0.4855 caught |
| 9 undo / redo of a move, four times | 52 | 12 / 12 | 52 / 0 / 0 | 0 / 0 / 0 | 0.0216 (0.0524) | the same: nothing to switch |
| 10 routing off with audio in flight, on | 34 | 14 / 14 | 28 / 6 / 0 | 0 / 0 / 0 | 0.0249 (0.0349) | 0.4400 caught |
| 11 a latent effect bypassed and back | 43 | 12 / 12 | 43 / 0 / 0 | 0 / 0 / 0 | 0.0144 (0.0349) | stale BYPASS line caught |

Planted controls: the hard switch caught in every case where it differs (8 of 8); a stale BYPASS line caught. **0 allocations** while
processing (392 impulse runs and 33 tone runs). Case 12, a group left with its tail: 0.6000, 0.3600, 0.2160, 0.1296, 0.0778, 0.0467 - as it
would have died away.

**Unavoidable, defined:** a mix that becomes less late skips that much (crossfaded); one that becomes later pauses (crossfaded); a routing
change that changes the total latency overlaps or gaps the two paths (crossfaded); a plug-in's own output while its latency changes is the
plug-in's; in the 256-sample crossfades a sample comes out in two parts.

## 2. Correction B - meters during latency changes (NEW-058)

`Player::meterSpan` scanned the stamped history newest first and stopped at the first chunk whose own delay placed it before the span.
After the latency falls (or a route hands over) older chunks are heard **later** than newer ones, so the scan stopped too early: the meter
went dark while their sound was heard. Now each stamp carries `reach`, the latest anything of that chunk or any older one is heard (the audio
thread's running maximum), and the scan ends only past that; a mixer reset cuts the history (nothing measured before it is shown after it).

`PRV_ONLY=meterhistory`: a played track through a 3000-sample latent group, notes stopping exactly as it is moved to the master and back,
the plug-in's latency down and up, PERFORMANCE in and out, a second latent effect inserted, the transport stopped and started further on,
a final move; render sizes 64 / 256 / 480 / 512 in turn; **every screen frame's meter compared with that frame's rendered output**:

- 423 screen frames (227 with sound): **heard but dark 0, lit in silence 0**; within the defined windows (a handover's crossfade, a
  latency change's pause / skip): dark 8, lit 13. Planted control (the old scan): 15 frames heard but dark - caught.
- The read against a full reference read (every entry kept, no early end) with delays rising and falling: **0 of 2,240 spans differ**
  (planted control, the old scan: 139 - caught).

The tracker's and mixer's meters read the same function (`heardMeters` over `meterSpan`): they cannot disagree. Defined tolerances (a
chunk's loudest over its whole length; a handover's 256-sample crossfade; a latency change's pause / skip) in MIXER_TRANSITIONS.md s5.

## 3. Priority 1 - D8: modulators moving modulators (item 33)

- **Engine** (Modulation.cpp): a route may target another modulator - its continuous controls (RATE, PHASE, ATTACK ... VALUE; not
  switches or choices) or the AMOUNT of any of its 8 routes (`kModModBase` 5000 + modulator, control 0-5 / 6-13). Every modulator runs
  after the ones moving it (index order otherwise: a song with no links runs exactly as before, bit for bit); its controls move by what
  those added this block. A link that would close a circle is refused when editing (`linkWouldCycle`) and, should a file hold one,
  ignored (counted) when playing - deterministically. No allocation. **Buffer-size consistency** (CP5 / CP6 review C): with links the
  modulators work in 32-sample steps whatever the buffer, so a rate moved by another modulator advances identically at 64, 128, 256,
  480 and 512 (0.000000 apart over 100 points; the planted once-a-block control drifts 0.1408 - caught); without links, once a block as
  before.
- **Automation** of modulators' controls: AUTOMATION lanes and V / J knobs (`setParamAuto`), listed on the AUTOMATION page as "MOD n RATE",
  "MOD n ROUTE 2 AMOUNT".
- **Right-click assignment:** on a modulator's knob - "MOD n (SOURCE) MOVES IT" for each modulator that may (never one it moves), "MOD n
  STOPS MOVING IT"; on **any effect knob** - "A NEW LFO / ENV / STEPPER MOVES IT" (on the effect's modulation section) or "MOD n MOVES IT
  TOO" / "STOPS MOVING IT". Each one undo step.
- **Visual indicator:** a linked knob carries the **M** mark (as an insert's); the MODULATION page names a link "MOD n: RATE".
- **Stable identities and compatibility:** links are routes of the existing modulators (their numbers are their identities); saved in a
  **REQUIRED MODM chunk (v43)** only when used (links, or a lane / knob on a modulator's control), with every route's place kept; a song
  without them is written exactly as before. An older reader refuses a MODM song (never plays it without its links); MODM is read
  strictly (10 damaged cases refused); a lane on a modulator's control without MODM is refused as damaged. The first save that needs it keeps
  the older file ("(before modulator links)").
- Tests: engine `modlinks` (10 sections: order, AMOUNT and control links, a backward chain, circles, modulated = set = automated, AMOUNT
  automation, legacy bit-identity, no allocation, buffer-size consistency, a lane while playing), FileTest COMPAT-017, ui2_test D8 and
  item 33 checks (9).
- Screenshots: docs/design/production-workflow/PW09_modulation_automation/poc/d8_links/ (before / after, 1440 x 940).

## 4. Regression evidence (Linux, idle)

| Suite | Result | Evidence (docs/engineering/evidence/pw_2026-12-21/) |
|---|---|---|
| ctest (41 suites; heritage 152 / 152; engine.all with the new sections) | **41 / 41** | ctest_linux_full_cp12.txt |
| ui2_test, full | **1806 / 1806** (CP11 1797; +9 D8 / item 33 checks) | ui2_test_linux_full_cp12.txt |
| ui2_test, Production Workflow section | 115 / 115 (CP11 106) | (in the full run) |
| transitions (correction A) | 11 / 11 cases, 392 impulse runs, planted 9 / 9, 0 allocations | transitions_cp12.txt, transitions_trace_cp12.txt |
| meterhistory (correction B) | 0 heard-but-dark / 0 lit-in-silence; reference 0 / 2,240 | meterhistory_cp12.txt |
| modlinks (D8) | 10 sections, 0 failed (planted once-a-block control caught) | modlinks_cp12.txt |
| routepdc (CP11 stage 11, case 7 redefined for the drain) | 0 failed, planted caught | routepdc_cp12.txt |
| routinglegacy | render hash 3c4c1b36663f5659 = before | routinglegacy_cp12.txt |
| prv_file_test (COMPAT-016 INS8, COMPAT-017 MODM: 10 / 10 damaged refused) | ALL PASSED | file_test_cp12.txt |

Timing suites run idle (nothing compiling). An earlier full ctest on the A + B state alone also passed 41 / 41 before D8 was added.

## 5. Native build preparation (not started)

docs/engineering/PW_NATIVE_VALIDATION_CHECKLIST.md: what a consolidated macOS validation build would run, and a 14-step owner checklist
(CoreAudio latency, visual / audible sync, meters while latency changes, routing changes while playing, effects changed while playing,
group tails, third-party plug-in latency changes, STUDIO / PERFORMANCE, MIDI and laptop keyboard auditioning, modulator links, native
layout, CPU across buffer sizes and rates, project compatibility, filesystem permission and backup failures), each with its expected
result. **No build without the owner's approval**; the Mac R3 build stays the fallback.

## 6. Compatibility

- Legacy playback unchanged: routing legacy hash `3c4c1b36663f5659`; 152 heritage renders; mod-ext legacy hashes (engine.all).
- File format: no change for songs that don't use the new data; MODM (REQUIRED) only for modulator links; INS8 / ROUT / FXID / SRCP as
  before. A song replaced or exchanged swaps its effects at once (no fades across songs).
- CHOPPAGE, saved slice points, approved functionality and owner decisions untouched.

## 7. Requirement progress

56 requirements (57 positions, item 19 blank). Changed at this checkpoint: item 33 (D8) implemented (Linux; owner confirmation pending);
item 39 (meters) corrected further (correction B); items 10 / 13 / 15 (routing, inserts) - transitions made safe while playing. Owner-
reported items stay open until the owner confirms them natively.

## 8. Risks

- Native behaviour of the transitions, meters and links is NOT RUN (CoreAudio, real plug-ins whose latency changes, real buffer sizes).
- Running a bypassed latent plug-in on a copy costs its CPU while bypassed (as DAWs that keep processing bypassed plug-ins).
- Removed / replaced plug-ins live up to one fade (5.3 ms) plus one editor-timer tick longer before being freed.
- Two nested groups that swap places re-time the audio between them by the moved groups' latencies (defined, crossfaded); the carry
  fallback (one block late) is implemented but not reached by any test.
- Reset of a plug-in on PERFORMANCE's return happens on the audio thread (as the existing non-finite containment).

## 9. Remaining stages (in the reviewed order)

Priority 2 track reordering (drag-and-drop, everything follows, undoable, no playback change); priority 3 bounce / resampling (all
approved modes, non-destructive, PDC-aware, tails, multi-lane / audio export); priority 4 the remaining features (EQ A/B and presets,
MONO / POLY, note-triggered FX envelopes, instrument volume after EQ / FX, instrument solo, triplets / per-track grids, note muting, fill,
section jumping, multi-position clone, instrument-column editing, shortcut / focus audit, REPLACE INSTRUMENT - KEEP SETTINGS, Drum Lab,
BUGS & REQUESTS, storage locations, COLLECT ALL & SAVE, cloud folders / notes); native validation build when approved.

## 10. Owner decisions requested

1. Approve (or not) the defined transition behaviour (MIXER_TRANSITIONS.md), in particular: a routing change that makes the mix less late
   **overlaps** the two paths briefly (nothing lost) rather than skipping; a latency change skips / pauses.
2. Approve the scope and cost of one consolidated macOS validation build (PW_NATIVE_VALIDATION_CHECKLIST.md) when convenient.
3. D8: links move continuous controls and route AMOUNTs only (not switches or choices) - confirm.

## 11. Commits

- `b094a55` - code: corrections A and B, D8, their tests (pushed to `pw/programme`; no build started).
- the documentation commit after it (`[skip ci]`): this report, MIXER_TRANSITIONS.md, PW_NATIVE_VALIDATION_CHECKLIST.md, the CP11 review
  recorded (docs/tasks/PW_CP11_INDEPENDENT_REVIEW.md, GOVERNANCE.md), registers (PW register items 33 / 39, NEW-057 / 058 / 059, PF-045,
  PB-015, IA-059), STATUS.md, ROADMAP.md, screenshots, evidence.
