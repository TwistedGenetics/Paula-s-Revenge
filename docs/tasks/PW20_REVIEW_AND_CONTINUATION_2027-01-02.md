
# PAULA — PW.20 INDEPENDENT REVIEW AND CONTINUATION

**Owner:** Jamie  
**Independent engineering reviewer:** ChatGPT  
**Reviewed branch:** `pw/pw20`  
**Reviewed commit:** `2e54e043`

## 1. PW.19 delivery accepted for studio testing

ChatGPT has verified successful GitHub build run `53194174420`.

Retain PW.19 as the current studio testing build and RC1 as the fallback.

The two fractional-pixel FX alignment failures and the missing explanation for an excessively long Break Lab preview do not justify another standalone PW.19 build.

Address these within PW.20.

Do not repeat previously accepted studio tests.

## 2. PW.20 development review

The owner approves the overall implementation and development direction.

Retain:

- Four independent live drum layer slots.
- KICK 1, KICK 2, SNARE 1 and SNARE 2.
- Existing sample browser integration.
- Independent sample processing, envelopes, filters and tuning.
- Positive and negative timing alignment.
- Live tracker note integration.
- Single-channel mixer routing.
- DRY and MIX audition.
- Optional baking.
- MATCHED BREAK mode.
- Project and instrument persistence.
- Approved POLAR interface and HTML design.

The reported Linux results are encouraging:

- 1,910/1,910 interface checks.
- 55/55 GCC engine suites.
- 31/31 Clang engine suites.
- 300 existing songs retain identical audio.
- Approximately 23% of one CPU core for the reported 16-track layered-break workload.

These are preliminary engineering results, not Mac studio acceptance.

## 3. Finding A — Whole-break live layering

The current implementation triggers layers from tracker note events.

This works correctly when individual slices are played and rearranged in the tracker.

However, triggering the entire unsliced break with a single note starts only the first hit's layers, whereas the whole-break audition can layer all detected hits.

This limits the owner's ability to use a complete layered drum loop on one channel.

### Required workflow

Support two distinct ways of using the same layered break instrument.

**SLICED PLAYBACK**

- Individual tracker notes trigger individual slices.
- The associated kick or snare layers follow those notes.
- Moving, copying or retriggering a slice carries its layers with it.

**WHOLE BREAK PLAYBACK**

- One tracker note triggers the complete break.
- The classified kick and snare positions trigger their associated layers as playback reaches them.
- Layer timing follows the actual sample playback position.
- FIT TO TEMPO, playback speed and applicable sample offsets are respected.
- Additional drum samples retain their independent tuning.
- The complete layered break remains on one instrument and one mixer channel.

Do not achieve this by creating hidden tracker notes, additional mixer channels or a separately running sequencer.

Avoid triggering a layer twice when a sliced note is played.

Retain independently editable layers without requiring the owner to bounce the break.

If this requires substantial new scheduling architecture, do not delay PW.20 indefinitely. Explain the limitation and schedule whole-break playback as the first focused PW.21 development item instead.

## 4. Finding B — Anti-click and layer voice protection

ChatGPT reviewed the new layer voice implementation in `Source/engine/Player.cpp`.

The new voice system includes independent envelopes and release behaviour, but some paths can still terminate a sounding layer abruptly.

Review:

- Layer sample replacement.
- Clearing and muting a layer.
- Voice-pool exhaustion and stealing.
- Abrupt natural sample endings.
- Explicit sample END positions.
- Note cancellation.
- Retriggers.
- Transport STOP.
- Project switching.

Reuse the existing successful anti-click principles.

### Permanent audio requirements

- Protect the outgoing voice where necessary.
- Preserve the incoming drum transient.
- Do not apply compulsory fade-ins to drum samples.
- Do not fade clean sample endings unnecessarily.
- Respect the instrument's ANTI-CLICK selection.
- Respect the established NOTE RELEASE behaviour.
- Preserve the deliberate behaviour of intentional hard-cut commands.
- Allow normal ONE SHOT tails and appropriate GATED release.
- Prevent abandoned or stuck layer voices.

Do not restart the previous extensive anti-click research programme.

This is an integration task: ensure the new layers inherit the proven audio behaviour already developed for Paula.

Use a small number of focused waveform and listening checks.

## 5. Finding C — MIX preview timing and processing

ChatGPT reviewed `makeFeed`, `feedLine` and the associated preview implementation.

MIX currently uses a rendered preview signal routed through the existing project mixer.

Check that preview repositioning cannot:

- Repeat or truncate audible drum tails unnecessarily.
- Introduce clicks at preview boundaries.
- Drift away from the song.
- Produce misleading timing after tempo changes.
- Trigger note-driven modulation at the wrong time.
- Interrupt or redirect unrelated instruments and tracks.

The following must remain consistent between preview and normal tracker playback:

- Groove.
- Swing.
- Micro-timing.
- Retriggers and rolls.
- Layer timing alignment.
- Instrument level.
- Track processing.
- Send and subgroup routing.
- Master processing.

Where practical, preserve actual event timing for note-triggered modulation, including delayed or advanced notes.

Verify the MIX path with a representative hosted AU/VST effect where available. If hosted plug-ins cannot be verified on Linux, include that specific check in the Mac studio checklist.

Do not introduce a second mixer or broadly redesign the audio engine.

## 6. BAKE limitations

LIVE remains the default workflow.

Review and clearly document any differences between live and baked playback, including:

- Long overlapping drum tails.
- Negative alignment.
- Reverse playback.
- Source sample rate and resulting bandwidth.
- Instrument processing and effects.

Never describe a baked result as identical if a known limitation makes it different.

Do not automatically bake instrument, track or master effects into sample data without an explicit user choice.

The owner should normally be able to continue editing all four layers live.

## 7. Project protection and compatibility

Retain the new BLYR persistence implementation.

Ensure:

- Existing projects remain unchanged.
- Live-layer samples travel with saved instruments and projects.
- Collect All & Save and project archives remain complete.
- Save, reopen, duplication and undo preserve the layers.
- Older builds refuse incompatible projects clearly rather than silently losing layers.

Keep the existing RC1 and PW.19 compatibility warnings.

## 8. Approved interface

Retain the exact approved visual direction in:

`Paula_POLAR_Break_Lab_Dual_Layers_POC.html`

Do not redesign the Break Lab interface during these corrections.

Maintain:

- Four visible layer slots.
- Independent selected-layer controls.
- Original break waveform.
- Pattern preview.
- DRY/MIX selection.
- Break level and mix trim.
- Peak indication.
- Clear LIVE and BAKE behaviour.
- Existing custom POLAR colour scheme support.

## 9. Proportionate verification

Use the existing test infrastructure.

Concentrate on the actual changed functionality and today's engineering findings.

Do not create:

- Another test framework.
- Another extensive preflight system.
- Unnecessary historical regression requirements.
- Additional manual acceptance exercises for previously passed features.

Use inexpensive engineering checks before native delivery.

## 10. PW.20 studio build authorisation

Following completion of the focused corrections, the owner authorises one normal Apple Silicon Mac studio delivery cycle.

Use the successful simplified PW.19 delivery workflow.

- Reuse compatible caches.
- Preserve build identity.
- Verify the application launches.
- Publish the downloadable DMG.
- Report any genuinely failed or incomplete checks.
- Do not initiate uncontrolled retries.
- Do not request installation of development software on the owner's Mac.
- Do not merge to main or publish a production release.

No further routine approval is required between successful stages of this delivery cycle.

## 11. Owner studio acceptance

Provide a short, editable walkthrough checklist with an individual comments field for each test.

Cover only new or changed functionality:

1. Loading all four layer samples.
2. Independent sample adjustments.
3. Live layering when moving kick and snare notes.
4. Whole-break playback, if implemented.
5. Rolls, groove and timing alignment.
6. ONE SHOT and GATED behaviour.
7. Drum transients and anti-click.
8. DRY versus MIX audition, including hosted effects.
9. Saving and reopening layered instruments and projects.
10. Optional baking.

Carry forward any previously outstanding PW.19 checks without repeating already passed tests.

No additional hour-long diagnostic exercise is required.

## 12. Roadmap continuation

Once PW.20 is delivered, prepare the next development package from the existing roadmap while the owner undertakes studio testing.

Maintain the distinction between:

- Implemented.
- Engineering verified.
- Mac verified.
- Awaiting studio acceptance.
- Owner accepted.

Do not reinstate independent track grids, retired skins or retired modulation systems.

Do not reopen approved visual designs unnecessarily.

Return the next roadmap priorities, dependencies and proposed development scope for independent review.

The objective is to continue productive development and deliver usable improvements rather than return to prolonged build and testing cycles.

**Proceed.**
