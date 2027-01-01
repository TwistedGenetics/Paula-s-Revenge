# PW.16: preparing the release candidate
31 December 2026 · `pw/pw16` from `pw/pw15` (`bf72164`) · 1.01.0-beta.3.1-pw.16 · Brief: docs/tasks/PW16_RELEASE_CANDIDATE_PREPARATION_2026-12-31.md. Linux only. **No Mac build, none asked for.**
PW.15's studio results haven't arrived. They go into the next consolidated candidate.

## 1. Corrected
| | What was wrong | Now |
|---|---|---|
| **SAVE, a real fault** (NEW-115; brief s3) | If something else changed the song's file **during** a save and left its size and date alone, that version was overwritten and lost: 3 of 3 in the old code. With another size or date it was kept | What the file holds is compared, not its size and date. Changed before or during: kept first, then saved. Changed again and again: nothing is saved, and it says so |
| **LOW-END CHECK's peak** (PR-DSP-021) | It fell faster with small sound-card buffers | One speed. Display only: no sound changes |
| **Notices** (NEW-116, part) | The app didn't carry the notices its typefaces and libraries ask for | In the app's Resources |
| **Manual and shortcuts** | The File, View and Help menus had 14 commands the manual didn't list. LOAD's keys weren't in Keyboard Shortcuts. One note from v0.6 | Corrected. Every shortcut listed is pressed by a test; every button, page and menu the manual names was looked up in the app. All pictures, HELP and the PDFs made again |

SAVE's limit: between its last look and the rename there is still an instant. No program can close that.

## 2. NEW-014: finished
A song file for **every format, 1 to 49**. Formats 1 to 42 were written by their own builds, compiled again from this repository's history (37 was frozen earlier). Today's app reads the same 3,485 values those builds read, saves them without loss and plays them. A planted wrong value is caught.
**What that proves, exactly** (added at PW.18, ChatGPT's review): one song a format, filled with what that format brought; the values listed in `Tests/FrozenDump.h` are compared, the song is saved and read again, and it plays. Not every possible setting of every format was tried.
Not compared: how the old builds sounded. That was changed on purpose since.

## 3. PW.15's review points
- **NOTE RELEASE:** on in new projects, off in saved ones: kept. POLY / MONO wait for Jamie.
- **Delay after changing projects:** nothing changed. What he heard was never reproduced here; his test decides.
- **LOAD** follows his approved picture; its lettering is the app's own, narrower one.
- **PB-008** is untouched: off, CLEAN only. It and NOTE RELEASE stay two separate settings.

## 4. Registers and findings
237 engineering findings: 143 corrected, 46 with DSP-Lab, 9 to be kept as they are. The rest are speed ideas, Windows, observations of the tests, or decisions; none is a known fault that loses work. The third, old copy of the register is marked as history.
**PR-AUD-001** (the audio lock) stays open: nothing measured asks for a new architecture. His largest project on his Mac is the last word.

**New, for Jamie: licences (NEW-116).** Only if anyone else gets the app; not legal advice.
1. A small part of HELIX says it follows another author's GPL code. Of that, only a soft clip runs in this app.
2. CHOPPAGE's Akaizer stretch says it was recovered from the original Akaizer program.
3. JUCE, which the app is built on, needs the right licence for a closed app. Its free tier has an earnings limit.

## 5. Prepared, not done
- **Old skins' code:** RETIRED_SKIN_REMOVAL_PLAN.md. About 7 hours, pictures compared pixel for pixel after each step. It waits for PW.8's four lines (PG-044, PF-069, PF-070, PG-045).
- **Release candidate:** RELEASE_CANDIDATE_CHECKLIST.md: ten areas, blockers, ten steps, five decisions.

## 6. Tests (Linux, on `fd4a9f3`; only documents changed after it)
| | |
|---|---|
| Whole interface test | 2384 of 2384 |
| Engine, format, hosting, project and export suites (GCC) | 53 of 53, the 152 heritage renders among them |
| Clang with FMA, as Apple's compiler does | 29 of 29 |
| 300 random old songs, engine before and after | The same bits |
| Changed pages on displays 681 and 743 high | 15 of 15 at each |
| `engine.pw16`, new | 4 of 4 |

`engine.pw16` showed as "not run" in the first GCC run because it hadn't been built there; built, it passes. Mac: **NOT RUN**, none of this package.

## 7. Where things stand
Feedback register: 185 entries; 178 of 180 wanted are implemented, 74 accepted, 104 waiting for Jamie's word. That count is unchanged: this package adds no features.
**Blockers:** PW.15's studio results · the whole native test, not run since PW.9 · his largest project on his Mac · PB-008's default or "off for 1.0".
**Left before 1.0, for Claude: about 8 to 15 hours,** of which 2 to 6 depend on PW.15's results. Machine: one release-route Mac run, 1.5 to 2 hours. Then Jamie's studio session and an hour with his largest project.

## 8. For ChatGPT's review
1. `PluginEditor.cpp` `startSaving`: `first`, `held`, `lastLook`. 2. `Tests/Pw16Test.cpp`, `Tests/FrozenDump.h`: is comparing values enough? 3. RELEASE_CANDIDATE_CHECKLIST.md s2 and s4. 4. RETIRED_SKIN_REMOVAL_PLAN.md.
