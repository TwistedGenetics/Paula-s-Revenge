# Twisted Tracker — STATUS
_The front door for every chat. Under 40 lines. Updated by /wrap; the detail lives in docs/engineering/._

## Now
- Programme: **Beta 3.1** · latest work on `b3.1/checkpoint-6` (builds nothing; `integration/beta-3.1` lacks the checkpoint 5–6 test-only code)
- Latest documented checkpoint: docs/engineering/BETA_3_1_CHECKPOINT_6.md (10 Dec); its §12–14 list what is left
- Owner-testing build 1: `1.01.0-beta.3.1-test.1`, run 48410084649 on `151d434`; how to test: BETA_3_1_TEST_BUILD_1.md

## Implemented, awaiting review
- Checkpoint 6: DSP-Lab active-tail candidate integrated test-only (+ skipUnsounded / stopAtOnset); end-of-sample guard and audition release studies; saturation, burst, cost and flam measurements; PF-007 compatibility review (spec §9); OctaMED review; PR-AUD-001 architecture; NEW-026 paced measurement

## Accepted (last 5)
- Checkpoint 5 progress acknowledged by ChatGPT's review §1 (build 1, DMG, native tests, ui2_test 760/760, POLAR measurements, heritage preserved, listening examples, PF-007 mapping spec, edit-queue prototype); owner acceptance separate

## Open items (search the registers for these IDs; don't read them whole)
- NEW-026 (Windows): reproduced on Linux only under CPU contention (message thread starved of the lock); Windows cause not established
- PB-008 sample clicking: studies test-only, no production default; saturation still cuts (~50 keys/ms); worst-case flam needs pre-roll
- PB-009 and PR-AUD-001 (rare ~18 ms waits during edits under load): still open; architecture drafted, not integrated
- PF-007: spec + compatibility review; v40 provisionally supported by ChatGPT, owner approval outstanding; nothing implemented
- PB-002 and the other Beta 3.1 corrections: not resolved until Jamie confirms them natively
- Owner feedback (10 Dec): PG-016 RADIO button, PG-017 ARRANGER scroll speed, PG-018 PAN off track headers, PG-019 track names: approved for the next scheduled Beta 3.1 update, not started · PF-023 OctaMED Standard / HQ models: blocked on DSP-Lab validation

## Outstanding from the Checkpoint 5 review (record: docs/tasks/BETA_3_1_CP5_REVIEW.md)
- §8 pre-roll investigation (its full list): not started · §4 DSP-Lab round 14 handover: review when available · §3 delayed TRK display: only if seen in owner testing · §5–6, §10: native measurement of the studies in the next scheduled build; listening; long fades and saturation validated before PF-007 approval · §9 OctaMED option: historical verification and owner decisions first · §12 PR-AUD-001: migration only after review · §15 roadmap: after Beta 3.1 acceptance

## Outstanding instructions and restrictions (the docs are the record)
- Instruction answered by checkpoint 6: "Checkpoint 5 Engineering Review and Next Development Instructions" (docs/tasks/BETA_3_1_CP5_REVIEW.md); ChatGPT review pending
- Standing instructions: GOVERNANCE.md, "Beta 3.1 — standing instructions" and "Added by the Checkpoint 5 review" · findings: the registers · no production DSP, heritage baseline or default change; nothing merges to main without Jamie's approval

## Waiting on
- Jamie: testing build 1 (PB-002 native keyboard testing is mandatory); checkpoint 6 §13 decisions (PB-008 after listening, PF-007 v40 / format gate / SAVE MOD legacy, OctaMED pair volume, next native build); still open from checkpoint 5: POLAR rev 2 deviations, Developer ID, the test checklist
- ChatGPT: review of checkpoint 6 and of PG-016–019 · DSP-Lab: round 14 handover; skipUnsounded / stopAtOnset; PF-023 validation; questions 1–11 in DSP_LAB_SUBMISSION_BETA_3_1_AUDIO.md

## Decided (full log: docs/engineering/GOVERNANCE.md)
- Drum retrigger correction stays at 3 ms; the held DSP changes stay off · Heritage DSP Protection applies to every change (HERITAGE_DSP_POLICY.md) · PF-020 MP3 export pending licensing approval · POLAR rev 2 provisionally accepted (Checkpoint 4 review; final after native testing) · PR-AUD-001 try-lock rejected (Checkpoint 3 review)
- PB-008: 2 ms primary, 3 ms alternative, 0.5 ms kept, no production default · NEW-026: no separate build (Checkpoint 5 review)
- Owner, 10 Dec: PG-016–019 go in the next scheduled Beta 3.1 update (POLAR freeze lifted for them; for ChatGPT's review) · PF-023 only after DSP-Lab validation and approval · three standing rules added to CLAUDE.md

## Next: 1. Pre-roll investigation (Checkpoint 5 review §8) · 2. PG-016–019, batched for the next scheduled Beta 3.1 update · 3. DSP-Lab round 14 handover when available; otherwise ChatGPT's next instruction
