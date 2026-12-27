# PW.8 review corrections — E01-E05, R01-R04 (27 Dec 2026)

**For ChatGPT's independent review, then Jamie's build decision. Linux only: nothing here has run on a Mac, and no Mac build was started.** Instruction: docs/tasks/PW8_REVIEW_CONTINUATION_2026-12-27.md. It adds to PW8_REPORT.md.

**Source:** `pw/pw8-polar`, code `ac2e66d`, `1.01.0-beta.3.1-pw.8`. **PW.7 fallback:** untouched (run 51993812106, artifact 17933675500, until 26 Mar 2027).

## 1. Results
| | Result | Check |
|---|---|---|
| E01 BLOCK arrows | **Cause found, corrected** | pw8rBlock |
| E02 meters | **Real fault, corrected** | pw8rMeters |
| E03 Collect All & Save | Self-contained; format unchanged; now explained in the app | tools/ci/restore_test.py |
| E04 transport after REDO | Done, POLAR | pw8rTransport |
| E05 owner's results | Recorded | registers |
| R01 FREE DRAW, SNAP off | **Real fault, corrected** | pw8rDraw |
| R02 NEW-050 | **Cause found**; reduced, not gone; Linux only | pw8rWindow |
| R03 mixer, 0-8 effects | No fault found | pw8rMixer |
| R04 DRAW settings | Kept in the app's settings, never the song | pw8rDraw |

## 2. E01: why the BLOCK arrows kept failing
It happened in **BLOCK play with FOLLOW on**, which is the default. The arrow picked the next block and it took over on time. But what you hear comes slightly after what the engine does. In that gap FOLLOW went back to the block still being heard, and the app took that as a new pick and lined the old block up again. The two blocks then took turns, and the arrows seemed dead.

The keys always arrived. The earlier tests pressed them but never let playback reach the change of block. Now the view stays on the block that has taken over, and FOLLOW never picks a block.

Tested stopped, in BLOCK play and in SONG play, with the sound 0, 1024 and 9600 samples late. The new check failed before the correction. The real app was also driven with real mouse and key events, stopped only, as there is no sound card here. **I can't be certain it is the case Jamie met:** his report doesn't say whether anything was playing. In a song with one block the arrows have nowhere to go, and say so.

## 3. E02: the meters
The track was measured after its fader. The MASTER and the top bar were measured **after the output's safety limiter**, which holds the sound just under 0 dB, so they could never show an overload. **My PW.7 answer to A9 ("no fault was found") was wrong:** that test read a point inside the engine, not the meters.

Steady tone, full level, in dB:

| Track fader | Master fader | MONITOR | Track | MASTER and top bar, before | Now | Sent out, before MONITOR's own cut |
|---|---|---|---|---|---|---|
| +6 | 0 | 100 % | +1.6 | **-0.9** | **+1.6** | -0.9 |
| 0 | 0 | 100 % | -4.4 | -4.4 | -4.4 | -4.4 |
| +6 | -6 | 100 % | +1.6 | -4.4 | -4.4 | -4.4 |
| +6 | 0 | 20 % | +1.6 | -0.9 | +1.6 | -0.9 |

- 15 settings at three levels: the largest difference is now **0.000 dB** with 8CH GRIT off. With it on (the default) quiet sounds differ by up to 0.58 dB, because it really does round the mix to 8 bits. All: evidence/pw8_review_2026-12-27/meters.txt.
- All meters show peaks, on one scale, with one fall and hold. Pan and stereo width come before the track's meter.
- **For review:** the MASTER and top bar now show the master as it leaves its fader, before the Amiga / Akai output filter and the limiter. Red there means the limiter is working. While a LIVE effect is held they show what leaves it, as before.
- The sound is the same: only the place measured moved. MONITOR changes no meter, and exports are the same at 100, 30 and 0 % (existing check, passed).

## 4. E03: where the samples are
**Inside the files.** The .prv holds the sound of every sample the song plays. Each .prvi holds one instrument with its sample. So no loose WAVs are needed. To have the WAVs as well, turn on the original samples in the dialogue.

Independent restore: three WAVs collected, the archive moved, **the samples' folder deleted**, and the archive opened by another run of the program with another home folder. It plays the same, sample for sample, and so do the .prvi files alone. Python's own ZIP and WAV readers found all 22,050 samples of each WAV in both files. The app's message, the archive's READ ME and the manual now say this. The format is unchanged.

Not in an archive: other makers' plug-ins and their sample libraries. They are listed.

## 5. R01: FREE DRAW
With SNAP off, points went to 63 hidden steps. Now every point is a place the hand really was. Places that add less than about a pixel are left out, so a stroke leaves room to edit (24 points in the test, not 64). Points outside the stretch drawn never move, also when the shape is full. Undo, redo, bends, and the curve after saving and opening are the same. The control check catches both SNAP's grid and the old hidden one.

## 6. R02: NEW-050
**Not test timing.** I first thought so, but a window found wrong was still wrong 5 seconds later. Paula asks for the right place every time. On Linux's X11 a window first exists at JUCE's starting size, 128 x 128 in the corner, and under load a late message about that one was sent back as a move.

On Linux the window is now made with its editor and place already set. Under deliberate overload: **53 of 720 wrong before, 2 of 720 after.** The last two come from inside JUCE's X11 code, which I haven't changed. NEW-050 stays open. Mac and Windows code is unchanged. It has never been seen on a Mac, and it isn't Jamie's minimise / black screen fault. No assertion was weakened.

## 7. R03: the mixer
Tracks, groups, SEND A, SEND B and MASTER with 0 to 8 effects; 30 views at each of five sizes. Nothing moves by a pixel and every control can be reached. Fader travel with MODULATION shut:

| Window | COMPACT | FULL | FADERS |
|---|---|---|---|
| 1024 x 700 | 99 px | 99 | 279 |
| 1280 x 800 | 123 | 99 | 367 |
| 1440 x 940 | 179 | 141 | 454 |
| 2056 x 1224 | 394 | 266 | 717 |

At 1024 x 700 with MODULATION open a fader is a little taller than what shows, so it is reached by scrolling.

## 8. E05: recorded, not to be tested again
LEARN cancel PASS. POLAR's look and navigation PASS, subject to PW.8. Mixer modulation dock PASS. Collect All & Save PASS, subject to E03. Plug-in minimise appears fixed.

## 9. Regression (Linux)
| Check | Result |
|---|---|
| Interface suite, all sections | **2331 / 2331**, first run (19 new checks) |
| Engine, file, profile and heritage suites | 44 / 45, then the 45th. `app.mf007taps` failed because my new meter test had left MONITOR, a saved app setting, at 20 %. The test now puts it back, and the check passes, 3 of 3. No app fault |
| Clang / FMA, engine suites | 21 / 21 |
| Heritage renders | 152 / 152 |
| Address and undefined-behaviour checks, the changed parts | No reports; 41 / 41 |
| The new sections under the Mac runner's display rules, simulated | All pass; not a Mac result |
| Controls | E01's check failed before the correction. E02, R01: the old behaviour is still caught in every run. E03: other sound isn't found |
| Other skins (0, 5, 11, 14, 21) | 200 pictures, PW.7 and PW.8 both freshly built: none differ |

**Correction to PW8_REPORT.md:** its "160 pictures, none differ" was made with a program built before PW.8, so it proved nothing. The line above replaces it.

## 10. Limits
- **Native macOS: one preflight, not passed** (section 12). No DMG exists.
- Audio engine: the meters' measuring point only. `SongFile.cpp` is unchanged and no song data is new. `PluginHost.cpp` changes on Linux only.
- E01 and E02 need Jamie's confirmation on his own project.

## 11. Recommendation
Ready for ChatGPT's review. Then, with Jamie's approval, one Mac preflight and, only if it passes, one DMG build.

## 12. First Mac preflight: NOT PASSED (27 Dec 2026, 10:59)
Jamie approved the build at 10:44, before ChatGPT's review. Run 52098351126, `integration/pw8-mac`, code `24f3e2c` (= `ac2e66d` with one test corrected: it would have failed on a Mac only). 32 minutes. **The delivery build was not started.**

| Part | Result on the Mac (Apple Silicon) |
|---|---|
| Compile, window code, project files, signed installers | Passed |
| Plug-in windows, alone and together | 128 / 128 twice |
| Every other section on its own, three machines | 507, 829 and 898: all passed, E01-E04 and R01-R04 included |
| **The whole test in one go** | **2355 / 2362: 7 failed** |

All seven are in the smallest window (1024 x 700), in DRAW and in loading from the slots. In most of them a single key's press never arrived. The same checks passed on their own on another Mac in the same run. On a Mac a press is lost when any other window is over that spot, also another program's. That fits, but **the log didn't say what was there, so the cause isn't proven** (NEW-093). The whole test passes on Linux with the Mac display's rules too (2331 / 2331).

**Corrected in section 13:** the explanation above (another program's window) is not what the evidence shows.

## 13. NEW-093 corrected; build reliability (27 Dec 2026, owner's instruction of 12:10)
**The cause given here was wrong: see section 14.** Kept as it was written before the run.

**Cause: a fault in our test window, not in Paula.** The test made the smallest window 1024 x 700. The app doesn't go below 1280 wide, so macOS stretched it. JUCE asks macOS which window is under every press, and past the window's first outline the answer was no. Every lost press was in the stretched part; none of the ones before it was lost.

**Evidence:** putting only that rule on Linux gives the same seven failures, word for word, and no others. It is strong evidence, **not yet proof on a Mac**: that is the next preflight.

| Correction (tests only; the app's code is unchanged) | Check |
|---|---|
| The test window is made at the size it will have, and used once macOS answers for all of it | pw8Draw 22 / 22, pw8Inserts 13 / 13 under the Mac's rules |
| The step that raised the test window above everything is **removed**. No window is raised, moved or got round, so there is no level to put back. A covered press is lost, names every window there, and fails | pw8rCovered: one of Paula's own windows over the button |
| The old behaviour kept as a planted control (`UI2_PLANT_STRETCHED=1`) | The seven failures come back: 21 / 22 and 7 / 13 |
| Every section starts from and leaves the settings the run began with | The meter test's MONITOR 20% can't reach the next program |

**NEW-050** stays open: late placing of a new window under load, on Linux's window system only, 2 of 720 left from 53. The correction is compiled for Linux only, so macOS is unaffected. JUCE is not changed.

**Policy, past failures and the readiness checklist:** CLAUDE.md, GOVERNANCE.md, BUILD_RELIABILITY.md.

**Whole interface test on Linux:** 2332 / 2332, normally and under the Mac display's rules.
The first run under the Mac's rules failed one check (PW6-A8, 2331 / 2332). It was looked into, not just run again: 1 of 10 repeats failed, the reopened window reported 1 x 20 screen pixels away, which is Linux's own window frame counted twice at half scale (NEW-050's family). The check now says what is wrong and measures in screen pixels **on Linux only**; its limits on the Mac are the same. Then 16 of 16, and the whole test.

### Readiness checklist (BUILD_RELIABILITY.md part 2), before the replacement preflight
| | Answer |
|---|---|
| 1 Compile | The changed test files pass Clang. The Mac-only file lost two functions and gained nothing; compiled first in the preflight |
| 2 Native windows | Made at their final size; no levels raised |
| 3 Keyboard and mouse | 2332 / 2332 twice. The Cmd / Ctrl difference in pw8Keys was corrected before the first preflight |
| 4 Small displays | 2332 / 2332 at 1024 x 681 |
| 5 Isolation | Changed sections alone and together |
| 6 Settings and state | Put back after every section |
| 7 Dependencies | JUCE 8.0.4 and ORT unchanged |
| 8 Signing and packaging | build.yml unchanged since PW.7's build passed; gate controls pass |
| 9 Build identity | Read from the preflight; the delivery build refuses anything else |
| 10 Past failures | Every line covered; none recurred |
| 11 Delivery-only steps | Engine suites: app code unchanged since ctest and Clang / FMA (21 / 21). Page pictures run at three sizes. The Intel half compiles only in the delivery build |

## 14. The replacement preflight: NOT PASSED (27 Dec 2026, 13:01 to 13:28)
Run 52112416239, `integration/pw8-mac` `2965bf6`, code `77113db`. 27 minutes. **Stopped there: no delivery build, no DMG, no retry.** Evidence: evidence/pw8_mac_2026-12-27/.

| Part | Result on the Mac |
|---|---|
| Compile, window code (300 windows, three times), project files, signed installers, delivery gates, launch check | Passed |
| Plug-in windows, alone and together | 128 / 128 twice |
| Every other section on its own, three machines | 846, 875 and 514: all passed |
| **The whole test in one go** | **2355 / 2363: 8 failed** |

### Seven: the same seven as this morning (NEW-093)
**Cause, now from the Mac's own log:** macOS had the test window 1280 x 800 at full size, on a display 1024 wide. Every lost press lay past the display's right edge, where nothing can be clicked. The test shrinks a window that doesn't fit, but it decided that from the 1024 x 700 it asked for, before macOS held the window to Paula's smallest size.
**Why it got through:** on machines with less free height the window was halved for its height, and passed. Linux imitated only that height. At 743 Linux gives the same seven failures at the same places.
**My mistake:** section 13's explanation gave the same seven failures too, so I took it as the cause. It wasn't.
**Corrected, tests only:** the final size first, then the scale. Passes at three display heights; the old way still fails as a planted control.

### One: a paint time (NEW-094)
MUTATOR's look, not POLAR, took 46.2 ms to draw a 3840 x 2160 window; the limit is 43.9. POLAR took 29.0. The same check passed on another Mac in the same run and in the two whole tests before it, with the same app code. Cause not established. The limit stays. A failure now prints every single paint. **It could fail another preflight.**

### Linux after the correction (tests only; the app's code is unchanged)
The whole interface test, 2332 / 2332: normally, and at Mac display heights 681 and 743. The first run at 743 failed one check, the control pw8rCovered: its own covering window was aimed at where the app's window had been, 20 pixels off after X reported the frame (NEW-050's family). It failed in 14 of 25 repeats; it now follows the window's real place and says where both are: 50 of 50, then the whole test again.

**Next:** one more preflight (about 27 minutes) needs Jamie's approval, then the DMG (about 75) if it passes. Open risk: NEW-094.

## 15. POLAR only; ready for the replacement preflight (27 Dec 2026, owner's decision of 14:37)
Instruction: docs/tasks/PW8_POLAR_ONLY_AND_DELIVERY_2026-12-27.md.

| Done | Check |
|---|---|
| **POLAR is the only look.** The skin key, the Skin menus and Cmd+K's SKIN lines are gone; CRT stays | New section polarOnly, 7 checks: none offered anywhere; asked for by number, still POLAR |
| **Old settings open in POLAR**, saved in any of the 25 looks or with a number no version had | The same notes, sequence, place and CRT; saved again and reopened the same |
| **POLAR frozen** | Pictures of 18 pages at two sizes, before and after: only the footer differs, where the keys after the skin key moved left |
| The other skins' code stays, shut out; only tests can let it in | Control: MUTATOR shows only when let in |
| **Original instrument panels archived**: 117 pictures, the source, commit `0e20fec` | docs/design/legacy-instruments/ |
| Validation levels, POLAR-only policy, roadmap | CLAUDE.md, GOVERNANCE.md, BUILD_RELIABILITY.md, ROADMAP.md |
| HELP and the manual's addendum say POLAR only | The PDF manual still shows the old skins (known limitation; its renewal is on the roadmap) |

**NEW-094, by the owner's decision outside this beta:** MUTATOR's 46.2 ms against 43.9 **failed** and stays recorded so. The limit is the same. It is still measured and printed (EXTENDED), never as a pass. POLAR is judged by
that limit in its own check.

**Linux:** whole interface test 2339 / 2339, three times: normally and at Mac display heights 743 and 681. Old window scaling as a control: 21 / 22 and 7 / 13, so it is caught. App and project suites 22 of 23;
the one, app.processor, passed 9 of 9 idle after that. With two other programs using both cores it failed 1 of 4 on a clock check (opening a project made the audio wait 4.0 ms, limit 2.0; PR-AUD-018, NEW-026's kind),
in code this package doesn't touch. That first failure's own text was overwritten, so that it was the same check is likely, not shown. Limit unchanged. Engine and heritage suites not repeated: no engine source changed
since 21 / 21 and 152 / 152.

## 16. DELIVERED for studio testing (27 Dec 2026)
**1.01.0-beta.3.1-pw.8**, code `f1d1951`, built from `88cf73d` (`integration/pw8-mac`). An owner-testing candidate: not accepted, not merged, not a release.

| Mac gate | Result |
|---|---|
| Preflight 52135864162 (31 min) | Passed: whole test 2370 / 2370; windows 128 twice; other sections alone 845, 878, 519 |
| Delivery run 52139830015 (65 min): same files as the preflight | Yes, all 924 build-relevant files |
| Engine, DSP, project, save / restore, heritage | 21 / 21 suites (heritage.baseline and app.processor among them) |
| Installers, signed | 188 checks, 0 failed |
| Profile (locks, deadlines) | 15 / 15 |
| Interface, plug-in hosting, POLAR | 2370 / 2370. NOT RUN: another display (one display there) |
| App started, signed | Running after 25 s; also the copy taken from the disk image. Both on Apple Silicon; the Intel half is built, not run |
| Disk image | Checksum valid |

- **DMG:** artifact 17990712857 (until 27 Mar 2027), 64,361,864 bytes, SHA-256 `7a5eee5c98c69c5b3b6686aac736e9cf48bc305ecbc305118f5df82c9eb92a98`. The checksum is the Mac's, from the log; the artifact was not downloaded here.
- **NEW-093:** the seven checks pass on the Mac, three times, one of them on a display 743 high, the case that failed. Corrected.
- **NEW-094 (extended, not judged):** MUTATOR at 3840 x 2160 was over its limit in all three measurements today (48.9 against 46.7, 44.3 against 37.8, 46.5 against 43.7). So it is that slow on a Mac, not a passing moment.
- **Known limitations:** ad-hoc signed, not notarised (the first opening needs Open Anyway) · Intel not run · the PDF manual still shows the old skins · NEW-050, Linux only · owner confirmation of every PW.8 item pending.
- **Fallback:** PW.7, run 51993812106.
- **After studio acceptance:** the retired skins' code is removed, as its own task.

