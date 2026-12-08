# Engineering status: Paula's Revenge (1 December 2026)

This is the canonical status page for the instruction *Engineering Integration and DSP Validation* (1 Dec 2026).

**Roles:**
- Claude implements.
- ChatGPT verifies independently.
- The product owner approves.

**Nothing here is engineering-approved.** Gates 5 and 6 are open.

## 0. Current: Private Beta 1 (instruction of 1 December 2026)

- Candidate branch `release/private-beta-1` (from `engineering-audit` `44643d4`, + label commit `d07652b`, + CI fix `a9ab385`);
  exact build in [PRIVATE_BETA_RELEASE_NOTES.md](PRIVATE_BETA_RELEASE_NOTES.md). Stopped at the private-beta independent acceptance
  checkpoint (PB-6); PB-7 (owner) not requested before it.
- Three P0s found and corrected by this programme: NEW-019, NEW-020, NEW-021. PR-AUD-001 measured, P2 proposed.
- One page: [PRIVATE_BETA_READINESS_REPORT.md](PRIVATE_BETA_READINESS_REPORT.md). Plan and estimates:
  [PRIVATE_BETA_RELEASE_PLAN.md](PRIVATE_BETA_RELEASE_PLAN.md). Matrix: [PRIVATE_BETA_TEST_MATRIX.md](PRIVATE_BETA_TEST_MATRIX.md).
- **CI note:** `engineering-audit` `46b73ab` and `74c4a91` failed CI (the new soak harness did not build on macOS / Windows). Fixed
  in `b738f8a` (`a9ab385` on the release branch): run 46693060009 green on macOS and Windows.
- **B-1 (repository visibility): no longer a blocker.** The owner decided on 1 December 2026 that the repository stays public for this
  stage ([GOVERNANCE.md](GOVERNANCE.md)); the exposure stays a documented commercial consideration.

## 0d. Current: Beta 3 — checkpoint 0, planning (8 December 2026)

- Backlog registered (34 feedback items); plan and open decisions in [BETA_3_PLAN.md](BETA_3_PLAN.md), awaiting engineering review.
  Nothing implemented; no reported defect reproduced yet. Private Beta 2 (`17dfb6e`) and the earlier betas preserved.

## 0c. Current: Private Beta 2 — integration checkpoint 2 (2 December 2026)

- `integration/beta-2`: Heritage skins (25 skins), modern mixer / editors / dialogs / menus, tooltips, reliability corrections
  NEW-022, -023, -025, PR-AUD-001 ranks 1-2. Not a candidate. Records: [BETA_2_CHECKPOINT_1.md](BETA_2_CHECKPOINT_1.md),
  [BETA_2_CHECKPOINT_2.md](BETA_2_CHECKPOINT_2.md). Open: Heritage mockups (not received), NEW-024 (owner), PR-AUD-001, a
  release-settings 60-minute soak, keyboard focus traversal (owner decision).

## 0b. Current: Beta 1.1 GUI Preview (Accelerated Parallel Development Programme, 1–2 December 2026)

- Candidate `release/beta-1.1-gui-preview` (`ba779fa` + label `6fe0f3c`, `1.01.0-beta.1.1`): Beta 1's reliability work, the MUTATOR /
  POLAR main windows and modern synth pages, heritage protection, per-build autosave. Release notes, evidence, known issues and tag
  command: [BETA_1_1_GUI_PREVIEW.md](BETA_1_1_GUI_PREVIEW.md). Waiting for ChatGPT's review, then the owner.
- Programme plan, schedule, testing tiers, build measurements, Heritage architecture: [PARALLEL_PROGRAMME.md](PARALLEL_PROGRAMME.md).
- Heritage skins blocked on the mockups (not received).

## 0a. Current programme: Controlled Beta Programme (instruction of 1 December 2026, evening)

- Private Beta 1 (`release/private-beta-1` @ `a9ab385`) is the owner's frozen reference build ([GOVERNANCE.md](GOVERNANCE.md)).
- Owner feedback register: [PAULA_BETA_FEEDBACK_REGISTER.md](PAULA_BETA_FEEDBACK_REGISTER.md) (initialised, no entries yet).
- Beta 1 / Beta 2 side by side: [BETA_COEXISTENCE.md](BETA_COEXISTENCE.md); autosave separation in `ad0d040`.
- Heritage DSP protection policy (owner, 1 Dec 2026): [HERITAGE_DSP_POLICY.md](HERITAGE_DSP_POLICY.md); 152 reference renders guarded by
  ctest `heritage.baseline` (identical on `main`; green on macOS and Windows CI, run 46745343911).
- Next major beta: Private Beta 2 — GUI Edition ([PRIVATE_BETA_2_RELEASE_PLAN.md](PRIVATE_BETA_2_RELEASE_PLAN.md),
  [GUI_COMPLETION_PLAN.md](GUI_COMPLETION_PLAN.md)).

## 1. Baseline (established before any change)

| Item | Value |
|---|---|
| `main` | `e9348ec2723df1138a1425829bb9d2944d6b3e27` ("Skins: MUTATOR and POLAR", 29 Nov 2026). This is the same commit the independent review read; nothing has been added to `main` since. |
| Active engineering branch | `engineering-audit`. It was at `cea30e2` at the start (CI success). This work is on top of it. |
| Instrument manifest on `main` | CRAFTY 0.21 (`0a2898f`), CHOPPAGE 0.17.2 (`2739249`), HELIX 0.5.5 (`00fa808`) |
| Instrument manifest on `engineering-audit` | CRAFTY 0.25 (`ab4ef0b`), CHOPPAGE 0.17.5 (`16ec3b0`), HELIX 0.5.5 (`00fa808`): matches every upstream head |
| GitHub issue #2 | Open: "Built-in instruments have updates". It lists the same 8 upstream commits against `main`. They are already on `engineering-audit`; the issue closes when that reaches `main`. |
| CI after this work | `engineering-audit` `556f392` (with NEW-018): run 46639514877, macOS universal and Windows x64 **success**. `ctest -L engine` on both ran `instruments.integration`: Passed (8.9 s / 8.0 s). Earlier: `c1e0844` and `8e8b1bd` success. |
| Last CI at the start | `engineering-audit` `cea30e2` success; `gui/mutator-polar` `16216de` success; `engineering/dsp-held` `db7aa09` success |

**Rollback points.** Annotated tags `rollback/2026-12-01-main` (→ `e9348ec`) and `rollback/2026-12-01-engineering-audit` (→ `cea30e2`)
exist locally. **Pushing tags was refused** by this environment's git proxy, so they are not on GitHub. Each branch's
previous tip is recorded above, and nothing was force-pushed. The rollback for this work is
`git reset --hard cea30e2` on `engineering-audit`.

## 2. Branches (Phase G)

| Branch | Ahead / behind `main` | Content | Merge check | Plan |
|---|---|---|---|---|
| `engineering-audit` | 22+ / 0 | The audit's corrections (58 items "Confirmed and corrected"), instrument syncs, the lab, autosave hardening, and this work | Clean with `gui/mutator-polar` (`git merge-tree`) | The candidate for `main` **after** Gate 5 review and owner approval. Not merged. |
| `engineering/dsp-held` | 17 / 0 | Three DSP sound changes, each switchable (PRV_DSP_BLEP_OSC, PRV_DSP_CRAFTY_SRC, PRV_DSP_DRIVE_OS4), plus the audit history up to `a058327` | **Conflicts** with `engineering-audit` in 7 files: AcidSynth, CraftySynth, Effects, MorphSynth, PadSynth, Tg101Synth, EngineTest. Expected: `854caa0` restored the reference implementations there. | **Preserved, not merged.** Waits for DSP-Lab measurement and owner acceptance. When accepted, the three changes are re-applied onto `engineering-audit` one at a time, not merged as a branch. |
| `gui/mutator-polar` | 3 / 0 | UI-0 audit, UI-1 design system, UI-2 modern main window under MUTATOR / POLAR (the 21 other skins pixel-identical) | Clean with `engineering-audit` and `engineering/dsp-held` | Waits at the **UI-2 acceptance checkpoint** (see §4). Not merged. |
| `v1-skins` | 0 / 0 | The same commit as `main` | n/a | Nothing to integrate |

Duplicate / superseded: `engineering/dsp-held` and `engineering-audit` share their first 16 commits. On
`engineering-audit`, the held changes were replaced by the reference code (`854caa0`). Nothing is duplicated between the
GUI branch and either engineering branch.

## 3. Progress against the instruction

| Phase | State | Evidence |
|---|---|---|
| Baseline | **Done** | §1 |
| A: CRAFTY 0.25 | **Integrated** (earlier, `a058327`). **Validated** headless: 12 checks; ASan / TSan clean; A/B against 0.21 | [INSTRUMENT_INTEGRATION_REPORT.md](INSTRUMENT_INTEGRATION_REPORT.md) §3 |
| B: CHOPPAGE 0.17.5 | **Integrated** (earlier); three-way merge **verified** byte-identical; **validated**: 9 checks; ASan / TSan clean; A/B against 0.17.2 | INSTRUMENT_INTEGRATION_REPORT §2, §4 |
| C: HELIX | 0.5.5 confirmed; file-identical; in the suite. **54 / 54 presets bit-identical to `main`** | INSTRUMENT_INTEGRATION_REPORT §6 |
| D: interface | Not touched by this work; status in §4 | |
| E: recent features | **Partial**: existing tests pass; most listed cases not yet tested | [REGRESSION_TEST_REPORT.md](REGRESSION_TEST_REPORT.md) §3 |
| F: DSP-Lab | Used (read-only, M1 v0.2.0): self-test 65 / 65; CRAFTY rate invariance measured. Product measurements await DSP-Lab M3 | [DSP_VALIDATION_REPORT.md](DSP_VALIDATION_REPORT.md) |
| G: branches | **Done** (analysis); no merges | §2 |
| H: 121-item register | Original audit **located and archived** (`source/`, SHA-256). All 138 findings (121 + 17) mapped to the instruction's scheme; nothing removed. 0 *Verified pass* (that needs the reviewer). | [ENGINEERING_ISSUE_REGISTER.md](ENGINEERING_ISSUE_REGISTER.md) |
| I: reliability roadmap | Not started in this session. Next: the 10 *Confirmed defect / Open* items in register order, starting with PR-AUD-001 field data. | |

## 4. The interface (Phase D)

- **Approved interface:** this work made no GUI change. On `engineering-audit` and `main`, MUTATOR, POLAR, the other 21
  skins, the panels, workflows and shortcuts are as on `main`.
- **MUTATOR / POLAR redesign:** on `gui/mutator-polar`, stopped at the UI-2 checkpoint:
  - UI-0 audit, UI-1 design system (accepted by the owner), UI-2 main window (submitted, awaiting acceptance);
  - the 21 other skins are pixel-identical (126 screenshots).

  It is not on `main`. Which UI the owner means by "the current, approved interface" (`main`'s, or UI-2's) is the owner's
  call. Nothing was reopened.
- **Built-in synthesisers under MUTATOR / POLAR (UI-4): not implemented.** The 13 synth pages still use their vintage
  drawing under every skin. CHOPPAGE is excluded, as instructed.
- **Crafty / Helix AU / VST3 interfaces in MUTATOR / POLAR: not implemented.** Decision D8 deferred this to UI-6, with
  authorisation needed to change those repositories. They were not touched.

## 5. Open risks and next work (in order)

0. **NEW-018** (found and corrected in this work): the PR-AUD-026 timing fix had made CRAFTY's arp / sequencer presets
   depend on the host's block size. It is corrected in Paula's host code. Arp presets now differ from `main` in step
   timing: **owner to confirm**. Crafty's own AU / VST3 probably need the same correction: **authorisation needed** for
   that repository.

1. **Gate 5:** send this package to the independent reviewer: the reports in this folder, the evidence, and commits
   `c1e0844` onwards.
2. **Phase E:** write the missing tests (SNAP TO HITS cases, playback boundaries under ASan, plug-in undo with real
   plug-ins).
3. **Phase B items not driven:** tempo-change ECHO, transport, and Uxy / Sxx with the real ChoppageProcessor in the Player.
4. **19 corrected findings with no linked test** (register: *Correction implemented*): link or write tests.
5. **Phase I:** the 10 open confirmed defects; long-duration and offline-render consistency runs.
6. **PR-DSP-026** (CRAFTY's converter), held: the Hermite path's measured images (−3.8 dBc at 20 kHz → 48 kHz) need an
   owner / DSP-Lab decision.
