# Paula's Revenge 1.01.0-beta.1.1 — Beta 1.1 GUI Preview: release notes, evidence and known issues

**Not accepted.** This candidate waits for ChatGPT's independent review and the owner's approval. It does not replace Private Beta 1,
which stays the frozen reference baseline (`release/private-beta-1` at `a9ab385`). Not a public release.

## Exact source

| Item | Value |
|---|---|
| Integration branch | `integration/beta-1.1-gui-preview` |
| Merge | `bfbdfb1` — `gui/mutator-polar` `942d37c` merged into `engineering-audit` `455db86`, no conflicts |
| Corrections on top | `ba779fa` — no modern synth control out of reach; CHOPPAGE evidence tool; `PRV_DEV_FAST` build option (off by default) |
| Release branch | `release/beta-1.1-gui-preview`: the integration commit + one commit setting the build label `beta.1.1` (see *Packages*) |
| Version shown | DIAGNOSTICS: `1.01.0-beta.1.1 (commit …)`; the app's version number stays 1.01.0 |
| Instruments | CRAFTY 0.25, CHOPPAGE 0.17.5, HELIX 0.5.5 (as Beta 1) |
| DSP | reference implementations, as Beta 1; `PRV_DSP_BLEP_OSC`, `PRV_DSP_CRAFTY_SRC`, `PRV_DSP_DRIVE_OS4` off |

## What is in it, against Private Beta 1

1. **The MUTATOR and POLAR interfaces** (skins 21 and 22): the main window, the pattern editor, the side panels, the spectrum, and the
   13 built-in synth pages drawn as modern hardware panels (knobs, faders, keys, drum pads). Choose them from the SKIN menu.
2. **Reliability corrections reviewed since Beta 1** (`engineering-audit` up to `455db86`): the soak and journey test harnesses, the
   heritage DSP baseline test, NEW-020 / NEW-021 recovery paths, and the CPU-overrun investigation (PR-AUD-001 report §7).
3. **Version-specific autosave**: this build keeps its autosaves and crash flag in `Autosave/beta.1.1`, apart from Beta 1's.
4. **Heritage protection**: the Amiga (A500 / A1200 / A4000 / CLEAN, stepped, 8-bit, 8CH grit, LED) and Akai (S950 / S1000) playback
   and the character DSP are unchanged, and a baseline test (`heritage.baseline`) proves it on every build.

Unchanged: the project file format (v37 — Beta 1 opens what this build saves), presets, parameters and automation ids, the 21 retro
skins, CHOPPAGE, workflows and shortcuts. One settings key is added (`modernScopes`), which Beta 1 ignores.

## Corrections made for this package (critical defects / inaccessible controls first)

| Defect | Where | Fix | Evidence |
|---|---|---|---|
| MORPH's MORPH FILTER / FILTER 2 / ENV boxes and GRAIN's lower rows cut off at the bottom of the page (12 controls out of reach) | MUTATOR / POLAR, 1280×800 and 1440×940, side panels shown | A modern synth page that cannot fit beside the side panels takes the window's width on that tab, as the mixer does; it re-checks when its tab or synth changes. The column count is also chosen to make the tallest column shortest. Modern skins only. | ui4_shots: 0 controls outside the page at 1280×800, 1440×940, 1920×1080 in both skins |

No other critical defect or inaccessible control was found by the checks below.

## Evidence (Linux, headless, on `ba779fa`; files in `evidence/beta-1.1_2026-12-01/`)

| Check | Result |
|---|---|
| ctest, 14 tests, including `heritage.baseline`, `beta.journeys`, `files.robustness`, `app.processor` | 14 / 14 passed |
| ui2_test (controls, resizing, high DPI, keyboard, GUI performance, audio thread) | 120 / 120 passed |
| ui4_shots, 13 synth pages × skins 0, 21, 22 × 1280×800, 1440×940, 1920×1080 — every parameter has one control, reachable on some tab or in its state, inside the page, no overlaps, each control moves its own parameter only | 39 / 39 checks in each of the 9 runs |
| Retro skins 0–20, synth page shots, against `gui/mutator-polar` | 273 / 273 pixel-identical |
| CHOPPAGE panel, skins 0–22 here against skins 0–20 in Private Beta 1 | 23 / 23 pixel-identical (and identical across skins) |
| Soak, 10 minutes real time (128 samples at 48 kHz, editing and autosave) | passed — see *Soak* below |
| CI on the integration commit `ba779fa`, macOS Universal and Windows x64 (engine tests included) | green — run 46770629250 |
| CI on the release commit `6fe0f3c` | green — run 46774630260, engine tests 6 / 6 on macOS and on Windows |

Screenshots: `docs/gui/beta-1.1/` (MORPH and GRAIN in both skins; MORPH's second tab widened; CHOPPAGE under MUTATOR).

Reached in their states rather than always shown (by design, same as the retro skins): SUB's BEAT rows (BEAT HZ / BEAT ST), GRANULAR's
SAMPLE, PAD's layer SAMPLE rows, and the 808 / 909 voices in groups of four (VOICES 1-4 / 5-8 / 9-12) on a narrow page.

## Soak

`prv_soak_test 10` on `ba779fa` (2-core cloud VM, the JUNGLE 170 fixture, editing ~20 times a second, autosave every 30 s):
**SOAK PASSED** — 225 006 blocks, 11 970 edits, 19 autosaves (0 failed), no non-finite output, memory growth 4.8 MB after the first minute.

Reported as measured, not filtered: **74 blocks missed their 2.667 ms deadline on the wall clock; 1 of them was over budget in the audio
thread's own CPU time** (block 160 054: 2.708 ms CPU, 33 blocks after an edit — `soak_slow_blocks.txt` in the run folder). Longest lock
wait 1.50 ms (minute 2). This is the same picture as Beta 1's 60-minute soak and PR-AUD-001 (REALTIME_SAFETY_REPORT §7): the GUI work adds
nothing to the audio thread, and the restriction stays **128 samples or more for long editing sessions**. Not a long-duration result: the
60-minute Beta 1 soak remains the long run. Log: `evidence/beta-1.1_2026-12-01/soak_10min_ba779fa.log`.

## Packages

Release commit **`6fe0f3c`** (`release/beta-1.1-gui-preview`; `ba779fa` + the label). CI run **46774630260 — green**.

| Package | Artifact | Size | SHA-256 of the artifact download (GitHub's digest) |
|---|---|---|---|
| macOS Universal (arm64 + x86_64) `.app` + INSTALL.txt | `PaulasRevenge-macOS` | 53 333 160 bytes | `45c2898eb7734d4540f62b13c78c223ecfb8d921b5fbf835b4f7802a5b6a80bb` |
| Windows x64 + INSTALL.txt | `PaulasRevenge-Windows` | 22 192 029 bytes | `99729bc52dedb338173dba9eaad3360c51a70b826b5b07d1f5df89a7c1bff5db` |

- Download: the run's page → *Artifacts* (GitHub sign-in needed). Artifacts expire on 1 March 2027.
- The digests are GitHub's SHA-256 of each artifact as downloaded (the outer zip); engineering cannot download artifacts here to hash
  the inner zip. Check after download: `shasum -a 256 PaulasRevenge-macOS.zip` / `Get-FileHash PaulasRevenge-Windows.zip`.
- In that run: files.robustness, app.processor, instruments.integration, beta.journeys, heritage.baseline, engine.all — passed on both.
  macOS **ad-hoc signed, not notarised**; Windows **unsigned**, **ASIO included**.
- No GitHub Release is created (that job runs for `main` only). Check the version after unpacking: DIAGNOSTICS must show
  `1.01.0-beta.1.1 (commit 6fe0f3c…)`.
- Same artifact names as Beta 1 (`PaulasRevenge-macOS` / `-Windows`): keep the downloads in separate folders.

## Keeping it beside Private Beta 1

As [BETA_COEXISTENCE.md](BETA_COEXISTENCE.md), with `beta.1.1` in place of `beta.2`: unpack into its own folder (e.g.
`/Applications/Paula Beta 1.1/`, `Documents\Paula Beta 1.1\`), never over Beta 1; autosaves stay apart; settings, instruments and projects
are shared safely (same formats). Run one at a time.

## Known issues and limitations

Everything in [PRIVATE_BETA_KNOWN_ISSUES.md](PRIVATE_BETA_KNOWN_ISSUES.md) still applies (no finding has been closed or downgraded by this
package). In addition:

1. **GUI checks are headless on Linux.** Layout, mapping and pixel checks ran on a virtual display at scale 1.0 (ui2_test covers 1.5 and
   2.0 scaling). Retina and Windows high-DPI rendering, fonts and real-screen behaviour need the owner's look on both machines.
2. **The mixer, the remaining editors (sample, instrument, FX), dialogs and menus** are still drawn in the retro style under MUTATOR /
   POLAR (workstreams B and C). They work as before.
3. **Heritage skins** (MUTATOR HERITAGE, POLAR HERITAGE) are not in this build.
4. **A modern synth page that needs the width hides the side panels on that tab**; they come back on the next tab or view. The retro
   skins are unaffected.
5. macOS ad-hoc signed, not notarised; Windows unsigned — as Beta 1.

## Tag (for the owner — tag pushes are refused from this environment)

```
git fetch origin
git tag -a v1.01.0-beta.1.1 6fe0f3c -m "Paula's Revenge 1.01.0-beta.1.1 (Beta 1.1 GUI Preview)"
git push origin v1.01.0-beta.1.1
```

Only after acceptance. The repository is public, so the tag is public; pushing it starts a CI build (no release: that job is for `main`).
