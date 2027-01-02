# Paula's Revenge — development roadmap

App branding: Twisted Tracker. From ChatGPT's Checkpoint 8 review §26 (10 Dec 2026). The stages are provisional and
flexible: independent approved work is not delayed merely because it belongs to a later stage. Nothing here is approval to
integrate: production DSP, architecture migration, format changes and merges to `main` each need review and owner approval
(GOVERNANCE.md).

**Interface policy: POLAR only** (owner, 27 Dec 2026; [PW8_POLAR_ONLY_AND_DELIVERY_2026-12-27.md](../tasks/PW8_POLAR_ONLY_AND_DELIVERY_2026-12-27.md)). The app has one look. Shared functionality, DSP, security, reliability and
compatibility never depend on it.

**Owner testing: incremental** (owner decision, 10 Dec 2026). Each owner-testing build has a short checklist of what is
new, changed, corrected or directly affected; full manual acceptance only at major milestones and release candidates.

**Production Workflow Programme** (owner, 17 Dec 2026; [brief](../tasks/PRODUCTION_WORKFLOW_PROGRAMME_2026-12-17.md),
[register](PRODUCTION_WORKFLOW_REGISTER.md)): PW01-PW12 for the owner PDF's items 1-57, decisions D1-D16, added to the stages
below (marked PW) without replacing anything. **Interface rule change (owner, 20 Dec 2026):** built-in FX controls adapt to the
space (D1), superseding TB6 D4 option B's single 12-unit dial (kept as history in GOVERNANCE.md). **Checkpoint 2 (20 Dec 2026)**:
item 1's modulation section (owner decision pending: proposal B), item 55 measured with a VDC proposal, architecture proposals for
review (PW_ITEM55_TIMING_ARCHITECTURE.md, PW_ARCHITECTURE_PROPOSALS_CP2.md); next: the review, the owner's choices, the remaining items
in the register's order, then one consolidated candidate for independent review before any packaging run. **Checkpoint 3 (20 Dec
2026, after the CP2 review)**: item 1 option B, VDC, live audition and the isolated routing prototype done on Linux; next PERFORMANCE /
DIAGNOSTIC modes, routing integration (8 inserts, 4 instrument inserts, 8 groups), ordered mod-to-mod (D8), track reorder (option A),
bounce (D4), the five activity states. **Checkpoint 4 (21 Dec 2026, after the CP3 review)**: live audition consistent across
instrument types and inputs, routing-graph lifecycle checks, VDC Linux checks; native VDC checks wait for the next authorised build. **Checkpoint 5 (21 Dec 2026)**: items 20, 43 (proof), 44, 53, 56 on Linux. **Checkpoint 6 (21 Dec 2026)**: items 22 + 54 (proof), 46, 35, 30, 11, 5 + 36, 14, 37 and then 51 on Linux. **CP5 / CP6 review (21 Dec, docs/tasks/PW_CP5_CP6_INDEPENDENT_REVIEW.md)**: provisionally accepted; items 30 (persistent source paths, gated), 11, 22 + 54 and 43 approved; next priorities A routing (8 groups, 8 inserts, 4 instrument inserts, GROUPS page), B STUDIO / PERFORMANCE / DIAGNOSTIC, C mod-to-mod, D track reorder, E bounce, then every remaining PW01-PW12 item. **Checkpoint 13 (21 Dec 2026)**: CP12 review validation A (transition capacity: changes wait, never forced) and B (linked modulation independent of the block partition; tolerances defined), D3 (continuous controls only); item 9 moving tracks (priority 1, done on Linux); PW08 part 1 - group stems, bounces through groups, bounce = live (priority 2 continues with modes A / B / C); native build prepared with its cost estimate, awaiting the owner; then the priority 3 features. **Checkpoint 12 (21 Dec 2026)**: CP11 review corrections A (routing / latency transitions while playing: MIXER_TRANSITIONS.md) and B (meter history); D8 modulator-to-modulator routing (item 33); native validation build prepared, not started; next track reordering (priority 2), bounce / resampling (3), the remaining features (4). **Checkpoint 11 (21 Dec 2026)**: mixer stages 6-13 - 8 inserts per mixer channel (groups included) and 4 per instrument (INS8, adaptive POLAR), compensation through the routed graph, DAW-style MUTE / SOLO through groups (table), one shared heard meter source (item 39), automation / modulation on the new slots, a full song saved and reopened; D16 STUDIO / PERFORMANCE and DIAGNOSTIC; next D8 mod-to-mod, track reorder, bounce. **Checkpoint 10 (21 Dec 2026)**: CP8 review corrections - FX clipboard per song (A), strict FXID and targets bound at once (B), byte-for-byte backup check (C), lock holds measured; mixer stages 6-13 next. **Checkpoint 7 (21 Dec 2026)**: item 30 persistent origins (v43), item 11 arranger names, 22 + 54 / 43 integrated with more tests, D16 DIAGNOSTIC page; routing integration proposal to review next. **CP7 review (21 Dec, docs/tasks/PW_CP7_INDEPENDENT_REVIEW.md)**: provisionally accepted; v43 chunks approved in principle (correction A: hardened reader; B: backup before an upgrade); mixer architecture approved with decisions 1-4 and an implementation sequence of 13 stages. **Checkpoint 8 (21 Dec 2026)**: corrections A and B; mixer stage 1 (persistent FX ids, FXID chunk). **Checkpoint 9 (21 Dec 2026)**: mixer stages 3-5 (destinations, 8 nested groups, ROUT, GROUPS page; legacy bit-identical) - stages 6-13 next. **Checkpoints 10-13 (21 Dec 2026)**: mixer stages 6-13, D8, D16, track order (item 9), PW08 part 1 - see PRODUCTION_WORKFLOW_CHECKPOINT_10..13.md. **Checkpoint 14 (22 Dec 2026)**: the CP13 Mac validation build (run 50937740186, passed after an Apple clang test-code fix; owner-authorised rebuild); PW08 bounce modes A / B / C engine side with AS RECORDED instruments (IREC), stems named against doubling + guide, the POLAR POC for review (BOUNCE_MODES.md); NEW-062 Option B (automation lane timing in the song, ATIM); NEW-063; NEW-064 observed (native profile). Next: the POC's review, then the bounce GUI; priority 3 (EQ A/B + presets, MONO/POLY, note-triggered FX envelopes, volume after EQ/FX, instrument solo, note muting, triplets / per-track grids, fills, section jumps, multi-position clone, instrument-column editing, shortcuts / focus, REPLACE INSTRUMENT - KEEP SETTINGS, Twisted Drum Lab, BUGS & REQUESTS, storage locations, COLLECT ALL & SAVE, cloud folders and song notes) in dependency order; all 57 PDF positions kept (19 blank). **Checkpoint 15 (22 Dec 2026, PW.1 owner testing corrections, first in line)**: item 13's G1-G8 under PAN and the GROUPS view from the main mixer's strips; item 12's EQ-only channel page; item 33's tooltips and EDIT MOD - all provisional pending review; group EQ / return routing / group ducking proposed for review (PW_SUBGROUP_COMPLETION_PROPOSAL.md); register reconciled (12 outstanding then provisional, 13 partial, 33 under review, 39 partial; 27 of 52 implemented on Linux, none owner-accepted). Next: the reviews, then P3's implementation, then the CP14 bounce GUI and priority 3. **Checkpoint 16 (22 Dec 2026, CP15 review)**: all 8 inserts visible (1280 x 800 - 2560 x 1440); group EQ (GREQ); returns into groups in one topological graph with longest-path PDC (RDST); return and master EQ (RMEQ); item 40 BYPASS / A / B / PRESETS on every EQ page (EQAB); EQ-only pages for every mixer EQ; item 33 MORE tab; item 39 METER points; subgroup ducking measured and proposal C revised for review. 31 of 52 implemented (Linux), 3 partial. Next: the CP16 review and proposal C's, the owner's Mac build decision, then ducking to groups, the CP14 bounce GUI and the remaining stages. **Checkpoint 17 (22 Dec 2026, CP16 review)**: mixer FULL / FADERS (app preference) with compact rows and the faders about twice as long; group VOLUME / SENDS / BALANCE automation and modulation (GSTR; a send that can move is a routing edge); the BOUNCE dialog in the app (A / B / C, a group, the highlighted notes; replacements never preselected); subgroup ducking branching study - exactly once not achievable for every routing, rule 1 (refuse) proposed (PW_DUCK_BRANCHING_ANALYSIS.md); DSP-Lab package prepared (NOT RUN). 31 of 52 implemented (Linux), 3 partial. Next: the CP17 review (ducking rule, the bounce dialog's design questions), the owner's legacy duck timing decision and Mac build authorisation, then ducking to groups, multi-lane range export and the remaining stages. **Checkpoint 18 (22 Dec 2026, CP17 review)**: bounces with hosted plug-ins render on their own thread (lifecycle on the message thread, CANCEL responsive); nothing committed from a render the song changed under; NORMALISE OFF by default; RENDER WAV - THE HIGHLIGHTED RANGE (a WAV per track / return / group / master, lined up, rate and bit depth, a new LANES folder, guide, progress and cancel); every modulator route on a group send a routing edge; lined-up track ducking in the engine (inactive until the legacy decision); rule 1 designed (PW_DUCK_RULE1_DESIGN.md); DSP-Lab package extended (DSP_LAB_SUBMISSION_PW_MIXER_CP18.md, NOT RUN). 31 of 52 implemented (Linux), 3 partial. Next: the owner's agreement to rule 1's restrictions and the legacy timing decision, then group ducking and its tests, then one consolidated Mac-only candidate on the owner's authorisation; meanwhile the remaining priority-3 items. **Checkpoint 19 (22 Dec 2026, owner decisions D1 - D3 = A, CP18 review)**: subgroup ducking (G1 - G8, rule 1 exactly once, lined up after the group's inserts, conflicts refused on every edit path, suspended when a file or an undo holds one), LINE UP and DKGR (legacy timing kept, new songs lined up); every bounce and RESAMPLE in the dialog on its own thread; plug-in safeguards (BOUNCE / EXPORT ANYWAY - INCOMPLETE, Mode C refused, NaN / silence refused); frozen jobs and race-safe CANCEL; the range export's EXACT / MASTER IS THE MIX check. Items 8 and 13 implemented: **33 of 52 (63.5 %)**, 1 partial (Linux; native and owner acceptance pending). DSP-Lab package extended (NOT RUN). Next: the consolidated Mac-only candidate (1.01.0-beta.3.1-pw.2 from 39c9d86) when the owner authorises it; the remaining roadmap items in dependency order. **Checkpoint 20 (22 Dec 2026, CP19 review and Mac build authorisation)**: the render workers' lifecycle corrected before the build - never a killed thread (no `stopThread` timeout), cooperative CANCEL, jobs destroyed only on the message thread after their thread ended (kept while a plug-in is stuck), "cancelled" only once stopped, a stuck plug-in named, one render at a time, RENDER THE RANGE reopened keeps its export, quitting waits (a stuck plug-in: save and quit on a second request); fault-injection tests 1 - 10 and an ASan / TSan harness; then the one authorised Mac-only validation build 1.01.0-beta.3.1-pw.2 (run 51175282633, `integration/pw-cp19-mac`, 03ecbbc = 7f13121 + label, 48 min 56 s, 0 ms billable) - **failed its native GUI gate, 1874 / 1875** (CP19's ducking check, planted-suspension step; likely the test's wait on macOS - a correction proposed, not applied; stopped for review); engine 19 / 19 and profile 13 / 13 passed natively. Still **33 of 52 (63.5 %)**. Open for review: a plug-in that never returns can't be recovered in-process (no sandbox - not introduced); RENDER WAV (song) still on the message thread; StemsJob's 30 s stop. **Checkpoint 20A (22 Dec 2026, CP20 review)**: the failed check classified on evidence as a test synchronisation defect (the old 15 - 46 ms wait saw the 267 ms safety net in 2 / 16 phases; the net works at 16 / 16 and not with the timer stopped); the test corrected (monotonic clock, 16 phases, negative control, state before clearing); a focused NEW-042 audit (render waits by the clock, settle() after PW-added clicks); no production change; Linux ui2_test 1865 / 1865, ctest 41 / 41; the authorised pw.3 Mac-only run 51194705217 (`integration/pw-cp20a-mac`, 51fbd4b = d83f759 + label, 55 min 21 s, 0 ms billable) - **every native gate passed**: ui2_test 1876 / 1876, engine 19 / 19, profile 13 / 13, DMG made; all 33 implemented items now natively validated (automated), none owner-accepted. Next: the review of CP20A and pw.3; the owner's walkthrough (PW_OWNER_WALKTHROUGH_PW2.md); then the remaining items in dependency order.

## Beta 3.1 — current

- POLAR-only GUI development
- AUDIO dropdown correction (PG-020)
- Integrated EQ and FX pages (PG-021)
- Outstanding GUI corrections
- Reliability investigations (PR-AUD-001, NEW-026, NEW-029)
- Experimental DSP validation (PB-008, NEW-028 STOP, audition, natural termination, slicing; all test-only)
- Incremental owner testing
- Manual feature registration (PF-024)
- Documentation architecture specification
- Deferred interface alignment register
- Consolidated Test Build 3 (scope approved first)
- PW: reproduce and correct owner-reported regressions (NEW-055 item 2, PB-011 item 17, PB-010 item 38); the PDC / display timing audit (NEW-056, item 55); keyboard focus; sample-replacement preservation; POLAR corrections (items 3, 4, 18, 26, 37, 44, 51, 53); plug-in browser and slot management (items 35, 36, 5); AUTO INST (items 31 / 52); continue Windows validation

## Reconciliation, PW.13 (29 Dec 2026)

Every entry of the feedback register, the 52 Production Workflow requirements (57 numbers, five of them pairs) and the owner's recorded studio results were compared. **An old line in a register is not new work.**

**The feedback register, 178 entries** (counted again on 30 Dec, PW.14)

| State | Count | Which |
|---|---|---|
| Implemented and accepted by the owner (a recorded PASS or confirmation; two "appears fixed") | 74 | Drum Lab, colour schemes, Serum AU presets, metering, modulation, LEARN, Collect All & Save, file locations, favourites, the animated logo, list keys, instrument workflow, FX entry, cloning and others. The register names the test |
| Implemented, waiting for his result | 97 | PW.13's own, and the many smaller Beta 3.1-PW.10 features never written up one by one. Most have been in builds he has used for weeks: **silence isn't recorded as acceptance** |
| Outstanding and approved | 1 | PB-008 anti-click: built and measured, switched off; needs review before it goes live |
| Blocked by something outside this repository | 2 | PF-009 shared MUTATOR core; PF-023 OctaMED (DSP-Lab) |
| Waiting on an owner decision | 0 | MP3 and the Drum Lab's GROOVE: decided on 30 Dec, implemented in PW.13 |
| Later, or kept in case it returns | 2 | PF-053 phone companion; PB-009 Amiga playback, not reproduced |
| Withdrawn or replaced by a later decision | 2 | PF-075 per-track grids; PG-007 the old skins. (PF-018, plug-in editors, is among the 97: their own windows replaced the first idea) |

**The 52 Production Workflow requirements:** all 52 implemented (27 counts its TRIPLETS; its per-track grid is withdrawn). 19 have a recorded studio PASS: 6, 7, 16 + 50, 21, 23 + 49, 24, 25, 27, 28, 29, 32, 33, 34, 38,
41, 42, 45, 48, 57.

**Completion:** of the 173 entries still wanted (178 less 2 withdrawn, less 2 later, less PF-009, a project of its own), **171 are implemented (99 %)**; 74 (43 %) are formally accepted.

## The way to a release candidate (PW.16, 31 Dec 2026)

**[RELEASE_CANDIDATE_CHECKLIST.md](RELEASE_CANDIDATE_CHECKLIST.md)** has the readiness, the blockers, the steps and Jamie's decisions. The feedback register has 185 entries.

**Reconciled again on 31 Dec 2026, with PW.15's 23 PASS, Jamie's four PW.8 approvals and every earlier studio result.** 185 entries: 2 withdrawn (PF-075, PG-007), 4 replaced by a later decision of his (PF-018, PG-025, PG-026, PG-027), 2 kept for later
(PF-053, PB-009), 1 a project of its own (PF-009). That leaves:

| State | Count | |
|---|---|---|
| Wanted | 176 | |
| Implemented | 174 (99 %) | All but PB-008 (the fade's length and default, under study) and PF-023 (OctaMED, waits for DSP-Lab) |
| Accepted by the owner | 102 | 74 before; 18 today by name or test number; 10 already covered by a recorded PASS or decision of his, each named in its entry |
| Engineering checks only | 4 | PB-001, PB-043, PB-044, PB-045: a full disk, wording, a layout, a start-up time. Not counted as accepted |
| Waiting for his word | 68, in 34 lines | [ACCEPTANCE_REGISTER.md](ACCEPTANCE_REGISTER.md). Five lines are worth listening to on purpose; the rest are ticked as he uses the app |
| Outstanding defects he reported | 1 | PB-008, "still some clicking on some samples" |

**Proof is kept apart from acceptance:** all 174 pass on Linux; a whole Mac test has covered everything up to PW.9, PW.10 to PW.15 only their own sections, PW.16 and later nothing yet. The numbered lists behind the PW.4 and PW.5 results (36 and 30 PASS) aren't in the
repository, so nothing more was credited to them than PW.13 already had. Of the 52 Production Workflow requirements, 23 now have a recorded result (1, 17, 53 and 55 are new).

| Work left before 1.0 | Whose | Effort |
|---|---|---|
| PW.15's studio results | - | **In: 23 PASS, 0 FAIL.** What they left: the click study (PB-008) |
| ChatGPT's review of PW.15 and PW.16 | ChatGPT | 1-2 h of answers |
| Freeze, version, last pictures and manual, Linux checks | Claude | 2-3 h, mostly the machine's |
| The release-route Mac run | Jamie's authorisation | 1.5-2 h, plus what it finds (2-4 h allowed) |
| His largest project on his Mac | Jamie | 1 h |

| Not blockers | |
|---|---|
| Retired skins' code | **Removed**, 31 Dec 2026 ([RETIRED_SKIN_REMOVAL_PLAN.md](RETIRED_SKIN_REMOVAL_PLAN.md)): 850 pictures compared, nothing looks different. Not yet run on a Mac |
| NEW-014, song files frozen from older versions | **Complete, PW.16**: every format from 1 to 49 |
| MP3 on Windows; Windows itself | With a Windows release |
| Exact modulation timing, OctaMED playback, shared MUTATOR core | Research, after 1.0 unless Jamie says otherwise (PW14_REPORT.md s7) |

## Beta 4 — functional development

- Approved anti-click protection (PB-008)
- Creative fade commands (PF-007) - **implemented on Linux, PW.9 (28 Dec 2026)**; review and owner pending
- OctaMED playback models (PF-023)
- Creative delay and reverb throws (PF-013) - **REVERB THROW `%xy` implemented on Linux, PW.9**; review and owner pending
- Colour schemes for POLAR (PF-073, TG CHROMA) - **implemented on Linux, PW.9**
- Audio Unit presets slow in Paula (PB-034, Serum) - **accepted by the owner with Serum, PW.11 studio test, 29 Dec 2026**
- Copied, duplicated and saved instruments keep their own modulation (NEW-101) - **corrected on Linux, PW.10**
- A late note followed by an early one (NEW-102), a delayed note's volume (NEW-103) - **accepted by the owner, PW.11 studio test**
- Modulation timing that doesn't depend on the block size: by destination, built and measured on a study branch, PW.10 (PW10_REPORT.md s4); the rest of the destinations and review next, not in the app
- Animated logo (item 25) - failed the PW.11 studio test (PB-041); **corrected on Linux, PW.12**, his eyes decide
- **PW.12 (PW12_REPORT.md): list keys, tooltips, rings while stopped, FILE LOCATIONS, named favourites, Drum Lab 1 bar / long rolls / KICK + SNARE export / double-click loading / long lists / lengths that repeat the pattern / COPY, PASTE, CLEAR BAR; preset copies never over another file - implemented**; in the PW.12 studio build (29 Dec 2026)
- **Twisted Drum Lab: accepted by the owner in the PW.11 studio test (29 Dec 2026)**; its additions above are PW.12
- **Twisted Drum Lab (item 34) - design, live instrument on one tracker channel, tracker exports, bounce and stems approved by the owner (28 Dec 2026)**; works in the app on Linux on `pw/drum-lab`; modulation and automation of every lane knob, and plug-ins on a lane with five movable dials, added 29 Dec 2026; in `pw/pw11`. Reviewed; in the PW.11 studio build (29 Dec 2026). Left: the owner's studio test
- MP3 export (PF-020) and the Drum Lab's FOLLOW SONG GROOVE (PF-085) - **approved 30 Dec 2026, implemented in PW.13**; owner pending
- Outstanding approved functionality
- POLAR-only interface development
- Incremental feature documentation
- PW: sequencer editing tools (items 20, 21, 23 / 49, 24, 27, 48); instrument workflows (28, 41, 57 - **CP21: implemented, Linux-tested**); EQ and FX extensions (14, 15, 40); modulation (32 - **CP21: implemented, Linux-tested**, 33); bounce modes A / B / C (8); arrangement operations (9, 16 / 50, 42); playback clock (56); instrument OUT after EQ / FX (29, from Beta 6 - **CP21: implemented, Linux-tested**); the Modulation V4 overhaul (proposed, below)

**Withdrawn by the owner (28 Dec 2026; docs/tasks/PW10_FINAL_DECISIONS_2026-12-28.md s1), permanently:** independent per-track grids (item 27's D7 part, PF-075). Not implemented and not counted as such; not to be taken up again
without a new request of his. Selected-note TRIPLETS, micro-timing (Mxx, EDx) and GROOVE stay as they are.

## Beta 5 — POLAR interface completion

- Complete POLAR layouts (including the pages still in the UI-2 style: SKIN_PROGRAMME_CP8.md §1.1)
- Improve workflow consistency; consolidate navigation
- Resolve outstanding POLAR interface issues
- Capture substantially finalised screenshots
- Record outstanding POLAR interface alignment requirements for the deferred appearance programme (documentation only)
- PW: adaptive FX interfaces (item 1, D1); mixer interface; instrument activity (22 / 54); reused-block indicators (43); navigation consistency (HOME, FOLLOW, NOTES); Twisted Drum Lab interface once its POC is approved (34)

## Beta 6 — architecture and documentation

- Approved audio reliability architecture migration (PR-AUD-001)
- Shared DSP integration (PF-009, TG-Development shared architecture)
- Performance optimisation
- Extended compatibility testing
- Complete the illustrated manual; integrated searchable HELP; PDF manual (PF-024) - **implemented on Linux, PW.13 (29 Dec 2026)**; the pictures are taken again at the release candidate
- PW: reviewed subgroup routing architecture (items 10-13, 39); complete PDC / VDC and the STUDIO / PERFORMANCE / DIAGNOSTIC modes (55, D16); instrument output gain stage (29 - implemented early, at CP21: a separate OUT; native / owner validation here); reviewed project storage architecture (6, 7, 46, 47); expanded compatibility and performance testing. Cloud notes, illustrated feedback (45 - **implemented, Linux-tested, 24 Dec, `7976d8c`, PW_ITEM45_PACKAGE_REPORT.md; annotation staged separately**) and Drum Lab prototyping may start earlier in parallel

## Appearance

**Owner, 27 Dec 2026: POLAR only.** The deferred appearance programme of 20 Dec 2026 (DARK III SILVER and GRAPHITE, six combinations, the colour editor, aligning the other skins) is **superseded**;
its text is in this file's history and in docs/design/deferred-appearance/.

- **Done in PW.8:** no other skin can be chosen; saved ones open in POLAR; the original instrument panels archived ([legacy-instruments](../design/legacy-instruments/README.md)).
- **Done, 31 Dec 2026** (accepted by Jamie, authorised in the 11:56 brief): the retired skins' code removed. No instrument, effect, DSP or format went with it; the archive of the original panels stays.
- **Possible later, not authorised:** POLAR / HERITAGE inside a built-in instrument's page. The app around it stays POLAR.
- The interface alignment register keeps its entries; targets for retired skins are superseded, never marked Done.

## Release candidate

- Feature freeze; full automated regression validation; installation testing; project compatibility
- Final interface acceptance; final documentation verification; final screenshot refresh
- Publish the illustrated manual
- Final owner approval; release packaging

## Independent work packages kept on the roadmap (review §22; not deferred or closed silently)

| Item | What | Stage it serves |
|---|---|---|
| PF-009 | MUTATOR shared DSP architecture (TG-Development) | Beta 6 (preparation now) |
| PF-013 | Creative delay and reverb throws | Beta 4 (design now) |
| PF-020 | MP3 export specification, subject to licensing | Beta 4 |
| NEW-024 | Exact-end loop behaviour (heritage: owner's decision) | Investigation now |
| NEW-027 | CLEAN reverse interpolation measurement | Investigation now |
| PB-009 | Amiga playback investigation (with DSP-Lab) | Investigation now |
| — | Plug-in hosting validation | Beta 4 / release candidate |
| — | Instrument workflow validation | Beta 4 / release candidate |
| — | **PW.5 correction package** - the PW.4 owner feedback C01-C11 (docs/tasks/PW4_OWNER_FEEDBACK_C01_C11_2026-12-23.md; PW.4 36 / 38): C02-C11 implemented on Linux and C01's diagnostic added (PW5_CORRECTION_PACKAGE_REPORT.md, 23 Dec; ui2_test 1951 / 1951) - C01 dropouts / double hits not reproduced (owner's project / DIAGNOSTIC page asked); native NOT RUN; a consolidated Mac-only PW.5 build (~55 min) waits on the owner's authorisation; owner confirmation of every item mandatory | Beta 4 |
| — | Modulation V4 overhaul (owner-approved direction and specification, 23 Dec 2026): four packages - **MOD-V4 A** engine and persistence (~8 h), **B** POLAR interface (~12 h), **C** hosted plug-ins, floating editors only (~4 h), **D** consolidated validation and one Mac candidate (~3 h + ~3 h tests + ~1 h build) - plan `MODULATION_V4_PLAN.md` rev 2; **all four authorised by the owner 23 Dec 2026** (docs/tasks/PW4_AUTH_MOD_V4_CONTINUATION_2026-12-23.md), no intermediate modulation build; development on `pw/mod-v4` after PW.4's submission; **A complete on Linux (23 Dec, `306684f`, MOD_V4_A_PACKAGE_REPORT.md)**, **B complete on Linux (`a880bce`, MOD_V4_B_PACKAGE_REPORT.md)**, **C complete on Linux (`3973bca`, MOD_V4_C_PACKAGE_REPORT.md)**, **D complete on Linux (`30ebd67`, MOD_V4_D_PACKAGE_REPORT.md: ctest 43 / 43, ui2_test 1968 / 1968)**; **M-5 done (owner 24 Dec 2026: the V4 interface POLAR's default; the TB6 section reached through SONG MODULATORS' ALL SETTINGS - its code kept until the owner retires it); NEW-067 / NEW-068 found by the new native floating check and corrected; the consolidated Mac candidate `1.01.0-beta.3.1-pw.5` authorised and built - PW5_MODV4_BUILD_REPORT.md**; **PW.6 (24 Dec 2026): the unified modulation interface, navigation bar, a bank per mixer channel and the owner's studio corrections complete on Linux and provisionally accepted; the final corrections R01-R05 (25 Dec 2026: an instrument's filter and envelopes modulated, LEARN, PR-AUD-009, the studio workload) complete on Linux, accepted for native validation; the authorised Mac run 51788505661 failed on the disk image and on GUI checks larger than the runner's display - no DMG; the second, 51800112596, made the DMG with one GUI check failed (a race in the test, NEW-075; native confirmation outstanding) - accepted for owner studio testing by the independent review (25 Dec 2026), a testing candidate and not a validated release; the owner's results awaited, no further build authorised - PW6_REPORT.md s7-s10**; **withdrawn by the owner (25 Dec 2026): full older-modulation rings, right-click and automatic conversion - the matrix lists and removes older routes**; outstanding: partition-independent modulation timing (follow-up), owner testing | Beta 4 |
| — | Remaining Production Workflow items as functional packages (owner policy, 23 Dec 2026), in priority order: **PW-WP1 editing and keyboard** (package report PW_WP1_PACKAGE_REPORT.md, 23 Dec: 38, 23 + 49, 42, 48 implemented on Linux - native in PW.4, owner pending; approved 23 Dec: 21 keys K1-K10 (**implemented, Linux-tested, 24 Dec, `34402eb`**), 24 note mute (option A: the note and its effect commands suppressed - **implemented, Linux-tested, `74e7e54`**), 27 selected-note triplets (**implemented, Linux-tested, `34402eb`**) - the D7 independent per-track grid stays an outstanding requirement (not started); 48's random values and preview for owner direction); **PW-WP2** 16 + 50 section jump (implemented on Linux, PW_WP2_PACKAGE_REPORT.md, 23 Dec - native / owner pending); **PW-WP3 project storage** 6, 7, 47 (Beta 6; **architecture, plan and POLAR prototype done 25 Dec 2026, awaiting the consolidated review and owner approval - nothing implemented**: PW_WP3_ARCHITECTURE.md, PW_WP3_IMPLEMENTATION_PLAN.md); **PW-WP4** 45 BUGS & REQUESTS, 25 logo; 34 Drum Lab research | Beta 4 - 6 · **PW-WP3 (6, 7, 47; 21 F1; 48 random) implemented on Linux, 25 Dec** (PW_WP3_PACKAGE_REPORT.md), waiting for the independent review; then one consolidated PW.7 Mac candidate with the PW.6 studio corrections and NEW-075's native confirmation, on the owner's authorisation |
| — | **PW.7 - the approved POLAR interface (V2 / V3), the WP3 review corrections and the PW.6 studio faults** (owner, 26 Dec 2026; docs/tasks/PW7_IMPLEMENTATION_AUTHORISATION_2026-12-26.md): implemented on Linux, `pw/pw7-polar`, PW7_REPORT.md; provisionally accepted by ChatGPT (26 Dec 2026), one consolidated Mac build next, with the owner's approval. Future consideration, not scheduled: an optional four-track tracker view. The deferred appearance programme (DARK III SILVER / GRAPHITE, Heritage panels, colours) stays after the main stages and starts from this POLAR | Beta 4 |
| — | **PW.7 studio correction — aligned mixer strips** (owner approved 26 Dec 2026 after trying the interactive proof of concept): retain POLAR; COMPACT fixed three insert slots + fixed overflow (slots 4–8), FULL fixed eight slots, FADERS maximum travel; shared fader and meter geometry across tracks, groups, returns and master, unaffected by insert loading/removal. Owner addition 26 Dec: neutral, noninteractive grey area below PAN on SEND A/B (two missing send rows); retain return group routing and align its G1–G8 rows and fader/meter extents with tracks/subgroups; neutral reserved master section. Revised full-mixer POC approved by owner 26 Dec 2026 (implementation/native acceptance pending). Supersedes IA-094's variable strip-height rule; preserve CP17 alignment intent, routing and all audio behavior. Binding [approved prototype and acceptance brief](../design/approved-polar-mixer-alignment-2026-12-26/README.md). **Open, not implemented**; next consolidated studio correction package, not a separate paid build. **PW.8: implemented on Linux (26 Dec 2026, `pw/pw8-polar`, PW8_REPORT.md); native NOT RUN; owner confirmation pending.** | Beta 4 |
| — | **PW.7 studio enhancement — DRAW LFO grid, snap and independent slope curvature** (owner approved 26 Dec 2026 after trying interactive proof of concept): cycle grid 8 / 16 / 32 (16 default); optional time snap and independent level snap; POINTS and FREE DRAW, per-segment draggable diamond and signed curvature / LINEAR, undo/redo and real graph/preview. Same four DRAW sources and reusable editor across instrument and independent mixer banks; preserve old project sound and existing modulation/automation. Binding [approved prototype and acceptance brief](../design/approved-polar-draw-lfo-2026-12-26/README.md). **Open, not implemented**; combine with aligned mixer and remaining PW.7 studio corrections, no separate paid build. **PW.8: implemented on Linux (26 Dec 2026, `pw/pw8-polar`, PW8_REPORT.md); native NOT RUN; owner confirmation pending.** | Beta 4 |
| — | **PW.7 studio enhancement — keyboard shortcuts reference popup** (owner request, 26 Dec 2026): add **Keyboard Shortcuts…** directly below **All Commands…** in the existing Help menu. Open a dismissible, searchable POLAR reference with grouped actions, actual platform-specific key combinations and context (transport, tracker editing, sequence/blocks, instruments, mixer, modulation/automation, navigation, projects/files and other supported actions). Show assigned shortcuts only by default; search by action or keys; clearly distinguish context-dependent bindings. Reuse the existing command-palette/shortcut inventory (PW-WP1 item 21, PW-WP3 F1, `CommandPalette`, existing KEYS reference); reconcile direct key handlers so no real shortcut is omitted or invented and future changes remain in sync. Reference only: opening, filtering and selecting text must not execute commands, edit notes, interrupt playback or affect audio; Esc/Close restores prior keyboard focus. Keep All Commands and F1 Help unchanged; no new global binding or shortcut remapping required. Verify complete coverage against actual handlers, platform formatting, search (including Space and Shift+Space), modal focus/close and compact/wide POLAR layouts. **Open, not implemented**; include in the next consolidated PW.7 studio correction package alongside mixer alignment and DRAW LFO refinements, not a separate paid build. **PW.8: implemented on Linux (26 Dec 2026, `pw/pw8-polar`, PW8_REPORT.md); native NOT RUN; owner confirmation pending.** | Beta 4 |
| — | **PW.7 studio correction — direct FX slot loading** (owner approved 26 Dec 2026 after trying the interactive proof of concept): remove redundant EFFECT and PLUG-IN loader buttons; single-click selects populated slot, double-click empty slot opens existing unified built-in/AU/VST loader, Enter accessible alternative; right-click occupied slot for existing replace/manage actions. Retain presets, bypass, defaults, floating native editor, established mixer click/shift-click workflow, parameter mapping and all effects. Apply to instrument, track, group, return and master FX pages. Binding [approved prototype and acceptance brief](../design/approved-polar-direct-insert-loading-2026-12-26/README.md). **Open, not implemented**; consolidate with other PW.7 studio corrections, no separate paid build. **PW.8: implemented on Linux (26 Dec 2026, `pw/pw8-polar`, PW8_REPORT.md); native NOT RUN; owner confirmation pending.** | Beta 4 |
| — | **Build reliability** (owner, 26 Dec 2026; not a feature stage): the Mac preflight, the section runner, the native GUI gate before packaging, the compiler cache, crash evidence - implemented, first native run waiting on the owner's approval. Then the PW.7 preflight, ChatGPT's readiness review and one delivery build. PW.7's interface is frozen; NEW-079 and NEW-087 stay deferred (PW7_REPORT.md s11) |
| PW01-PW12 | Production Workflow Programme (owner PDF items 1-57): every item in PRODUCTION_WORKFLOW_REGISTER.md | Beta 3.1 to Beta 6, as above |

## After RC1 (Jamie, 1 January 2027; docs/tasks/RC1_BUILD_AUTHORISATION_2027-01-01.md)
Not before RC1 has been delivered.
- **Anti-click for one instrument:** SONG / OFF / 1 MS / 2 MS. Done on `pw/pw19` (Linux), 1 Jan 2027; waits for his ears (PF-087).
- **Synthesiser envelope retrigger modes**; **synthesiser oscillator phase**, reset or continuity: PW.21, below.
- Waiting until RC1 is accepted: speed (`pw/perf-1`), JUCE, Windows, OctaMED, further roadmap work.
- **BREAK LAB, VIEW's list and pages, the FX columns** (docs/tasks/PW19_BREAK_LAB_AND_TRACKER_2027-01-01.md): built on `pw/pw19` (Linux), PF-088, PG-049, PG-050; PW19_REPORT.md. Waits for ChatGPT's review, then his word for a Mac build.
- **Jamie's new suggestions** (he said on 1 Jan 2027 that he has some): not received yet; they come onto this list without stopping the work.
- **PW.20, live drum layers in BREAK LAB** (KICK 1, KICK 2, SNARE 1, SNARE 2; DRY and MIX preview): approved by Jamie, 1 Jan 2027. PW20_REPORT.md. In the studio build of 2 Jan 2027 (run 53233163186); waits for Jamie's checks.
- **PW.21, `pw/pw21`:** ENV START and OSC PHASE in nine synths, PW.20's three findings. Authorised 2 Jan 2027; PW21_REPORT.md. Reviewed; the review's corrections, and saving songs with stretched samples (NEW-128), in the studio build of 2 Jan 2027 (run 53290368034). Waits for Jamie's checks.

### The way to 1.01.0 Stable (ChatGPT, 2 January 2027; docs/tasks/PW21_DEVELOPMENT_AUTHORISATION_2027-01-02.md s8 to s10)
1. RC1 stays the fallback: accepted for private use. Not a public release.
2. Jamie's checks of PW.19 and PW.20.
3. PW.21 beside them.
4. What his checks find is corrected.
5. What he accepts is brought together.
6. One properly verified stable release, with his word. No build that only changes RC1's label.
7. Afterwards, each by itself: `pw/perf-1`, JUCE 8.0.18. The audio device changes are watched in ordinary use; no more hour-long tests.
