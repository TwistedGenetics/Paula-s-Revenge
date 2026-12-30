# Paula's Revenge — STATUS
_The front door for every chat. Under 40 lines. Engineering name Paula's Revenge; app branding Twisted Tracker (unchanged); not the Twisted-PolyEnd-Tracker firmware. The docs are the record; this only indexes them._

## Now
- **PW.13, `pw/pw13`: docs/engineering/PW13_REPORT.md (latest documented checkpoint).** Brief: docs/tasks/PW13_CONTINUOUS_DEVELOPMENT_2026-12-29.md. The owner's additions: docs/tasks/PW13_ADDITIONAL_FEEDBACK_2026-12-29.md. The illustrated manual (HELP, three PDFs), Drum Lab latency, rolls and lane colours, the logo's name, the roadmap reconciled, performance measured. **Then his decisions of 30 Dec (docs/tasks/PW13_OWNER_DECISIONS_2026-12-30.md): EXPORT MP3 with LAME 4.1, FOLLOW SONG GROOVE, one Mac studio build: delivered, run 52682556235, `fdd1eb0` (PW13_REPORT.md s8).**
- **PW.12: accepted by Jamie, 17 PASS, 0 FAIL, 29 Dec** (studio beta, run 52587576742, `2b935ed`; docs/engineering/PW12_REPORT.md). None of it is to be tested again unless a change touches it.
- **Exact modulation timing: `pw/pw10-modtiming-study`, research only, never in the app** without review and Jamie's word.
- `integration/pw9-mac` is the studio-delivery branch: never merged.

## Where the roadmap stands
- docs/engineering/ROADMAP.md, "Reconciliation, PW.13": what is accepted, awaiting test, outstanding, blocked, waiting on a decision, withdrawn, and the way to a release candidate.
- Registers (search, don't read whole): PAULA_BETA_FEEDBACK_REGISTER.md (from paula_beta_feedback.json), ISSUE_REGISTER.md (from register_data.py), PRODUCTION_WORKFLOW_REGISTER.md.

## Waiting on
- **Jamie:** PW.13's studio test (PW13_OWNER_CHECKLIST.md) · NEW-079: CHOPPAGE's missing breaks in ordinary songs (PW7_REPORT.md s3) · NEW-065: a muted group's faint 8CH GRIT leak.
- **ChatGPT:** independent review of PW.12 and PW.13 · PB-008 anti-click (its production use needs review, then Jamie) · the modulation timing study · the Test Build 6 candidate review and the Mac feedback results, as in the archive.
- **DSP-Lab:** OctaMED (PF-023), the shared MUTATOR core (PF-009).

## Permanently withdrawn (owner) — not to be proposed again
- Independent per-track grids. Every app skin but POLAR.

## Outstanding instructions and restrictions
- CLAUDE.md, GOVERNANCE.md and every brief in docs/tasks/ stay in force; the newest wins where two conflict.
- **The long lists that stood here until 29 Dec are in docs/engineering/STATUS_ARCHIVE_2026-12-29.md, word for word.** Moving them closed nothing: the unfinished items of the Test Build 3-6, Checkpoint 7-9 and Mac feedback briefs still stand.
- After PW.8's studio acceptance, as its own task: remove the retired skins' code. No instrument, effect, DSP or format goes with it.

## Fallback builds
- **PW.13, under test (run 52682556235)** · PW.12 (52587576742) · PW.11 (52502560001) · PW.6 (51800112596).

## Next
1. PW.13's studio test and its corrections. 2. ChatGPT's review of PB-008 and the modulation study. 3. The release-candidate stage (ROADMAP.md).
