# Paula's Revenge — the Windows testing candidate (for independent engineering review)

14 December 2026. The owner's instruction (TASK.md, 14 Dec 08:12): while he tests the Mac's Test Build 6, prioritise Windows -
NEW-043, ASIO (licensing, provenance, pinning), audio devices / plug-in hosting / focus / keyboard, Windows regression and
compatibility, cross-platform DSP reference differences with justified tolerances (the Linux bit-exact tests not weakened); keep
every approved macOS function and the heritage DSP; avoid unnecessary macOS rebuilds; one consolidated Windows candidate for
review; no unrelated features, no merge to main.

Written by engineering (Claude), which never accepts its own work: **implemented and tested on Linux only (this cloud VM) - nothing
here is a native Windows result.** Branch `b3.1/checkpoint-7`, on the Test Build 6 candidate (`BETA_3_1_TB6_CANDIDATE.md`, code
`c14cdb8`, then `9fb3873`). Test Builds 1-6 untouched (fallbacks). TB6 work packages and open items stay where STATUS.md lists them.

| | State |
|---|---|
| Code | **`a62ecdf`** (s1) |
| NEW-043 | the committed corrections kept; the focus one made robust on Windows; Windows' own focus state printed on failure (s3) |
| ASIO | 2.3.4 pinned and checked by CMake; **licence and the SDK's source: owner decisions; workflow change (pinned source, hashes, a distribution gate): for approval** (s4) |
| Cross-platform DSP | the WP7 legacy renders judged on every platform within a measured three-tier tolerance; the Linux bit-exact hash check unchanged (s5) |
| Windows devices | a new ui2_test section W (device types incl. ASIO, devices, one opened / run / closed) (s6) |
| Compatibility | non-ASCII song and sample paths, a path past 260 characters (s7) |
| Linux results | ctest 39 / 39, ui2_test 1351 / 1351, heritage 152 / 152 unchanged (s9) |
| Native | **none yet**: the Windows-only build (s8) waits on the workflow approval and the ASIO decisions |
| Review | **independent review, 14 Dec 10:14** (`docs/tasks/WINDOWS_CANDIDATE_INDEPENDENT_REVIEW.md`): provisional engineering acceptance for native validation; the Windows-only workflow approved in principle, subject to the owner; JUCE 8.0.4 and ASIO SDK 2.3.4 retained. Its requirements: s12 |

## 1. Source
`a62ecdf` (code) on `b3.1/checkpoint-7`; this document, the registers and the evidence follow in a `[skip ci]` commit.
Changed: `CMakeLists.txt` (ASIO pin), `Source/ui/PluginEditorArea.cpp` (NEW-043 focus), `Tests/EngineTest.cpp` and
`Tests/data/fx_legacy_renders.f32` (s5), `Tests/FileTest.cpp` (s7), `tools/gui_audit/` (ui2_test W, NEW-043 state;
`native_focus_win.cpp`, Windows only). Not changed: any DSP, the heritage engines and their 152 renders, the song format, any
skin or layout, macOS code paths (the one cross-platform line in s3 asks the same question earlier), `.github/workflows/` (s4, s8:
a proposal only).

## 2. What the last native run says (Test Build 6 replacement run 49193381669, 14 Dec)
Windows: engine 17 / 17, profile 13 / 13, packaged; ui2_test 1345 / 1349 - NEW-043's four checks; no ASIO ("No ASIO SDK - this
build has no ASIO"). Evidence: `evidence/tb6_2026-12-14_replacement/native/windows/`. macOS: every gate passed (the owner's DMG).

## 3. NEW-043 (Windows: four ui2_test checks)
- **The three NEW-037 / NEW-038 checks** - the test's plug-in was 2 px too tall for Windows' editor area (838 x 238): corrected in
  the test at `920dce0` (480 x 220). Kept as committed; nothing more is needed until the native run confirms it.
- **ATTACH and the keyboard** - corrected at `9fb3873` (after ATTACH closes the plug-in's window, the app's window takes the focus
  back when this app is in front). Kept, and made robust in two ways, because the native evidence (`focused component none, app's
  window not focused`) does not say which of two Windows behaviours happened:
  1. *Whether this app is in front is asked before the plug-in's window goes* (it is this app's window then). Asked afterwards, as
     at `9fb3873`, the answer is no if Windows has already put another process's window in front - and the correction would not run.
     On the Mac and Linux the answer is the same either way.
  2. *Windows only:* the focus is taken back once more after the queued messages, only right after this ATTACH and only while
     this app is in front - an embedded editor's own (child) window can take the focus as it is attached to the page.
- **State lines:** the failing checks now also print Windows' own view - `GetFocus`, the foreground and the active window, each as
  none / the app's window / a child of it / another window of this process / a window of another process, with its window class
  (`native_focus_win.cpp`: windows.h on its own, as `Source/win/DefaultOutput.cpp`), before ATTACH and 500 ms after. If the check
  still fails, the next run says which case it is.
- Linux: nativeEditors and ui2_test as s9. **Windows confirmation needs the native run (s8); NEW-043 stays open until then, and
  owner confirmation after that.**

## 4. ASIO (NEW-053)
**What is wrong.** Since Test Build 4 every Windows build has had no ASIO. In run 49193381669 the step ended in about 1.7 s with no
per-URL warning: none of the three Steinberg downloads (`steinberg.net/asiosdk`, `ASIO-SDK_2.3.4_2025-10-15.zip`,
`asiosdk_2.3.3_2019-06-14.zip`) arrived as a zip, and `curl -fsS` says nothing about why. Test Build 3 built with 2.3.4. The SDK is
not pinned or verified, and nothing stops a Windows build without ASIO. Steinberg's newest SDK ("latest") declares its interface
with `ASIOInt32`, which JUCE 8.0.4 does not compile. A JUCE upgrade is excluded: JUCE has bundled the ASIO headers itself since
8.0.11, but upgrading JUCE for this is not allowed (CP7 review s11).

**Licensing** (from 2.3.4's own `LICENSE.txt`; Steinberg's FAQ). The SDK is dual-licensed: the proprietary Steinberg ASIO License
or GPLv3. Twisted Tracker is closed source (private repository, no licence), so GPLv3 does not fit and the proprietary licence
applies. Under it, the SDK is not distributed, in part or whole, without Steinberg's written agreement, and **before software using
it is published, Steinberg's countersigned licence agreement is needed**. The licence is royalty-free and is held by the licensee,
not per product. This is the owner's to sign: checkpoint 7 s14 asked for it, and it is still open.

**Provenance and pinning** (done in the candidate, `CMakeLists.txt`):
- Pinned: **ASIO SDK 2.3.4 (2025-10-15)**. It is the version Test Build 3 built with, its interface declares `long` as JUCE 8.0.4
  needs, and it is the first release under the current dual licence.
- `asio.h` and `asiosys.h` are pinned by the SHA-256 of their text, with line endings ignored (an archive may carry CRLF):
  `6d83d9b6…98096` and `387fc21d…fe583`. Two independent copies of 2.3.4 have identical files: JUCE's official repository (the
  copy bundled since 8.0.11) and a public import of Steinberg's 2.3.4 archive.
- `iasiodrv.h` is checked by its interface: no `ASIOInt32`, and `getChannels(long *…, long *…)` present. Its hash is printed,
  because the two copies differ in their include lines. It should be recorded against Steinberg's own archive.
- Any other SDK stops the configure with a plain message. **`PRV_REQUIRE_ASIO=ON` stops a build with no ASIO.** The define
  `PRV_ASIO_SDK_VERSION` reaches ui2_test's report (s6).
- Checked here with copies of the headers (CMake on Linux with `WIN32` set):

  | SDK given | Result |
  |---|---|
  | the 2.3.4 headers | on; iasiodrv.h hash printed |
  | the same with CRLF | on |
  | JUCE's bundled copy | on |
  | asio.h altered | stops |
  | an `ASIOInt32` interface | stops |
  | none | off |
  | none with REQUIRE | stops |

  Not compiled with MSVC here: Windows and the SDK are needed for that (s8).
- **This changes today's workflow in one way.** If Steinberg's download returned 2.3.3 or a damaged 2.3.4, the configure would now
  stop instead of silently building something else. Today all three downloads fail, so nothing changes until the source is settled.

**The workflow** (`proposals/WINDOWS_CANDIDATE_build_yml.patch`, **not applied**: `.github/workflows/` changes need the owner's
approval). It supersedes `proposals/ASIO_PINNING_build_yml.patch` (CP8), which is kept on record:
- The SDK comes from `third_party/asiosdk-2.3.4/` if the owner adds it; otherwise from the one versioned 2.3.4 download, HTTPS only.
- The download's HTTP status, size and SHA-256 are printed and go into the job summary. Once `ASIO_ZIP_SHA256` is recorded, the
  archive must match it. A non-zip says what arrived.
- A build without ASIO still builds and runs every Windows test (their coverage is not lost), but its package is named
  `TwistedTracker-Windows-NO-ASIO-not-for-distribution.zip`, and on a push (main, integration/**, release/**, tags: builds that may
  be distributed) a last step, *ASIO (distribution gate)*, turns the run red after the results are kept. So a Windows package can no
  longer be ASIO-less by accident. CMake's ASIO line goes into the job summary. (`PRV_REQUIRE_ASIO=ON`, which stops at Configure,
  is there for release builds; the patch does not use it, so a missing SDK never costs the Windows tests.)
- The native GUI tests' build gets the SDK too, so ui2_test W sees the ASIO device type.
- Checked: the patch applies to today's `build.yml`, the YAML parses and both scripts pass `bash -n`. It has not been run.

**Owner decisions (ASIO):**
1. **Licence:** sign Steinberg's proprietary ASIO SDK licence agreement, and have the countersigned copy before any Windows build
   with ASIO is distributed. The GPLv3 route only applies if Twisted Tracker itself becomes GPLv3.
2. **Where the build gets the SDK:**
   - (a) **Recommended.** Download ASIO SDK 2.3.4 from Steinberg yourself and add its `common/` headers and `LICENSE.txt` to
     `third_party/asiosdk-2.3.4/` in this private repository - if the agreement permits it. This is the reliable one, and the
     hashes above should match your download.
   - (b) Keep the build-time download. It has failed since Test Build 4; the patch at least shows why.
3. **Approve the workflow patch** (with s8's `[windows only]` marker and the distribution gate).

## 5. Cross-platform DSP reference differences (NEW-052)
**What was outstanding.** The WP7 legacy proof compares bit-exact hashes of 67 effect renders against the effects before WP7. Since
NEW-052 it is judged only on Linux x86-64 / GCC, where the hashes were written. On macOS (65 / 67 differ) and Windows (35 / 67) it
says NOT JUDGED, and only the same-machine check runs there. The other references already have tolerances: the heritage renders
(1e-5) and the legacy modulation trace (1e-5), and both passed natively in run 49193381669.

**What was added** (`testFxLegacyCrossPlatform`, `ctest engine.all`; on its own: `PRV_ONLY=fxtol`):
- Reference renders, `Tests/data/fx_legacy_renders.f32` (3.2 MB, the 67 cases' left channels, enhanced off). They were written on
  this VM, Linux x86-64 / GCC 13 Release, by `PRV_WRITE_FXRENDERS`. It writes a REFERENCE only while all 67 hashes match the
  effects before WP7, and it reported 67 / 67. So these samples are the effects before WP7, bit for bit.
- Every platform compares its renders with them in three tiers:
  - **(a)** |d| ≤ 1e-5 on every sample. This is the heritage baseline's approved bound.
  - **(b)** Rounding noise: the difference is at least 90 dB down and no sample is past 1e-4.
  - **(c)** Only for the five effects whose output depends chaotically on rounding while their controls move (REVERB, ROOMS,
    FLANGER, ENSEMBLE, FREQ SHIFTER / RING), what is heard: 10 ms RMS windows within 0.5 dB, four band energies within 0.5 dB,
    alignment 0 samples, difference ≥ 30 dB down.
- **The bit-exact hash check is unchanged.** It still judges, and only on the platform that wrote it (67 / 67 here); the new check
  is separate and adds to it.

**Why these numbers** (measured here; the Mac and Windows numbers come from the native run). Two builds that round the way the other
platforms do: clang 18 with FMA contraction (`-march=x86-64-v3`, like Apple clang on arm64) and GCC 13 with FMA contraction (`-march=x86-64-v3
-ffp-contract=fast`):

| Build | Bit-identical | (a) | (b) | (c) | Worst |
|---|---|---|---|---|---|
| clang + FMA | 2 | 53 | 1 (MORPH moving, -99.5 dB) | 11 | 0.0048, -43.7 dB; windows 0.065 dB, bands 0.011 dB, lag 0 |
| GCC + FMA | 0 | 57 | 1 (MORPH moving, -99.5 dB) | 9 | 0.00093, -65.2 dB; windows 0.006 dB, bands 0.001 dB, lag 0 |

The GCC + FMA build also shows the bit-exact check is untouched: GCC on Linux is where it judges, and with other floating-point
flags it fails (0 / 67 hashes) while the tolerance check passes - the two answer different questions. The 53 (a) cases of the clang
build differ by at most 8.9e-6. The (c) cases are exactly the modulated feedback delays and free-running oscillators
with moving controls; their samples drift apart, while what is heard stays within 0.065 dB. The thresholds leave margin: about
8x on windows, 45x on bands, 13 dB on the difference.

**Planted controls** (`PRV_PLANT_FXTOL`; each altered the reference in memory):

| Planted | Where | Result |
|---|---|---|
| one sample +2e-5 | AUTO FILTER | passes by (b) - shows (b) admits only rounding noise |
| ×1.0001 (-80 dB) | AUTO FILTER | fails |
| one sample late | AUTO FILTER | fails |
| one sample late | REVERB moving | fails: lag 1 |
| +1 dB | REVERB moving | fails: windows 1.000 dB |
| 10 ms of silence | REVERB moving | fails: windows 7.9 dB |
| ×1.0001 | REVERB moving | passes (c) |

**Limitation, stated:** tier (c) cannot see a gain change below 0.5 dB or a change that keeps the envelope, in those five effects
when they move. The precise legacy proof stays the Linux bit-exact one. A native case outside its tier is a finding to classify,
never re-recorded to pass. **OWNER-026** (DSP-Lab's cross-platform render comparison) is not this, and stays open with DSP-Lab.

## 6. Windows audio devices, plug-in hosting, focus, keyboard
| Area | What runs natively on Windows (ui2_test / engine) | Not on a build runner (owner checklist s10) |
|---|---|---|
| Audio device selection | **new section W**: the device types the app's AUDIO SETTINGS lists - Windows Audio, its Exclusive and Low Latency modes, DirectSound, **ASIO when built in** (with the SDK version) - each type's devices and its default; one device of the shared type opened at 48 kHz, run (silence) and closed where one exists | opening a real interface, ASIO drivers, FOLLOW SYSTEM OUTPUT on a device change (a runner has no sound device: section W says NOT RUN) |
| Plug-in hosting | TB5 / TB7: two VST3 test plug-ins built with ui2_test - editor in the page, DETACH / ATTACH / EXPAND, editors never scaled, processors never recreated (NEW-037 / 038 / 040 / 041) | a real third-party VST3 on the PC |
| Editor focus | TB7: DETACH gives the plug-in's window the keyboard; ATTACH gives it back (NEW-043, s3) | app switching, a second display, full screen (NOT RUN on Windows) |
| Keyboard | ui2_test's keyboard and dialogKeys sections (passing on Windows in run 49193381669) | - |

## 7. Windows regression and compatibility
- **Unchanged and passing natively** (run 49193381669): the engine tests 17 / 17, which include heritage 152 / 152, COMPAT-001..009
  (the frozen v37 file read and written byte-identical, v41 gating) and the file robustness tests; the profile 13 / 13; and
  ui2_test except NEW-043.
- **New (FileTest):** a song saved and opened, and a sample written and imported, in a folder and under file names outside ASCII:
  accents, Japanese, a dash, an apostrophe as in "Paula's Revenge", brackets and spaces. This must work on every platform; Linux
  passes. A path past Windows' classic 260 characters is measured and reported. On Windows it is NOT JUDGED, because it depends on
  the system's long-path support: a finding to classify, not a pass.
- **Still open on Windows** (unchanged): NEW-026 (lock starvation, cause not established on Windows); PB-008's Windows numbers
  (CHECKPOINT_11 s5); NEW-050 and NEW-051 (environment-sensitive, Linux).

## 8. The Windows-only build (none made; it waits on approval)
A push to an integration branch builds the Mac and Windows side by side (in run 49193381669 the macOS job took 24 minutes on a
macOS runner, the costliest kind; Windows took 2 h 5 min). The
proposed workflow change has a marker: **a push whose newest commit says `[windows only]` builds Windows alone**, and every other
build is unchanged. The proxy refuses starting a build by hand, so a push is the only way.

The candidate's build would be **one push**: `integration/windows-candidate-1`, the code above plus the label
`1.01.0-beta.3.1-win.1` (CMakeLists only), with `[windows only]` in the commit message. Its gates: engine (incl. heritage and
the new cross-platform check), profile (saved to `evidence/`), ui2_test N / N with its summary (NEW-043, section W), the package,
and ASIO built in (the distribution gate). Windows is distributed only if every gate passes, ASIO included.

**Needs, in order:**
1. the workflow approval (s4);
2. the owner's go for the run - a packaging run, so its scope is approved first (CLAUDE.md).

The ASIO source (s4.2) and the licence decide whether the package can be distributed, not whether the run is worth making.
Without the SDK, the run still gives the native NEW-043, section W and cross-platform results, and its package says
NO-ASIO. With the SDK added first, one run can give a distributable candidate. Without the workflow approval, an integration
push would also rebuild the Mac, which the owner asked to avoid; no build has been made.

## 9. Linux results on this code (this VM; never native validation)
All on `a62ecdf`, Release (GCC 13.3), the machine idle (nothing compiling); evidence in `evidence/windows_candidate_2026-12-14/`.
- **ctest 39 / 39** (`ctest_linux.txt`; 17 min 42 s). heritage.baseline: 152 cases, 0 changed, largest difference 0. engine.all
  includes the WP7 bit-exact proof (67 / 67 hashes, unchanged) and the new cross-platform check (67 / 67, all bit-identical here).
  files.robustness includes the new path tests (`filetest_paths_linux.txt`): non-ASCII song saved and opened, sample written and
  imported (1000 frames), a 344-character path saved and opened.
- **ui2_test 1351 / 1351 PASSED** (`ui2_test_linux.txt`; Xvfb + openbox). That is 1349 plus section W's two Linux checks: ALSA,
  no device here, so the opening says NOT RUN. TB5-TB9 passed, the VST3 test plug-ins' DETACH / ATTACH keyboard checks included.
  An earlier full run on this code found a mistake in this change: the new NEW-043 state line had split an `if` / `else`, so Linux printed
  a false NOT JUDGED. It was corrected before the commit and the run repeated.
- **Measurement builds** (s5): clang 18 + FMA and GCC 13 + FMA, `PRV_ONLY=fxtol`: 67 / 67 within tolerance on both
  (`fxtol_clang18_fma.txt`, `fxtol_gcc13_fma.txt`). Planted controls: `fxtol_reference_and_planted_controls.txt`.
- **CMake ASIO checks** (s4): `cmake_asio_pin_checks.txt`.
- Sanitizers: s13. Nothing compiled with MSVC, nothing native.

## 10. Owner checklist - Windows (incremental; only once the Windows gates pass)
Only what is new or affected on Windows. Keep Test Build 3's Windows package aside; nothing on the Mac changes.
1. **AUDIO SETTINGS.** Open it. → The device types list Windows Audio (and its Exclusive / Low Latency modes), DirectSound and
   **ASIO**. Choose your interface under ASIO, play a song. → Clean sound; the buffer size and latency are the interface's own.
2. **Back to Windows Audio.** Switch, play. → Sound continues on the chosen output; the app remembers the choice after a restart.
3. **A plug-in effect on the FX page.** Load a VST3 effect. → Its editor is in the page at once (NEW-037); DETACH → its own window
   over the app's (NEW-038); ATTACH → back in the page, and **the tracker's keys work straight away** (NEW-043).
4. **A plug-in instrument.** EDIT on its instrument page. → Its editor in the page; EXPAND gives it more room; DETACH / ATTACH as
   above.
5. **Folders with accents.** Save a song as "Sóng ✓" in a folder named with accents; open it again; load a sample from there. →
   Saved, reopened, the sample loads.

## 11. Outstanding (nothing dropped)
NEW-043 and NEW-053 open until the native run and the owner; the ASIO licence and source (owner); the workflow patch (owner); the
independent review of this candidate and of the TB6 candidate; DSP-Lab's TB6 measurements and OWNER-026; every TB6 open item and
earlier instruction as STATUS.md lists them.

## 12. The independent review's requirements (14 Dec 2026) - where each stands
| # | Requirement | State |
|---|---|---|
| 1 | ASIO licence verified, the official SDK from an authorised source | licence terms verified from 2.3.4's own LICENSE.txt (s4); **the owner signs the agreement and downloads the SDK from Steinberg** (asked 14 Dec) |
| 2 | no SDK source or ASIO-enabled package redistributed without the licence | nothing distributed; no SDK file in the repository; a build without the owner's confirmation is not distributed |
| 3 | the Windows-only workflow applied after owner approval | **waits on the owner**; prepared locally (branch `prep/windows-candidate-1`, not pushed): the patch applied, then the label commit with `[windows only]` |
| 4 | macOS workflows and packages preserved | the patch adds one condition to the macOS job: it is skipped only when the newest commit says `[windows only]`, so every other build runs it as before; no macOS step is changed; Test Builds 1-6 kept |
| 5 | sanitizer regression | done on Linux: ASan + UBSan, 0 reports (s13) |
| 6 | the Linux bit-exact references retained | unchanged (s5); also 67 / 67 in the sanitizer build |
| 7 | the tolerance methodology to DSP-Lab | `DSP_LAB_SUBMISSION_FX_TOLERANCE.md`, for the owner to pass on (DSP-Lab is read-only) |
| 8-10 | native NEW-043; VST3, ATTACH / DETACH, focus, devices; ASIO compiled and the distribution gate | the Windows-only run, after 3 (and, for ASIO, 1) |
| 11-12 | one consolidated Windows package; its link, native evidence and checklist | after that run: the package only if every Windows gate passes; checklist s10 |

## 13. Sanitizer regression (review requirement 5; Linux, never native validation)
A GCC 13.3 Debug build with `-O1 -fsanitize=address,undefined -fno-sanitize-recover=undefined` (LeakSanitizer on, as default) of
the code `a62ecdf`. Each run had the machine to itself. Evidence is in `evidence/windows_candidate_2026-12-14/`.

| Run | Result | Sanitizer reports |
|---|---|---|
| ui2_test, whole app with GUI (Xvfb + openbox) | **1351 / 1351 PASSED**, exit 0 (6 min) | 0 |
| engine.all (incl. the WP7 bit-exact 67 / 67 and the cross-platform 67 / 67) | ALL PASSED, exit 0 (22 min) | 0 |
| files.robustness (incl. the non-ASCII and long-path tests) | ALL PASSED, exit 0 | 0 |

- Files: `ui2_test_asan_ubsan.txt`, `engine_all_asan_ubsan_summary.txt`, `files_asan_ubsan.txt`.
- **Planted controls** (`sanitizer_planted_controls.txt`): `PRV_PLANT_MODEXT=ubsan` exits 1 with "signed integer overflow"
  (EngineTest.cpp:5710). `PRV_PLANT_MODEXT=asan` exits 1 too: in this combined build UBSan reports the planted out-of-bounds read
  first ("insufficient space for an object of type 'float'", EngineTest.cpp:5703). The checks can fail.
- **JUCE debug assertions** (Debug only; not sanitizer reports), as in the TB6 candidate's runs: 847 x juce_Component.cpp:2694
  (the tests' off-screen windows) and 1 x juce_Timer.cpp:99 at exit. NEW-051's juce_AsyncUpdater.cpp:67 was not seen this time
  (intermittent; it stays open).
- **TSan: not run for this change.** No code that runs on two threads changed. The PluginEditorArea correction is message-thread
  only, and its Windows part isn't compiled here. Section W's audio callback is the one new second thread, and it only runs where a
  device exists - none here; it gets its first run on a machine with a sound device. The TB6 candidate's TSan runs (meters,
  presets, TABLE publish and preview) cover code this candidate doesn't touch.


## 14. Windows candidate 1 - the authorised run (14 Dec 2026): failed its gates, not distributed
The one owner-authorised Windows-only run (`docs/tasks/WINDOWS_CANDIDATE_FINAL_APPROVAL.md`):
- **Run** [49276934790](https://github.com/TwistedGenetics/Paula-s-Revenge/actions/runs/49276934790), branch
  `integration/windows-candidate-1`.
- **Source** `2fcf0f2`: code `a62ecdf`, workflow `ba72362`, label 1.01.0-beta.3.1-win.1. Image windows-2025-vs2026, MSVC 14.52.
- **macOS job: skipped** by the marker. No macOS build; Test Builds 1-6 untouched.

Evidence (log extracts) is in `evidence/windows_candidate_1_run_49276934790/`. The artifacts, kept until 14 Mar 2027, can't be
downloaded from this session.

| Gate | Result |
|---|---|
| MSVC compilation | **pass** (63 min) |
| Engine tests (`ctest -L engine`) | **17 / 17 pass**: heritage.baseline, engine.all (incl. the WP7 legacy proof - bit-exact NOT JUDGED here - and the new cross-platform check, 67 / 67 within tolerance, else engine.all fails), files.robustness (incl. the non-ASCII paths), journeys, drums, instruments, TABLE publish / preview, stack, tb6browse |
| Lock profile | 13 / 13 measured (saved: `lock-profile.txt`) |
| Package | made, **named `TwistedTracker-Windows-NO-ASIO-not-for-distribution.zip`** (unsigned: no code-signing secrets); artifact `TwistedTracker-Windows`, 22 743 596 bytes, digest sha256:fbe140c0…1267f |
| Native GUI (ui2_test) | **1350 / 1357 - 7 FAILED** (run guard control reported); see below |
| ASIO compiled | **no** (`-- ASIO: off`) - see below |
| ASIO distribution gate | **failed the run, as designed** |

**Distribution: none.** No ASIO, ui2_test failing, the licence not signed. The package is engineering evidence only; there is
no download link for owner testing.

**What the run established:**
- **NEW-043 sizing (the three checks): PASS.** The 480 x 220 fixture fits Windows' 838 x 238 area. The correction changed only the
  test plug-in's size (920dce0: one fixture line); every assertion and the app's own rules are unchanged.
- **NEW-043 ATTACH: FAIL, now classified.** Windows' own view (the new state line): the focus is in a *child of the app's window*,
  of class `JUCE_1a274c2df84`, which is the embedded test plug-in's own editor window. The *foreground* is another process's
  window (`CASCADIA_HOSTING_WINDOW_CLASS`, the runner's terminal). The app is not the foreground process on the runner, so the
  reclaim, which asks for that, never ran. **Corrected at `ab71554`** (Windows only): the keyboard goes back to the app's window
  with SetFocus on its own window - per thread, no foreground change, nothing taken from another app - right after ATTACH and
  again after the queued messages.
- **NEW-054 (new): TB5 s6.7 and the five checks after it FAIL.** They passed on Windows in run 49193381669. The plug-in window's
  close is posted as a message and the test waited a fixed 4 ms (`pump (4)`), which the NEW-042 rule excludes; the five later
  checks need the state s6.7 should have left. **Corrected in the test at `ab71554`** (`settle()`). This is classified from the
  code and the log's FAIL lines; the full `ui2_test.txt` in the artifact has not been read.
- **Section W (devices).** The 8 Windows checks passed: Windows Audio, its Exclusive and Low Latency modes and DirectSound
  offered; each type's default is one of its outputs or it has none. The count, 1357 = 1349 + 8, means no device was opened: the
  runner has no output device, and opening says NOT RUN. ASIO not offered (not built). **No audio hardware was tested.**
- **NEW-053, the cause of "no ASIO since Test Build 4", found.** Steinberg's versioned download *worked*: HTTP 200, 8 910 208
  bytes, starting `PK`, SHA-256 `d5ebf0c20dd2c5f43771fd0c1418f4b361bf52434ee670097cfa6b3a335e2eca`. `unzip` on the
  windows-2025-vs2026 image reported it "not a zip". The correction uses 7-Zip, which the Package step already uses on that image,
  and records the hash as `ASIO_ZIP_SHA256`; it was checked here on a good and a damaged zip. **It is a workflow change, so it is
  held for the owner's approval:** `proposals/WINDOWS_CANDIDATE_2_asio_7zip_build_yml.patch`. (Auto mode refused pushing it under
  the existing approval.)
- **Cross-platform DSP.** The per-case Windows figures and tiers are in `engine-tests.xml` (artifact `engine-tests-windows`),
  which can't be downloaded here. engine.all passing means every case met its tier. The figures are reported once the owner
  provides the file.

**Linux after the corrections:** ui2_test 1351 / 1351, and 1351 / 1351 with the Windows focus code enabled for that one run to
exercise it. Never native validation.

**Next, needing the owner (requirement 9: no further paid run without authorisation):**
1. **Approve the 7-Zip ASIO patch.**
2. **Authorise one more Windows-only run** (`integration/windows-candidate-2`, `ab71554` plus that patch). It would compile ASIO
   if the pinned headers match, which can't be checked here.
3. **Send the two artifacts** from run 49276934790 (`native-gui-windows` → `ui2_test.txt`, `engine-tests-windows` →
   `engine-tests.xml`), so NEW-054 and the per-case DSP figures can be confirmed.
4. **The ASIO licence** (`ASIO_OWNER_STEPS.md`) before any ASIO-enabled package goes out.

## 15. Windows Candidate 2 - the authorised run (14 Dec 2026): ASIO built in, 2 GUI checks failed, not distributed
- **Run** [49319731886](https://github.com/TwistedGenetics/Paula-s-Revenge/actions/runs/49319731886), branch
  `integration/windows-candidate-2`, label 1.01.0-beta.3.1-win.2.
- **Source** `ed09ba0`: code `ab71554`, workflow `d1f90e3` + `001ecac`.
- **Authorisation** `docs/tasks/WINDOWS_CANDIDATE_2_APPROVAL.md`. macOS job skipped; no other build.
- **Evidence** `evidence/windows_candidate_2_run_49319731886/`.

| Gate | Result |
|---|---|
| ASIO SDK | Steinberg's 2.3.4 archive: HTTP 200, 8 910 208 bytes, **SHA-256 = the pin** (d5ebf0c2…); asio.h and asiosys.h **= the pins**; iasiodrv.h 0b7d9786… (= JUCE's bundled copy; pinned since `f4bd394`) |
| MSVC compilation | pass, **`-- ASIO: on - ASIO SDK 2.3.4`** |
| Engine tests | **17 / 17 pass** |
| Cross-platform DSP (NEW-052) | **67 / 67 within tolerance: 32 bit-identical, 35 by tier (a), none by (b) or (c); largest 5.66e-07 (-128.1 dB)**. Every case's figures: `engine-tests_and_fx_tolerance.txt`. The bit-exact proof: NOT JUDGED on Windows, as designed. |
| Lock profile | measured; saved in full (`lock-profile.txt`) |
| Package | `TwistedTracker-Windows`, with ASIO (no NO-ASIO name); artifact 22 757 975 bytes, digest sha256:2d8a6f06a111e399d1ba392a5de0ef6a7c2e7b918a369283392af944e7c890d8 |
| ASIO distribution gate | **pass** |
| Native GUI (ui2_test) | **1357 / 1359 - 2 FAILED**; run guard control reported |

**Native GUI, in detail:**
- **NEW-043, keyboard after ATTACH: PASSES** (with `ab71554`). Before ATTACH, Windows' focus was in the plug-in's window, of this
  process, while another process's window was in front. The sizing checks also pass.
- **NEW-054: s6.7 and the five checks after it PASS.** The same pattern failed once elsewhere: TB7, *VST3 PRV Test SYNTH: its window
  closed - the native editor back in the page: no native view*, after a fixed `pump (150)` following a posted close. Corrected at
  `f4bd394`: `settle()`, and the page's state printed if it fails again.
- **NEW-049: WORKBENCH "painting never holds the audio lock past 1 ms" FAILED at 47.814 ms** (MUTATOR passed). This is the
  timing check that failed twice on Linux under load at 3-4 ms. Its "holds past 0.5 ms" line, which says whether the paint held
  the lock or the waiting thread was descheduled, was not in the log; the workflow logs it from `f4bd394`. **Threshold
  unchanged.** Unclassified until that line is seen, either from this run's `native-gui-windows` artifact (`ui2_test.txt`) or
  from the next run.
- **Section W (devices).**
  - Offered: Windows Audio, Exclusive, Low Latency, DirectSound and **ASIO (ASIO SDK 2.3.4)**.
  - Found: DirectSound found the runner's *Primary Sound Driver*; WASAPI and ASIO found no devices.
  - **Opening a device: NOT RUN.** The test opens only the shared type, Windows Audio, which had no output here.
  - **No audio hardware and no ASIO driver were tested** - that is the owner's checklist.

**Distribution: none.**
- ui2_test did not pass, a mandatory gate.
- The ASIO licence is not yet countersigned by Steinberg.
- No download link. The package is engineering evidence only.

**Linux after the corrections:** ui2_test 1351 / 1351; the CMake pin checks pass for the official copy and stop for altered or
non-official ones. Never native validation.

**Next, needing the owner:**
1. **A third Windows-only run** (additional expenditure): `f4bd394`, the NEW-054 TB7 correction and the logged lock holds.
   Whether NEW-049 passes there depends on the runner. If it fails again, the logged holds say whether it is a defect or the
   environment; its threshold is not changed either way.
2. **The ASIO licence** (`ASIO_OWNER_STEPS.md`).
3. *Optional:* `ui2_test.txt` from this run's `native-gui-windows` artifact, to classify NEW-049 now.
