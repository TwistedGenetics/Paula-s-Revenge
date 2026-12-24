# PAULA PW.6 — CONTINUATION AUTHORISATION

Continue development on `pw/mod-v4` from checkpoint `8e168e5`.

The approved interactive HTML proof of concept accompanies this instruction. This resolves the visual-reference blocker identified in PW6_A_ENGINE_REPORT.md.

## 1. Continue implementation

Retain the completed Package A engine work.

Continue against `docs/tasks/PW6_UNIFIED_MODULATION_BRIEF_2026-12-24.md` in full.

The attached HTML is the owner-approved POLAR design. Preserve it in the repository and use it as the binding visual reference.

The subsequent independent mixer-channel bank and trigger requirements in the written specification supersede the prototype's earlier mixer-bank architecture.

Do not invent alternative designs or remove existing production functionality.

Complete all outstanding modulation work, including:

- Consistent fixed-bottom modulation dock.
- Eight LFOs, four editable drawn LFOs and eight envelopes.
- Independent mixer-channel banks.
- Drag-and-drop and right-click mapping.
- Thick, animated, mouse-adjustable modulation rings.
- Independent signed depth for every destination.
- Unified editable project modulation matrix.
- Five assignable AU/VST parameter dials with LEARN.
- Sequencer automation mapping and clear visual indicators.
- Permanent POLAR navigation bar.
- Discoverable, editable and removable legacy assignments.
- Hidden-by-default hosted parameter list.
- Envelope curve shaping.
- Correct floating plug-in minimisation and restoration.

## 2. Final PW.5 owner studio results

Build: `1.01.0-beta.3.1-pw.5 / 1032bd0`

MacBook Pro M2 Max, POLAR, 256-sample buffer.

Final results:

- 30 PASS.
- 2 FAIL.
- 1 SKIP.
- 19 DEFERRED TO PW.6.
- No remaining untested items within the PW.5 continuation scope.

Passed: 15, 19–23, 27–41, 43, 45–52.

Failed: 42 and 44.

Skipped: 26.

Deferred: 01–14, 16–18, 24–25.

Replace the provisional owner results in section 29 of the PW.6 brief with these results.

Preserve earlier reported defects even where the corresponding functional test passed.

## 3. Additional corrections for PW.6

### PW6-C01 — BLOCK page keyboard navigation

Test 42 failed.

Up/down arrows still do not work correctly on the BLOCK page.

Investigate actual keyboard focus and event delivery. Test navigation after clicking different areas, during playback and with playback stopped.

This is a recurring owner-reported defect from PW.4.

### PW6-C02 — Cmd+I

Test 44 failed.

Cmd+I must open the change-instrument workflow for highlighted notes or instrument entries.

Verify real keyboard event delivery with a valid selection. Preserve existing selection safeguards and Cmd+Shift+I instrument SOLO behaviour.

### PW6-C03 — Mixer insert opening behaviour

The owner wants faster access to effects.

For every applicable mixer track, subgroup, send return and master insert:

- Click an empty slot: open the effect chooser.
- Click a populated built-in FX slot: open its effect controls.
- Click a populated AU/VST slot: open or bring forward its native floating editor.
- Shift-click a populated slot: open Paula's effect settings and modulation interface.

Preserve bypass and other slot-management functions through explicit controls or the context menu.

Update tooltips and keyboard documentation accordingly.

### PW6-C04 — Built-in synth PARAMS

PARAMS must initially open the filter and envelopes page, rather than the built-in synthesiser's main settings page.

The synthesiser settings must remain accessible through BACK TO PLUG-IN or EDIT.

## 4. Outstanding PW.5 observations

Retain and verify:

- Floating plug-in minimisation causes a black screen.
- Automated parameters lack sufficient visual identification.
- Mixer and top-bar master meters disagree.
- Legacy modulation can remain difficult to identify or remove.

MOD-01 and AUDIO-01 have Package A corrections. Do not consider them owner-confirmed until retested.

Keyboard audition latency, dropouts and double hits passed the latest studio session. Retain previous intermittent-failure diagnostics rather than declaring every historical audio issue resolved.

Plug-in persistence test 26 remains unverified.

## 5. Validation and delivery

Continue in a single development stream without unnecessary intermediate approval stops.

Complete the outstanding PW.6 scope and the four additional corrections in one consolidated candidate.

Run all applicable regressions, sanitizers and Clang/FMA preflight checks before proposing native packaging.

Investigate the intermittent PR-AUD-009 result and the worst-case modulation processing cost recorded in the Package A report. Do not conceal failures or relax acceptance criteria merely to pass a build.

Provide screenshots of the actual implementation matching the approved HTML.

Update the roadmap, defect register, STATUS.md and owner acceptance checklist.

Stop at the independent engineering and visual review gate.

Do not trigger a paid Mac build, release, merge to main or replace the existing PW.5 DMG without separate owner authorisation.

Development is authorised to continue immediately.