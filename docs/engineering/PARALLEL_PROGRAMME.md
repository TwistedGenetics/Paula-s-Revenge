# Accelerated Parallel Development Programme: plan, schedule and how it actually runs

Instruction *Accelerated Parallel Development Programme* (1 Dec 2026). Claude implements, ChatGPT verifies, the owner approves.
Kept short on purpose (lean reporting); evidence lives in the documents it links.

## 1. What parallelism is available (measured, not assumed)

| Resource | Reality | Consequence |
|---|---|---|
| Engineering machine | one cloud VM, 2 cores, 7 GB RAM | builds and GUI runs share the two cores; a real-time soak must run alone (other work distorts its timing) |
| Separate agents in isolated environments | requested once; **refused** in this session | the workstreams are run one after another by one implementer, interleaved while builds and CI run |
| CI | GitHub-hosted macOS and Windows runners, one run per pushed branch | the useful parallelism: each branch push builds and tests on both platforms while local work continues |
| Owner's Windows i9 / 64 GB | optional, owner-run (section 5); **no self-hosted runner** is connected to the public repository | a second, faster local test machine when the owner wants one |
| ccache | not installable here (package sources refused) | no compile cache; see section 3 |

So "parallel" here means: independent branches and CI runs in flight at once, with one implementer. Elapsed time is reported apart from
active effort below.

## 2. Workstreams and dependency-based schedule

Provisional; elapsed days assume CI turnarounds of ~30 min (Windows is the slower job) and the owner's / reviewer's response times,
which are not under engineering's control and are not counted as active effort.

| | Workstream | Depends on | State (2 Dec 2026) | Active effort left | Elapsed (est.) |
|---|---|---|---|---|---|
| G | Integration: Beta 1.1 GUI Preview | — | **candidate built** — [BETA_1_1_GUI_PREVIEW.md](BETA_1_1_GUI_PREVIEW.md) | packaging record only | day 0–1, then review |
| E | Reliability (register items, feedback P0s) | owner feedback | continuing on `engineering-audit`; nothing open at P0 | as feedback arrives | continuous |
| F | Testing (tiers below, GUI automation) | — | ui2_test, ui4_shots, chop_shots, heritage baseline, soak in place | contact sheets for B / C as they land | continuous |
| A | Modern synth pages | — | 13 pages done, all controls reachable | refinements from the owner's look | after Beta 1.1 feedback |
| B | Mixer (MUTATOR / POLAR) | A's painters | not started | ~1–1.5 days | days 1–3 |
| C | Remaining editors, dialogs, menus | A's painters | not started | ~1.5–2 days | days 2–4 |
| D | Heritage skins | **the approved mockups (not received)**; architecture below | architecture planned, no code | ~2–3 days once the mockups are here | days 3–5+ |
| — | Beta 2 (complete GUI) | B, C; D only if ready | — | integration + checks ~0.5 day | days 4–5 |

Release order (instruction): Beta 1.1 first; Beta 2 = the complete GUI, Heritage included only if ready.

## 3. Build optimisation (measured; floating-point semantics unchanged)

- `PRV_DEV_FAST` (CMake option, **off by default**): drops link-time optimisation for local development builds only. Releases and CI
  keep LTO. It changes no compiler floating-point flag (no `-ffast-math`, no `/fp:fast`); the heritage baseline is checked on a
  `PRV_DEV_FAST` build to confirm the audio is the same. Measured figures: section 6.
- Not done, deliberately: unity builds (would change translation units and need a separate review), precompiled headers for JUCE
  (small gain, more CI risk), compiler flag changes affecting maths.

## 4. Tiered testing

| Tier | When | What | Time (2-core VM) |
|---|---|---|---|
| 1 | every edit | the changed target builds; the matching quick ctest label (`ctest -L quick`) | 1–3 min |
| 2 | every commit | ctest without the long engine runs; ui4_shots in the touched skin at 1440×940 | ~5 min |
| 3 | every push | CI on macOS and Windows (engine tests); locally ui2_test and ui4_shots at three sizes in skins 0 / 21 / 22 | ~30 min CI |
| 4 | release candidate | full ctest (14, incl. `heritage.baseline`), ui2_test, ui4_shots ×9, retro-skin pixel comparison (273), CHOPPAGE comparison (23), a soak run alone | ~1.5 h |

## 5. Optional: testing on the owner's Windows i9 (no runner, nothing connected to GitHub)

The full guide (build, ctest, heritage, soak, lock profile, CPU profiling, offline render, memory) is now
[WINDOWS_WORKSTATION.md](WINDOWS_WORKSTATION.md); the short version:

Only if the owner wants a faster local check; nothing here is required for a beta.

```
git clone https://github.com/TwistedGenetics/Paula-s-Revenge.git && cd Paula-s-Revenge
git checkout release/beta-1.1-gui-preview
cmake -B build -S . -G "Visual Studio 17 2022" -A x64 -DPRV_STEMS=OFF
cmake --build build --config Release -j 16
ctest --test-dir build -C Release --output-on-failure
```

Visual Studio 2022 with the C++ workload, CMake 3.22+ and Git are needed; JUCE is downloaded by CMake. A full build takes minutes on
the i9 instead of ~15 min here. Send the ctest summary (last 20 lines) through ChatGPT as feedback. The packaged app from CI is still
the build to test the interface with.

## 6. Measurements

Measured on this 2-core VM, 2 Dec 2026, integration source (`ba779fa`), Release, no stems:

| Build | Time |
|---|---|
| Full build, everything (230 steps), `PRV_DEV_FAST=ON` | 426 s (7.1 min) |
| Full build with LTO (the release setting) | ~10–15 min (earlier runs on this VM; dominated by serial LTO links) |
| One GUI file changed (`EnginePage.cpp`) → the app rebuilt, `PRV_DEV_FAST=ON` | **13 s** |
| The same, with LTO | **172 s** |
| `heritage.baseline` + `lab.*` on the `PRV_DEV_FAST` build | 4 / 4 passed (the audio matches the reference renders) |

So the GUI edit–check loop is ~13× faster locally. Releases, CI and every figure in the beta documents use the LTO build.

## 7. Heritage skins: architecture (planned; no code until the mockups arrive)

Goal: MUTATOR HERITAGE and POLAR HERITAGE as **additions**, keeping each instrument's hardware identity with a modern finish.

- **Two independent choices instead of one skin switch:** the *host theme* (MUTATOR or POLAR: main window, panels, pattern editor) and
  the *instrument presentation* (MODERN — today's synth panels — or HERITAGE — each synth's own hardware layout and identity, finished
  in the host's materials). Four combinations.
- **Skin ids stay append-only:** 21 MUTATOR and 22 POLAR keep their meaning (MODERN presentation); 23 MUTATOR HERITAGE and 24 POLAR
  HERITAGE are added. Saved settings keep one `skin` number, so nothing old changes. A build that doesn't know 23 / 24 (Beta 1) clamps
  them to its last skin (22, POLAR) — readable, not broken; recorded as a known coexistence effect.
- **No duplicated GUI:** one EnginePage. `modern::appliesTo` splits into "host is modern" and "instrument presentation" (MODERN /
  HERITAGE); the synth page asks for the presentation, the painters take the host's tokens. A heritage page reuses the page's own
  controls and parameter bindings; only the layout table and the paint differ, so presets, automation ids and mappings cannot drift.
- **Order:** CRAFTY, HELIX, ACID, TG-101 first, then the other nine.
- **Checks (each synth):** ui4_shots in skins 23 / 24 at three sizes (all controls reachable, inside, no overlap, own parameter only),
  DPI 1.0 / 1.5 / 2.0 via ui2_test, preset recall and automation unchanged (same MAP lines as skin 0), skin switching 0 ↔ 21–24 live,
  CHOPPAGE comparison, and the retro pixel comparison (273) unchanged.
- **Blocked on:** the approved mockups. The instruction says they were approved, but they did not reach engineering; without them the
  look of each heritage panel would be engineering's guess, which is an identity decision for the owner.
