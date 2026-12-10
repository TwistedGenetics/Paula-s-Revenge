# Paula's Revenge — engineering governance and decisions

The canonical record of how the programme is run and of the owner's standing decisions. Other documents link here rather than
restating these rules.

## Roles

| Role | Who | Does |
|---|---|---|
| Product owner | Jamie | Final approval of every beta, release, merge to `main` and repository setting. Tests the product by making music with it. |
| Independent engineering authority | ChatGPT | Writes the engineering instructions, classifies and prioritises owner feedback, verifies corrections independently, accepts or rejects gates. |
| Implementation | Claude | Writes the code, tests and evidence; never accepts its own work. |

## Decisions log

| Date | Decision | By | Effect |
|---|---|---|---|
| 1 Dec 2026 | **The repository stays public** for the present development stage. Supersedes the Private Beta 1 requirement that repository privacy be resolved first. | Owner (via the *Controlled Beta Programme* instruction) | B-1 is **no longer a blocker** to the owner's controlled beta evaluation. It stays a documented commercial consideration (below). |
| 1 Dec 2026 | Private Beta 1 is the owner's **reference testing baseline** and is frozen (below). | Owner | Corrections reach the owner only as separately identified builds. |
| 1 Dec 2026 | Owner feedback arrives through ChatGPT as *Paula Bug / Feature / GUI / Performance*; it is recorded in [PAULA_BETA_FEEDBACK_REGISTER.md](PAULA_BETA_FEEDBACK_REGISTER.md). | Owner | Feedback IDs PB- / PF- / PG- / PP-; audit IDs unchanged. |
| 1 Dec 2026 | **Heritage DSP protection policy** (mandatory): the 8-bit and Akai-style playback engines, and vintage emulations / character processors, are protected; profile-specific validation; no intentional characteristic removed without owner approval. | Owner | [HERITAGE_DSP_POLICY.md](HERITAGE_DSP_POLICY.md); ctest `heritage.baseline` |
| 1 Dec 2026 | Next major beta: **Private Beta 2 — GUI Edition** (provisionally 1.01.0-beta.2), after the GUI programme. Proposed sequence: Beta 2 GUI → Beta 3 Feedback → Beta 4 DSP → Release Candidate → release; names and scopes may change. | Owner | [PRIVATE_BETA_2_RELEASE_PLAN.md](PRIVATE_BETA_2_RELEASE_PLAN.md) |
| 10 Dec 2026 | **Three standing rules moved into CLAUDE.md** (study code off unless a study tool activates it, the 152 heritage renders preserved, no production DSP activation or default change without ChatGPT's review and the owner's approval; owner-reported issues never resolved on automated tests alone; new diagnostics ride the next scheduled native build). | Owner (checkpoint 6 wrap) | CLAUDE.md "Standing rules". |
| 10 Dec 2026 | Beta 3.1 owner feedback: **PG-016** RADIO back as a permanent bottom-row button, **PG-017** slower ARRANGER scrolling (both directions), **PG-018** PAN off the sequencer track headers (full panning stays in the mixer), **PG-019** track names in the freed space in the normal 8-track view; **in the next scheduled Beta 3.1 update**, preserving existing functionality, sequencer space and heritage compatibility. No build for the registration. | Owner | Approved for implementation; changes the POLAR revision 2 freeze for these items (for ChatGPT's review). |
| 10 Dec 2026 | **PF-023**: OctaMED Standard and HQ playback models in the AUDIO dropdown, **after DSP-Lab validation and approval**. | Owner | Answers checkpoint 6 decision 5: pursued as two separate models; A500 and 8CH GRIT unchanged; blocked until validated. |
| 10 Dec 2026 | **The product name stays Twisted Tracker** (PF-010 stands). The Checkpoint 7 review's last instruction in §15 (headings saying Twisted Tracker to become Paula's Revenge) is **not carried out**. | Owner (asked at the start of checkpoint 8) | The rename of PF-010 is unchanged. Repository, compatibility identifiers and historical references stay as they are. To be noted in the checkpoint 8 report. |

## Public repository: conditions (owner decision of 1 December 2026)

- Keep `TwistedGenetics/Paula-s-Revenge` public until the owner says otherwise. **Engineering does not change repository visibility.**
- Keep using GitHub-hosted Actions runners. **Do not connect a persistent personal self-hosted runner** to this public repository's
  workflows (anyone can open a pull request that runs code on it).
- Do not promote a public beta or a commercial release without owner approval. The beta branches produce CI artifacts only; the public
  GitHub Release job remains restricted to `main` (as before this decision).
- **Acknowledged exposure:** the source, every commit, every CI log and every CI artifact of a public repository can be seen and
  downloaded by third parties (artifacts by anyone signed in to GitHub). That includes the Private Beta packages and these documents.
  This is a commercial consideration the owner has accepted for now, not a security control.

## Private Beta 1: the frozen reference baseline

| Item | Frozen value |
|---|---|
| Version | 1.01.0-beta.1 |
| Branch / build commit | `release/private-beta-1` at **`a9ab385`** |
| CI run / packages | 46693060009 — `PaulasRevenge-macOS` (sha256 `322f89c9…66ad8c`), `PaulasRevenge-Windows` (sha256 `ae8fa71e…522587`) |
| Instruments | CRAFTY 0.25, CHOPPAGE 0.17.5, HELIX 0.5.5 |
| DSP | reference; held changes off |
| Documents | PRIVATE_BETA_RELEASE_NOTES, PRIVATE_BETA_KNOWN_ISSUES, the test evidence in `evidence/beta_2026-12-01/` |

Rules:
- No commit is added to `release/private-beta-1`, and its history is never rewritten or force-pushed.
- An emergency correction for Beta 1 (feedback P0) is built as a **separately identified maintenance build**: branch
  `release/private-beta-1-fix` from `a9ab385`, label `beta.1-fix.1` (then `.2`, …), only the correction and its test, its own CI run,
  hashes and notes. (Renamed 1 Dec 2026: the name `beta.1.1` now belongs to the Beta 1.1 GUI Preview, below; no maintenance build had
  been made under the old name.)
  It never replaces the Beta 1 packages, and needs the reviewer's and the owner's approval before it is given to the owner.
- Features and experimental DSP never enter a maintenance build.
- Check: `git rev-parse origin/release/private-beta-1` must print `a9ab385…`.

## Beta 1.1 GUI Preview

| Item | Value |
|---|---|
| Version / label | 1.01.0-beta.1.1 (label `beta.1.1`; autosaves in `Autosave/beta.1.1`, apart from Beta 1's) |
| Integration branch | `integration/beta-1.1-gui-preview`: `engineering-audit` + `gui/mutator-polar` + the Beta 1.1 corrections |
| Release branch | `release/beta-1.1-gui-preview`: the integration commit + one commit setting the label (as Beta 1) |
| Contents | Beta 1's reliability corrections and the later reviewed ones; the MUTATOR / POLAR main windows and modern synth pages; heritage DSP protection and its baseline test; version-specific autosave |
| Not in it | Heritage skins (MUTATOR HERITAGE / POLAR HERITAGE), held DSP changes, unapproved features |
| Acceptance | ChatGPT's independent review, then the owner's approval. It does not replace Beta 1, which stays the reference baseline. |

Release notes, evidence and known issues: [BETA_1_1_GUI_PREVIEW.md](BETA_1_1_GUI_PREVIEW.md).

## Private Beta 2 — Completed GUI Edition (candidate)

`release/private-beta-2` at `17dfb6e` (integration `40489f9` + the label `beta.2`; `1.01.0-beta.2`; autosaves in `Autosave/beta.2`).
Frozen like the earlier betas once submitted: corrections go to `integration/beta-2` and a new candidate, never onto this commit.
MUTATOR HERITAGE and POLAR HERITAGE are included as **provisional** skins by the owner's direction of 2 Dec 2026 (for evaluation; not
final visual acceptance; alignment with the approved mockups deferred to the next GUI refinement update).
Release notes, evidence, known issues: [PRIVATE_BETA_2.md](PRIVATE_BETA_2.md). Acceptance: ChatGPT's review, then the owner.

## Workstreams

| | Workstream | Where |
|---|---|---|
| A | Owner beta testing (Beta 1) | owner; feedback via ChatGPT |
| B | Reliability engineering | `engineering-audit` |
| C | GUI completion (MUTATOR / POLAR) | `gui/mutator-polar` |
| D | DSP research | DSP-Lab repository, separate authorisations — not modified from Paula sessions |

Integration of B and C happens on a separate candidate branch for review, never directly on `main` and never on a beta branch that has
been given to the owner.

## Beta 3.1 — standing instructions (Checkpoint 3 and 4 reviews)

Recorded at the checkpoint 5 wrap (10 Dec 2026) so they carry over between chats. Summarised from the review documents,
which are not in the repository; quoted where the wording is the review's. They stand until the reviewer or the owner
lifts them.

| Area | Instruction | From |
|---|---|---|
| Sound | "Do not change production DSP in the upcoming owner-testing build." Held DSP off; the 152 heritage renders unchanged; drum correction 3 ms; experimental protection test-only | Checkpoint 4 review |
| PB-008 | No universal release length; incoming transients and timing preserved; "Do not conceal these increases through limiting or incoming fade-in"; any heritage anti-click optional and off by default; coordinated with DSP-Lab | Checkpoint 4 review |
| Heritage | "Do not alter heritage algorithms based solely on secondary historical descriptions." PB-009 (8-BIT / 8CH GRIT) investigated with DSP-Lab | Checkpoint 4 review |
| POLAR | Revision 2 provisionally accepted and retained as built; "Do not make further substantial POLAR layout changes before owner testing"; not applied to MUTATOR or other skins yet; mixer and CHOPPAGE unchanged | Checkpoint 3 and 4 reviews |
| PF-007 | Specification for independent review before implementation; imported commands must never activate; no destructive export; nothing discarded silently | Checkpoint 4 review |
| PF-020 | The disabled MP3 entry stays; no unapproved dependencies | Checkpoint 4 review |
| PR-AUD-001 | Try-lock rejected; the edit queue developed separately, with no production integration without review | Checkpoint 3 and 4 reviews |
| Findings | "Do not mark owner-reported issues resolved solely because automated tests pass." "Do not represent a registered request as implemented or an implemented correction as independently verified." | Reviews |

### Added by the Checkpoint 5 review (recorded at checkpoint 6, 10 December 2026; the review is `docs/tasks/BETA_3_1_CP5_REVIEW.md`)

| Area | Instruction |
|---|---|
| Owner testing | Keep build 1 (`1.01.0-beta.3.1-test.1`, run 48410084649, `151d434`) available; no further application build unless necessary; owner feedback goes into the existing feedback register; PB-002 native keyboard testing stays mandatory |
| POLAR | Frozen while the owner evaluates it: rotary master volume, compact stereo meters, integrated track banking, rectangular bottom buttons, categorised hamburger menu, audio model dropdown, all track controls, the recovered sequencer space, Recent Projects, existing shortcuts. The delayed TRK display is investigated only if it occurs in owner testing, with no assumption about its cause. No roll-out to MUTATOR or other skins before approval; mixer and CHOPPAGE unchanged |
| PB-008 | A fixed raised-cosine outgoing release stays the preferred experimental approach; 0.5, 2 and 3 ms kept for comparison, 2 ms the primary candidate, 3 ms the alternative; **no production default yet**; incoming attack and exact timing preserved |
| Active tails | Test-only integration; no allocation or blocking locks on the audio path; not declared solved until saturation is validated; **no production activation** |
| Natural termination | Original sample data preserved; clean endings and valid loops untouched; drum transients preserved; heritage protection off by default; the quarter-length cap reviewed against short-sample energy |
| Audition | Test-only protection, separate from intentional heritage sequencer behaviour; safe buffer lifetime |
| Pre-roll | Investigated separately; no added latency; incoming timing untouched; never a replacement for live MIDI and key protection; the fixed outgoing release stays primary |
| OctaMED | A500 and 8CH GRIT unchanged; a separate authentic option only after historical verification, listening and owner approval; existing projects and heritage renders untouched |
| PF-007 | v40 provisionally supported by the reviewer, owner approval outstanding; EFx table from 1 ms proposed; E3x kept; EF0 and E30 defined; the compatibility list of review section 10; creative fades separate from automatic anti-click |
| NEW-026 | Keep the diagnostic; include it in the next scheduled native build; no separate expensive build without a compelling reason; not dismissed as a CI artefact without evidence |
| PR-AUD-001 | Architecture for the real song structure prepared for review; no blocking locks or allocation on the audio thread; no skipped sequencer processing; kept separate from the owner-testing build |
| 808 / 909 | The 3 ms correction stays; completed investigations are not repeated without a new engineering reason |
| Roadmap | The approved packages (MUTATOR modernisation, 21 skins and Heritage variants, PF-007, PF-020, reverb throw and delay, MUTATOR shared core, audio reliability, documentation and release) are prepared for after Beta 3.1 acceptance; **not** blanket approval; no wider skin modernisation before POLAR acceptance |
| Efficiency | Reuse the existing workflow and infrastructure; batch changes; avoid redundant builds; coordinate DSP-Lab's native verification with the next required build; Music Production Protection; nothing that interferes with the owner's workstation |
