# PW.10: consolidated report (28 Dec 2026, after ChatGPT's review)

Briefs: docs/tasks/PW10_CONTINUED_DEVELOPMENT_2026-12-28.md and PW10_REVIEW_AND_CONTINUATION_2026-12-28.md. On `pw/pw10`, from PW.9's `40f49d7`. **Linux only: no Mac run was started.** PW.9's studio
build (`8492a9e`) is untouched and stays not validated.

## 1. What is done

| Part | State | Where |
|---|---|---|
| Copied, duplicated and saved instruments (NEW-101) | **Corrected** | `003028f` |
| PASTE over a synth or plug-in | **Asks first** | `003028f` |
| MASTER on the mixer against the top bar | **The same meter now** | `003028f` |
| Audio Unit presets (PB-034, Serum) | **One more cost removed**; Serum itself untested | `911e732` |
| BLOCK page Up / Down | No failing path found; 21 ways tested; nothing changed | `003028f` |
| Colour schemes | Complete in every page, effect and synth looked at | `911e732` |
| Animated logo (off by default), NEW-100 | As reported before | `ea54d2f`, `e5c82cc` |
| A track's own grid | Review findings corrected, integration prepared. **Not in the app** | `pw/pw10-grid-study`, `891fb8a` |
| Exact modulation, by destination | Built and measured. **Not in the app** | `pw/pw10-modtiming-study`, `24cf2dd` |
| Twisted Drum Lab | Prototype only | docs/design/production-workflow/PW10_drum_lab/poc/ |

## 2. Decisions wanted
**Jamie**
1. **Track grid:** is the look right? Rows as now, 25 % or 50 % taller? The line you are on enlarged?
2. **Drum Lab:** is this the workflow?
3. **NEW-102:** correct it in new songs only, or in every song? (section 6)

**ChatGPT**
1. The grid's corrected engine and its preparation (section 3).
2. Exact modulation by destination: carry on with the destinations that are left? (section 4)

## 3. The track grid: ready to integrate, once Jamie approves the look

**The review's findings.** The new test fails on the reviewed engine and passes now.

| Finding | Now |
|---|---|
| Delayed notes (EDx) didn't start layered instruments | They do, at the same moment |
| An early note (M81-FF) replaced a delayed note still waiting | Each has its own place; both play |
| A file's number of grid cells wasn't checked against its block | It must be exactly what the block's length and ratio give, or the file is refused |
| Chances in a grid changed the other tracks' chances | Grid tracks, and instruments layered on them, draw their own numbers. The other tracks are bit for bit as without the grid |
| Songs without a grid | 300 random songs: bit for bit the same engine output |

**Prepared** (Source/engine/GridOps, and everything that reads or changes a block):
- Giving a track a grid and taking it back: keep the times, keep the lines, or start empty. Each says how many notes were kept, moved or lost.
- Cell editing, INSERT / DELETE, COPY / PASTE between any two grids, and the line the cursor lands on when it changes track.
- F, B, D, E6 and EE refused between song lines.
- UNDO / REDO, CLONE, PASTE BLOCK, DOUBLE, HALVE, COMBINE, TRACK ORDER, PURGE, IN USE, block length, the song's length, range bounce and export. Where a grid can't follow, the action is refused with the reason.
- Save and open again. The first save over a file that earlier builds open keeps that file, byte for byte, once.
- SAVE MOD asks before it writes: onto the song's lines (so many exact, a little off, left out), without those notes, or CANCEL.
- Break tools, REVERSE, STUTTER and CAPTURE leave such a track alone.
- Automation beside a grid is bit for bit as before.

**Left, after approval, about 8 to 12 hours:** drawing the cells and joining the pattern editor's keys, mouse and menus to the prepared functions; HELP; screenshots. Phrases don't play a block's grids.

**Prototype:** docs/design/production-workflow/PW10_track_grid/poc/Track_Grid_POLAR_POC.html.

## 4. Exact modulation, by destination
The engine and hosted plug-ins keep their full buffers. The modulators run on the 32-sample steps that links between modulators already use, on the song's own clock. Only what a route moves follows them.
Built in the study: a track's VOLUME and SENDS, and built-in effects on tracks, groups, returns and the master.

| Furthest the sound differs between buffers of 64, 128, 256, 333, 512 and uneven ones (1 = full scale) | As now | By destination |
|---|---|---|
| Hard-edged LFO on a track's volume | 0.35 | under 0.000001 |
| The same on a send | 0.28 | under 0.000001 |
| An envelope started by notes, on volume | 0.027 | under 0.000001 |
| LFO on FILTER's cutoff, smooth / hard-edged | 0.35 / 0.35 | 0.030 / 0.048, only at 333 and uneven buffers |

At 64, 128, 256 and 512 all of these are bit for bit the same. An export (512) and playback at the usual buffer sizes therefore agree for these destinations.

| Studio song at 48 kHz / 256, share of one core | Without modulation | With it |
|---|---|---|
| As now | 30 % | 35 to 36 % |
| By destination | 30 % | 40 % |
| Whole engine in 32s (turned down) | 33 % | 43 % |

**Limits.** Not built yet: pan, EQ points, groups' and returns' own levels, instruments' filters and synth controls. The whole studio song still differs between buffers, also with no modulation: its automation
is applied once a buffer, and its stand-ins for plug-ins depend on the buffer. **Proposal:** finish those destinations and automation in the study, then offer it as a setting in each song, off in every existing one.

## 5. Jamie's reports

| Report | Found | Now |
|---|---|---|
| Serum AU presets | Beside PW.9's correction: for UNDO, Paula read the plug-in's whole settings after every preset, and every 5 s while stopped. In a model with slow settings, five presets meant five reads | An Audio Unit that takes over 20 ms is read once, when you stop stepping. VST3 and quick plug-ins as before. The log line READING ITS SETTINGS FOR UNDO shows whether Serum was slow there |
| Mixer against master meters | The levels agree: a track, straight or through a group, and the master fader are within 0.07 dB. But the MASTER strip and the top bar each measured and held peaks on their own, so they could show different moments | One meter shown in both places. After the mixer has been closed the strips start fresh. MONITOR is in neither |
| BLOCK Up / Down | 21 ways in and out, stopped and playing: it steps the block every time | Nothing changed. If it still fails in PW.9, what was clicked just before is what I need |
| Instruments | BACK TO SAMPLE and loading already asked. PASTE didn't. And NEW-101, worse: see below | Asks; CANCEL keeps it |
| Colour schemes | Every page, 25 effects and 13 synths in a warm scheme: none keeps POLAR's cyan | Nothing to correct |

**NEW-101.** A duplicated or pasted instrument's own LFO, knobs and MACROs kept moving the *first* instrument. A saved instrument with a MACRO on its own effect couldn't be opened again: Paula called the file damaged. Both
are corrected, and files saved that way open again. Copies already in a saved song are left as they are: only you know which ones you have since put right by hand.

## 6. A new finding, not corrected: NEW-102
A note played late (Mxx 01-7F, or by GROOVE) is **lost** when the next line on its track holds an early note (M81-FF). It has always been so. A correction adds a note that wasn't heard before, so by the standing rule it can't
simply be switched on in existing songs. **Recommended:** on in new songs; an older song that has such a place keeps its sound until you turn it on.

## 7. Tests (Linux)
| Check | Result |
|---|---|
| Interface suite, whole, on the final code | 2373 / 2373 |
| Engine, file and project suites (before the last two small edits: a test helper in the mixer page and a test) | 30 / 30, heritage 152 / 152 among them |
| Engine suites with Clang and FMA, as Apple's compiler works | 21 / 21 |
| Grid branch: engine, file and project suites | 31 / 31, heritage among them |
| Grid branch: its own engine test; its test in the app | 7 / 7 groups; 1 / 1 |
| Grid branch: 300 songs without a grid | Bit for bit as `pw/pw10`'s engine |

The first whole interface run stopped early, with 2 checks failed and a crash. All were in the tests: one gave the mixer made-up levels, which the shared MASTER meter ignored; and a new test took another test's open
dialog for its own. Both were corrected in the tests, and the whole suite was run again. The whole interface suite has not been run on the grid branch.

## 8. Roadmap of the Production Workflow
50 of 52 items are done on Linux. **27** waits for approval of its look, then 8 to 12 hours. **34** waits for approval, then about 40 to 50 hours. Deferred as before: MP3 (licence), OctaMED models (DSP-Lab), automatic
anti-click, audio architecture reliability, shared DSP, the illustrated manual and searchable help, removing the retired skins' code.

## 9. The next studio build
One candidate, after the grid's approval and integration, by PW.9's delivery process. **Not requested yet.** Nothing in PW.10 has been compiled or run on a Mac.

**Jamie's checklist for it so far**

| # | Do this | You should get |
|---|---|---|
| 1 | Give a synth or sample an LFO on its filter, then DUPLICATE it and play both | Each moves its own filter |
| 2 | Save that instrument, load it into another slot | It opens, and moves itself |
| 3 | COPY an instrument, PASTE it over a synth | It asks first; CANCEL keeps the synth |
| 4 | Serum AU: step through ten presets | No wait after each |
| 5 | Mixer open, music playing | MASTER and the top bar move together |
| 6 | ☰ > DISPLAY & APPEARANCE > Animated Logo | Colour drifts slowly along the mark; it rests while you record |
