# PW.7 — The approved POLAR interface, the WP3 review corrections and the PW.6 studio faults (26 Dec 2026)

**The authorised Mac build FAILED (26 Dec 2026): no DMG. Section 10 is the current state.**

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
