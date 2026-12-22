# Production Workflow Programme - Checkpoint 16 (22 Dec 2026): CP15 review and continuation

Branch `pw/programme`. Instruction: **CHECKPOINT 15 REVIEW AND CONTINUATION** (docs/tasks/PW_CP15_REVIEW_2026-12-22.md, word for word).
Claude implements; ChatGPT reviews; Jamie accepts. Nothing here is accepted by its author or called resolved for the owner. Everything below
ran on Linux (x86-64, GCC); **native NOT RUN** - no GitHub build was started (s13: none without the owner's explicit authorisation).

## 1. Summary

| Review section | State at CP16 |
|---|---|
| s2 subgroup keys; insert visibility | keys as approved (+ the returns'); **all 8 inserts on every strip at all four sizes**, +n only for less room - implemented |
| s3 subgroup mixer | every group strip: name, **EQ**, 8 inserts, sends A / B pre / post, balance, G keys, fader, meter, mute, solo, PDC; SEND A, SEND B, master in the view - implemented. Automation / modulation of a group's controls: no target exists in this version (see s8 of this report) |
| s4 group EQ (proposal A) | implemented: the shared ChannelEq before the group's inserts, EQ-only page, spectrum, undo, GREQ (switched-off points kept), in bounces / stems; legacy bit-identical; malformed and older-reader tests |
| s5 FX return routing (proposal B) | implemented: G1-G8 on each return, one destination, master default, one topological graph of 8 groups + 2 returns, longest-path PDC, send edges (> 0, or moved), circles refused everywhere, held sends and postponed handovers so no transition feeds back, RDST |
| s6 subgroup ducking | **measured; proposal C revised for review** (PW_DUCK_PROPOSAL_C_REVISED.md) - not implemented, as instructed |
| s7 EQ-only pages | track, group, return and master EQ pages (any skin for the buses) - implemented |
| s8 shared EQ (item 40) | one ChannelEq everywhere; BYPASS, A / B, COPY A TO B / B TO A, RESET, named PRESETS, undo, EQAB - implemented |
| s9 contextual modulation (item 33) | the approved overflow: **MORE n** tab in the effect's section; the 32-modulator page kept - implemented |
| s10 metering (item 39) | **METER: POST / PRE / INPUT** on the mixer's strips, lined up with what is heard (STUDIO, PERFORMANCE) - implemented |
| s11 regression | ctest **41 / 41**, ui2_test **1831 / 1831** (productionWorkflow 140 / 140), heritage **152 / 152, 0 changed** - s5 |
| s12 roadmap / registers | status by category, progress 31 of 52 implemented - s9 |

## 2. Commits

092f45a (inserts visible), 8456fbf (group / return / master EQ, the one graph, RDST, engine and file tests), ba748ea (returns bounced and
stemmed through their group), 7b5ac5d (EQ keys on every strip, returns' G keys, looping sends refused, item 40 UI and EQAB), da798c4
(MORE tab), 27ee1d3 (METER point), e874b2a (ducking measurements), 9880389 (meter scan reach, tooltips); docs after.

## 3. Original PDF requirements addressed

| Item | What CP16 did |
|---|---|
| 10 | eight inserts per channel visible whenever space permits (CP15 had folded them to 3) |
| 12 | EQ-only page for every mixer EQ (track, group, return, master) |
| 13 | group EQ; FX returns routed into groups; group strips complete - **ducking to groups still to do** (partial) |
| 14 | the Hz / note / cents / gain readout on the new EQ pages (the same graph) |
| 33 | overflow tab for modulators beyond the tabs |
| 39 | selectable diagnostic metering points |
| 40 | shared EQ with bypass, A / B, presets, reset, undo, persistence, for every EQ owner |

## 4. Before / after (POLAR, application-generated)

| Folder (docs/design/production-workflow/) | Shows |
|---|---|
| PW05_mixer_subgroups/poc/cp16_insert_visibility/ | `cp15_*` vs `cp16_*` - the mixer in 1-8, 9-16, ALL 16 and the GROUPS view at **1280 x 800, 1440 x 940, 2056 x 1224, 2560 x 1440** |
| PW05_mixer_subgroups/poc/cp16_subgroup_completion/ | a group's EQ page; SEND A's G keys (into group 2, a looping group greyed, the refusal); METER: PRE |
| PW04_fx_eq_workflow/poc/item40_eq_ab_presets/ | the master's EQ page with BYPASS / A / B / A-B / PRESETS after a preset load; a track's EQ page at four sizes |
| PW09_modulation_automation/poc/item33_contextual/ | the whole contextual workflow, 5 steps (open, assign on its tab, depth and range, MORE with a RANDOM in the section, the overview) |

At 1440 x 940 the strips now show 8 inserts (rows 28 px, shortest fader 139 px); 1280 x 800: rows 24 px, fader 119 px; 2056 x 1224: rows 36 px,
fader 182 px; 2560 x 1440: rows 44 px, fader 209 px. The key text keeps its size where the row holds it (smaller rows: as large as fits,
never below 14).

## 5. Regression evidence (Linux; native NOT RUN)

| Check | Result | Evidence |
|---|---|---|
| ctest, 41 suites (idle, in parts) | 41 / 41 (heritage.baseline 152 / 152 0 changed; engine.all incl. the new graph, meter-point and duck-timing tests; lab.smoke / calibrate / gate) | - |
| prv_file_test | ALL PASSED - COMPAT-021 (GREQ / RMEQ / RDST: 18 / 18 damaged refused, older reader refuses 3 / 3, a circle in a file refused), COMPAT-022 (EQAB: 9 / 9, older reader refuses) | - |
| ui2_test full | 1831 / 1831 | evidence/pw_2026-12-22/cp16/ui2_test_linux_full.txt |
| routing graph (PRV_ONLY=graph) | circles refused 6 / 6 (direct, nested, via A, via B, both returns, a raised send, a moved group; a moved zero send is an edge); return in a group at unity = master path (0.0); one impulse through 4 latencies and 4 paths in one sample; return moved master > group > master under tones: no step beyond the fades' bound, 0 allocations; a send raised during a handover held (planted: feeds back - caught); group EQ before its inserts = the track's (planted after - caught); return / master EQ +12.0 dB; BYPASS / A / B exact | cp16/graph_group_eq_bus_eq_linux.txt |
| bounce against live (PRV_ONLY=bouncelive) | 3 / 3 cases bit-exact incl. a return into a group with group and return EQ; planted controls 6 / 6 | cp16/bounce_live_linux.txt |
| meter points (PRV_ONLY=meterpoints) | every point first lit with the output it feeds, STUDIO and PERFORMANCE; pre / post = 6 dB; planted (as measured) caught; not chosen: nothing measured | cp16/meter_points_linux.txt |
| legacy routing hash (routinglegacy) | bit-identical to the mixer before the routing work (judged here: Linux x86-64 GCC) | ctest |
| clang `-Werror=c++11-narrowing` | clean on every changed file | - |

GUI layout at all supported resolutions: ui2 checks at 1280 x 800, 1440 x 940, 2056 x 1224 and 2560 x 1440 (inserts, G keys, EQ pages).
Real-time allocation: 0 in the graph's transitions; CPU: the graph runs only for songs that route a return (the meter points only while
chosen) - no native CPU figures yet.

## 6. DSP-Lab measurements

The repository's own DSP lab suites (lab.smoke, lab.calibrate, lab.gate) pass within ctest. The DSP-Lab application (TwistedGenetics/DSP-Lab,
read-only) was not run here - **NOT RUN**; its V1.0 submission of the CP16 audio paths (group EQ, return routing PDC, metering points) is
prepared by the tests above and waits for the reviewer's call. Measured in the engine (deterministic): the ducking timing table
(PW_DUCK_PROPOSAL_C_REVISED.md s1; evidence cp16/duck_timing_linux.txt).

## 7. Audio compatibility

* Songs without the new data play exactly as before: the routing hash (written before the routing work) unchanged; the graph never runs
  without a return in a group; a flat group / return / master EQ is never processed; BYPASS and A / B change nothing until used.
* New data is gated (v43 REQUIRED chunks, written only when used): **GREQ** (groups' EQ), **RMEQ** (returns' and master's EQ), **RDST**
  (returns' destinations), **EQAB** (BYPASS / A / B of any EQ). An older build refuses such a song ("saved by a newer version") rather than
  playing it wrong; damaged data is refused, never changed silently (circles included).
* Ducking timing unchanged (the measured early dip with latent track inserts stays as it was; its correction is proposed with a per-song
  opt-in for legacy songs).

## 8. Remaining limitations

* Subgroup ducking not implemented (proposal C revised, for review).
* A group's controls (fader, sends, balance) can't be automated or modulated in this version - no such target exists; the routing rule
  already treats a send that could be moved as an edge (the `moved` input), so adding such targets later needs no new loop logic.
* A return routed into a group: its meter and stem are measured before its line (as a group's); solo keeps the existing rule (a group's
  solo hears the tracks reaching it; a return into that group carries what is sent to it).
* The METER point applies to the mixer's strips; the pattern's track meters stay POST (the production view).
* Linux only: native macOS validation and owner acceptance outstanding for everything above.

## 9. Roadmap progress

PRODUCTION_WORKFLOW_REGISTER.md "Status by category (Checkpoint 16)": not started 13, audit / concept 5, partially implemented 3 (8, 13,
38), implemented 31 - all with automated tests passed (Linux), 25 of them also natively validated by the CP13 Mac build (automated), 0 owner
accepted. 31 of 52 = 60 %. Owner testing: PW_NATIVE_VALIDATION_CHECKLIST.md tests 24-36 (new / changed only, each with its expected result).

## 10. Decisions needed

1. **Independent review** of proposal C revised (the timing rule, the once-per-path rule) before it is implemented.
2. **Owner**: legacy songs' ducking timing - keep as before with a per-song LINE UP (proposed), or correct all songs.
3. **Owner / review**: the adaptive strip rows (all 8 inserts, faders 119-209 px) and the new EQ page keys - layout acceptance.
4. **Owner**: authorise a GitHub macOS build of this candidate (s11 below).

## 11. Mac build readiness

Ready to be built for owner testing once authorised: local regression complete (above), code commits pushed (pushes to `pw/**` start no
build). Proposed: one consolidated Mac-only validation build from an `integration/pw-cp16-mac` branch (the CP13 pattern), Windows not
distributed. Its checklist: PW_NATIVE_VALIDATION_CHECKLIST.md tests 24-36. Fallback: the Mac R3 build (and the CP13 validation DMG) stay
available. Engineering review gates: proposals A and B approved by the CP15 review and implemented as conditioned; the CP16 review itself
is pending - a build before it would be recorded as owner-authorised, not reviewed.
