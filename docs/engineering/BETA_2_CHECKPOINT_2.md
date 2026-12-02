# Private Beta 2 — integration checkpoint 2 (2 December 2026)

Responds to *Independent review checkpoint 1 response*. **Not a release candidate; nothing accepted.** Private Beta 1 (`a9ab385`) and
the Beta 1.1 GUI Preview (`6fe0f3c`) untouched; nothing merged into main.

## Exact commits

| Branch | Commits since checkpoint 1 (`e1f93b0`) |
|---|---|
| `reliability/beta-2` | `8a6829e` NEW-025 · `c8e1ae2` NEW-024 research · `52568f5` PR-AUD-001 rank 2 + PR-AUD-018 study |
| `gui/beta-2` | `554e812` dialogs / menus (modern + keyboard), mixer and effect tooltips, sample editor tags, review screenshots |
| `integration/beta-2` | `b63c069` CI consolidation + native lock profile · `d24307b`, `f8381a6` merges · this record |

## Review items

| # | Item | Done |
|---|---|---|
| 1 | Menus, dialogs, editor tooltips, keyboard navigation, high-DPI | **Dialogs and right-click menus** (one component) drawn as a modern plate with big words fitted to their keys (they overflowed before); **keyboard** in every skin: UP / DOWN / TAB move, RETURN / SPACE choose, ESC cancels, digits never choose. **Tooltips**: every mixer strip control and every effect parameter (synth controls since checkpoint 1). **High-DPI**: ui2_test's 1.5 / 2.0 checks and every review shot at 2×. Open: keyboard focus *traversal* across the main window's controls (see Risks), sample-editor button tooltips. |
| 2 | Full-size screenshots | `docs/gui/beta-2/review/` — 52 images: main, mixer, effect editor, modulation, automation, sample editor, dialog in MUTATOR, POLAR, MUTATOR HERITAGE, POLAR HERITAGE at 2880×1880 (1440×940 at 2×); the 13 synth pages in both HERITAGE skins at 1920×1080. |
| 3 | Heritage: development only, final acceptance against the mockups | Unchanged by this checkpoint; **the mockup images have still not reached engineering**. |
| 4 | NEW-022 / NEW-023 | For independent verification: `app.new022`, `files.robustness` NEW-023 (evidence in `evidence/reliability_beta2_2026-12-02/`). |
| 5 | PR-AUD-001 open; rank 1 natively; remaining contention | Kept OUTSTANDING. CI now runs `ctest -L profile` on macOS and Windows (lock holds incl. rank 1's old and new form; PR-AUD-018 study) and keeps `lock-profile.txt`. **Rank 2 corrected:** opening a song reset the old song's effects (delay / reverb memory) inside the lock just before replacing them — the audio waited 2.6–2.8 ms; now below the 1 ms recording threshold, load 25 → 9 ms. Ranks 3–4 proposed. RELIABILITY_BETA2 §7. |
| 6 | PR-AUD-018: keep the threshold, investigate | Threshold unchanged (2.0 ms). `aud018-study`: 0 / 150 over 2 ms on a quiet machine; under CPU saturation the waits are **lock-holder preemption** (the message thread descheduled while holding the lock) and **waiter preemption** (shown with nothing holding the lock: 8.0 ms). The original failure (2.104 ms against a 0.8 ms load) is the second. RELIABILITY_BETA2 §7. |
| 7 | NEW-024 research | NEW024_LOOP_RESEARCH.md: a 2-word (4-byte = 4-frame) ProTracker loop is a real loop and Paula repeats it → expected to **loop** on A500 / A1200 / A4000 and CLEAN; S950 / S1000 **not established** (no published Akai minimum). Proposed one-character change trialled and reverted: heritage 152 / 152 unchanged, only the two NEW-024 cases change. **Owner decision; nothing changed.** |
| 8 | WAV export failures reported as success | **NEW-025, corrected.** Reproduced on a real full disk: render returned success and the earlier MIX.wav was replaced by a cut-short file. Now every WAV (render, stems, CV, sample export) goes to a temporary, every write is checked, it is read back, then renamed over the old file; on failure the old file is kept and the error shown. FileTest NEW-025 (real full disk before / after; every step forced to fail). |
| 9 | Extended soak, native validation | Soak: see below. Native: the CI run of this checkpoint (macOS, Windows) with the lock profile; Windows i9 instructions in WINDOWS_WORKSTATION.md. |
| 10 | 25 skins, CHOPPAGE, heritage DSP | Retro skins 0–20: all 10 views identical to Beta 1.1 (210 / 210). CHOPPAGE identical to Beta 1 under 25 / 25 skins. Heritage 152 / 152 unchanged. |
| 11 | CI budget | Pushes build only `main`, `integration/**`, `release/**`, tags; docs-only commits don't build; superseded runs cancelled; workstream branches built on request. One CI run for this checkpoint. (Standard GitHub-hosted runners are free on a public repository, so this repository's builds don't draw on the $60 budget; kept few all the same.) |
| 12 | Continue Beta 2 without the workstation | Yes; WINDOWS_WORKSTATION.md is ready for when it is set up. |

## Test outcomes at the integration head

| Check | Result |
|---|---|
| ctest (15, Linux, integration `f8381a6`) | **15 / 15** |
| Heritage baseline | **152 cases, 0 changed, largest difference 0** |
| ui2_test | 147 / 147 (27 new: dialogs by keyboard in skins 0, 21, 24) |
| ui4_shots, skins 0 / 21 / 22 / 23 / 24 × 1280×800, 1440×940, 1920×1080 | 52 / 52 in all 15 runs |
| Retro skins 0–20, 10 views each, against Beta 1.1 | 210 / 210 identical |
| CHOPPAGE, 25 skins against Private Beta 1 | 25 / 25 identical |
| Soak, 60 minutes (integration `f8381a6`) | **passed** its criteria; timing worse than Beta 1's soaks — see *Soak* |
| CI (macOS, Windows), run 46880450188 on `f8381a6` | **green** — engine tests 7 / 7 and profile 2 / 2 on each; the only run this checkpoint |

## Soak (reported as measured)

`prv_soak_test 60` on integration `f8381a6`, Linux VM (2 vCPUs), **a `PRV_DEV_FAST` build (no link-time optimisation)**:
**SOAK PASSED** — 1 348 890 blocks, 71 675 edits, 119 autosaves (0 failed), no non-finite output, memory growth 6.6 MB (the harness's
own 20.6 MB timing record excluded, as in every soak). No message-thread lock hold over 0.5 ms; longest audio lock wait 2.11 ms.

**Worse timing than Private Beta 1's two 60-minute soaks:** 131 blocks over budget in CPU time (Beta 1: 16 and 20), 1 693 wall-clock
deadline misses (208 and 532), median p99 block time 637 µs (421 and 455). A first run was cut at minute 36 by a VM restart (not the
app; its log is kept) with the same picture (51 CPU-time overruns in 36 minutes).

Is Beta 2's code slower? An A / B on the same machine and the same build type, 10 minutes each, alternating
(`evidence/beta2_checkpoint2_2026-12-02/soak_ab/`):

| Run | wall-clock misses | over in CPU time | median p99 | longest lock wait |
|---|---|---|---|---|
| Beta 1.1 source (`912c97e`), `PRV_DEV_FAST` | 222 | 10 | 612 µs | 0 |
| Beta 2 (`f8381a6`), `PRV_DEV_FAST` | 314 | 19 | 667 µs | 2.1 ms |
| Beta 1.1 again | 380 | 16 | 792 µs | 0 |
| Beta 2 again | 288 | 17 | 658 µs | 0 |

The two overlap: **no measurable slowdown from Beta 1.1 to Beta 2**. The difference from the Beta 1 soaks is the build without
link-time optimisation and / or today's VM (it restarted twice during this work) — not separated here. **Open, required before a
Beta 2 candidate:** the 60-minute soak on a release-settings (LTO) build, run alone. PR-AUD-001 stays open; the 128-samples-or-more
restriction for long editing sessions stays.

## Native lock measurements (CI run 46880450188, from the job logs)

| | macOS (3 CPUs) | Windows (4 CPUs) | Linux VM (2 vCPUs) |
|---|---|---|---|
| RENDER / BOUNCE / RESAMPLE copy inside the lock (old): hold / audio wait, max | 59.7 / 59.7 ms | 26.8 / 26.1 ms | 87.3 / 87.1 ms |
| the same, copied outside (rank 1 correction) | 0.001 / 0.000 ms | 0.000 / 0.000 ms | 0.000 / 0.000 ms |
| opening a song (rank 2 correction): audio wait, max | 0.000 ms | 0.000 ms | 0.000 ms (was 2.6–2.8) |
| PR-AUD-018 study, 100 rounds, no load: waits ≥ 2.0 ms | 0 (worst 1.39) | 0 (worst 0.00) | 0 / 150 |

("0.000" = below the 1 ms level at which DIAGNOSTICS records a wait.)

## Remaining defects and risks

- **PR-AUD-001** outstanding (shared spin lock; lock-holder preemption is its general risk). **NEW-024** waits for the owner.
- **Keyboard focus traversal** of the main window's controls is not added: the tracker's keys (notes, hex digits, TAB between tracks,
  arrows) go to the pattern editor, and moving focus to controls would change that workflow. Dialogs and menus are keyboard-operable;
  a traversal scheme for pages (e.g. only on the synth and mixer pages, entered with a key of the owner's choosing) needs the owner's
  decision.
- **Heritage visual acceptance** blocked on the mockups.
- Integration risk: `Source/ui/Widgets.cpp` / `ChoiceBox.h` are shared by every page; owned by `gui/beta-2`.

## Critical path

Mockups (owner) → Heritage alignment. Without them, Beta 2's candidate can go ahead with Heritage held back as a separate follow-up,
as the authorisation allows. Next engineering: sample-editor and instrument-page tooltips, remaining editor polish from the review,
`release/private-beta-2` candidate.

## Packages

None (integration checkpoint). CI artifacts of the checkpoint run exist but are not beta packages.
