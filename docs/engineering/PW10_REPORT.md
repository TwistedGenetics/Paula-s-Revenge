# PW.10: consolidated report (28 Dec 2026, after the owner's final decisions)

**Delivered as an owner studio beta, 29 Dec 2026** (docs/tasks/PW10_STUDIO_DELIVERY_2026-12-29.md). Run 52453165893, commit `3b5c1d5`, source `c935162`, Apple Silicon, DMG SHA-256
`f2edda438070b230e1d8477fed8bb718f19231deb644bec194466f5208f8dd97`. On the Mac: compiled; project files and installers passed; signature, DMG and start-up from the DMG passed; 5 of 6 PW.10 sections passed, the logo's not
(NEW-104, looks only). Not run there: the whole interface test, the engine tests. Not a validated release. What follows was written before it.

Brief in force: docs/tasks/PW10_FINAL_DECISIONS_2026-12-28.md. PW.10 is on `pw/pw10`, from PW.9's `40f49d7`. **Linux only: no Mac run was started.** PW.9's studio build (`8492a9e`) is untouched and stays not validated.

## 1. Where it stands

| Part | State | Where |
|---|---|---|
| PW.10's corrections (instruments, Serum AU, meters, PASTE asks first, colour schemes, animated logo, NEW-100, NEW-101) | **Done.** Ready for a studio build, once Jamie authorises the Mac run | `pw/pw10`, `866f5bf` |
| Independent track grids | **Stopped for good.** Never merged; the branch is marked as archived; roadmap, registers and CLAUDE.md say so | `pw/pw10-grid-study`, `04cfeab` |
| Twisted Drum Lab | **Works in the app on Linux, on its own branch.** What is left is in section 4 | `pw/drum-lab`, `1b8223c` |
| Exact modulation | Two of the faults named in the brief corrected. **Study, not in the app** | `pw/pw10-modtiming-study`, `0212943` |

## 2. Decisions wanted from Jamie
1. **The PW.10 Mac build:** one preflight and, if it passes, one delivery build (section 8).
2. **NEW-102 and NEW-103:** may both be corrected in new songs, with a choice for each existing song that would change? Recommended by ChatGPT for NEW-102. Until you decide, nothing changes (section 6).

## 3. Jamie's reports

| Report | Found | Now |
|---|---|---|
| Serum AU presets | Beside PW.9's correction: for UNDO, Paula read the plug-in's whole settings after every preset, and every 5 s while stopped. In a model with slow settings, five presets meant five reads | An Audio Unit that takes over 20 ms is read once, when you stop stepping. VST3 and quick plug-ins as before. The log line READING ITS SETTINGS FOR UNDO shows whether Serum was slow there |
| Mixer against master meters | The levels agree: a track, straight or through a group, and the master fader are within 0.07 dB. But the MASTER strip and the top bar each measured and held peaks on their own, so they could show different moments | One meter shown in both places. After the mixer has been closed the strips start fresh. MONITOR is in neither |
| BLOCK Up / Down | 21 ways in and out, stopped and playing: it steps the block every time | Nothing changed. If it still fails in PW.9, what was clicked just before is what I need |
| Instruments | BACK TO SAMPLE and loading already asked. PASTE didn't. And NEW-101, worse: see below | Asks; CANCEL keeps it |
| Colour schemes | Every page, 25 effects and 13 synths in a warm scheme: none keeps POLAR's cyan | Nothing to correct |

**NEW-101.** A duplicated or pasted instrument's own LFO, knobs and MACROs kept moving the *first* instrument. A saved instrument with a MACRO on its own effect couldn't be opened again: Paula called the file damaged. Both
are corrected, and files saved that way open again. The last part of ChatGPT's finding too (`ddd3c51`): a saved instrument whose own notes start its modulation starts itself after loading, not the slot it was saved from. Copies already in a saved song are left as they are: only you know which ones you have since put right by hand.

## 4. Twisted Drum Lab
An instrument like the others: LOAD > SYNTHS > DRUM LAB. Its page follows the approved prototype (screenshots: docs/engineering/evidence/pw10_drum_lab/).

**How it plays.** One note on one track plays a whole pattern, through that track's mixer channel. A kit holds its own 16 ordinary Paula instruments, played by Paula's own engine on the song's clock; there is no second sound engine and no second clock.

| Asked for | Now |
|---|---|
| 16 lanes, 8 patterns, 2 / 4 / 8 bars; velocity, pitch, roll, delay and a command on each step | Done |
| Changes at once, at the next bar or at the end; what plays and what waits is shown; M and S | Done |
| Samples: the browser, files dropped from Finder, a copy of a song's instrument; a new sample keeps the lane's settings; waveform, HEAR | Done. Finder itself can only be tried on a Mac |
| Lane: pitch, fine, volume, pan, start, end, cutoff, resonance, filter envelope, drive, ADSR | Done; the song's modulation and automation move all fourteen |
| Lane: loop, three-band EQ, four insert effects | Done, by hand. **Not yet moved by modulation or automation** |
| Drag a pattern onto a line of a track; a double-click on the note opens it again | Done; an occupied cell asks first |
| To tracker, a track for each lane | Done. Tracks, instruments and lines are shown before anything is written; ADD TRACKS and LENGTHEN THE BLOCK are offered; one UNDO takes it all back |
| To tracker, one track | Done, only when it sounds the same. Else it says which step and why |
| Bounce to an instrument, a loop, stems, only the soloed lanes, with or without tails | Done; MONITOR is not in them |
| Kit and pattern files; copy, paste, duplicate, clear; UNDO / REDO; saved in the song | Done. A song with a Drum Lab doesn't open in PW.10 or earlier; the first save over an older file keeps that file |

**Left:** modulation and automation of loop, EQ and effects; third-party plug-ins on a lane; ChatGPT's review of the engine part; merging into the main line after PW.10's delivery; a Mac.

**Behaviour to know.** A pattern repeats until a note-off, another pattern or another instrument's note on its track. The drums' tails ring on, except at STOP. START, END and pitch steps are read when a drum is struck; a pitch moved by
modulation follows while it sounds. F, B, D, E6, EE, `!` and `%` belong on the tracker's note, not inside a step.

## 5. Exact modulation (study)
- **Back to where it is set.** A control whose modulation reached zero kept the last moved value for the rest of the buffer (0.36 of full scale off in the test). Corrected.
- **Memory on the audio thread.** It is made when the setting is switched on. Counted while rendering: none.
- **Between buffer sizes.** Track volume, sends and note-started envelopes agree to rounding at every buffer. FILTER's cutoff agrees at 64, 128, 256 and 512; at uneven buffers it is up to 0.048 off. An export uses 512, so it agrees with playback at those sizes.
- **Not solved:** pan, EQ points, groups' and returns' levels, instruments' filters and synth controls, and automation, which is still read once a buffer.

## 6. Two findings, not corrected
- **NEW-102:** a late note (Mxx 01-7F, or GROOVE) is lost when the next line on its track holds an early one (M81-FF).
- **NEW-103 (new):** a note with a delay (EDx) and a volume (Cxx) plays at full volume. Mxx with Cxx is right.

Both are in every build so far, and correcting them changes how some saved songs sound.

## 7. Tests (Linux)
| Check | Result |
|---|---|
| **PW.10, final code:** the whole interface suite, at three display heights | 2373 / 2373 each. After it only the logo's test changed; that section was run again |
| Engine, file and project suites | 30 / 30, heritage 152 / 152 among them |
| Engine suites with Clang and FMA, as Apple's compiler works | 21 / 21 |
| **Drum Lab branch:** the whole interface suite, its own section with real clicks and drags included | 2374 / 2374 |
| Engine, file and project suites; with Clang and FMA | 32 / 32; 23 / 23, heritage in both |
| 300 songs without a Drum Lab | Bit for bit as PW.10's engine |
| 16 lanes on one channel against the same drums on 16 tracks | The same, sample for sample, on three machine models |
| **Exact modulation study:** its own measurements | Section 5. Not tested further: it is off and not in the app |

## 8. The next studio build
One candidate from `pw/pw10`, by PW.9's delivery process: a preflight, then the delivery build if it passes. **It waits only for Jamie's authorisation.** The Drum Lab and exact modulation are not in it. Nothing in PW.10 has been compiled or run on a Mac.

**Readiness (BUILD_RELIABILITY.md part 2), on `866f5bf`**

| | Checked | Evidence |
|---|---|---|
| 1 | Compile risks | Every changed .cpp and the interface test read by Clang: no errors, no new narrowing. **SystemMotion.mm (two system calls) can only be compiled on the Mac:** the preflight does it first |
| 2 | Native windows | None new; the logo is drawn inside the app's own window |
| 3, 4 | Keyboard, mouse, small displays | Whole interface test normal, and as a Mac display 681 and 743 high: 2373 / 2373 each time |
| 5, 6 | Isolation, settings | The whole test together; each of the six new PW.10 sections alone: all pass. The logo's section puts its setting back |
| 7 | Dependencies | Unchanged |
| 8, 9 | Packaging, identity | Workflows as on the main PW.9 branch; `test_ci_gates.sh` passes. PW.9's packaging exception is not on this branch |
| 10 | Past failures | NEW-069: Clang / FMA 21 / 21. NEW-070, 073, 093: line 4. NEW-091: gates. NEW-098, 099: corrected in the tests, **not yet seen to pass on a Mac** |
| 11 | Delivery-only steps | Nothing in the change touches the Intel half, launch or disk image |
| 12 | Causes worked out on Linux only | NEW-099's cause is likely, not proven |
| 13 | What Linux doesn't have | **Found one:** the logo's test read the Mac's own Reduce Motion setting and would have failed on a Mac that has it on. Corrected in the test (`866f5bf`); with the setting imitated the old test fails, the new one passes |
| 14 | Late notices from the system | The new BLOCK section makes its focus changes itself; it doesn't wait for a notice from macOS |

**Time, from PW.8's successful pair:** preflight about 31 minutes (48 Mac machine minutes in all), delivery build about 65 minutes.

**Jamie's checklist for it so far**

| # | Do this | You should get |
|---|---|---|
| 1 | Give a synth or sample an LFO on its filter, then DUPLICATE it and play both | Each moves its own filter |
| 2 | Save that instrument, load it into another slot | It opens, and moves itself |
| 3 | COPY an instrument, PASTE it over a synth | It asks first; CANCEL keeps the synth |
| 4 | Serum AU: step through ten presets | No wait after each |
| 5 | Mixer open, music playing | MASTER and the top bar move together |
| 6 | ☰ > DISPLAY & APPEARANCE > Animated Logo | Colour drifts slowly along the mark; it rests while you record |
