# Twisted Tracker — STATUS
_The front door for every chat. Under 40 lines. Updated by /wrap; the detail lives in docs/engineering/._
_Drafted by Claude from the repo, 10 Dec 2026 — Jamie to check._

## Now
- Programme: **Beta 3.1** · latest work on `b3.1/checkpoint-5` (one commit ahead of `integration/beta-3.1`)
- Latest documented checkpoint: docs/engineering/BETA_3_1_CHECKPOINT_5.md (10 Dec)
- Owner-testing build 1: `1.01.0-beta.3.1-test.1`, run 48410084649 on `151d434`; how to test: BETA_3_1_TEST_BUILD_1.md

## Implemented, awaiting review
- Checkpoint 5: native results (ui2_test 760/760 on macOS and Windows), PB-008 listening files remade, PF-007 final mapping spec

## Open items (search the registers for these IDs; don't read them whole)
- NEW-026 (Windows only): opening a song takes 0.74–1.0 s in the lock profile; cause not established; diagnostic runs in the next native build
- PB-008 sample clicking: reproduced; no protection in the product yet
- PB-009 and PR-AUD-001 (rare ~18 ms waits during edits under load): still open
- PB-002 and the other Beta 3.1 corrections: not resolved until Jamie confirms them natively

## Outstanding instructions and restrictions (the docs are the record)
- Instruction answered by checkpoint 5: "Checkpoint 4 Engineering Review and Next Development Instructions"; ChatGPT review pending
- Approvals, restrictions and decisions: docs/engineering/GOVERNANCE.md · unresolved findings: the registers (search by ID)
- Nothing merges to main without Jamie's approval

## Waiting on
- Jamie: testing build 1 (PB-002 native keyboard testing is mandatory) and the six decisions in checkpoint 5 section 10:
  POLAR rev 2 deviations, PF-007 (v40 song format), PB-008 approach, Developer ID, NEW-026 build run, plus the test checklist
- ChatGPT: review of checkpoint 5

## Decided (full log: docs/engineering/GOVERNANCE.md)
- Drum retrigger correction stays at 3 ms; the held DSP changes stay off
- Heritage DSP Protection applies to every change (HERITAGE_DSP_POLICY.md)
- PF-020 MP3 export stays pending licensing approval

## Next
1. <from ChatGPT's next instruction>
