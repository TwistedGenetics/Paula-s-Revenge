# PW.9 corrections and delivery (28 Dec 2026)

Continues PW9_REPORT.md. Brief: docs/tasks/PW9_CORRECTIONS_AND_DELIVERY_2026-12-28.md (ChatGPT's review of `238a949`, with the owner's authorisation of one Mac preflight and one delivery build).
Version 1.01.0-beta.3.1-pw.9. Nothing of PW.9 was taken out; the audio engine's code is unchanged since `d71c4fb`.

## 1. E01: the copy kept before a save PW.8 can't open - corrected
- Cause: decided by the file's version number, and PW.8 writes v43 as well.
- Now by what the file needs. A v43 song without fades or reverb throws is copied, byte for byte and checked, before the first save that adds them. The status line names PW.8 and earlier.
- A copy that fails or differs stops the save; the song on the disk stays as it was. Later saves make no second copy. A v43 file too damaged to judge is copied as well.
- ui2_test `pw9Keep`, six cases. With the old code it fails: no copy.

## 2. E02: Copy to a new instrument - corrected

| Goes with the copy | Stays with the original only |
|---|---|
| The highlighted samples; the loop, slices, START / END inside them | Automation, modulators, its modulation bank, macros, knob assignments |
| Volume, OUT, envelopes, filter, EQ, TABLE | Phrases, layers |
| Its effects, each a new one with an identity of its own | |
| A hosted effect's settings as they are at that moment, read from the running plug-in | |

- ui2_test `pw9CopyFx`: a free slot before and after the original, two built-in effects and a hosted one, with a lane, a modulator, a macro and a knob on the original. All still name the original's effects; the copy is turned apart; saved,
  read, UNDO, REDO. With the old code it fails.

## 3. E03: colour schemes that can't be read - corrected
- Every pair of colours used together is checked again after every change, until all are right. A colour that is already readable isn't touched, and the palette itself is never rewritten.
- ui2_test `pw9Read` measures it itself: a dark, a light and a mixed palette with unreadable words, and 300 random ones. All 303 fail before adjustment and pass after. A separate run took 20,000.
- TG CHROMA's own 24 palettes: not one colour changed. Original POLAR afterwards: exact.

## 4. Serum's AU presets
**Found in Paula's code, and corrected. Not tested with Serum: it isn't on any test machine. Only Jamie's test can show that Serum is right.**

- On a preset change an Audio Unit reports every control it has. A VST3 reports only those that moved, and its values are read from a copy JUCE keeps; an Audio Unit's are asked of the plug-in one at a time.
- For each report Paula made the AUTOMATION list again, twice, and read every control's value each time only to count them. So the work grew with the square of the number of controls, on the window's thread.
- Now all that arrived since the last look is worked through once, with the last value of each control. The list follows a control moved by hand, not a preset. The count no longer reads any value.

| A model: 502 controls, 5 millionths of a second to read one | Before | After |
|---|---|---|
| Values read for one preset | 504,008 | 0 |
| The window stands still for | 3,062 ms | 0.1 ms |

- Unchanged: the audio thread, how plug-ins are loaded and their windows. The VST3 path gets the same shorter list work, as both use it. REC AUTO still writes the last value of all 502 controls (tested).
- On the Mac, one of Apple's own Audio Units (41 controls) was given back settings it already had and reported nothing. With its controls changed first (run 52297927988) it reported **all 41 controls together, in 82 reports**: the behaviour described above, seen natively in one of Apple's Audio Units.
- Another cause inside Serum's AU can't be ruled out. The diagnostics now say how many controls came together and how long Paula took, and when reading a plug-in's settings for UNDO is slow.

## 5. Owner feedback, reconciled (brief s6)
"Checked" is by the automated tests on this code. "Accepted" is only what Jamie has said himself.

| Item | Implemented | Checked | Accepted |
|---|---|---|---|
| BLOCK Up / Down | PW.7, PW.8 | pw7Faults, pw8rBlock | not yet |
| Meters agree; MONITOR apart | PW.7, PW.8 | pw7Faults, pw8rMeters | not yet |
| Collect All & Save: samples inside the .prv and .prvi | PW-WP3, explained in PW.8 | wp3Journeys, prv_project_test, restore with the samples' folder deleted | passed, subject to the explanation |
| Mixer strips and faders | PW.8 | pw8Mixer, pw8rMixer | not yet |
| DRAW grid, snap, bends | PW.8 | pw8Draw, pw8rDraw | not yet |
| Keyboard Shortcuts window | PW.8 | pw8Keys | not yet |
| Double-click an empty effect slot | PW.8 | pw8Inserts | not yet |
| Transport after REDO | PW.8 | pw8rTransport | not yet |
| BACK TO INSTRUMENT loses nothing | PW.9 | pw9Nav, 17 kinds of instrument | not yet |
| Colour schemes | PW.9 | pw9Scheme, pw9Files, pw9Read | not yet |

None was developed again. No PW.8 studio result has reached this session.

## 6. Roadmap work kept apart (brief s7)
Nothing of it is in this build. Per-track grids: PW9_PER_TRACK_GRID_REVIEW.md. Twisted Drum Lab: the proof of concept waits for Jamie. Animated logo: specified. Both in PW9_PREPARATION.md.

## 7. Linux checks on the final code (`0996a0d`)

| Check | Result |
|---|---|
| Interface suite, all sections, full display and the two Mac display heights (743, 681) | 2365 / 2365 each (on `58a6988`; `0996a0d` only changes comments and test titles, its four new sections rerun: 8 / 8) |
| Engine, file and project suites (ctest) | 30 / 30, engine.all and heritage 152 / 152 among them |
| The new tests on the old code | All three fail, as they should |
| 20 page pictures at 1440 x 940 against PW.8 | The menu's new line only |
| The app opens and stays open | Yes |
| Clang / FMA engine suites and the 300 songs | Not run again: no file under Source/engine changed since they passed |

## 8. Readiness (BUILD_RELIABILITY.md part 2)

| # | Evidence |
|---|---|
| 1 | All nine changed files through Clang 18: no errors. The one Mac-only test block compiled here against the VST3 format in the Audio Unit's place |
| 2 | Window code unchanged |
| 3, 4 | Full suite at the normal, 743 and 681 displays |
| 5 | Whole suite together; the changed sections alone |
| 6 | The new sections put colours, hooks and files back |
| 7 | JUCE 8.0.4 and ORT unchanged |
| 8, 9 | tools/ci/test_ci_gates.sh passed; workflows unchanged |
| 10 | Every line of part 1 covered: 743 and 681 displays, bounded waits, no program left running, paint budget in the suite |
| 11 | Delivery-only steps unaffected: no build file, engine code, launch or packaging change |
| 12 | The Audio Unit cause rests on Paula's and JUCE's code and a model. The preflight measures one of Apple's own Audio Units (no gate); Serum is Jamie's test |

## 9. The Mac preflight: NOT PASSED, on one check (28 Dec, 11:15 to 11:53)
Run 52283409038, `integration/pw9-mac`, code `0996a0d`. **The delivery build was not started and there is no DMG.** No second run was started.

| Part on the Mac (Apple Silicon) | Result |
|---|---|
| Compile, window code, project files | Passed (188 checks) |
| Plug-in windows, separately and together | Passed (128 and 128) |
| Interface suite, sections alone | 859 / 859, 880 / 880, 528 / 529 |
| Interface suite, whole | 2395 / 2396 |
| The three corrections and PB-034's tests | Passed |

The one check, in both places: after two colour schemes, Original POLAR must be pixel for pixel as before. Three pages weren't. **It is a fault in the test, not in the app (NEW-098):** parts of those pages change by themselves on a
Mac. RADIO was asking the internet for stations, the plug-in list was looking for plug-ins, and the spectrum had not had its first reading. This Linux machine has neither internet nor plug-ins.

- The spectrum's difference is reproduced here to the pixel: 386, 858, 1018 x 2. RADIO's is at the same line. The plug-in line is read from the code and its place on the page, not reproduced.
- What else could give the same: colours left over from a scheme. Ruled out for the spectrum: its marks came back in their exact colour, only the gaps between them differ. No other part of 17 pages differs.
- Corrected in the test only. The app's code is still `0996a0d`'s. With the moving parts put back, the test fails as on the Mac.

## 10. Recovery (owner, 28 Dec, 12:31; docs/tasks/PW9_RECOVERY_AND_DELIVERY_2026-12-28.md)
Tests and policy only (`03a48c9`); Source, README, the manual and the build files are those of `0996a0d`.
- Fixtures: a station and a plug-in of the test's own; the spectrum's first reading waited for; three pictures with nothing done in between before anything is compared.
- What still moves is left out and said as a diagnostic, never called passed. The rest is compared exactly, and the 89 colours are also checked without a picture.
- Controls: one colour a shade wrong is seen on all 17 pages; the Mac's own failure is given again by UI2_PLANT_MOVING=1; content that changes all the same (=live) is a diagnostic only.
- Linux: 2366 / 2366 at the 743 display, all 17 pages judged.

## 11. The replacement preflight: NOT PASSED, on three other checks (28 Dec, 12:46 to 13:16)
Run 52297927988. **The delivery build was not started; there is no DMG.** The authorised run is used, and no other was started.

| Part on the Mac | Result |
|---|---|
| Compile, window code, project files | Passed (188) |
| Plug-in windows, separately and together | Passed (128, 128) |
| Interface suite, sections alone | 859 / 859, 880 / 880, 530 / 530 |
| Interface suite, whole | 2394 / 2397 |
| NEW-098's correction | Passed, whole and alone |

The three (NEW-099) belong to the old DETACH view, which the app no longer uses. They read a macOS notice ("unobscured") once, 150 ms after a window opened. The same three passed in this run's two other jobs. The
window was shown, on the right space and in front of the app. The notice being late on a slow machine is the likely cause; it can't be proven from the log.

- Corrected in tests only: every native window and focus check now waits for the facts, which stay a gate. The notice is a diagnostic.
- `windowFacts` proves the rule: a window behind the app, not shown or on another space is still caught.
- The app's code hasn't changed since `0996a0d`. Every check of the app itself has passed natively at least once in the two runs.

## 12. The owner's studio beta: delivered, NOT VALIDATED (28 Dec, 13:37 to 13:46)
The owner's packaging exception for this candidate only (docs/tasks/PW9_OWNER_STUDIO_BUILD_2026-12-28.md). No tests were run on this build, and both preflights stay recorded as not passed.

| | |
|---|---|
| Version | 1.01.0-beta.3.1-pw.9, Apple Silicon only |
| Commit | `8492a9e` on `integration/pw9-mac`; the app's sources are those of `0996a0d` |
| Run, artifact | 52306464417, TwistedTracker-PW9-studio-beta-AppleSilicon-DMG (18055986207), kept until 28 March 2027 |
| DMG SHA-256 | `8e3896e9a9c3aac076cdd2dcb67d0e1600ec34900da0e3f73037b21858549fe0` |
| Done on the Mac | Compiled; signature whole; image verified; the app taken out of the image is the one built, and ran for 25 seconds |
| NOT RUN on this build | Engine, project, installer and interface suites; Intel; Windows |

The exception is in build.yml on that branch alone, tied to its name and to a marker in the commit message. It is not on `pw/pw9-beta4` or main and must not be merged; every other build keeps every gate. A "READ ME FIRST"
in the image says all this. A later validated build still needs a passed preflight. NEW-099's correction has not run on a Mac.
