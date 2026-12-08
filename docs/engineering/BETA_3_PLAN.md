# Beta 3 — engineering checkpoint 0: backlog registered, plan and open decisions (8 December 2026)

Responds to the *Beta 3 Engineering Handover*. Claude develops, ChatGPT reviews, the owner accepts.
**This is a plan. Nothing in it is implemented, no reported defect has been reproduced yet, and no build was run for it.**

## 1. Baseline (preserved)

| | Commit | State |
|---|---|---|
| `release/private-beta-1` | `a9ab385` | frozen |
| `release/beta-1.1-gui-preview` | `6fe0f3c` | frozen |
| `release/private-beta-2` | `17dfb6e` | frozen; candidate — engineering has no record of its acceptance or of a `v1.01.0-beta.2` tag |
| `integration/beta-2` | `4f3c585` | closed for new work |
| `main` | `e9348ec` | untouched |

Beta 3 starts from **`4f3c585`** (Beta 2's source plus its records, build label empty).

## 2. Feedback register

`paula_beta_feedback.json` / `PAULA_BETA_FEEDBACK_REGISTER.md` now hold **34 items**: PB-001 (unchanged) and the handover's requests
under their own identifiers — PB-002…006 (5), PG-001…012 (12), PF-001…016 (16).

- **That is 33 new items; the handover says 32.** Every identifier named in the handover is registered. Either the count treats
  PB-003 and PF-008 as one request, or one identifier is not meant to be there: to be confirmed.
- **The owner's own wording was not passed on.** Each entry quotes the handover's line and says so; reproduction steps, expected and
  actual behaviour, app version and OS are *unknown*. For the five bugs this is what reproduction needs first (section 8).
- Status: bugs **Reproduction pending** (reported, not reproduced); features and GUI requests **Triaged** (registered, not approved
  for implementation, not implemented). Engineering findings (PR-AUD-001, NEW-024, NEW-025 / PB-001) are tracked as before.

## 3. Proposed branch structure

| Branch | For | CI |
|---|---|---|
| `b3/planning` | this checkpoint (register, plan) | none (not a build branch) |
| `b3/a-reliability` … `b3/f-branding` | one per work package, each from `4f3c585` | none; built on request only |
| `integration/beta-3` | the single integration authority; created at the first code checkpoint | one build per integration checkpoint |
| `release/private-beta-3` | integration + the label `beta.3`, when a candidate is ready | one build per candidate |

Autosaves for the label `beta.3` go to `Autosave/beta.3`, as for the earlier betas.

## 4. Work packages and source ownership

| | Package | Items | Owns (only this package edits) |
|---|---|---|---|
| A | Reliability and audio corrections | PB-002, PB-004, PB-005, PB-006; PR-AUD-001, NEW-024, PB-001 follow-up | `Source/History.*`, `Source/engine/DrumSynth.*`, `Tests/**` |
| B | Sequencer and transport | PB-003, PF-004, PF-005, PF-007, PF-008, PG-008, PG-011, PG-012 | `Source/ui/PatternEditor.*`, `Source/engine/Player.*` |
| C | Arranger, blocks, project | PG-001…006, PG-009, PF-001, 002, 003, 006, 014, 015, 016 | `Source/ui/Panels.*`, `Source/ui/ArrangePage.*`, `Source/engine/SongOps.*` |
| D | Instruments and presets | PG-010, PF-011, PF-009 | `Source/ui/EnginePage.*`, `Source/ui/SampleBrowser.*`, `Source/engine/BuiltinSynths.*` |
| E | FX commands | PF-012, PF-013 | `Source/ui/CommandPicker.*`, `Source/engine/Commands.*`, `Source/engine/Mixer*` |
| F | Branding and skins | PF-010, PG-007 | `Source/ui/modern/**`, `Source/ui/heritage/**`; the skin tables in `Widgets.*` and product naming in `CMakeLists.txt` by agreement with integration |

**Shared files — integration only, or one package at a time by agreement:** `Source/PluginEditor.*` and `Source/EditorModern.cpp`
(key routing, button rows: A, B, C, D and F all need them), `Source/ui/Widgets.*` and `ChoiceBox.h` (inline editing for C; skins for
F), `Source/SongFile.*` and `Source/engine/Song.h` (the data model and file format: any change goes through integration with a
compatibility test), `CMakeLists.txt`, `.github/workflows`, `docs/engineering/*` registers.

Known overlaps to sequence, not parallelise: B's `Player.cpp` (PF-007) with E's command reads (PF-012 / 013); A's key-focus fix
(PB-002) with B's key exchange (PG-011) and C's inline editing (PG-002 / 003 / 006) — all three change who receives a key.

## 5. Dependencies

```
PB-002 (focus)  ──►  PG-011 (Space / Return)  ──►  PG-002 / 003 / 006 (inline editing)  ──►  PG-004 (capitalisation)
PB-003 ◄──► PF-008 (banking)   ;   PF-004 (block views)  ──►  PF-005 (page loop)      [PF-008 independent of PF-004 by requirement]
PF-003 (sync)  ──►  PF-001 (select / clipboard)  ──►  PF-002 (drag), PF-014 (paste to block), PG-005 (menus), PF-006
PG-009 (naming)  before the arranger work, so the new code and help text use the final name
PF-012 (live FX editing)  ──►  PF-013 (new throws; needs design approval)
reference inventory + integrity checker  ──►  PF-015, PF-016   (after PF-001 … 006, so the remapping covers the final arranger data)
PF-010 (rename): last before a candidate (touches names everywhere; early would conflict with every package)
PG-007: designs  ──►  owner approval  ──►  programme      PF-009: shared core + DSP-Lab validation  ──►  integration
```

## 6. Implementation priorities (proposed order)

1. **A — reproduce PB-002, PB-004, PB-005, PB-006 and (B) PB-003**, each with a failing test or a measurement before any fix. Escalate
   at once anything that corrupts or loses a project.
2. **Foundations:** the fixed key-focus model (PB-002) and block / sequence / arranger synchronisation (PF-003).
3. **B:** PF-008 with PB-003, PG-008, PG-011, PG-012; then PF-004 and PF-005.
4. **C:** PG-009, PG-001, the inline editor (PG-002 / 003 / 006), PG-004; then PF-001, 002, 006, 014, PG-005.
5. **D:** PG-010; PF-011 after a survey of what each synth's presets do today.
6. **E:** PF-012; PF-013 once its design is approved.
7. **C, last and alone:** PF-015 and PF-016.
8. **F:** PF-010 just before the candidate; PG-007 designs can be prepared in parallel at any time (no code).

## 7. Proposed Beta 3 scope

| In (proposed) | Held for a decision or a prerequisite |
|---|---|
| PB-002…006 (corrections only where reproduced; 808 / 909 only with an accepted, measured change) | **PF-009** MUTATOR: until the shared core and DSP-Lab validation exist |
| PF-008, PG-008, PG-011, PG-012, PF-004, PF-005 | **PG-007** full programme: representative designs first; proposed for a later GUI edition |
| PG-001…006, PG-009, PF-001, 002, 003, 006, 014, PG-005 | **PF-013**: until the delay type, routing and command characters are approved |
| PG-010, PF-011, PF-012 | **PF-007**: until its design is accepted as a DSP change (below) |
| PF-015, PF-016 (only with independent validation of the remapping) | |
| PF-010 as a display rename (below) | |

This is a large beta. If an earlier package is wanted, a natural split is **Beta 3** = A + B + C without the purges, and **Beta 3.1** =
D, E, the purges and the rename.

## 8. Risks and unresolved decisions

**For the owner**

1. **Bug details (PB-002…006).** For each: the skin, the page, the exact keys or clicks, what happened and what should have. For
   808 / 909: which drum voices click, whether on the first hit, on retrigger or at the end of the sound, and the audio buffer size.
   Without these, engineering reproduces by search, which is slower and may find a different fault.
2. **PG-011.** Today, outside the pattern, Space plays *and records* and Return plays only. After the exchange: does Space also
   **stop** playback, or only start it? ("Starts playback only" reads as: it never records. Confirm the stop.)
3. **PG-009.** The app has THE LANE (the song as clips over the pattern) and a separate ARRANGE page. Which becomes ARRANGER, and what
   is the other called?
4. **PF-010.** The name appears in the user's own folders (`Documents/Paula's Revenge/Songs`, `Instruments`, autosaves, settings,
   logs). Proposed: change what is *shown* (window, menus, about, packages, documents) and keep those folders and all identifiers as
   they are, so nothing moves on disk. Also: do the Amiga-era skins keep their original title art?
5. **PF-007.** A fade-out and retrigger anti-click changes how samples sound. Proposed: optional, off by default, per instrument, with
   all 152 heritage renders unchanged when off. It needs acceptance as a DSP change, not as a routine feature.
6. **PB-005 / PB-006.** If the click is part of how the voice is made (a hard start or a cut tail), removing it changes the
   character. Engineering will measure and show before / after; the change itself needs acceptance.
7. **PG-007** suspends, for those skins, the standing rule that the 21 retro skins stay pixel-identical — only after the
   representative designs are approved.
8. **PG-004.** Which names are capitalised (blocks, markers, instruments, songs?) and what counts as a manual override.
9. **PF-013.** Confirm stereo ping-pong; which send / return it and the reverb throw use; the command characters.
10. Still open from Beta 2: **NEW-024** (4-frame loops), the **Heritage mockups** (not received), and whether Beta 2 is accepted.
11. **PF-009** needs authorisation to read the MUTATOR / shared-core repository, and that core's readiness.

**Engineering risks**

- **Key routing** (PB-002, PG-011, inline editing) is one mechanism: three packages changing it at once would conflict and could
  break note entry. One package at a time, in the order of section 5.
- **PF-015 / PF-016** rewrite references across the whole project: a missed reference silently changes the music. Mitigation in
  section 9; they go last, alone, behind an integrity checker.
- **File format.** Nothing above requires a format change except possibly PF-007 (a per-instrument setting) and PF-013 (new commands).
  Any change keeps older songs opening identically and is called out for Beta 1 / 1.1 / 2 coexistence.
- **PR-AUD-001** remains open; arranger editing during playback (PF-001 / 002) adds new message-thread edits under the shared lock
  and must be measured with the lock profile.

## 9. Regression and acceptance test plan

Every item: a test that fails before and passes after (bugs), or a test of the stated behaviour (requests); nothing reported as
verified until ChatGPT has verified it.

| Area | Tests |
|---|---|
| Every checkpoint | ctest (15 + new), heritage baseline 152 / 152, ui2_test, ui4_shots, CHOPPAGE 25 / 25, retro-skin pixel comparison (until PG-007 changes it by approval) |
| PB-002, PG-011, PG-002 / 003 / 006 | key-routing tests in ui2_test: for each view and focus state, which component receives Delete, Space, Return, letters and digits; text entry never plays notes or deletes pattern data |
| PB-004 | playback continues across undo / redo of each kind of step (pattern, instrument, mixer, song), position unchanged |
| PB-005 / 006 | per-voice renders: discontinuity at note start, on retrigger and at the end, measured before and after; the attack's level and timing unchanged within a stated tolerance |
| PF-008, PB-003, PF-004, PF-005 | banks 1–4 … 13–16 in BIG VIEW, 1–8 / 9–16 otherwise, in skins 0, 21–24; hidden tracks render identically (bit-exact) to shown ones; zoom levels do not change the bank |
| PF-001 / 002 / 003 / 006 / 014 | arranger operations against a model: shared block references preserved; removing an instance never deletes a block; undo / redo; save / reopen identical |
| PF-012 / 013 | an edited parameter is heard on the next trigger (rendered); existing songs render bit-identically; tails preserved |
| PF-015 / 016 | an inventory of every stored instrument / block reference; a referential-integrity checker run before and after; **render before = render after, bit-exact**, on every fixture and on generated songs with random references; undo restores byte-identical project data; save / reopen; no file outside the project touched |
| PF-010 | existing songs, instruments, settings and autosaves found and opened unchanged; automation and plug-in identifiers unchanged |
| PF-011 | preset save / load round-trips every parameter of every synth; factory presets unchanged |
| Candidate | 60-minute soak on a release-settings build, lock profile on macOS and Windows, packages on both |

## 10. GitHub Actions cost-reduction plan

In place since Beta 2: builds only for `main`, `integration/**`, `release/**` and tags; document-only commits don't build; a newer
push cancels the older run of the same branch (never on `main`). Registering this backlog triggered no build.

Proposed for Beta 3 (a workflow change, to be made with the first code checkpoint, not before):

1. **No duplicate push + pull-request builds:** the `pull_request` trigger limited to pull requests from forks; same-repository
   branches build on push only.
2. **Never push integration and release for the same commit separately** (Beta 2's one avoidable extra run): a candidate is one push
   of the release branch.
3. **Packaging only where a package is wanted:** integration checkpoints build and test on both platforms without the package and
   upload steps; `release/**`, tags and manual runs package.
4. **Work packages test locally** (targeted ctest label, the GUI tools) and are built on GitHub only by request.
5. **One integration checkpoint per group of merged packages**, not per package.

Standard GitHub-hosted runners are free for a public repository, so these builds should not draw on the paid Actions budget; the
measures keep runs few regardless, and matter fully if the repository is ever made private. No self-hosted runner is used or proposed.
Local-machine work happens only on the owner's instruction.

Also seen: a scheduled workflow, *Instrument updates*, runs on `main` (about 15 seconds a run). It is not part of this plan and is left as it is.

## 11. Not started (by instruction)

Photism visualisation; Twisted Tracker LINK / Polyend controller integration. Held DSP changes stay off; heritage playback and
CHOPPAGE are not touched by this plan.
