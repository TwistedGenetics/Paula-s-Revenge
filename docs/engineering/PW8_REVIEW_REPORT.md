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

Corrected since, in the tests only: a lost press names the window over it. The test window rises above another program's window. If the window is one of Paula's own, the check still fails, because that would be a real fault. A new control proves that. The app's code is the same.
The whole test on this version, on Linux: **2332 / 2332**.
**Next:** one more preflight needs Jamie's approval: about 32 minutes, then about 70 to 75 for the DMG if it passes.
