# Paula's Revenge 1.01.0-beta.2 — Private Beta 2, Completed GUI Edition: release notes, evidence and known issues

**Candidate. Not accepted.** It waits for ChatGPT's independent review and the owner's approval. It does not replace Private Beta 1
(`release/private-beta-1` at `a9ab385`) or the Beta 1.1 GUI Preview (`release/beta-1.1-gui-preview` at `6fe0f3c`); both stay as they
are. Not a public release.

## Exact source

| Item | Value |
|---|---|
| Release branch / commit | `release/private-beta-2` at **`17dfb6e`** (`17dfb6ec3ed1d79830e8470e6090929782309d0e`) = integration `40489f9` + one commit setting the label `beta.2` |
| Started from | `912c97e`, the integrated Beta 1.1 source (the same code as Beta 1.1's release `6fe0f3c` without its label) |
| Workstream branches | `gui/beta-2` `3d828a0`, `reliability/beta-2` `52568f5`, merged by `integration/beta-2` |
| Version shown | Help ▸ Save Diagnostics Report: `1.01.0-beta.2 (commit 17dfb6e…)`; the app's version number stays 1.01.0 |
| Instruments | CRAFTY 0.25, CHOPPAGE 0.17.5, HELIX 0.5.5 (as Beta 1) |
| DSP | reference implementations; `PRV_DSP_BLEP_OSC`, `PRV_DSP_CRAFTY_SRC`, `PRV_DSP_DRIVE_OS4` off |

## What is new, against the Beta 1.1 GUI Preview

1. **The modern interface carried through the rest of the app** (MUTATOR and POLAR): the mixer (strips, faders, meters, channel,
   effect and plug-in pages), the sample editor, automation, modulation, the effect editor, the instrument pages, and every dialog
   and right-click menu.
2. **Tooltips** on every synth control, every mixer strip control, every effect parameter and every sample-editor control: what it
   is, its range and default, and what the mouse does. Large dark text on a light card. Modern and Heritage skins only.
3. **Dialogs and menus by keyboard** (every skin): UP / DOWN or TAB move a highlight, RETURN or SPACE choose it, ESC cancels. Digits
   and note keys never choose anything.
4. **Two more skins — provisional: MUTATOR HERITAGE (23) and POLAR HERITAGE (24).** The MUTATOR or POLAR window around synth pages
   that keep each instrument's own hardware identity (25 skins in all). **Built from the written brief: the owner's approved mockup
   images have not reached engineering, so their look is not final** and they are offered for comment, not for acceptance. Everything
   else in this build stands without them.
5. **Reliability corrections:**
   - **WAV export (NEW-025 / PB-001):** a render, stem, CV file or sample export that fails (full disk, removed drive) now says so, and
     the earlier file of that name is kept. Before, it could report success and leave a cut-short file.
   - **Undo and plug-ins (NEW-022):** UNDO of BACK TO A SAMPLE, CLEAR or LOAD INSTRUMENT brings a plug-in back with the settings it had.
   - **Recovery (NEW-023):** after a refused or interrupted autosave rename, SAVE after a recovery could overwrite the previous
     song's file. It can't now.
   - **Audio lock (PR-AUD-001, still open):** RENDER WAV / BOUNCE / RESAMPLE no longer hold the audio lock while copying the song
     (measured natively: up to 59.7 ms of audio wait on macOS and 26.1 ms on Windows before; none after), and opening a song no
     longer makes the audio wait while old effects are cleared.

Unchanged: the project file format (v37 — Beta 1 and Beta 1.1 open what this build saves), presets, parameters and automation ids, the
21 retro skins (pixel-identical), CHOPPAGE (pixel-identical under all 25 skins), workflows and shortcuts, and all audio: the Amiga
(A500 / A1200 / A4000), CLEAN and Akai (S950 / S1000) playback and the character DSP — 152 reference renders unchanged. The held DSP
changes (`PRV_DSP_BLEP_OSC`, `PRV_DSP_CRAFTY_SRC`, `PRV_DSP_DRIVE_OS4`) are off.

## Evidence

Linux, headless, on integration `40489f9` unless noted; files in `evidence/beta2_candidate_2026-12-02/` and `docs/gui/beta-2/`.

| Check | Result |
|---|---|
| ctest, 15 tests (engine, files, app, journeys, instruments, heritage) | **15 / 15** |
| Heritage audio baseline | **152 cases, 0 changed, largest difference 0** |
| ui2_test (controls, resizing, high-DPI 1.5 / 2.0, keyboard, dialogs by keyboard, tooltip coverage, GUI performance, audio thread) | **160 / 160** |
| ui4_shots: 13 synth pages × skins 0, 21, 22, 23, 24 × 1280×800, 1440×940, 1920×1080 — every parameter has one reachable control, inside the page, no overlaps, moves its own parameter only, has its tooltip | **52 / 52 in all 15 runs** |
| Retro skins 0–20, 10 views each, against Beta 1.1 | **210 / 210 pixel-identical** |
| CHOPPAGE panel, skins 0–24, against Private Beta 1 | **25 / 25 pixel-identical** |
| CI on the release commit `17dfb6e`, macOS Universal and Windows x64 | **green** — run 46951082960; engine tests 7 / 7 and lock profile 2 / 2 on each |
| Soak, 60 minutes, release settings | **passed** — below |

**Soak (reported as measured).** `prv_soak_test 60`, a release-settings (link-time optimised) build of integration `f8381a6`, run alone
on the 2-vCPU Linux VM: **SOAK PASSED** — 1 349 498 blocks, 71 741 edits, 119 autosaves (0 failed), no non-finite output, memory growth
5.7 MB. 34 blocks over budget in CPU time and 1 009 wall-clock deadline misses (Private Beta 1's two soaks: 16 and 20; 208 and 532);
longest audio lock wait 1.11 ms; median p99 block time 560 µs. The only source change between `f8381a6` and the candidate is the
sample editor's tooltip text (`SampleEditor.cpp`, +55 lines, no audio code). An earlier run on a build without link-time optimisation
gave 131 CPU-time overruns; an A / B against Beta 1.1 on that same build type showed no measurable slowdown (BETA_2_CHECKPOINT_2.md).
Somewhat more overruns than Beta 1 on a noisy shared VM: **not claimed as equal, and PR-AUD-001 stays open.**

**Native lock measurements (CI run 46951082960):** render / bounce / resample copy and opening a song: audio wait 0.000 ms (below the
1 ms recording level) on both platforms. PR-AUD-018 study, 100 rounds each: no wait of 2.0 ms or more on one runner; **one round of
100 at 3.4 ms on the other** (a shared CI machine; consistent with the preemption finding in RELIABILITY_BETA2 §7, and the reason the
finding stays open).

Not done here: the app has not been run on a real Mac or Windows screen by engineering; the owner's evaluation is that test.

## Packages

CI run **46951082960 — green**, release commit `17dfb6e`.

| Package | Artifact | Size | SHA-256 of the artifact download (GitHub's digest) |
|---|---|---|---|
| macOS Universal (arm64 + x86_64) `.app` + INSTALL.txt | `PaulasRevenge-macOS` | 53 465 147 bytes | `628f51f8b03be4c436e9b0d8e56269fc1dfee99813d6359b8c4b1da0b56805f3` |
| Windows x64 + INSTALL.txt | `PaulasRevenge-Windows` | 22 239 215 bytes | `5c182ef341c5c4d050e7980cf724ca0f599891d670a249d80d02a0a38e975d41` |

- Download: https://github.com/TwistedGenetics/Paula-s-Revenge/actions/runs/46951082960 → *Artifacts* (GitHub sign-in needed).
  Artifacts expire on 2 March 2027.
- The digests are GitHub's SHA-256 of each artifact as downloaded (the outer zip); engineering can't download artifacts to hash the
  inner files. Check: `shasum -a 256 PaulasRevenge-macOS.zip` / `Get-FileHash PaulasRevenge-Windows.zip`.
- macOS **ad-hoc signed, not notarised**; Windows **unsigned**. Same artifact names as the earlier betas: keep the downloads apart.
- No GitHub Release is created (that job runs for `main` only).

## Keeping it beside the earlier betas

As [BETA_COEXISTENCE.md](BETA_COEXISTENCE.md): unpack into its own folder (e.g. `/Applications/Paula Beta 2/`, `Documents\Paula Beta 2\`),
never over Beta 1 or Beta 1.1. Autosaves and the crash flag are kept in `Autosave/beta.2`, apart from the others'. Settings, instruments
and projects are shared safely (same formats). Run one at a time. **One effect to know:** if you leave the skin on MUTATOR HERITAGE or
POLAR HERITAGE and then start Beta 1 or Beta 1.1, that build doesn't know skins 23 / 24 and shows its last skin (POLAR) instead; nothing
is lost, and Beta 2 shows the Heritage skin again.

## Known issues and limitations

Everything in [PRIVATE_BETA_KNOWN_ISSUES.md](PRIVATE_BETA_KNOWN_ISSUES.md) still applies unless listed as corrected above. In addition:

1. **Heritage skins are provisional** (above): included for the owner's evaluation by the owner's direction of 2 Dec 2026, not
   visually accepted; alignment with the approved mockups is deferred to the next GUI refinement update.
2. **PR-AUD-001 is not resolved.** One lock is still shared by the audio and the interface. Keep to **128 samples or more** for long
   editing sessions. See *Soak* in the evidence.
3. **NEW-024, not changed (owner decision pending):** a loop of exactly 4 frames that ends at the sample's end plays once instead of
   looping. On an Amiga it would loop. Research and a tested one-line proposal: NEW024_LOOP_RESEARCH.md.
4. **Keyboard:** dialogs and menus are keyboard-operable; moving the keyboard *focus* around the main window's controls is not added,
   because note, hex and TAB keys belong to the pattern editor (owner decision).
5. **GUI checks are headless on Linux** (virtual display; 1.0, 1.5 and 2.0 scale). Real Retina and Windows high-DPI rendering, fonts
   and feel need the owner's look on both machines.
6. macOS ad-hoc signed, not notarised; Windows unsigned — as before.

## Tag (for the owner — tag pushes are refused from engineering's environment)

```
git fetch origin
git tag -a v1.01.0-beta.2 17dfb6e -m "Paula's Revenge 1.01.0-beta.2 (Private Beta 2, Completed GUI Edition)"
git push origin v1.01.0-beta.2
```

Only after acceptance. The repository is public, so the tag is public; pushing it starts one CI build (no release: that job is for `main`).
