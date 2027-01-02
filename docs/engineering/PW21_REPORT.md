# PW.21: how a new note starts a synth, and PW.20's three findings
2 January 2027 · `pw/pw21`, from the delivered PW.20 · Brief: docs/tasks/PW21_DEVELOPMENT_AUTHORISATION_2027-01-02.md · **Reviewed by ChatGPT at `3453168`; its corrections and the one studio build are s9 to s11** (brief: docs/tasks/PW21_CORRECTIONS_AND_DELIVERY_2027-01-02.md). s3 to s8 are the record as reviewed.

## 1. Synths: ENV START and OSC PHASE
Nine synths have them on their own pages: SUB, REESE, ACID, TG 101, RAVE, MORPH, PAD, ROM and GRANULAR. Each offers only what it doesn't do already, and AS NOW to start with.

| | |
|---|---|
| **FROM ZERO** | Every new note's envelope starts at nothing. What sounded goes in 4 ms; the new attack is as fast as it is set |
| **LEGATO** | A note that overlaps, or follows at once, carries on with the envelope. After a rest, and in a chord struck together, it starts afresh |
| **RUN ON** | The waves go on from the last note's |
| **RESTART** | The waves start at the same place at every new attack |

What each synth did before, measured, who got what and why, and the rules: PW21_SYNTH_STARTS.md. HELIX and CRAFTY were measured and left alone. The MUTATOR core isn't in the app. Hosted AU and VST instruments don't have the controls.

**Worth knowing:** SUB and REESE start in MODE LEGATO, which joins notes that follow each other. RESTART alone is then heard only after rests; with FROM ZERO, or MODE OFF, on every note. The manual says so.

**Files.** The settings are the last of each synth's own. A song that uses them carries the REQUIRED part `SYST`: PW.20 and earlier refuse it, and saving says so. Every other song is written as before, to the byte: at AS NOW the two aren't written at all. (The first version always wrote them. `files.robustness` caught that in the full run, and it is put right.)

**Pictures:** evidence/pw21_2027-01-02/. The controls are the pages' own switches; no page was laid out again. At 1440 x 940 and up every dial is as large as before. At 1180 x 743 to 1280 x 800 some pages' dials are 4 to 12 pixels smaller (ACID's DEVIL FISH page at 1040 x 681: 60 to 48), to make room. ACID's first page keeps its approved dials: OSC PHASE is on DEVIL FISH.

## 2. PW.20's findings
| | Was | Now |
|---|---|---|
| **A. MIX and another track** | The preview took the instrument's effects to its own track, and what the song played elsewhere went with them | The song's track keeps them. The preview is heard there, and the page says so in amber: HEARD THROUGH TRACK 3, with three ways round it: stop the song, DRY, or a copy of the instrument. Checked: the other track's sound is the same to the sample |
| **B. A break backwards** | Only the first hit's layers, at the start | Each hit's layers as the playing gets down to it, played forwards. A ping-pong loop's way back too. A single slice backwards is as it was |
| **C. FX dots (NEW-124)** | One place on the Mac 0.49 of a pixel off | The check's own fault. In the smallest view it took its background from inside the digit. It takes it from the empty line now: 18 of 18 within 0.04, limit unchanged. With the dots moved 0.6 on purpose, 18 of 18 fail. The app's drawing was not touched |
| **D. Jamie's results** | - | None yet: his PW.20 page is still empty |

**Why not an independent way out for A:** an instrument's effects are one chain with one way out. A second one for the preview would be a second copy of its effects and plug-ins. That is the redesign the brief rules out.

## 3. Found on the way, not changed then (both corrected since: s9)
| | |
|---|---|
| **NEW-126** | PAD takes its 13th voice without a fade and can click. Every build has it. The fix is the 4 ms fade the other synths have, but it changes how long rolls end in saved songs: for review |
| **NEW-127** | GRANULAR's dials can't be read at 1040 x 681 with the modulation panel open. Folding the panel helps |

## 4. Tests (Linux)
| | |
|---|---|
| Every synth, 348 set-ups, against PW.20's engine | The same to the bit |
| 300 old songs, against RC1's engine | The same bits |
| `engine.pw21` (new) | 10 of 10: today's behaviour, AS NOW to the bit, each mode in every MODE, clicks, a note every 2 ms, NOTE RELEASE, buffer sizes, the song file |
| `engine.pw20` | 20 of 20, two new: backwards, MIX beside the song's own use |
| Whole interface | 116 of 116 sections. The new sections also at the Mac runners' small displays. New: `pw21Synths`, 6 checks, five window sizes |
| Engine, GCC | 56 of 56 suites, the heritage reference renders with them |
| Engine, Clang with FMA | 32 of 32 |

Two suites failed in the first full run, and both had a point: a SUB at AS NOW was saved 8 bytes longer than before (put right, s1), and the frozen list of the synths' controls had grown. That list's file is unchanged; the check now allows the two new names after everything frozen, and nothing else. All suites were run again on the final source.

## 5. Limits
- An instrument is one keyboard. Under LEGATO its notes on other tracks count as the note before.
- Going on legato into a pluck that has died away gives a quiet note, as on any legato synth.
- ENV START and OSC PHASE can be automated. A song that only automates them, with both left at AS NOW, doesn't ask for PW.21; PW.20 would ignore the automation. **(Corrected, s9.)**
- While two tracks share an instrument with effects, MIX can't show the preview's own track's mixer strip.

## 6. States
| | Implemented | Engineering verified (Linux) | Mac verified | Owner accepted |
|---|---|---|---|---|
| RC1 | Yes | Yes | Yes | Yes, eight checks. Accepted by ChatGPT as the private fallback, 2 Jan |
| PW.19, PW.20 | Yes | Yes | In part (studio builds) | Waiting for his checks |
| PW.21 | Yes | Yes | No | No |
| `pw/perf-1`, JUCE 8.0.18 | On their own branches | Yes | No | Not asked. They stay out |

## 7. The Mac candidate, proposed
One owner studio build of `pw/pw21`, 1.01.0-pw.21, Apple Silicon, by PW.20's recipe.

| | |
|---|---|
| Added to the recipe | `pw21Synths`; `engine.pw21`. Stops also if a synth's settings don't survive a song file |
| Run on the Mac | Project files, the nine engine suites, 13 interface sections, signature, start-up, disk image |
| Time | About 30 minutes, one run, no retry |
| First | ChatGPT's review of this. Jamie's PW.19 and PW.20 results, if they bring corrections, go into the same build |
| Needed | **Jamie's word** |

His walkthrough is ready: eight checks with a comments field each (PW21_OWNER_CHECKLIST.md, and as a page).

## 8. For ChatGPT
1. NEW-126: may PAD's stolen voice have the 4 ms fade?
2. HELIX and CRAFTY: HELIX starts a tied note again, CRAFTY goes on with it. Should either have ENV START? Both would need a change inside their own cores.
3. The candidate in s7.

## 9. Corrections after the review (2 January 2027)
| | Cause | Now |
|---|---|---|
| **NEW-128. Songs with stretched samples couldn't be saved** | After writing, the app reads the file back and compares it with the song. The file rightly holds the original sample; the check took the length of the stretched one that plays, found another and refused. Every build since NEW-021 has it, RC1, PW.19 and PW.20 too. SAVE, SAVE AS, the autosave, PROJECT FOLDER and COLLECT ALL & SAVE were all refused. The last good file was never touched | What is written and what it is compared with are the same original. The file format hasn't changed. A stretched sample edited since is saved as it plays. The MPC edition's correction was read, not copied |
| **NEW-129. Automation alone wasn't marked** | `SYST` looked at the synth's settings only | A lane, V / J or L Q H W that points at ENV START, OSC PHASE or STEAL asks for it too. Every other song's file is the same to the byte. No new compatibility part |
| **The two as switches** | Not defined | The nearest choice, read as a note starts, never in the middle of one. Lanes begin as POINTS and show the choice by name. Modulation never moves them, with a lane under it or without |
| **NEW-126. PAD's 13th note** | The voice was cut | **STEAL** on PAD's SPACE page: AS NOW as always, to the bit; FADE takes the old note down in 4 ms beside the new one. At most four such notes, nothing allocated, no delay. Off to start with, so he has to switch it on |
| **NEW-127. GRANULAR in small windows** | The sound across the top left no room | Where a page doesn't fit under it, the sound and SOURCE have a tab of their own. Every dial is then 48 pixels or more. At 1180 x 743 and up it is as it was |
| **NEW-130. Stopping MIX's preview** | The instrument's bus went back at once, and ringing echoes jumped to another track | They ring out where they were; after four silent seconds the bus goes back. A note of the song takes it at once. No second plug-in |

HELIX, CRAFTY, the MUTATOR core, `pw/perf-1` and JUCE were not touched.

**Build fault found here, not the app's:** the manual's picture run crashed in the phrase page. One compiled file was older than a header changed while it was being compiled. Every source was compiled again; the crash was gone, and the checks below are from that build.

## 10. Tests of the corrected source (Linux)
| | |
|---|---|
| Whole interface | 118 of 118 sections. New: `pw21Stretch` (SAVE AS, SAVE four times, another tempo, PROJECT FOLDER, COLLECT ALL & SAVE, each opened again), `pw21Grain` (GRANULAR at five window sizes, a switch's lane). The new and the nearest sections also at the Mac runners' small displays |
| Engine | GCC 56 of 56, Clang with FMA 32 of 32 |
| `engine.pw21` | 13 of 13. NEW-128 was reproduced by its test before it was corrected |
| `engine.pw20` | 20 of 20, the preview's ringing echoes among them |
| 348 synth set-ups against PW.20 | The same to the bit |
| 300 old songs against RC1 | The same bits |

## 11. The Mac studio build
Authorised by Jamie, 2 Jan 2027, 09:10. One run, no retry, 36 minutes. **An owner studio build, not a validated release.**

| | |
|---|---|
| Run | [53290368034](https://github.com/TwistedGenetics/Paula-s-Revenge/actions/runs/53290368034), `integration/pw9-mac` `fd1e490`, source `pw/pw21` `ac01e61` |
| Version | 1.01.0-pw.21, Apple Silicon |
| Disk image | TwistedTracker-macOS.dmg, 43,412,537 bytes, SHA-256 `ac18e59a2ba978fbef67e73eb03ca64ecacd08ef08c484a2775b2fb61d380c92`. [Download](https://github.com/TwistedGenetics/Paula-s-Revenge/actions/runs/53290368034/artifacts/18464212500); GitHub keeps it until 2 April 2027 |
| Passed on the Mac | Project files and installer checks; 15 of 15 interface sections, `pw21Stretch`, `pw21Synths` and `pw21Grain` with them; 9 of 9 engine suites; signature; start-up, also out of the disk image |
| NEW-124 | `pw19Cells` 18 of 18: the FX dots pass on a Mac for the first time |
| Not run on a Mac | The whole interface test and the other engine suites (all passed on Linux); MIX through a real AU or VST3 effect: Jamie's check 14 |

**Workflow:** PW.20's recipe with the three new sections, `engine.pw21`, and two more reasons to stop: stretched samples that don't save, synth starts lost from a song file. The change is in `fd1e490`. Claude hasn't opened the disk image: the run did. Evidence: evidence/pw21_2027-01-02/mac_run_53290368034/.

**His checks** are one page now, 20 short ones with comments: everything open from PW.19, PW.20 and PW.21 (PW21_OWNER_CHECKLIST.md). RC1 stays the accepted fallback.

**States:** PW.21 is implemented, verified on Linux, verified on the Mac in part (this studio route), not accepted by Jamie, and waits for ChatGPT's review of s9.

**Correction, 2 Jan, 18:55 (NEW-127):** the app's window stops at 1280 x 800, and there GRANULAR's pages already fit under the sound. The SOURCE tab appears only below that, on a screen too small for such a window. His check 7 asked him to look for that tab; it no longer does, and the synth checks now say how to load the synth. At 1280 x 800 the SOURCE choices themselves are still small.
