# Paula's Revenge — STATUS
_The front door for every chat. Under 40 lines. Engineering name Paula's Revenge; app branding Twisted Tracker (unchanged); not the Twisted-PolyEnd-Tracker firmware. The docs are the record; this only indexes them._

## Now
- **PW.19, `pw/pw19`: docs/engineering/PW19_REPORT.md.** BREAK LAB, VIEW, FX columns, ANTI-CLICK per instrument; ChatGPT's review findings and LENGTH done (s8). second review corrected (s10). All Linux checks pass. **Studio build delivered, 1 Jan: run 53194174420, source `f2be825`** (s11). Waits for Jamie's checks. Briefs: docs/tasks/PW19_BREAK_LAB_AND_TRACKER_2027-01-01.md, PW19_REVIEW_AND_PW20_ROADMAP_2027-01-01.md, PW19_DELIVERY_AND_PW20_CONTINUATION_2027-01-01.md.
- **PW.21, `pw/pw21`: docs/engineering/PW21_REPORT.md (latest documented checkpoint).** ENV START, OSC PHASE; the review's corrections; songs with stretched samples save (NEW-128: no earlier build since NEW-021 could). **Studio build delivered, 2 Jan: run 53290368034, source `ac01e61`** (s11). Waits for Jamie's one checklist (PW.19, PW.20 and PW.21 together) and ChatGPT's review of s9. Brief: docs/tasks/PW21_CORRECTIONS_AND_DELIVERY_2027-01-02.md.
- **PW.20, `pw/pw20`: docs/engineering/PW20_REPORT.md.** Live drum layers, DRY / MIX. ChatGPT's findings corrected (s7), 2 Jan. **Studio build delivered, 2 Jan: run 53233163186, source `86f8236`** (s8). Waits for Jamie's checks. Brief: docs/tasks/PW20_REVIEW_AND_CONTINUATION_2027-01-02.md.
- **PW.18, `pw/pw18`: docs/engineering/RC1_READINESS.md.** Preparing 1.01.0 RC1; scope frozen (brief s7: speed, JUCE, Windows, OctaMED and exact timing wait until after 1.0). No Mac build, none asked for. Brief: docs/tasks/PW18_FINAL_ANTICLICK_AND_RC1_2026-12-31.md.
- **ChatGPT has reviewed PW.18 (sent by Jamie, 31 Dec, 23:02):** NEW-117 is in the candidate; ANTI-CLICK stays OFF by default; no more general anti-click studies: only his own sample and project. Brief: docs/tasks/PW18_REVIEW_AND_RC1_2026-12-31.md. Report: PB_008_FINAL_ANTICLICK.md.
- **PW.17, `pw/pw17`: docs/engineering/PW17_REPORT.md.** Accepted in direction by ChatGPT, 31 Dec. PW.15 accepted, 23 PASS; acceptance reconciled (68 wait, in 34 lines); the retired skins' code removed; anti-click studied, nothing changed. No Mac build. Briefs: docs/tasks/PW16_OWNER_ACCEPTANCE_AND_CONTINUATION_2026-12-31.md, PW16_ANTICLICK_INVESTIGATION_2026-12-31.md.
- **On their own branches, after 1.0:** `pw/perf-1` (speed, same sound), `pw/juce-8.0.18` (JUCE trial).
- **PW.16, `pw/pw16`: docs/engineering/PW16_REPORT.md.** Release preparation; no Mac build. RELEASE_CANDIDATE_CHECKLIST.md is the way to 1.0. Brief: docs/tasks/PW16_RELEASE_CANDIDATE_PREPARATION_2026-12-31.md.
- **PW.15, `pw/pw15`: docs/engineering/PW15_REPORT.md.** Owner corrections: sampled bass clicks (NOTE RELEASE), delay kept after changing projects, logo, save question, LOAD window, PHRASES, navigation. Brief: docs/tasks/PW15_OWNER_CORRECTIONS_2026-12-30.md. **Accepted by Jamie, 31 Dec: 23 PASS, 0 FAIL** (run 52887198344, `e017146`). None of it is to be tested again unless a change touches it.
- **PW.14, `pw/pw14`: studio build delivered** (run 52833317472, `cd074f5`; PW14_REPORT.md). Jamie, 30 Dec: 1 PASS (8CH GRIT accepted), 0 FAIL, 8 untested. **PW.13** (`f7163db`; run 52682556235): what it left untested was accepted with PW.15.
- **PW.12: accepted by Jamie, 17 PASS, 0 FAIL, 29 Dec** (studio beta, run 52587576742, `2b935ed`; docs/engineering/PW12_REPORT.md). None of it is to be tested again unless a change touches it.
- **Exact modulation timing: `pw/pw10-modtiming-study`, research only, never in the app** without review and Jamie's word.
- `integration/pw9-mac` is the studio-delivery branch: never merged.

## Where the roadmap stands
- docs/engineering/ROADMAP.md, "Reconciliation" and "The way to a release candidate": every state, and the real release blockers. ACCEPTANCE_REGISTER.md: what only waits for Jamie's word, by page.
- Registers (search, don't read whole): PAULA_BETA_FEEDBACK_REGISTER.md (from paula_beta_feedback.json), ISSUE_REGISTER.md (from register_data.py), PRODUCTION_WORKFLOW_REGISTER.md.

## Waiting on
- **1.01.0 RC1 delivered, 1 Jan 2027: run 53132941175, source `57fa279`. Every gate passed (1896 of 1896).** RC1_READINESS.md s1. **Jamie's eight checks: all passed, 1 Jan (RC1_OWNER_RESULTS_2027-01-01.md).** His largest song: done, over 4 hours (PW19_REPORT.md s9); why the audio device kept changing is open. ChatGPT accepted it as the private fallback, 2 Jan; PW.15 (52887198344) is the way back.
- **ChatGPT:** review of PW.16 (PW16_REPORT.md) and PW.15 (PW15_REPORT.md s3; direction approved 31 Dec) · PW.14 approved in direction, 30 Dec (`1d50227`; its one finding corrected) · review of PW.12 and PW.13 · the modulation timing study · the Test Build 6 candidate review and the Mac feedback results, as in the archive.
- **DSP-Lab:** OctaMED (PF-023), the shared MUTATOR core (PF-009).

## Permanently withdrawn (owner) — not to be proposed again
- Independent per-track grids. Every app skin but POLAR.

## Outstanding instructions and restrictions
- CLAUDE.md, GOVERNANCE.md and every brief in docs/tasks/ stay in force; the newest wins where two conflict.
- **The long lists that stood here until 29 Dec are in docs/engineering/STATUS_ARCHIVE_2026-12-29.md, word for word.** Moving them closed nothing: the unfinished items of the Test Build 3-6, Checkpoint 7-9 and Mac feedback briefs still stand.

## Fallback builds
- **RC1 (run 53132941175)** · PW.20 (53233163186) · PW.19 (53194174420) · PW.15, accepted (52887198344) · PW.14 (52833317472) · PW.13 (52682556235) · PW.12 (52587576742) · PW.11 (52502560001) · PW.6 (51800112596).

## Next
1. Jamie's one checklist: PW.19, PW.20 and PW.21. 2. ChatGPT's review of PW.21's corrections. 3. 1.01.0 Stable from what he accepts: ROADMAP.md, last section.
