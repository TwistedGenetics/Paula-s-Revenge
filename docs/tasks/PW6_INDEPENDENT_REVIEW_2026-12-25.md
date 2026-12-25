# PAULA PW.6 — Independent Review and Owner Studio Testing

_Received from the owner 25 Dec 2026 (16:45, sent again 17:02); word for word below. Carried out: PW6_REPORT.md s10._

Reviewed checkpoint: `b03be454b2bbb5e8bbe52caf0f168f09adc9afbf`
Studio build: `1.01.0-beta.3.1-pw.6 / a1446fc`
GitHub Actions run: `51800112596`

## 1. Independent review decision
The PW.6 replacement Mac build is accepted for owner studio testing.
Native results:

* Engine tests: 20/20.
* Performance profiles: 15/15.
* GUI tests: 2137/2138.
* DMG creation and integrity verification: PASS.
* All 17 previous native GUI failures corrected, including NEW-070.

This is an owner-testing candidate, not a fully validated production release.

## 2. NEW-075
The independent review accepts the diagnosis and test-only correction for NEW-075.
The LIVE page keyboard sweep incorrectly attributed FOLLOW-driven cursor movement to the Insert key after launching a block.
The reproduced failure and corrected Linux results provide sufficient evidence to proceed with owner studio testing.
Retain the corrected regression test.
Record native confirmation as outstanding until the next authorised Mac build. Do not retrospectively mark run 51800112596 as fully passed.

## 3. No additional build
Do not initiate another paid Mac build solely to repeat the corrected test.
The existing PW.6 DMG contains the intended production application code.
Preserve this artifact and the PW.5 fallback.
Any subsequent build should consolidate genuine corrections identified during owner studio testing and include the corrected NEW-075 test.

## 4. Owner acceptance testing
Prepare the final PW.6 studio walkthrough and acceptance checklist.
Concentrate on:

* Unified modulation workflow.
* Instrument and mixer bank independence.
* Standard and drawn LFOs.
* Envelopes and trigger modes.
* Drag-and-drop and right-click mapping.
* Modulation depth adjustment and removal.
* Instrument filter and envelope modulation.
* Project modulation matrix.
* AU/VST parameter LEARN and automation.
* Floating plug-in minimisation and restoration.
* Navigation bar.
* Mixer FX opening behaviour.
* BLOCK arrows and Cmd+I.
* Master metering.
* Existing project compatibility.
* Save/reopen persistence.
* Playback stability on the owner's M2 Max.

Carry forward previously accepted PW.5 tests. Do not unnecessarily repeat unrelated functionality.

## 5. Project records
Update STATUS.md, the roadmap, defect register and PW6_REPORT.md with this independent review decision.
Await the owner's studio results.
No further paid build, production merge, release or interface redesign is authorised.
