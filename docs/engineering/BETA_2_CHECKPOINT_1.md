# Private Beta 2 — Completed GUI Edition: integration checkpoint 1 (2 December 2026)

Instruction: *Beta 2 Accelerated Parallel Development Authorisation*. Claude implements, ChatGPT verifies, the owner approves.
**Not a release candidate and not accepted.** Private Beta 1 (`a9ab385`) and the Beta 1.1 GUI Preview (`6fe0f3c`) are untouched.

## Exact commits

| Branch | Commit | What |
|---|---|---|
| Starting point | **`912c97e`** (`integration/beta-1.1-gui-preview`; the same code as Beta 1.1's release `6fe0f3c` without its label) | every Beta 2 branch starts here, not from the older `gui/mutator-polar` |
| `gui/beta-2` (workstreams A–D) | `859643d` Heritage · `8d5dc08` mixer and editors · `eb25c0e` tooltips | |
| `reliability/beta-2` (E) | `8b4f510` regression evidence · `303e732` NEW-023 · `c67f507` report · `0c8cba8` NEW-022 + PR-AUD-001 rank 1 | |
| `integration/beta-2` (G, the single integration authority) | **`573869b`** | merges of the above |

Shared-file ownership: `Source/ui/**`, `Source/EditorModern.cpp`, `tools/gui_audit/**` → `gui/beta-2`; `Tests/**`, `Source/Autosave*`,
`Source/History.cpp`, engine and file code → `reliability/beta-2`; `PluginEditor.*`, `CMakeLists.txt`, `docs/engineering/*` registers and
status → integration only (workstreams propose register entries; integration enters them). `Source/engine/**` DSP: nobody (heritage policy).

## Workstreams and what is done

| | Workstream | Done at this checkpoint | Open |
|---|---|---|---|
| A | Modern synth completion | 13 pages, all controls reachable (Beta 1.1 clipping fixes kept); **tooltips on every synth control** (MUTATOR, POLAR, both HERITAGE; off in the retro skins); hover / focus / modulation feedback on heritage controls | keyboard focus traversal, disabled-state audit, high-DPI shots at 1.5 / 2.0 per synth page, rendering-time measurement per page |
| B | Mixer | strips on plates in the track colour, design-system faders and segmented meters, readouts in screens, channel / effect / plug-in pages | tooltips; owner look |
| C | Remaining editors | sample editor, automation, effect editor, modulation, sample page, instrument PARAMS, plug-in page use the shared painters; load dialog checked | menus and remaining dialogs (still the retro drawing); tooltips |
| D | Heritage | skins 23 MUTATOR HERITAGE and 24 POLAR HERITAGE (25 skins); host theme and instrument presentation separated (`Theme::hostOf`, `Theme::presentationOf`); one material per synth plus one set of painters (`Source/ui/heritage`); all 13 synths | **built from the written brief: the approved mockup images have not reached engineering** — alignment to them when received |
| E | Reliability | regression evidence for latency, plug-in undo, CHOPPAGE transport, sample edges, render block sizes; NEW-022 and NEW-023 corrected; PR-AUD-001 lock-hold ranking, rank 1 narrowed; NEW-024 recorded for the owner | PR-AUD-001 ranks 2–4 (proposed only); soak on the integration build |
| F | Validation | ui4_shots tooltip check; GA_STILL deterministic shots; chop_shots across 25 skins | contact sheets per view for B / C at three sizes |
| G | Integration | this checkpoint | Beta 2 candidate and `release/private-beta-2` |

Concurrency actually used: workstreams A–D and E ran as separate branches and worktrees (`wt-b2`, `wt-rel2`) with their own build
trees, sharing one 2-vCPU VM; integration merged them in `wt-i2`. CI builds each pushed branch on macOS and Windows in parallel. The
real-time soak is not run while other work loads the machine.

## Test outcomes at `573869b`

| Check | Result |
|---|---|
| ctest, 15 tests (Linux, `PRV_DEV_FAST` build), incl. `heritage.baseline` and the new `app.new022` | **15 / 15** |
| Heritage audio baseline | **152 cases, 0 changed, largest difference 0** |
| ui2_test | 120 / 120 |
| ui4_shots, skins 0, 21, 22, 23, 24 at 1440×940 (reachability, inside, overlap, mapping, tooltips) | 52 / 52 each |
| CHOPPAGE, skins 0–24, against Private Beta 1 | **25 / 25 identical** |
| Retro skins 0–20, every view against Beta 1.1 (increment 2) | 210 / 210 identical |
| Synth pages of skins 0–22 against Beta 1.1 (Heritage increment) | 299 / 299 identical |
| CI, macOS Universal and Windows x64 | **green** — run 46798863739 (Windows 22 min, macOS 20 min) |

Contact sheets: `docs/gui/beta-2/` — heritage 13 synths in both HERITAGE skins, editors in MUTATOR and POLAR, tooltips.

## Remaining defects and risks

- **PR-AUD-001** (audio-lock contention, CPU deadline overruns): **not resolved**. Rank 1 (render / bounce / resample copy) narrowed;
  ranks 2–4 proposed. Beta 1.1's 10-minute soak: 74 wall-clock misses, 1 in CPU time, 1.50 ms longest lock wait.
- **NEW-024** (a 4-frame loop at END plays once): heritage playback — owner decision; not changed.
- **PR-AUD-018 timing check** failed once under load (2.104 ms against 2.0 ms) and passed on three re-runs: recorded as load-sensitive,
  not relaxed.
- Integration risks: `Source/ui/Widgets.cpp` is edited by A, B, C and D (shared painters) — one branch (`gui/beta-2`) owns it to avoid
  conflicts; the Heritage look may change when the mockups arrive.

## Critical path

Mockup images (owner) → Heritage alignment → Beta 2 candidate. Everything else (A–C completion, soak, packages) proceeds without them;
by the instruction, Heritage ships as a separately controlled follow-up if it is not ready.

## Packages

None for this checkpoint (integration builds only; CI artifacts exist per run but are not beta packages).
