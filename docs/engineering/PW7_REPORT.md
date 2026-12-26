# PW.7 — The approved POLAR interface, the WP3 review corrections and the PW.6 studio faults (26 Dec 2026)

**DELIVERED for Jamie's studio testing (26 Dec 2026): section 16. An owner-testing candidate, not accepted and not a release.**

**Reviewed by ChatGPT on 26 Dec 2026: provisionally accepted for Mac studio testing, NEW-085 to be verified first. That is done: section 9.** Branch `pw/pw7-polar`, from `pw/wp3-storage` `d2dd69d`; code `23953e0`.
Authorised by docs/tasks/PW7_IMPLEMENTATION_AUTHORISATION_2026-12-26.md; brief and references in docs/design/approved-polar-v3-2026-12-25/.
**Linux only: native NOT RUN.** No Mac build, package, release or merge. The PW.6 candidate (`a1446fc`, run 51800112596) is untouched and is not re-marked.

## 1. Outcome
- Every POLAR page now uses the approved controls, colours, type, spacing and arrangement. Pages the references draw follow them; pages they don't draw keep their own layout and take the same controls.
- WP3-IR1, IR2 and IR3 are corrected. A2, A8 and D3 are corrected; A9 is answered in section 4.
- **No engine source changed** (Source/engine is identical to `d2dd69d`), no song-file format change, and the other 23 skins draw exactly as before.
- It isn't accepted: it needs this review, then a Mac build, then Jamie.

## 2. The interface
Comparisons, whole windows at 1280 x 800, 1440 x 940, 1920 x 1080 and 2056 x 1224: docs/engineering/evidence/pw7_2026-12-26/ (its README is the coverage table; `compare/` has the reference beside the app). Alignment entries IA-091 to IA-101.

### Where Paula differs from the mock-ups, and why
| Difference | Reason |
|---|---|
| The tracker shows 8 tracks (01-08, 09-16, 16 CH, FULL), where the mock-up shows 4 in a small window | The native banks are to be kept |
| No VL column; the block has SCROLL beside GRID; track headers have M and S | Paula's own commands and controls. The mock-up leaves them out |
| Dials never overlap | At 1280 and 1440 the mock-up's own dials run into each other or out of their boxes; that wasn't copied |
| More keys in page headings (presets, DEFAULTS, LEARN, MACROs, SIGNAL PATH, DUCK, METER ...) | The mock-up abbreviates; the brief keeps every native control |
| Real names and values: DUB DELAY, COMPRESSOR, 380 HZ ... No LIMITER or EQ SAT | Those two effects don't exist in Paula |
| Dials for START, END and PAN aren't on the sample page | START and END are the handles on the waveform; PAN is on PARAMS |
| SEND A and SEND B strips have no sends of their own; each strip's meter is one bar unless the sound is stereo | As in Paula's mixer |
| RADIO keeps its list of genres or countries beside the stations; TABLE has 16 rows | Native content |
| Large windows show 8 mixer tracks and small ones 4, COMPACT, the first time | As in the mock-ups. The user's own choice is kept |
| FADERS shows no sends, PAN or G1-G8; FULL and COMPACT do | As in the mock-up. Until now FADERS kept them |
| In a short window the strips fold inserts to "+n", or show sends and PAN side by side | The mock-up is cut off there. At 1024 x 700 with the dock open the faders are short: MODULATE hides the dock |
| An effect's page has no EXPAND | The page is the whole window already. An editor too big for it opens in its own window |
| Text in the dock is in capitals | Paula's POLAR labels are |

POLAR HERITAGE shares POLAR's windows, so it follows; its own instrument panels keep their colours.

### Small behaviour changes that come with the design
MIXER leaves GROUPS for the tracks. SEARCH SAMPLES filters the folder shown. Synths, effects and saved instruments are picked by a press and loaded by LOAD, Return or a second press (a double-click in the list). While a sample is armed or recording, the source, sampler, rate, channel and trigger keys wait for STOP.

## 3. Corrections
| ID | What was wrong | Now | Checked by |
|---|---|---|---|
| WP3-IR1 | Without a "never replace" rename, a file arriving at the last moment could be overwritten; two jobs could share a working name | The name is claimed first and never replaced; every job has its own working name | files.project: files and folders, the fallback branch, four openings and three archives at once |
| WP3-IR2 | A signature tool that didn't start could read as valid; the kept installer was deleted before the new one was safe | A tool counts only if it started, ended and answered 0; the last good installer stays until its replacement is checked. Only our own mount is let go | files.project, with the Mac's tools played by the test. **The real tools need a Mac** |
| WP3-IR3 | Impossible sizes, and a damaged or missing project file, could pass as a complete restore | Sizes are checked before use; a project file that is missing, damaged, newer or names something else is refused; anything missing is named | files.project: 13 altered archives, a drive that goes away, an archive being made by another copy of the app |
| A2 / PB-030 / NEW-082 | BLOCK's title, and its folded title, didn't take the keyboard | They do | pw7Faults: every place in BLOCK, from six places, stopped and playing |
| A8 / PB-031 / NEW-084 | A full-screen window was minimised with the plug-in's | The plug-in's window lets go of it first and is hidden on its own | pw7Faults (order of events). **pw7NativeMinimise is the real check and runs on the Mac only** |
| D3 / PB-032 / NEW-083 | Esc went to the plug-in's window | A CANCEL key on the dial; Esc in Paula, and in the plug-in's window where the plug-in lets it through | pw7Faults. A plug-in may keep Esc to itself: use CANCEL |
| NEW-078 | FX1's last digit under the meter | Columns end before the meter | pw7Look, five sizes |
| NEW-080 | The radio's threads could delete themselves while starting | They start through WP3's safe helper | By source; the helper itself is clean under the thread sanitizer |
| NEW-081 (found here) | LOAD's MIDI OUT and VST / AU lists closed at once over some instruments | They stay | pw7Look; fails without the correction |
| NEW-085 (found here) | A modulation source dropped on a control with its tip showing did nothing | A tip never takes a press or a drop | pw7Look; fails without the correction |

**NEW-079 (Jamie's decision, nothing changed).** In an ordinary song CHOPPAGE still plays another break of the same name when its own is missing. Smallest safe step: one line on CHOPPAGE's page naming the replacement, with USE IT and FIND THE ORIGINAL, and playback as it is until one is pressed. No change to CHOPPAGE's sound or to saved songs.

## 4. Jamie's question (A9): why a track can be red when the master isn't
They measure different places. A track's meter reads that track after its own fader. The master's reads everything added together, after the master's fader. So one loud track can be in the red while the master fader, or sounds that partly cancel, keep the master lower. The opposite happens too: many quiet tracks can add up to a red master.
- One track alone, no effects, both faders at 0: both meters read the same (within 0.04 dB).
- Master fader down 6 dB: its meter is 6 dB lower.
- The bar at the top and the mixer's MASTER are the same reading. MONITOR changes only what you hear.
- Amber starts at -6 dB and red at 0 dB. **Red on a track alone doesn't damage the mix; red on the master can clip.** No fault was found, and nothing in the levels changed.

## 5. Results (Linux, code `23953e0`)
| Check | Result |
|---|---|
| ui2_test, whole, twice | **2,261 / 2,261** both times (39 more checks than PW-WP3's 2,222) |
| ctest, GCC, every suite | **45 / 45** |
| Heritage renders | in ctest (`heritage.baseline`): 152 of 152 identical, largest difference 0 |
| Clang / FMA, engine suites | **21 / 21** |
| Address + undefined sanitizers | Clean: files.project; wp3Journeys 27 / 27 (the three that were missing included); wp3Pages; pw7Look; pw7Faults; every page drawn once at 1440 x 940 |
| Thread sanitizer | Clean: wp3Journeys 27 / 27, wp3Pages, pw7Look, pw7Faults, pw6Threads. The radio's network requests weren't exercised (no network) |
| Playing while storage works | No block over 10 ms in any phase; the longest was 5.5 ms |
| The 23 other skins, 40 pages each | 920 of 920 the same, pixel for pixel (at `593e27d`; later changes touch only POLAR's drawing) |
| Mac, Windows | **NOT RUN** |

- Many existing layout checks described the older POLAR (key positions, dial limits, row heights, FADERS' contents). They now describe the approved one, each with its reason beside it. No sound, timing or safety limit was loosened.
- **The intermittent failure is explained (section 9):** it was the test, not the modulation, and not NEW-085 as this report first suggested.
- "Before" images are from the start of PW.7; 36 states have one.

## 6. Limits and what isn't proven
- **Needs a Mac:** A8 in full screen, D3 with real AU / VST3 windows, the menus and small windows on a real display, NEW-075, the installer check, iCloud files, folder permissions, and performance with the new drawing.
- RADIO's stations in the images are test data; there was no network.
- The other skins' MIXER MODULATION key on SONG MODULATORS is cut short, as before (IA-101).
- Everything else on the roadmap stays there: nothing was dropped or closed.

## 7. Jamie's checklist (for the Mac build that carries this; new or changed things only)
| # | Do this | You should get |
|---|---|---|
| 1 | Click through HOME, MIXER, GROUPS, MODULATION, PARAMS, EDIT, INSTR FX, and one MIXER FX page | The approved look on each |
| 2 | Click BLOCK's title, press Up / Down, stopped and playing; fold BLOCK and do it again | The block steps; no notes change |
| 3 | Full screen, song playing: open a plug-in, press its yellow button, click its slot. Do it three times, for an instrument and an effect | Only the plug-in goes away, and comes back where it was |
| 4 | LEARN on a plug-in's dial, touch the plug-in's window, press Esc; LEARN again, press CANCEL | Cancelled, nothing learned. If Esc does nothing in one plug-in, note its name |
| 5 | Mixer: 4 WIDE, 8 CHANNELS, ALL 16, < and >, COMPACT, FULL, FADERS; restart | Each view; your choice is kept |
| 6 | A send's POST key, then UNDO | PRE, then POST again |
| 7 | MODULATE in the mixer; drag LFO 1 onto a fader; HIDE MODULATION | The dock, the ring on the fader, then the faders' full length |
| 8 | LOAD: SYNTHS, SAVED INSTRUMENT, SEARCH SAMPLES, VST / AU, MIDI OUT | Each list stays open; LOAD loads the one picked |
| 9 | An empty insert: search for an effect, load it, then CANCEL on another | Loaded; CANCEL changes nothing |
| 10 | Record a sample with THRESHOLD | ARMED, REC, the take; the choices are grey until STOP |
| 11 | Play and record notes with EDIT on | Red only while recording; cyan shows what has the keyboard |
| 12 | A window about 1280 wide, 8 tracks, FX1 only | The last digit is clear of the meter |
| 13 | Right-click a command, and a #xx chord | The two windows, over a darkened page |
| 14 | PW-WP3's twelve checks (PW_WP3_PACKAGE_REPORT.md s7) | As written there |

## 8. Next
One consolidated Mac build, only when Jamie authorises it (section 9). First check on it: pw7NativeMinimise.

## 9. After the review: NEW-085 verified, the candidate ready (26 Dec 2026)
**Candidate: `8880643` on `pw/pw7-polar`, 1.01.0-beta.3.1-pw.7.** Since the reviewed `23953e0` only tests and the version label changed; the app's source is the same.

### What was found
1. **NEW-085 is real, and the correction works.** Real mouse events, with tips that came up by themselves over a dial, at 1280 x 800 and 1440 x 940: with the correction taken out **0 of 20** drags landed; with it **20 of 20**.
2. **It was not the cause of the intermittent failure.** That failure came back with the correction in and no tip showing. The cause is **NEW-086, a fault in the tests**: the modulation dock's size is remembered on the computer, an earlier run had left it folded, and a folded dock has no tab to drag. With the folded size saved it fails every time; with the normal size it never does. Every run now starts from the normal size.
3. Under deliberate overload, two other checks clicked before the last action had finished. They now wait for the event. No limit was loosened, and no app code changed.
4. **NEW-087 (open, small):** in the smallest window, 1024 x 700, the dock's FOCUS size leaves no room for the mixer's faders or a plug-in's dials. BALANCED is fine. Not changed, as the layout is approved.

### Results
| Check | Result |
|---|---|
| Assign, depth by the ring, depth in the matrix, REMOVE, UNDO; dial and matrix agree throughout | Pass at both sizes (pw7Drag) |
| ui2_test, whole | **2,265 / 2,265** |
| The interface section, 24 runs, four at once on two cores | 24 of 24 clean (before: 7 failures in 24 runs) |
| The eight sections new to the Mac, under the Mac display's rules (simulated on Linux) | All pass. A8's real check is NOT RUN here |
| The GUI tests through Clang | Compile without errors |
| ctest, heritage, Clang / FMA, sanitizers | **Not repeated:** the app's source hasn't changed since section 5 |

Evidence: docs/engineering/evidence/pw7_2026-12-26/new085_new086.txt.

### The Mac build, when authorised
- **In it:** the POLAR interface; PW-WP3's storage and archives with IR1-IR3; the PW.6 corrections (A2, A8, D3, NEW-078, NEW-081); NEW-085; and the native checks of NEW-075, A8 and LEARN.
- **How:** the usual workflow, unchanged: one commit on a new `integration/pw7-mac` branch, Mac only. The last run took 56 minutes; allow about 60 to 65, as there are more interface checks. Its cost is that many macOS runner minutes on the GitHub plan.
- **If a gate fails:** it is investigated and reported. There is no automatic second run.
- **Fallback:** the PW.6 DMG, run 51800112596, artifact 17855928442, stays available on GitHub until 25 Mar 2027.
- **Not provable by the runner:** real vendor plug-ins, iCloud, external drives and how it feels in the studio. Those are in section 7.

## 10. The authorised Mac build failed; corrections (26 Dec 2026)
**Run [51931947410](https://github.com/TwistedGenetics/Paula-s-Revenge/actions/runs/51931947410)**, `31e0ec4` on `integration/pw7-mac` (= `8880643` + one comment), 51 minutes. **Two gates failed, so nothing was signed or packaged.** The authorisation is used up; no second run was started.

| Step | Result on the Mac |
|---|---|
| Universal build | Passed |
| Engine tests | **FAILED 20 / 21** (NEW-089) |
| Native interface checks | **INCOMPLETE**: stopped by a crash after 1,312 checks (NEW-088). Diagnostic only |
| Sign, start check, package, disk image | Not run |

### NEW-089: cause proven, a fault in the test
A test hands the app its own test program as if it were an installed app. On the Mac that program is a bare file, not a signed app, so macOS refused its signature, and the app rightly wouldn't call it verified. The test expected the opposite. On the Mac it now expects the refusal, and it also signs a small real app and checks both answers.

### NEW-088: where is known, why is NOT proven
- **Where:** opening a plug-in window too big for the page (1300 x 900), closing it, or changing slots around it.
- **Why:** macOS raised an exception and our test program didn't record its name or reason. That was a gap in our reporting.
- **Suspect:** the A8 minimise correction changed the class of a window already on the screen, which can clash with macOS. It is the main new Mac window code since this section passed at `a1446fc`. **Against it:** the same code ran for every earlier plug-in window in that section without trouble.
- **It could be a crash a user would meet**, not only a test fault. It stays OPEN.

### Changed since `8880643` (`974c6bd`)
1. **App, Mac only:** the window keeps its class; the minimise requests are answered another way. What A8 does is meant to be the same.
2. **Tests:** NEW-089 as above.
3. **Reporting:** a crash now gives the exception's name, reason and call stack, and the later sections still run. The run still counts as failed.

No limit was loosened and no check removed. NEW-087 and NEW-079 are untouched.

### Results on Linux at `974c6bd`
| Check | Result |
|---|---|
| ui2_test, whole | 2,265 / 2,265 |
| The same with an exception planted in that section | 1 counted failure, later sections all run, exit 1 |
| ctest (heritage included) | 45 / 45 |
| Clang / FMA engine tests | 21 / 21 |
| Sanitizers | Not repeated |
| The changed Mac window code | Syntax only, against stand-in headers. **Never compiled or run on a Mac** |

### Still NOT RUN on the Mac
Everything after that section: real plug-in editors, NEW-075, A8, LEARN (D3), the new POLAR pages, dragging, and the project and storage pages.

### Next
A replacement Mac run needs Jamie's authorisation. Allow 55 to 65 minutes. If NEW-088 is still there it fails again, but it then names the cause and covers the other sections. The PW.6 DMG (run 51800112596) stays the fallback.

Evidence: docs/engineering/evidence/pw7_build_2026-12-26/.

## 11. Build reliability correction (26 Dec 2026)
Instruction: docs/tasks/PW7_BUILD_RELIABILITY_2026-12-26.md. Code `a75bdad` on `pw/pw7-polar`. **No Mac run was started. Nothing below has run on a Mac yet.** PW.7's interface is unchanged; NEW-079 and NEW-087 stay deferred.

### 1. Root causes
| Failure | Cause | State |
|---|---|---|
| NEW-089, installer test | **Proven.** The test expected an unsigned program to pass the Mac's signature check | Corrected; Mac run needed |
| NEW-088, plug-in window crash | **Not proven.** Our log dropped the reason | Open; the preflight is built to settle it |
| NEW-090, tests that could pass without testing | **Proven**, by ChatGPT's review and by running each section alone | Corrected; shown on Linux |

**The best explanation for NEW-088.** When macOS observes a window, it swaps in a class of its own and keeps private data with it. The A8 correction made another class on top of that one, without the data, so macOS could read memory that isn't its own. That would fail only now and then, which fits: many windows opened safely before the crash. It is reasoning from how macOS is known to work, not a measurement.

### 2. What was corrected
- **Window code:** a window's class is never changed. JUCE's one window class gets the two minimise requests, only if it has none of its own; windows without a "put away" get exactly what would have answered before, any class in between included.
  - *Checked by reading JUCE 8.0.4:* it makes this class itself, once, has no minimise methods, and clears its link to the window before closing it. The "put away" is owned by the window and goes with it. If the plug-in's window has gone meanwhile, nothing is called.
  - *Remaining risk:* the app's own window shares the class, so its minimising goes through this code too. The probe checks that.
- **Installer test:** the test also runs from inside a signed app, with macOS's own `codesign` and `hdiutil`. A valid app must be accepted. Changed, unsigned, signed-again and broken ones must be refused, with the verified installer kept before still whole. The app's rules are not loosened.
- **Test program:** one list of sections. Unknown names, empty runs, sections without checks, early ends and time-outs all fail.
- **Crashes:** every macOS exception is printed when it is raised, with name, reason and stack, even one the system swallows, and it fails the section. The last 16 plug-in window operations are printed, and macOS's own crash report is kept.
- **Isolation:** `run_sections.py` runs each section in its own process. After an exception that process ends; nothing after it is trusted.

### 3. The Mac preflight (.github/workflows/mac-preflight.yml)
GitHub-hosted, Apple Silicon, test programs only: no app, signing or package. It runs only for a commit marked `[mac preflight]` on an integration branch.

1. **The window code on its own**, about a minute: the failed run's version for evidence, then the new one, which must pass. 300 windows, three times each.
2. **Installer checks**, bare and from a signed app.
3. **Plug-in window sections** (the five named, and three beside them): each alone three times, then all in one process five times.
4. **The whole interface test**, in one process and then section by section. This covers everything that has never run on a Mac.
5. **The failed run's window code put back**, up to the point of the crash, up to three times. If only that version crashes, the cause is shown. This is evidence and never decides the result.

Logs, crash reports and stacks are kept for 60 days, and the important parts are printed in the log.

### 4. The delivery build (build.yml; diff in the evidence folder)
| Before | Now |
|---|---|
| Any integration push could start it | Starts only from sources that passed the preflight on that branch; otherwise ends in seconds |
| Compile, engine tests, sign, package, **upload**, then GUI tests | Compile, engine and installer tests, **GUI tests**, sign, start the app, package, verify the DMG, upload |
| "Check the app starts" never started it | The signed app, and the one taken out of the DMG, must each run for 25 seconds |
| Everything compiled again each time | Unchanged files come from a compiler cache |

**Limit of the reuse:** the GUI test program needs a JUCE setting the shipped app doesn't have, so its files can't be shared with the app. They are shared between the preflight and the delivery build. The link-time optimisation of each program is still done every time.

Windows keeps its order of steps: its package is still uploaded before its GUI checks. Not in this instruction, so not changed.

### 5. Evidence so far (Linux only)
| Check | Result |
|---|---|
| ui2_test, one process | 2,266 / 2,266 |
| Each of the 70 sections alone | 69 passed at first; pw6Shots made no checks. Given one, it passes |
| Planted failures: unknown name, no name, exception, no checks, crash, abort, terminate | All 7 caught |
| files.project | Passed |
| Workflows and scripts | Linted (actionlint, shellcheck) |
| New Mac code | Syntax only, against stand-in headers |

The engine and the app's other sources haven't changed since section 10, so those suites were not repeated.

### 6. Outstanding, all on the Mac
The probe; both installer runs; the plug-in window sections (with pw7NativeMinimise: yellow button, Cmd+M, full screen); every section after `editorPresentation`; NEW-075, A8, D3, NEW-085; the real start of the app and of the DMG's copy. The new workflow itself has never run, so its first run may show a fault of its own. The runner can't show real vendor plug-ins or the studio.

### 7. The shortest credible route to the DMG
1. ChatGPT looks at `a75bdad`.
2. Jamie approves **one preflight** on `integration/pw7-mac-r2`: about 35 to 45 minutes the first time, about 25 once cached. If the window code is at fault, step 1 says so in the first few minutes.
3. Anything found is corrected, and only the preflight is repeated, each time with approval.
4. When it passes, ChatGPT reviews readiness and Jamie approves **one delivery build**: about 45 to 60 minutes.
5. Jamie gets the DMG, SHA-256, run link and section 7's checklist.

These times are estimates; the first run gives real ones. **Cost:** the repository is public, and GitHub's record for run 51931947410 shows 0 billable minutes on every platform.

Evidence: docs/engineering/evidence/pw7_reliability_2026-12-26/. **Fallback:** the PW.6 DMG, run 51800112596, until 25 Mar 2027.

## 12. The first Mac preflight (26 Dec 2026, 13:05 to 14:26 UTC)
Authorised by docs/tasks/PW7_BUILD_RECOVERY_2026-12-26.md. **[Run 51951890448](https://github.com/TwistedGenetics/Paula-s-Revenge/actions/runs/51951890448) did NOT pass. The delivery build was not started. There is no DMG.** Source `284e5ee`, branch `integration/pw7-mac-r2`.

### ChatGPT's two corrections, done before the run
- **Stale programs:** each program is deleted before it is built, checked for which window code it holds, and followed by its SHA-256. If the old window code doesn't compile, the reproduction is called unavailable. Only a crash or exception in the same section counts as the same failure.
- **Revision integrity:** `tools/ci/build_identity.sh` compares every tracked file except a short named list of records. The README, the manual and the TABLE help count, as they are built into the app. JUCE must be the pinned commit, unmodified. JUCE and ONNX Runtime must match the preflight's, file by file.

### Results on the Mac
| Step | Result |
|---|---|
| **This window code on its own**, 300 windows, three times | **Passed** |
| The failed run's window code on its own | Ended after 5 seconds for all three tries; the new code took 64. That looks like a crash, but **the log is lost, so it proves nothing** |
| Compile the project and interface tests (Apple Silicon) | Passed |
| Project files, compatibility and installers | **FAILED** |
| The runner's own controls | Passed |
| **Plug-in window sections**: eight sections, each alone three times, then together five times | **Passed**, the crashed section and pw7NativeMinimise included |
| The whole interface test | **NOT FINISHED**: no result when the job hit its 75-minute limit |
| The failed run's window code in the interface test | NOT RUN |

GitHub's machine never handed its log back, and the evidence was to be uploaded at the end, so only the steps' results survive.

### Causes
1. **Installers: a fault in the new test, reproduced on Linux.** The ZIP the test makes of its signed app left out the `.app` folder, so the app correctly said "it isn't the app that is running". Corrected; it passes in the same simulation. As the Mac's log is lost, a second fault in that step can't be ruled out.
2. **The whole test: cause NOT known.** The section limits should have ended a stuck test after 35 minutes, and GitHub's cancel should have ended the step. Neither got an answer, so the machine itself seems to have stopped responding. The sections after `modv4Map` that are new since PW.6 had never run on a Mac.
3. **Losing the evidence: a fault in my workflow's design**: one long job, with the upload at its end.

**NEW-088:** the new window code has now passed on a real Mac wherever it was tried. The original cause is still not proven.

### Corrected since (`1d5d8ce`)
- The programs are compiled once, then tested in six short jobs, each on its own machine. One lost machine loses one part.
- Each job posts what it is doing every 30 seconds, with memory and disk, to the commit. That survives a lost machine.
- A test is ended if it takes over 3 GB, fills the disk, floods its log or says nothing for 4 minutes, and what it was doing is recorded.
- A report job on Linux prints everything the Macs left.
- The workflow's own scripts were tried on Linux: a pass, a crash and an ordinary failure. Ten planted failures are all caught.

No check was removed or loosened, and the app is unchanged since `284e5ee`.

**Next:** one more preflight, then the delivery build only if it passes. About 25 to 35 minutes, as the compiled files are kept. The authorised preflight has been used, so this needs Jamie's approval.

Evidence: docs/engineering/evidence/pw7_preflight_2026-12-26/. **Fallback:** the PW.6 DMG, run 51800112596, until 25 Mar 2027.

## 13. The second Mac preflight (26 Dec 2026, 14:54 to 15:08 UTC): the crash's cause shown
Authorised by Jamie at 14:53 (one preflight, then one delivery build if it passes). **[Run 51964168506](https://github.com/TwistedGenetics/Paula-s-Revenge/actions/runs/51964168506) did NOT pass. The delivery build was not started. There is no DMG.** Source `1d5d8ce`.

| Step on the Mac | Result |
|---|---|
| This window code on its own, 300 windows, three times | **Passed**, no exceptions |
| **The failed run's window code on its own** | **Crashed on the first window, three times out of three** |
| Project files and compatibility (files.project, files.robustness) | **Passed** |
| Installers from a signed app, by macOS's own codesign and hdiutil | **Passed**, 188 / 188: valid accepted; changed, unsigned, signed-again and broken refused; the verified one kept |
| Compile the interface test | Passed; 98% of files came from the cache |
| The runner's own controls | **FAILED**, 10 of 11: the memory control |
| The interface tests | NOT RUN: they wait for the controls |

### NEW-088: what the old code did wrong
`NSRangeException: Cannot remove an observer <NSKVOForwarder> for the key path "_windowLayerContext" from <PrvPutAway_...> because it is not registered as an observer`, raised in `-[NSWindow dealloc]`.

macOS observes its own windows. The A8 correction changed the class of a window already being observed, so when the window closed macOS couldn't find its own observer, and threw. **Shown on a real Mac with the exact file from the failed run.** The new code never changes a window's class and passes the same test.

**Still an inference:** that this is the exception that ended run 51931947410. It fits (an uncaught non-C++ exception around closing a plug-in window), but that log didn't record the reason. The interface test with the old code has not run yet.

### Why the preflight stopped
A fault in my test tool, not the app. The new memory limit read a program's resident size, which leaves out what a Mac compresses. The planted program grew unseen until macOS killed it. It was never passed, but it was named a crash, so the control failed.

**Corrected (`4667e20`):** memory is read as macOS counts it. A program killed by the system is named so. The planted run stops at 5 GB. Linux: all controls caught, ui2_test 2,266 / 2,266. The Mac's memory reading itself can only be proven on a Mac; if it fails there, the system's own kill still counts as caught and never as a pass.

### Outstanding on the Mac
The whole interface test (NEW-091, cause not known) and everything in section 11.6 that depends on it, then the delivery build's own gates. NEW-089 is now confirmed natively.

**Next:** another preflight, about 25 minutes, then the delivery build if it passes. Needs Jamie's approval, as the approved run has been used.

## 14. The third Mac preflight (26 Dec 2026, 15:40 to 16:36 UTC)
Authorised by docs/tasks/PW7_FINAL_RECOVERY_2026-12-26.md. **[Run 51969622419](https://github.com/TwistedGenetics/Paula-s-Revenge/actions/runs/51969622419) did NOT pass. No delivery build. No DMG.** Source `3ed6e0c`.

**Both workflow corrections were in first:** the delivery build now chooses a preflight by its jobs, artifacts, test evidence and build identity (`tools/ci/select_preflight.sh`), and a dependency mismatch ends it before compiling (`build_identity.sh match`; ChatGPT was right, `diff ... && echo` did not stop). 44 checks, mostly refusals, in `tools/ci/test_ci_gates.sh`; passed on Linux and on the Mac. The memory control is 400 MB against a 200 MB limit.

| Part | Result on the Mac |
|---|---|
| Window code, project files, installers, compile, all 12 runner controls | Passed |
| Plug-in windows: 8 sections, 3 times alone, 5 times together | Passed |
| Sections alone, shares 1 and 2: 47 sections | Passed |
| **The whole interface test, finished on a Mac for the first time since PW.6** | **2,294 / 2,297** |
| Sections alone, share 3 | **No result: the machine froze** as nativeEditors started |
| The launch check's own test | **Failed:** its test program did not link |

| Failure | Cause | Correction (`e435081`) |
|---|---|---|
| POLAR's full paint at 3840 x 2160: 51.4 ms, limit 49.0 | Real, from PW.7: names looked up and characters shaped again for every cell | Looked up and shaped once a paint. Linux: 33.9 to 24.3 ms. Looks the same |
| SOLO not LOOP's width at 1440 x 940 | Real, one pixel: the width followed the word | SOLO takes LOOP's width |
| Focus sweep, LIVE: the cursor moved after 1 | The test (NEW-075's race, one step earlier): the pad launched its block and FOLLOW took the cursor | FOLLOW off for that page, so any move is a leak |
| Launch check's test program | My script fed one input to two compilers | Built from a file |
| The frozen machine (NEW-091) | **Not known.** The whole machine stopped, not only the test. nativeEditors passed all nine other times in this run | It ran nine times over; now once in each of two jobs |

Linux at `e435081`: ui2_test 2,266 / 2,266; the changed sections three times; engine suites passed except engine.all and beta.journeys, not repeated (no engine source changed). **Native NOT RUN for these corrections.**

**Risk that remains:** a frozen machine can stop a preflight or the delivery build whatever the code does.

**Next:** one more preflight, then the delivery build if it passes. Needs Jamie's approval.

## 15. The fourth Mac preflight (26 Dec 2026, 17:22 to 18:17 UTC): the "frozen machine" explained
**[Run 51981937420](https://github.com/TwistedGenetics/Paula-s-Revenge/actions/runs/51981937420) did NOT pass. No delivery build. No DMG.** Source `e435081`. The infrastructure retry was not used: this is a fault in our tests, not GitHub's.

| Part | Result on the Mac |
|---|---|
| Compile, window code, installers, project files, delivery gates, launch check, runner controls | **Passed** |
| Plug-in windows | **Passed** |
| **The whole interface test in one process** (the delivery build's own gate) | **Passed, 2,297 / 2,297** |
| Sections alone, share 1 | 20 / 21: paint time at 3840 x 2160 (59.3 / 50.0 ms, limit 49.6) |
| Sections alone, share 2 | 20 / 21: CP15's group keys, at two sizes |
| Sections alone, share 3 | No result: the machine choked |

**One cause, reproduced on Linux (NEW-091).** The app looks at plug-ins in a helper copy of the program it runs in. In the test program, that copy ran the whole test again, which started more. With two plug-ins installed on Linux, one section left nine extra test programs running after it ended. Linux had none installed, so it never showed; a Mac always has Apple's. The app itself handles its helper correctly. The progress lines show the Mac slowing from that section onwards in this run and the one before; the first preflight's stall fits but left no log.

**It explains the share that never finished, and probably the other two:** a shared machine measured slow, and a click checked after a fixed 2 ms (NEW-042). MUTATOR's paint, unchanged, measured 38.5 ms in one run and 59.3 in the next.

**Corrected (`9af4158`, tests only; the app is unchanged since `e435081`):** a helper copy of a test program ends at once; 36 clicks and one background load are waited for; the paint time is the middle of its paints, not their mean. The limit is unchanged.

**Linux, now with plug-ins installed:** nothing left running; whole test 2,266 / 2,266; all 70 sections alone under heavy load; the timing-prone ones again under heavier load, 32 / 32.

**Next:** a preflight of `9af4158`, then the delivery build if it passes. Needs Jamie's approval, as the source has changed.

## 16. Delivered: the PW.7 DMG (26 Dec 2026, 20:13 UTC)
Authorised by Jamie at 18:34. **1.01.0-beta.3.1-pw.7**, commit `a364082aba2cf153f9007785b6e7f854aa88e638` (`integration/pw7-mac-r2`); the app's source is unchanged since `e435081`.

- **Preflight [51990834841](https://github.com/TwistedGenetics/Paula-s-Revenge/actions/runs/51990834841) PASSED**, every mandatory job: whole interface test 2,297 / 2,297; 62 sections alone; eight plug-in window sections alone and together; installers from a signed app 188 / 188; window code 900 windows. **No test program was left running in any job:** NEW-091 confirmed natively.
- **Delivery [51993812106](https://github.com/TwistedGenetics/Paula-s-Revenge/actions/runs/51993812106) PASSED every macOS gate**, 72 minutes, 0 billable: the same build-relevant files (917) and dependencies as the preflight; engine 21 / 21 (heritage included); profiles 15 / 15; interface test 2,297 / 2,297; signature whole; Apple Silicon and Intel; the app, and the one taken out of the DMG, each started and ran for 25 seconds as Apple Silicon; the DMG verified, mounted, its app identical to the one tested.
- **DMG:** artifact 17933675500, 64,150,533 bytes, SHA-256 `d6cef88419da52888d5a1cb396ebea2831a63a99f588c25edce942217d035a59`, on GitHub until 26 Mar 2027.
- **Checklist:** PW7_OWNER_CHECKLIST.md.

**Not proven:** real vendor plug-ins, a second display, external drives, iCloud on a real account, real audio hardware, how it feels in the studio. The Intel half was built but not run. Signed ad hoc, so macOS asks the first time. **Open:** NEW-087 (FOCUS at 1024 x 700), NEW-079 (CHOPPAGE), both deferred by the owner. Owner-reported A2, A8, A9 and D3 stay open until Jamie confirms them.

Not merged to main, not a release. PW.6 (run 51800112596) stays available until 25 Mar 2027.
