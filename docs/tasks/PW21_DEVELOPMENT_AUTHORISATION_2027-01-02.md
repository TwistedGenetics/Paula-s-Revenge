PAULA — PW.21 DEVELOPMENT AUTHORISATION

Owner: Jamie
Independent engineering reviewer: ChatGPT
Reviewed branch: pw/pw20
Reviewed commit: 26847239

1. PW.20 engineering review

ChatGPT has independently reviewed the latest source changes, engineering report, native build evidence and PW.21 proposal.

The PW.20 studio delivery is accepted for owner testing.

Retain:

* Four independent live drum layers.
* Whole-break live layering.
* Single-channel tracker and mixer integration.
* DRY and live MIX preview.
* Improved layer anti-click protection.
* Independent sample processing.
* Optional baking.
* Existing project compatibility.
* Approved POLAR interface.

GitHub build 53233163186 completed successfully in one attempt.

Eight native engine suites passed. Eleven of twelve targeted interface sections passed. The remaining fractional-pixel FX alignment failure is acknowledged.

Do not rebuild PW.20 solely to correct that issue.

2. PW.21 development approval

Proceed with the proposed PW.21 development package while the owner tests PW.20.

The owner does not need to complete studio acceptance before development begins.

Approved scope

* Built-in synthesiser envelope restart modes.
* Built-in synthesiser oscillator phase modes.
* Outstanding PW.19 and PW.20 corrections.
* Any additional owner feedback received during development.
* Documentation and integrated HELP updates.

3. Synthesiser envelope restart modes

Implement the following per-instrument options where appropriate.

Mode	Behaviour
AS NOW	Preserves the synthesiser’s existing behaviour exactly
FROM ZERO	Restarts the amplitude envelope from zero on a new note
LEGATO	Overlapping notes continue the existing envelope without an unnecessary restart

AS NOW must remain the default for existing projects and presets.

Before implementation, establish and document the present retrigger behaviour of each built-in synthesiser.

Do not assume that all synthesis engines behave identically.

Audio requirements

* Protect against abrupt discontinuities when restarting an envelope.
* Reuse the existing proven outgoing-voice protection where appropriate.
* Do not introduce unavoidable attack fades.
* Preserve punchy bass, drum and pluck transients.
* Respect MONO, POLY, legato, glide and NOTE RELEASE behaviour.
* Preserve existing sounds when the new options are unused.

4. Oscillator phase modes

Implement appropriate oscillator phase choices for the built-in synthesiser engines.

Mode	Behaviour
AS NOW	Existing oscillator behaviour
RUN ON	Oscillators retain continuous phase between notes
RESTART	Oscillators begin from a defined, repeatable phase on each new note

The purpose is to allow the owner to choose between consistent bass transients and the variation associated with free-running oscillators.

Requirements:

* Existing behaviour remains the default.
* Oscillator phase restart must not unnecessarily introduce clicks.
* Envelope restart and oscillator phase restart are independent settings.
* Respect polyphonic voice allocation and intentional legato behaviour.
* Preserve existing presets and projects.

Do not apply these controls to hosted AU/VST instruments.

5. Protected synthesiser engines

For HELIX, CRAFTY and the shared MUTATOR core, initially document and measure their existing behaviour only.

Do not change their underlying synthesis architecture until the implications have been independently reviewed.

Protect previously approved DSP behaviour and preset compatibility.

6. Interface requirements

Integrate the new controls into the existing synthesiser pages using the established POLAR design.

* No additional configuration page.
* No redesign of approved synthesiser interfaces.
* Clear, consistent terminology.
* Preserve existing controls and functionality.
* Support custom POLAR colour schemes.

Provide screenshots of the actual implementation.

If a synthesiser requires a substantial layout change, provide a proof of concept before implementing it.

7. PW.20 outstanding findings

A — Shared-instrument MIX preview routing

PW.20 reports that an instrument already sounding on another track may temporarily be routed through the preview’s destination track.

This conflicts with the requirement that preview must not disturb unrelated project playback.

Review the existing instrument bus architecture.

Implement proportionate protection so that MIX preview cannot silently redirect unrelated playback.

If independent preview routing cannot be achieved safely within the current architecture, provide a clear warning and a safe alternative rather than redesigning the mixer.

B — Reverse whole-break playback

Forward whole-break layering is implemented.

Reverse whole-break playback currently triggers only the first associated hit’s layers.

Investigate whether the existing sample-position trigger mechanism can support reverse traversal safely.

Retain independent forward playback of the additional drum samples unless the owner explicitly requests another behaviour.

Do not delay PW.21 indefinitely over this enhancement.

C — FX alignment

Carry forward NEW-124.

Correct the remaining fractional-pixel FX placeholder alignment issue without changing the approved tracker layout, typography or cursor design.

D — Owner feedback

Incorporate any new PW.19 and PW.20 studio results before the next consolidated delivery.

Do not require the owner to repeat previously accepted tests.

8. RC1 independent review decision

ChatGPT accepts RC1 as the verified private-use fallback build.

The owner’s eight studio checks passed, and the native build and installer verification were successful.

The long-session diagnostic exercise has also been completed.

The relationship between the reported audio-driver dropouts and device-change events remains under observation, not a proven root cause.

Collect further evidence during ordinary studio use.

Do not request another dedicated hour-long test.

This acceptance does not constitute public production-release approval.

9. Performance and framework upgrades

Keep pw/perf-1 on its separate branch.

Its bit-identical Linux results are encouraging, but the optimisation changes should not be merged into PW.21 without a separate engineering review.

Similarly, defer the JUCE 8.0.18 migration.

Neither should unnecessarily complicate the forthcoming stable release.

10. Revised stable release strategy

The preferred roadmap is:

1. Retain RC1 as the working fallback.
2. Complete PW.19 and PW.20 owner acceptance.
3. Develop PW.21 in parallel.
4. Correct any genuine outstanding studio findings.
5. Consolidate accepted functionality.
6. Prepare one properly verified stable release, subject to owner authorisation.
7. Introduce performance optimisation and framework upgrades separately.

Do not create an unnecessary intermediate stable build that only changes RC1’s version label.

Do not merge to main or publish a production release without explicit authorisation.

11. Engineering verification

Use existing test infrastructure.

Concentrate on:

* Existing preset and project compatibility.
* Envelope restart behaviour.
* Oscillator phase consistency.
* Rapid retriggers and rolls.
* MONO, POLY and legato.
* Click prevention without damaged transients.
* New parameter persistence.
* Corrected Break Lab preview routing.
* Targeted interface checks.

Retain bit-identical playback for unchanged instruments and projects wherever applicable.

Do not introduce another elaborate testing framework or lengthy anti-click research programme.

12. Delivery and continuation

Proceed with PW.21 development now.

Do not initiate a paid Mac build until the consolidated candidate has been reviewed and authorised.

Prepare:

* PW.21 engineering report.
* Actual interface screenshots.
* Focused test evidence.
* Outstanding limitations.
* Updated roadmap and acceptance register.
* One proposed Mac delivery candidate.
* A short, editable owner walkthrough with individual comments fields.

Maintain the distinction between implemented, engineering-verified, Mac-verified and owner-accepted functionality.

The goal remains continued productive development, reliable delivery and practical studio use without unnecessary testing cycles.

Proceed.