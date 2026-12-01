# Regression test report (Gates 2 and 3): interim, 1 December 2026

**Environment:**
- Ubuntu 24.04.5 LTS (x86_64, 2-core cloud VM)
- GCC 13.3.0, CMake 3.28.3, Ninja
- JUCE 8.0.4, built with `JUCE_USE_XRANDR=0 JUCE_USE_XINERAMA=0 JUCE_USE_XCURSOR=0 JUCE_ALSA=0 JUCE_JACK=0` (headless)

Logs are in [evidence/integration_2026-12-01/](evidence/integration_2026-12-01/).

## 1. Full suite at the start (baseline) — `engineering-audit` `cea30e2`, Release

`ctest --output-on-failure -j4`: **11 / 11 passed**, 360.8 s ([ctest_audit_cea30e2.log](evidence/integration_2026-12-01/ctest_audit_cea30e2.log)).

| Test | Result | Time |
|---|---|---|
| engine.all | PASS | 360.8 s |
| engine.helix / tg101 / ring / studio / audit | PASS | |
| files.robustness | PASS | 47.1 s |
| app.processor (RT sweep, oversized blocks, lock-free save) | PASS | |
| lab.smoke / lab.calibrate / lab.gate | PASS | |

**CI.** GitHub Actions on `engineering-audit` at `cea30e2` (run 46543431815), macOS universal and Windows x64: **success**.

The run before it, at `6bfbba0`, failed on macOS (COMPAT-001: FMA in the test's own values). That was fixed in `e48eab6`;
see WORKLOG §16.

## 1a. Full suite after this work's correction (NEW-018), Release

`ctest -j2`: **12 / 12 passed**, 290 s ([ctest_after_fix.log](evidence/integration_2026-12-01/ctest_after_fix.log)). That
is the 11 above plus `instruments.integration`.

## 2. New: instrument integration tests (`prv_instrument_test`, ctest `instruments.integration`)

| Build | Instruments | Result | Log |
|---|---|---|---|
| Release, final (with NEW-018 corrected; C6b added) | CRAFTY 0.25, CHOPPAGE 0.17.5 | **25 / 25** | `instrument_test_release.log` |
| Release, before NEW-018's correction | same | C6b **failed** (arp presets depend on block size) | report §3a |
| Release, `main` `e9348ec` | CRAFTY 0.21, CHOPPAGE 0.17.2 | **17 / 25** (C2, C3, C7 ×4, C10, P2b fail) | `instrument_test_MAIN_e9348ec.log` |
| RelWithDebInfo, ASan + UBSan (`-fno-sanitize-recover=undefined`), leak check on | same, before NEW-018 | **21 / 21**, no sanitiser report | `instrument_test_asan_ubsan.log` |
| RelWithDebInfo, ThreadSanitizer | same, before NEW-018 | **21 / 21**, **0** race reports | `instrument_test_tsan.log` |
| Release, previous versions (A/B) | CRAFTY 0.21, CHOPPAGE 0.17.2 | 21 / 24: **fails C2, C3, P2b** | `instrument_test_PREVIOUS_crafty021_choppage0172.log` |
| ThreadSanitizer, previous versions | same | 18 / 21; **28 race reports** (CRAFTY `cr_wt_build`, CHOPPAGE `SlotContent`) | `instrument_test_PREVIOUS_tsan.log` |

In the sanitiser builds the allocation and lock hooks are off, so C10, C10b and P7 do not run there; hence 21 checks.

The previous-version rows show that the checks detect the defects the upstream corrections fixed.

**Upstream suites run here:**
- Crafty host tests at `ab4ef0b`: synth / inst / src / wav all ok, ASan + UBSan.
- Choppage core at `16ec3b0`: 176 / 176 in plain, TSan and ASan + UBSan builds.

## 3. Phase E: recent features

| Feature | Commit | Existing test | Result | The instruction's items not yet covered |
|---|---|---|---|---|
| SNAP TO HITS | `9b06cd4` | `EngineTest` (v1.01 SNAP TO HITS: Sxx part starts on the nearest hit) | PASS (engine.all) | Every listed case beyond the existing one: quiet / loud hits, close transients, short and stereo samples, silence, no transients, marker alignment, the saved bit's compatibility. Also: an RT-path check that the analysis stays off the audio thread. |
| Sample playback boundaries | `55fd1ff` | `EngineTest` (PLAY / Space from START to END) | PASS (engine.all) | Cursor playback, highlight, instrument-vs-preview semantics, loops, and out-of-range reads under ASan |
| AU / VST3 undo / redo | `cceff16` | None found in Tests/ | **unverified** | All listed items. They need real plug-ins: on macOS (AU, VST3) or with Linux VST3 plug-ins, which are not installed here. |
| Effect command builder, CHOPPAGE pattern integration | various | `testChoppageCommands` (U / S timing against a stand-in synth) | PASS (engine.all) | Ranges, invalid input, undo, persistence, keyboard navigation, older projects |

**Phase E is not complete.** The items above are the next regression work. They are listed as *not performed*, not as
passed.

## 4. Tests not performed, and why

| Test | Why |
|---|---|
| AU / VST3 compatibility (auval, pluginval) | Needs macOS and installed plug-ins. Upstream CI builds them (green) but does not validate them. |
| CI for this work's commits | Pushing triggers it; the result is recorded in ENGINEERING_STATUS.md when known. |
| Long-duration stability (hours) | Not started (Phase I). |
| Offline-render consistency, PDC, transport | Phase I, not started. |
