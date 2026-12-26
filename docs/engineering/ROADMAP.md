# Paula's Revenge — development roadmap

App branding: Twisted Tracker. From ChatGPT's Checkpoint 8 review §26 (10 Dec 2026). The stages are provisional and
flexible: independent approved work is not delayed merely because it belongs to a later stage. Nothing here is approval to
integrate: production DSP, architecture migration, format changes and merges to `main` each need review and owner approval
(GOVERNANCE.md).

**Interface policy: POLAR-first** (owner decision, 10 Dec 2026). New GUI features, layouts and corrections go into POLAR
only through Beta 6 and until the deferred appearance programme is explicitly started; every POLAR-only change is logged in
[INTERFACE_ALIGNMENT_REGISTER.md](INTERFACE_ALIGNMENT_REGISTER.md). Shared functionality, DSP, security, reliability and
compatibility stay reusable across skins.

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

## Beta 4 — functional development

- Approved anti-click protection (PB-008)
- Creative fade commands (PF-007)
- OctaMED playback models (PF-023)
- Creative delay and reverb throws (PF-013)
- MP3 export, subject to licensing (PF-020)
- Outstanding approved functionality
- POLAR-only interface development
- Incremental feature documentation
- PW: sequencer editing tools (items 20, 21, 23 / 49, 24, 27, 48); instrument workflows (28, 41, 57 - **CP21: implemented, Linux-tested**); EQ and FX extensions (14, 15, 40); modulation (32 - **CP21: implemented, Linux-tested**, 33); bounce modes A / B / C (8); arrangement operations (9, 16 / 50, 42); playback clock (56); instrument OUT after EQ / FX (29, from Beta 6 - **CP21: implemented, Linux-tested**); the Modulation V4 overhaul (proposed, below)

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
- Complete the illustrated manual; integrated searchable HELP; PDF manual (PF-024)
- PW: reviewed subgroup routing architecture (items 10-13, 39); complete PDC / VDC and the STUDIO / PERFORMANCE / DIAGNOSTIC modes (55, D16); instrument output gain stage (29 - implemented early, at CP21: a separate OUT; native / owner validation here); reviewed project storage architecture (6, 7, 46, 47); expanded compatibility and performance testing. Cloud notes, illustrated feedback (45 - **implemented, Linux-tested, 24 Dec, `7976d8c`, PW_ITEM45_PACKAGE_REPORT.md; annotation staged separately**) and Drum Lab prototyping may start earlier in parallel

## Deferred appearance programme — after Beta 3.1, 4, 5 and 6; before release candidate

**Owner direction, 20 Dec 2026: DEFERRED.** Finish the main stages first. POLAR alone is the active GUI target.
Do not implement new themes, the colour editor, skin conversion or retirement during the current programme.
The appearance programme supersedes the earlier plan to modernise all existing skins.

- Retain three app themes: **POLAR (current appearance), DARK III SILVER, DARK III GRAPHITE**. Each supports
  independently selectable **Modern** and **Heritage** built-in instrument/plugin presentation (six combinations).
- Bring both DARK III variants to the completed POLAR standard for navigation, layout, responsiveness, accessibility,
  functionality and all applicable interface alignment requirements. Keep their distinctive Silver/Graphite styling.
- Settings: customise all app colour roles (including modern built-in plugin controls); named palettes, live preview,
  defaults/reset, save/load, validated import/export and persistent preferences. Heritage plugin-panel colours remain fixed;
  hosted third-party plugin editors are never recoloured or scaled. Appearance is independent of audio model, DSP and song data.
- Reconcile every historical [interface alignment entry](INTERFACE_ALIGNMENT_REGISTER.md) against the retained themes;
  preserve the records, including MUTATOR M1–M7 and retro PAN decisions. Record applicable work or superseded
  appearance-only targets with reasons; never falsely mark an unimplemented item Done.
- Keep all current skins usable throughout the main stages; in the deferred phase, retire the other app skins only
  after equivalent functionality, deterministic migration/fallback of old preferences and six-combination validation.
  No removal of instruments, plugins or the shared MUTATOR DSP work (PF-009); CHOPPAGE stays unchanged unless authorised.
- Native Mac and Windows acceptance, minimum/maximum/resized-window checks, colour contrast/readability, stable focus,
  no audio/heritage-render regression, persistence, project compatibility, before/after screenshots and final documentation.
  Follow the existing review and owner approval gates before implementation, retirement and consolidated packaging.
- Visual reference: [interactive approved concepts](../design/deferred-appearance/Paula_Approved_Appearance_Concepts.html)
  and [appearance specification](../design/deferred-appearance/README.md). Visual study only; POLAR remains as implemented.
  [Claude continuation and deferred appearance handover](../tasks/PW_CONTINUATION_AND_DEFERRED_APPEARANCE_2026-12-20.md).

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
| — | **Build reliability** (owner, 26 Dec 2026; not a feature stage): the Mac preflight, the section runner, the native GUI gate before packaging, the compiler cache, crash evidence - implemented, first native run waiting on the owner's approval. Then the PW.7 preflight, ChatGPT's readiness review and one delivery build. PW.7's interface is frozen; NEW-079 and NEW-087 stay deferred (PW7_REPORT.md s11) |
| PW01-PW12 | Production Workflow Programme (owner PDF items 1-57): every item in PRODUCTION_WORKFLOW_REGISTER.md | Beta 3.1 to Beta 6, as above |
