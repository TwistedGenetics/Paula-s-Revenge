# Paula's Revenge — STATUS
_The front door for every chat. Under 40 lines. Engineering name Paula's Revenge; app branding Twisted Tracker (unchanged); not the Twisted-PolyEnd-Tracker firmware. The docs are the record; this only indexes them._

## Now
- **PW.14, `pw/pw14`: docs/engineering/PW14_REPORT.md (latest documented checkpoint).** Release-candidate preparation. Brief: docs/tasks/PW14_RELEASE_CANDIDATE_PREPARATION_2026-12-30.md. CHOPPAGE in exports and its missing breaks corrected; exports made as they are heard (NEW-108); anti-click offered per song and off, 8CH GRIT corrected in new songs (docs/tasks/PW14_OWNER_DECISIONS_2026-12-30.md); ChatGPT's review of 30 Dec worked in (its s0: docs/tasks/PW14_INDEPENDENT_REVIEW_2026-12-30.md). **Studio build delivered: run 52833317472, `cd074f5` (PW14_REPORT.md s9); its one authorised run is used.**
- **PW.13: accepted for studio testing, not as a release** (`pw/pw13` `f7163db`; run 52682556235, `fdd1eb0`; docs/engineering/PW13_REPORT.md). Jamie is testing it: PW13_OWNER_CHECKLIST.md.
- **PW.12: accepted by Jamie, 17 PASS, 0 FAIL, 29 Dec** (studio beta, run 52587576742, `2b935ed`; docs/engineering/PW12_REPORT.md). None of it is to be tested again unless a change touches it.
- **Exact modulation timing: `pw/pw10-modtiming-study`, research only, never in the app** without review and Jamie's word.
- `integration/pw9-mac` is the studio-delivery branch: never merged.

## Where the roadmap stands
- docs/engineering/ROADMAP.md, "Reconciliation" and "The way to a release candidate": every state, and the real release blockers. ACCEPTANCE_REGISTER.md: what only waits for Jamie's word, by page.
- Registers (search, don't read whole): PAULA_BETA_FEEDBACK_REGISTER.md (from paula_beta_feedback.json), ISSUE_REGISTER.md (from register_data.py), PRODUCTION_WORKFLOW_REGISTER.md.

## Waiting on
- **Jamie:** PW.13's studio test · his word on four PW.8 features (first in ACCEPTANCE_REGISTER.md), which unlocks the skin clean-up · PW.14's studio test (PW14_OWNER_CHECKLIST.md) · PB-008: his listening approval, at studio acceptance (then `kAntiClickInNewSongs` = 1).
- **ChatGPT:** PW.14 approved in direction, 30 Dec (`1d50227`; its one finding corrected) · review of PW.12 and PW.13 · the modulation timing study · the Test Build 6 candidate review and the Mac feedback results, as in the archive.
- **DSP-Lab:** OctaMED (PF-023), the shared MUTATOR core (PF-009).

## Permanently withdrawn (owner) — not to be proposed again
- Independent per-track grids. Every app skin but POLAR.

## Outstanding instructions and restrictions
- CLAUDE.md, GOVERNANCE.md and every brief in docs/tasks/ stay in force; the newest wins where two conflict.
- **The long lists that stood here until 29 Dec are in docs/engineering/STATUS_ARCHIVE_2026-12-29.md, word for word.** Moving them closed nothing: the unfinished items of the Test Build 3-6, Checkpoint 7-9 and Mac feedback briefs still stand.
- After PW.8's studio acceptance, as its own task: remove the retired skins' code. No instrument, effect, DSP or format goes with it.

## Fallback builds
- **PW.14, under test (run 52833317472)** · PW.13 (52682556235) · PW.12 (52587576742) · PW.11 (52502560001) · PW.6 (51800112596).

## Next
1. PW.14's studio results and their corrections (NEW-109 is in). 2. The skin clean-up, on his four lines. 3. The release blockers in ROADMAP.md.
