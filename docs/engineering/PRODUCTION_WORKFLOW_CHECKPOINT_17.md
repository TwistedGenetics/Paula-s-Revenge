# Paula's Revenge - Production Workflow Checkpoint 17 (the CP16 review)

22 December 2026. Branch `pw/programme`. The CP16 independent review (docs/tasks/PW_CP16_REVIEW_2026-12-22.md, word for word) in its order:
the owner's fader-travel refinement and FULL / FADERS (priority 1), subgroup ducking (2), the remaining subgroup functionality (3), the bounce
interface (4), a DSP-Lab package (5). POLAR only; nothing of the deferred appearance programme started. **Linux only - native NOT RUN; owner
testing pending; nothing here is owner-accepted.** Claude implements; this needs ChatGPT's independent review and Jamie's approval.

## Summary

| | |
|---|---|
| Code commits | `0aaa83e` (FULL / FADERS, fader travel), `ee91580` (ducking study; group automation / modulation targets), `388356f` (the BOUNCE dialog) |
| Priority 1 | done on Linux: compact fixed-unit strip rows, FULL / FADERS (app preference), faders about twice as long as CP16's, measured at 4 sizes |
| Priority 2 | analysed and measured: **exactly-once ducking is not achievable for every routing** with the allowed duck points (proven by exhaustive search); rule 1 (refuse such routings, as circles are) proposed; nothing changed in the app. Legacy timing: **owner decision needed** |
| Priority 3 | group VOLUME / SEND A / SEND B / BALANCE as automation and modulation targets, a moving send a routing edge even at zero; subgroups as ducking destinations wait for priority 2's review |
| Priority 4 | the BOUNCE dialog in the app (A / B / C, a group, the highlighted notes); the POC's design questions still open, multi-lane range export not done - item 8 stays partial |
| Priority 5 | DSP-Lab package prepared (DSP_LAB_SUBMISSION_PW_MIXER_CP17.md) - **NOT RUN** externally |
| Linux regression | ctest **41 / 41** (heritage **152 / 152, 0 changed**), ui2_test **1854 / 1854** (+23: 17 FULL / FADERS, 2 group automation, 4 BOUNCE), prv_file_test **ALL PASSED** (+ COMPAT-023), routing legacy hash unchanged |
| Register | 31 of 52 implemented, 3 partial, 5 audit / concept, 13 not started (counts unchanged: CP17 works inside 8, 13 and the owner's request) |

## 1. Priority 1 - fader travel, FULL / FADERS

Reference: the owner-approved concept on `pw/fader-layout-concepts-2026-12-22` (64a10b3; documentation only, not merged) - a concept, its
sizes illustrative. Implemented in the shared `MixStrip` (one layout for 1-8, 9-16, ALL 16, GROUPS, the returns and the master):

* **FULL** (the default): name and EQ 7.5 units, each insert / send / PAN 6.5, G1-G8 rows 6, the read-out 6.5, M / S 7 - fixed, so a larger
  window makes only the fader and meter longer. All 8 inserts whenever the fader keeps 45 units; below that the rows shrink to 85 %, and only
  then do the inserts fold to "+n". The pixel skins keep 8.5 - 9 units for their 7-cell text (checked in WORKBENCH).
* **FADERS**: the insert rack hidden (the effects still play); name, EQ, sends, PRE / POST, PAN, G1-G8, fader, meter and M / S stay.
* **FULL / FADERS** keys left of the bank tabs: one app preference (`mixerFadersView`, FULL the first time), never song data; switching only
  lays the strips out again - no song change, no undo step, no sound change, playback carries on (tested).
* Readability: the sends read **"A 0% POST" / "A 0% PRE"** where wide enough ("AP 0%" in narrow strips); the sends', PAN's and the dB read-out's
  text is sized from its row (it was 60 % of the row - about 6 px at 1280 x 800); the toolbar keys are as wide as their words, with short names
  (RESET, MODS, M: POST, LOW END) only in a window too narrow for all of them; "MIXER" a size smaller rather than cut.

### Measurements (logical px; on Linux 1 logical px = 1 screenshot px; a Retina Mac draws the same layout at twice the physical pixels)

| Window | CP16 fader area / travel | FULL fader area / travel | FADERS fader area / travel | Insert row CP16 -> FULL | Meter height (= travel) |
|---|---|---|---|---|---|
| 1280 x 800  | 119 / 104 | 239 / **224** (89.6 u) | 383 / **368** (147.2 u) | 24 -> 16 (6.4 u) | FULL 224, FADERS 368 |
| 1440 x 940  | 139 / 121 | 279 / **261** (87.0 u) | 455 / **437** (145.7 u) | 28 -> 20 (6.7 u) | 261 / 437 |
| 2056 x 1224 | 182 / 158 | 351 / **327** (81.8 u) | 583 / **559** (139.8 u) | 36 -> 26 (6.5 u) | 327 / 559 |
| 2560 x 1440 | 209 / 182 | 456 / **429** (95.3 u) | 712 / **685** (152.2 u) | 44 -> 29 (6.4 u) | 429 / 685 |

Fader area = the fader component's height; **travel** = the length its whole range is dragged over (`FaderMeter::troughArea`, the area less 3
units at each end for the cap); CP16's travel is its area less 6 units (FaderMeter is unchanged). The same in every view, the returns and the
master (every strip's fader level - tested). The concept shows about 465 / 697 px at 2056 x 1224 and 395 / 563 px in ALL 16 at 1440 x 940:
the app's travel is shorter mainly because the concept draws the app's title bar, toolbar rows and bottom bar about 90 / 83 px shorter (those
are outside the mixer and unchanged); the rest is the cap room and slightly taller rows kept for readability. Evidence:
`evidence/pw_2026-12-22/cp17/full_faders_measure_linux.txt`.

Screenshots (app-generated, `gui_audit GA_PW17`): `docs/design/production-workflow/PW05_mixer_subgroups/poc/cp17_full_faders/` - FULL and
FADERS for 1-8, ALL 16 and GROUPS at the four sizes (24 images). Before: `poc/cp16_insert_visibility/cp16_mixer_*`, `cp16_groups_*`.

**Judgement point for the owner:** at 1280 x 800 the FULL rows are 16 px with about 12 px text (all 8 inserts kept, as required); FADERS is
the mode for larger, longer faders at that size.

## 2. Priority 2 - subgroup ducking (docs/engineering/PW_DUCK_BRANCHING_ANALYSIS.md)

A study (`Source/engine/DuckPaths.h`, used by the tests only) enumerates every path of 14 routings and tries **every** placement of the duck
gain on the allowed duck points (a destination's outgoing edges, after its inserts):

* The review's case - ducked track -> unducked group -> ducked outer group, the inner group also sending to a return heard at the master, with
  another (unducked) track in the inner group - has **no placement** that ducks every path exactly once (proven, all 4 assignments tried); the
  same with an unducked track joining the outer group, and with the inner send at zero but automated (an edge).
* The outermost rule never misses a path and never ducks a path without a destination; its only failure is ducking twice.
* A trigger whose sound passes a ducked group (directly or through a return) would duck itself; a common gain can't leave it out.
* Shared nonlinear processing: a -12.0 dB dip before a DRIVE 70 % leaves **1.1 dB**, before a COMPRESSOR **1.8 dB**; after either, 12.0 dB.
  So moving the gain to the sources isn't neutral, and a shared group's mix can't be split after the fact.

Proposed (for review): **rule 1** - keep proposal C (outermost destination, after its inserts, lined-up timing) and refuse, with the path
named, any edit that would make a path ducked twice or put a trigger through a ducked group, the way circles are refused (solver on the
message thread; files with such a combination refused as damaged). Alternatives 2 (let the parallel path escape), 3 (double), 4 (sources
only), 5 (run a group twice) and their costs are in the analysis. Nothing in the app changed: group ducking, the corrected timing and its
refusal UI wait for the review. **Legacy timing (owner):** the review recommends existing songs keep their historical timing with a per-song
LINE UP option and new songs lined up by default - recommended, not decided.

## 3. Priority 3 - the remaining subgroup functionality

* **Group VOLUME (fader travel), SEND A, SEND B, BALANCE** as automation lanes and modulation targets (`kModGroupStripBase` = 2100 + group,
  params 0 - 3): the group strip's right-click (fader: AUTOMATE ITS VOLUME and the meters' colour; send: MAKE IT PRE / POST-FADER and AUTOMATE;
  BAL: AUTOMATE ITS BALANCE), the AUTOMATION list (the track's groups, every fed group, any already automated), MODULATION's ADD TARGET >
  A GROUP'S VOLUME, SENDS OR BALANCE; grabbing a group's control picks it in the AUTOMATION list. Applied in the mixer exactly as before when
  unused; modulation glides across the block; allocation-free.
* **No feedback through moving sends**: a group send that a lane (any block, bypassed or not) or a modulator's route (on a modulator that is on)
  can move is a routing edge even at zero - in every routing edit (group / return destinations, raising a send), in the automation list
  (a looping send isn't offered; its right-click says why), in MODULATION (refused with the reason), in the engine's order and PDC, and in
  files (a circle through such a send refused as damaged).
* **Persistence**: GSTR (REQUIRED v43 marker, written only when a lane or route aims at a group strip; an older build refuses the song rather
  than leave the group still); routes and lanes read back the same, played the same (COMPAT-023).
* CP16's work kept: group EQ, return routing, single destinations, topological ordering, longest-path PDC, cycle prevention, pre / post sends,
  mute / solo, persistence, click-free transitions (all their tests pass). **Subgroups as ducking destinations: not done** - waits for section 2.

Measured (`groupstrips`): automated VOLUME / SEND A against the same set by hand 0.0 (also in the graph, and with a 300-sample group insert -
the planted control, the send not counted as an edge, mistimes the return by 0.250); BALANCE hard right L 0.0000; LFO on VOLUME block peaks
0.100 - 0.804; amount 0: 0.0; 0 allocations; the loop rules with their planted controls.

## 4. Priority 4 - the BOUNCE dialog (PW08)

`Source/ui/BouncePanel.*` makes the PW08 POC real (`Cmd+B`, or BOUNCE... in the highlight's menu). THE HIGHLIGHTED NOTES keeps BOUNCE's four
effect choices and RESAMPLE exactly as before; ONE INSTRUMENT offers A / B / C; A GROUP bounces a group's output. **WHAT HAPPENS** is the
engine's own answer (scope check, the one note's place, what moves its effects). D4: A, B, a group and the highlighted notes change no note.
C used elsewhere lists the places and **BOUNCE waits** until CLONE AND REMAP or REPLACE EVERYWHERE is chosen (neither preselected - the POC
showed CLONE AND REMAP preselected; changed to meet the review's "intentionally chosen"); the key says what it will do. Renders on its own
thread (its own Player on a copy) with progress and CANCEL (stops at once, nothing made); with a hosted plug-in in the song, on the message
thread, as plug-ins expect. The result goes in through `applyBounce` (engine) and one whole-song undo step. Kept: rendered audio export
(RENDER WAV / STEMS untouched), group stems, FX boundaries, PDC, tails, AS RECORDED, undo / redo, persistence, no duplicated processing.

Screenshots (app, `gui_audit GA_PW17B`, 1440 x 940 and 2560 x 1440): `docs/design/production-workflow/PW08_bouncing/app_cp17/` - A, B, C
safe, C used elsewhere (waiting), CLONE AND REMAP chosen, the highlighted notes, a group.

**Outstanding before the bounce programme counts as implemented:** the design review of the dialog (the POC's questions: the order of the
modes, C's default when used elsewhere - now none, where it opens from, whether multi-lane export belongs here or in RENDER WAV), and
multi-lane export of a range to files. Item 8 stays **partial**.

## 5. Regression (Linux, run idle, after the last code commit)

| Suite | Result | Change |
|---|---|---|
| ctest 1-34, 35 (engine.all, incl. `duckpaths`, `groupstrips`), 36-41 | **41 / 41**; heritage.baseline 152 cases, 0 changed, 0 missing | same count |
| ui2_test (full) | **1854 / 1854** | +23 (17 FULL / FADERS at 4 sizes + preference, 2 group automation, 4 BOUNCE) |
| prv_file_test | **ALL PASSED** (COMPAT-023: GSTR only when used, read back, played the same, older reader refuses, damaged 3 / 3, a circle through a moving send refused) | + COMPAT-023 |
| routinglegacy | hash 3c4c1b36663f5659 unchanged | - |
| graph | circles 6 / 6, unity 0.0, impulses at one sample, held send caught, 0 allocations | - |

One environment finding: in the first full ui2_test run, `VST3 PRV Test FX: DETACH with the app's window moved` failed once (the window opened
at 65, 84 instead of over the app's window, 325 160 1440 940) - not reproduced in 3 isolated runs (centre 1046, 650) or in the next full run
(1854 / 1854). Recorded with its numbers (an X11 / openbox placement timing on Linux); nothing changed for it.

Regression checks asked for: view switching without audio / song change (FULL / FADERS: bytes, undo list, change count, playback - tested),
the display preference's persistence (a new editor; none saved -> FULL), automation / modulation identity (group targets, GSTR), routing cycles
(moving sends), dynamic latency (the group-insert case), parallel sends (the study), plug-in state preservation (B copies; C keeps the slot),
save / reopen, undo / redo (BOUNCE one step; group automation), old project compatibility (legacy hash, heritage, COMPAT suites), RT safety
(0 allocations). Native CPU / memory: NOT RUN.

## 6. DSP-Lab

Package: `docs/engineering/DSP_LAB_SUBMISSION_PW_MIXER_CP17.md` - 14 items (group EQ, return / master EQ, PDC at merges, routing, routing
changes, nested groups, pre / post sends, group automation, ducking timing, ducking exactly-once, meter timing, bounce / stems, bounce modes,
legacy), each with its deterministic signal, tolerance, negative control and the in-repo result. **External DSP-Lab: NOT RUN** (read-only to
engineering; for the owner to pass on). Meter timing: the audio lines up to the sample; a metering point is shown at most one 480-sample block
(10.0 ms) from what it shows - inside a display frame, not sample-accurate metering, reported as measured.

## 7. Documents updated

PRODUCTION_WORKFLOW_REGISTER.md (status by category, PW05 / PW08), INTERFACE_ALIGNMENT_REGISTER.md (IA-060..IA-066: the CP15 / CP16
POLAR changes recorded late, FULL / FADERS, the BOUNCE dialog), paula_beta_feedback.json (PF-032, PF-034, PF-035) and the generated
register, PW_NATIVE_VALIDATION_CHECKLIST.md (tests 37 - 46; 24 replaced by 37), README.md (in-app help: FULL / FADERS, sends, group
automation, the BOUNCE dialog), ROADMAP.md, STATUS.md, GOVERNANCE.md (the CP16 review), PW_DUCK_BRANCHING_ANALYSIS.md,
DSP_LAB_SUBMISSION_PW_MIXER_CP17.md, docs/tasks/PW_CP16_REVIEW_2026-12-22.md (the review, word for word). Owner testing: the checklist's
"Checkpoint 17" table is the owner testing procedure for the next build (incremental: only what is new or changed).

## 8. Mac candidate - ready, not started

* **Version identifier:** 1.01.0-beta.3.1-pw.2 (label only, as pw.1 was for CP13).
* **Source:** `pw/programme` at code commit `388356f` (later commits are documents only), pushed to a new `integration/pw-cp17-mac` branch with
  the label change as its unique commit, `[mac only]` (Windows not built).
* **Estimated duration:** one macOS job, about 40 - 55 minutes (CP13's estimate was 35 - 45; the suites have grown since).
* **Estimated cost:** the repository is public and the job uses GitHub's standard macOS runner, which GitHub lists as free for public
  repositories - **expected $0, not confirmed from the account** (the billing pages can't be read here).
* **Deliverable:** the downloadable DMG from the run's artifacts (the session can't download artifacts; the owner does), with its SHA-256;
  native gates as before (ctest incl. heritage, ui2_test's N / N summary, the real VST3 / AU checks, the profile saved to evidence).
* **Owner testing:** PW_NATIVE_VALIDATION_CHECKLIST.md, Checkpoints 15 - 17 tables (tests 25 - 46; 24 replaced by 37).
* **Fallback:** the CP13 validation DMG (run 50937740186, SHA-256 b9569edc...bb43) and Mac R3 stay available.
* **Known limitations in it:** subgroups are not ducking destinations; ducking timing unchanged (early with latent track inserts); the bounce
  dialog's design review pending and no multi-lane range export; Windows not built; none of it owner-accepted.

**Not started: a chargeable / GitHub Actions build needs the owner's explicit authorisation.**

## 9. Outstanding decisions

1. **Owner - Mac build:** start the one Mac-only build of section 8 (1.01.0-beta.3.1-pw.2 from `388356f`)?
2. **Owner - legacy ducking timing:** existing songs keep their historical (early) timing with a per-song LINE UP option and new songs lined
   up by default (the review's recommendation), or correct every song?
3. **Review:** PW_DUCK_BRANCHING_ANALYSIS.md - rule 1 (refuse routings that can't be ducked exactly once; triggers can't pass a ducked group)
   or another option; then group ducking is implemented with the corrected timing.
4. **Review:** the BOUNCE dialog's design questions (mode order; C used elsewhere: no default - as now; entry point: `Cmd+B` / the highlight's
   menu; multi-lane export of a range: in this dialog or RENDER WAV).
5. **Review:** FULL / FADERS and the measurements against the concept (the app's own bars make the travel shorter than the concept's figures).

## 10. Next

Next work package: multi-lane export of a range to files (proposed in RENDER WAV unless decision 4 says otherwise), then the priority-3
features of the roadmap in dependency order. After the reviews: group ducking (rule chosen), its corrected timing and compatibility.
