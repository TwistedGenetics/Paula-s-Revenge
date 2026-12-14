# Paula's Revenge — Beta 3.1 owner-testing build 6 (app branding: Twisted Tracker)

14 December 2026. **An owner-testing build of the consolidated Test Build 6 candidate (`BETA_3_1_TB6_CANDIDATE.md`), made before
its independent engineering review**, because the owner asked for it ("please keep going and give me an app download, dont stop
overnight", 14 Dec 00:41) - as he authorised Test Builds 3-5's packaging runs. Not a release candidate; not merged to main. Written
by engineering (Claude): nothing here is independently verified, and nothing the owner reported is resolved until he says so.
**Test Builds 1-5 are kept** (s4).

**Run 49193381669: macOS passed every mandatory gate** - engine 17 / 17, profile 13 / 13, signed (ad hoc) and started, DMG
built and verified (VALID), **native GUI ui2_test 1359 / 1359 PASSED, exit 0**. **The Mac DMG is the Test Build 6 owner-testing
build.** **Windows: engine 17 / 17, profile 13 / 13, packaged; native GUI ui2_test 1345 / 1349 (NEW-043's four checks, now with their state - s2) and no ASIO (the SDK step found no compatible SDK), so Windows is withheld.**

## 1. The two runs
| Run | Source | macOS | Windows |
|---|---|---|---|
| [49187500847](https://github.com/TwistedGenetics/Paula-s-Revenge/actions/runs/49187500847) (first) | `4385002` on `integration/beta-3.1-test-6` = `c14cdb8` + label | engine 16 / 17: engine.all failed **only** on the WP7 legacy-render hashes (65 / 67 differ: NEW-052); profile 13 / 13; packaging skipped (nothing to download) | engine 16 / 17 (only NEW-052: 35 / 67 hashes differ); profile 13 / 13; packaging skipped |
| [49193381669](https://github.com/TwistedGenetics/Paula-s-Revenge/actions/runs/49193381669) (replacement) | `42c0081` on `integration/beta-3.1-test-6r` = `b1138c5` (= `c14cdb8` + the NEW-052 test correction) + label | **all gates passed** (above) | engine 17 / 17, profile 13 / 13, packaged; ui2_test 1345 / 1349; no ASIO - **withheld** |

Before each push, `gh run list`: nothing queued or running (the replacement was pushed while the first run's Windows job was still
building - a different branch, so it was not cancelled). NEW-052: a bit-exact hash of floating-point output belongs to the compiler
and CPU that wrote it (Linux x86-64, GCC); the check now judges only there (67 / 67) and says NOT JUDGED elsewhere (never a pass),
and every platform checks that standing still SMOOTH FX MOVES on and off are bit-identical. Test code only; the app is the same.

| Item | Value |
|---|---|
| Version and label | **1.01.0-beta.3.1-test.6** |
| What is in it | Test Build 6 (WP1-WP15): NEW TABLE COMMANDS, 512 TABLE presets and the browser, the FX device design, SMOOTH FX MOVES, the WP7 effect upgrades and new controls, the GAIN REDUCTION meter, 512 FX presets and the browser, 32 modulators, ENV / MSEG, device modulation sections, the TREMOLO GATE; NEW-047, NEW-048 |
| Sound | Heritage 152 / 152 (Linux; natively: heritage.baseline passed); legacy effects unchanged with SMOOTH FX MOVES off (Linux proof, 67 / 67); no experimental DSP; the experimental limiter not activated |
| Song format | v41 for songs that use Test Build 6 additions (gated); other songs still open in Test Builds 1-5 |

Evidence: `evidence/tb6_2026-12-14_run1/native/macos/` (the first run's engine and profile output) and
`evidence/tb6_2026-12-14_replacement/native/` (engine tests, the full profile output, the native GUI step, the nine macOS screenshots
from the log).

## 2. Native results (replacement run)
| Check | macOS | Windows |
|---|---|---|
| Engine tests (ctest -L engine) | 17 / 17 | 17 / 17 |
| Profile (timings, capacity, FX cost) | 13 / 13 | 13 / 13 |
| Native GUI (ui2_test) | **1359 / 1359 PASSED**, exit 0 | 1345 / 1349 - NEW-043 (below) |
| Package | DMG VALID; ad-hoc signed (no Developer ID), not notarised | packaged and signed by the workflow; **not distributed** (NEW-043, ASIO off: "No ASIO SDK - this build has no ASIO") |

**NEW-043, diagnosed by the new state lines** (`evidence/tb6_2026-12-14_replacement/native/windows/ui2_fail_lines.txt`):
- The three NEW-037 / NEW-038 failures: the page's editor area is **838 x 238 on Windows** (823 x 256 on Linux, where the same test
  passes), so the test's 480 x 240 editor is rightly too big and goes to its own window (NEW-040 / 041: "slot 33 detached, too big",
  still so after the queued messages and 500 ms); DETACH then attaches it ("window none"). The app does what it is designed to do; the
  test's plug-in was 2 px too tall for Windows. Corrected in the test (480 x 220, as editorPresentation's PRV FX A that passes on
  Windows; Linux 7 / 7 and 1349 / 1349) - native confirmation at the next scheduled build, no extra build.
- The fourth, ATTACH and the keyboard: "focused component none, app's window not focused", still so 500 ms later - Windows activates
  whatever comes next when the window that had the focus is destroyed (macOS hands it back itself). Corrected after this build on that
  evidence: when ATTACH closes the plug-in's window, the app's window takes the focus back (only when the app is in front). Linux
  unchanged (nativeEditors 11 / 11; ui2_test 1349 / 1349); Windows confirmation at the next scheduled build. **Not in this DMG.**

Native CPU / memory (macOS runner, `profile.fxcost`, one effect, every continuous control moving each block): the dearest PHAT CRUSHER
at 192 kHz 6.07 % of real time; FILTER 0.105 → 0.184 %, DRIVE 0.091 → 0.169 % at 48 kHz with SMOOTH FX MOVES on; libraries 148 KB
(FX) and 214 KB (TABLE), built in 0.34 / 0.22 ms; search 0.26-0.30 ms a keystroke; 32 modulators: MODULATION 22.8 KB per mixer copy.

## 3. Owner testing
`BETA_3_1_TB6_OWNER_CHECKLIST.md` (19 steps, only what is new, changed or directly affected). Mac first. Report failures with the step
number. NEW-047 and NEW-048 need the owner's confirmation.

## 4. Downloads and fallbacks
Run 49193381669's page (Artifacts; GitHub sign-in; they expire on **14 March 2027**):
https://github.com/TwistedGenetics/Paula-s-Revenge/actions/runs/49193381669

| For | Artifact | Size | GitHub's SHA-256 of the download |
|---|---|---|---|
| **Mac - disk image (Test Build 6)** | TwistedTracker-macOS-DMG (id 16709329788) | 58 239 265 bytes | `adcb2848608180097d4ae0275e019d0b5c4a5cab2ddc22ebac931cd2c75737b6` |
| Mac - zip (same app) | TwistedTracker-macOS (id 16709583625) | 54 937 385 bytes | `8b7a42b561a257ae32e555b12e2df47425731fbfccbdcebb681b9bcf4c220177` |
| Mac - native GUI results (ui2_test.txt, captures) | native-gui-macos (id 16709932816) | 71 165 639 bytes | `710e40d5171621ce726acfa646f2688ebacec9e32d9afa249f219095e17aa75f` |
| Mac - engine test results | engine-tests-macos (id 16710231797) | 25 424 bytes | `9e45da996badecb71f750a50b1414d4cc9b4751032e60f55c9f1d9de9feb01dc` |
| Windows | **none distributed** (TwistedTracker-Windows, id 16713461782, 22 742 796 bytes, exists in the run: gates failed; native-gui-windows id 16715381097 holds its ui2_test.txt) | - | - |

The runner's own checks: `hdiutil verify` VALID; SHA-256 of the DMG file inside the artifact
`08b57abc4bb60cc5b1f614a2abe8535983835386b407ceb18c17de72f0bec574` (the zip inside its artifact
`35fc1ed277e94977d261b08109f6068d8f5c0be2db43a772e691598569c20844`). **Engineering has not downloaded or opened any artifact**
(the environment refuses downloads).

**Fallbacks, unchanged:** Test Build 5 (`1.01.0-beta.3.1-test.5`), run 49026099317; Test Build 4 run 48912515205; Test Build 3 run
48665048347; Test Build 2 run 48530277931; Test Build 1 run 48410084649.

## 5. Outstanding
The independent engineering review of the candidate (`BETA_3_1_TB6_CANDIDATE.md`); owner testing; NEW-043 and ASIO (Windows);
NEW-049..052 (registers); DSP-Lab's Test Build 6 measurements (WP14); STATUS.md at the wrap.
