# PW.17: completion report
31 December 2026 · `pw/pw17` from `pw/pw16` · Briefs: docs/tasks, 31 Dec, 11:46 (anti-click) and 11:56 (acceptance and continuation). Linux only. **No Mac build, none asked for.**

## 1. Acceptance
PW.15: **23 PASS, 0 FAIL** recorded. PG-044, PF-069, PF-070 and PG-045 accepted. Nothing accepted is asked for again. Register: ACCEPTANCE_REGISTER.md, and by number in PAULA_BETA_FEEDBACK_REGISTER.md.

## 2. The roadmap, counted again
| | |
|---|---|
| Entries | 185, of which 176 are wanted (2 withdrawn, 4 replaced by later decisions, 2 later, 1 a project of its own) |
| Implemented | 174 of 176. Not: PB-008's default, PF-023 (OctaMED, with DSP-Lab) |
| Accepted by Jamie | 102: 74 before, 18 today, 10 that results he had already given cover |
| Checked by engineering only | 4: nothing in them for a musician to judge |
| Waiting for his word | **68, in 34 lines** (it was 104). None is work left to do. Five lines are worth listening to on purpose; the rest is noticed in normal use |
| Faults he reported that are still open | 1: PB-008 |

## 3. Skin clean-up
Done: RETIRED_SKIN_REMOVAL_PLAN.md. POLAR is the only look in the code, with its colour schemes and TG CHROMA. Gone: every other skin, the synths' original panels as code, the layouts only they used, five typefaces. About 9,600 lines fewer, 81 files.
Kept: the design pictures of the original synths, every instrument, preset, effect and format. **No engine file is touched.** An old saved skin number opens in POLAR (27 cases tested).
**Proof:** 850 pictures before and after. 838 the same but for meters, clock and CPU figure; the other 12 (5 pages that play, record or load) change from run to run in the old app too; taken again three times at two sizes, each of those pages had an identical twin in the old app.

## 4. Anti-click
PB_008_LENGTH_STUDY.md; listening files went to Jamie. Nothing changed in the app; the default stays NOT DECIDED.
- **Drums:** 1 ms, rounded shape, is the shortest that cleans them. 2 ms is his preference so far and measures a little cleaner on bass.
- **Soft, deep bass** keeps a small thump at any of these lengths. NOTE RELEASE is the tool for that.
- **New, NEW-117:** notes repeated by E9x or R get no fade at all, so ANTI-CLICK can't help there. The correction is a study switch, off.
- **No adaptive system needed.** The cost is under 1.5 % of one processor core.

## 5. Left of PW.16 and the parallel work
| | State |
|---|---|
| Speed (`pw/perf-1`) | Done, the same sound to the bit. For review; not in the release unless wanted |
| JUCE 8.0.18 (`pw/juce-8.0.18`) | Trial on its own branch, JUCE_8_0_18_TRIAL.md there: works, 110 of 110 interface sections. Advice: after 1.0 |
| Windows | WINDOWS_STATE.md: the engine compiles; a run waits |
| Native test plan | NATIVE_REGRESSION_TEST_PLAN.md: ready |
| Then | The label RC1, manual and pictures from the frozen source, readiness checklist: about 2 to 4 hours, after the answers in s6 |

## 6. Decisions
| Whose | What |
|---|---|
| Jamie, after listening | ANTI-CLICK for 1.0: off as now, or on in new songs, and 1 or 2 ms |
| ChatGPT | Review: PW.15, PW.16, the skin clean-up, PB-008's study with NEW-117; does `pw/perf-1` go in before or after 1.0? (Claude's advice: after) |
| Jamie, when that's settled | One release-route Mac run: about 1.5 to 2 hours of machine time |
| Jamie | An hour with his largest song and DIAGNOSTIC open (PR-AUD-001) |

## 7. Checklist for the next studio build: only what changed
| | Do | Expect |
|---|---|---|
| 1 | Install over PW.15; open a song made before | Colours, settings, recent songs still there; it sounds as it did |
| 2 | Walk through the pages and synths you use | **Everything looks exactly as before.** Anything that looks different is a fault |
| 3 | DISPLAY & APPEARANCE: choose another colour scheme, then POLAR's own | Both as before |
| 4 | Save a song, change it, save again over itself | As before. (New underneath: a file something else changes during a save is kept first) |
| 5 | LOW-END CHECK while a song plays | The peak falls at one steady speed |

If ANTI-CLICK gets a decision, its lines are added then.

## 8. Tests (Linux)
| | |
|---|---|
| Whole interface test | 1865 of 1865 in 110 sections. PW.16 had 2384: the difference is the same checks repeated in the removed looks, and tests of those looks themselves |
| Changed and window-size sections at heights 681 and 743 | 36 of 36 sections at each |
| Engine, format, hosting, project and export (GCC) | 53 of 53, the 152 heritage renders among them |
| Clang with FMA; 300 old songs | Not run again: no engine or test source has changed since PW.16, where both passed |

Mac: **NOT RUN**, none of PW.16 or PW.17.
