# Twisted Tracker — STATUS
_The front door for every chat. Under 40 lines. Updated by /wrap; the detail lives in docs/engineering/._

## Now
- Programme: **Beta 3.1** · latest work on `b3.1/checkpoint-7` (builds nothing) · `integration/beta-3.1` = Test Build 2's source `b341dba`
- Latest documented checkpoint: docs/engineering/BETA_3_1_TEST_BUILD_2.md (10 Dec); the DSP / reliability work stands as in BETA_3_1_CHECKPOINT_6.md §12–14
- Owner-testing build 2: `1.01.0-beta.3.1-test.2`, run 48530277931 (downloads §2, checklist §7) · build 1 kept as fallback: run 48410084649 (BETA_3_1_TEST_BUILD_1.md)

## Implemented, awaiting review
- Test Build 2: PG-016 RADIO a permanent POLAR bottom-row key · PG-017 ScrollSteps for ARRANGER, BLOCK, SEQUENCE (notch = 1 step, trackpad by distance, momentum ignored, one axis per gesture, per-event cap) · PG-018/019 PAN off the MUTATOR / POLAR headers, names in its row (retro skins unchanged) · DSP-Lab studies run natively ('profile' label) · build.yml ASIO step skips an SDK JUCE 8.0.4 can't compile (an edit to the existing workflow, for review)
- Checkpoint 6: DSP-Lab active-tail candidate integrated test-only (+ skipUnsounded / stopAtOnset); end-of-sample guard and audition release studies; saturation, burst, cost and flam measurements; PF-007 compatibility review (spec §9); OctaMED review; PR-AUD-001 architecture; NEW-026 paced measurement

## Accepted (last 5)
- Checkpoint 5 progress acknowledged by ChatGPT's review §1 (build 1, DMG, native tests, ui2_test 760/760, POLAR measurements, heritage preserved, listening examples, PF-007 mapping spec, edit-queue prototype); owner acceptance separate

## Open items (search the registers for these IDs; don't read them whole)
- PG-016–019: in Test Build 2; not resolved until Jamie confirms natively · PB-002 and the other Beta 3.1 corrections: the same
- NEW-026 (Windows): Linux mechanism = lock starvation under contention; Windows cause not established; did not reproduce in Test Build 2's native run (3.9 ms unpaced)
- PB-008 sample clicking: studies test-only, no production default; 24-slot saturation fallback still cuts (~50 keys/ms); worst-case flam needs pre-roll · PB-009, PR-AUD-001 (rare ~18 ms waits under load): open, architecture not integrated
- PF-007: spec + compatibility review; v40 provisionally supported by ChatGPT, owner approval outstanding; nothing implemented · PF-023 OctaMED Standard / HQ: blocked on DSP-Lab validation and owner approval · ASIO: Steinberg's newest SDK needs a JUCE update (not proposed); builds use SDK 2.3.4

## Outstanding instructions and restrictions (the docs are the record; docs/tasks/BETA_3_1_CP6_REVIEW.md's numbered sections are the full criteria)
- §2 PB-008: keep 0.5 / 2 / 3 ms, no production duration; validate skipUnsounded (simultaneous MIDI notes, dense chords, rapid replacement, deterministic order, voice stealing, unchanged attacks and timing); 24-slot saturation fallback, no unbounded processing or allocation
- §3 pre-roll: separate experimental package vs the outgoing release (all 11 criteria); no latency, incoming timing unchanged, doesn't replace live MIDI / keyboard protection; review DSP-Lab's latest findings first
- §4 end guard: quarter-length cap (very short percussive samples); discontinuities at high pitch, pitch modulation, reverse, band-limited settling, quantisation models; register CLEAN reverse's missing interpolation as a separate investigation; reverse behaviour unchanged · §5 audition: 3 ms primary, 5 ms comparison; safe behaviour with both slots occupied; buffer lifetime, no audio-thread (de)allocation; no activation before review and listening
- §6 PF-007: keep the listed mappings, warnings and backup; review the inert legacy encoding (conflicts, round-trip); no production commands before approval · §7 PF-023: AUDIO dropdown only, existing models and 8CH GRIT kept, no new buttons or rows; historical verification; no integration
- §8 PR-AUD-001: staged migration spec (all 11 points; shared-object reference counting, no destruction on the audio thread); existing architecture until approved · §9 NEW-026 diagnostics stay in builds, no separate build · §11 DSP-Lab round 14 handover when available; no repeated research
- Still from the Checkpoint 5 review (docs/tasks/BETA_3_1_CP5_REVIEW.md): §3 delayed TRK display only if seen in owner testing · §5–6, §10 listening; long fades and saturation validated before PF-007 approval · §9 OctaMED: historical verification and owner decisions first · §12 PR-AUD-001 migration only after review · §15 roadmap after Beta 3.1 acceptance
- Standing instructions: GOVERNANCE.md, "Beta 3.1 — standing instructions" and "Added by the Checkpoint 5 review" · findings: the registers · no production DSP, heritage baseline or default change; nothing merges to main without Jamie's approval

## Waiting on
- Jamie: testing build 2 (BETA_3_1_TEST_BUILD_2.md §7; PB-002 native keyboard testing still mandatory); should PAN leave the 21 retro skins' headers too?; checkpoint 6 §13 decisions (PB-008 after listening, PF-007 v40 / format gate / SAVE MOD legacy, OctaMED pair volume); still open from checkpoint 5: POLAR rev 2 deviations, Developer ID, the test checklist
- ChatGPT: review of Test Build 2 (PG-016–019 implementation, the build.yml ASIO edit) · DSP-Lab: round 14 handover; skipUnsounded / stopAtOnset; native study output in evidence/beta3_1_tb2_2026-12-10/native/; PF-023 validation; questions 1–11 in DSP_LAB_SUBMISSION_BETA_3_1_AUDIO.md

## Decided (full log: docs/engineering/GOVERNANCE.md)
- Drum retrigger correction stays at 3 ms; the held DSP changes stay off · Heritage DSP Protection applies to every change (HERITAGE_DSP_POLICY.md) · PF-020 MP3 export pending licensing approval · POLAR rev 2 provisionally accepted (Checkpoint 4 review; final after native testing) · PR-AUD-001 try-lock rejected (Checkpoint 3 review) · PB-008: 2 ms primary, 3 ms alternative, 0.5 ms kept, no production default · NEW-026: no separate build (Checkpoint 5 review)
- Owner, 10 Dec: PG-016–019 approved for the next Beta 3.1 update (POLAR freeze lifted for them) · three standing rules added to CLAUDE.md · PF-023 only after DSP-Lab validation and approval · Checkpoint 6 review (10 Dec): one consolidated Test Build 2, Test Build 1 kept as fallback · skipUnsounded provisionally supported (experimental) · audition 3 ms primary · PF-007 format-gated compatibility preferred in principle

## Next: 1. Owner testing of build 2, ChatGPT's review · 2. Pre-roll package (CP6 review §3) · 3. PB-008 skipUnsounded validation and saturation (§2), then §4–§8 · DSP-Lab round 14 when it arrives
