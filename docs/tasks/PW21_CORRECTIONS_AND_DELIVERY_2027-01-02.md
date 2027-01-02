PAULA PW.21 — CONSOLIDATED CORRECTIONS AND STUDIO DELIVERY

Following ChatGPT’s independent engineering review of commit 3453168d on pw/pw21, the owner authorises the following corrections and one Apple Silicon studio build.

1. Retain completed PW.21 development

Retain all successfully implemented features, including:

* ENV START and OSC PHASE controls.
* Existing synthesiser behaviour under AS NOW.
* Break Lab live layering.
* Reverse and ping-pong layer synchronisation.
* Shared-instrument MIX preview routing correction.
* FX dot alignment test correction.
* Existing POLAR appearance and approved layouts.

The reported compatibility results of 348 synthesiser configurations and 300 existing songs are encouraging. Preserve these results.

Do not reopen completed development unnecessarily.

2. CRITICAL — Mac project saving with stretched samples

Claude has identified a bug where saving a song containing a stretched sample can fail on the Mac version of Paula.

A correction has been made on the MPC version, but the Mac code has not yet been corrected.

This is the highest-priority correction.

* Review the MPC correction and establish the root cause in the Mac implementation.
* Do not blindly copy platform-specific code.
* Correct the applicable sample processing, storage or serialisation path.
* Preserve original and stretched sample data as required by the existing project format.
* Preserve pitch, timing, loop points, instrument settings, modulation and effects.
* Ensure SAVE, SAVE AS, Collect All & Save and project reopening work correctly.
* Ensure a failed save cannot corrupt or overwrite the last valid project.
* Test both newly stretched samples and existing projects containing stretched samples.
* Check repeated save, close and reopen operations.

Include a targeted regression test reproducing the original failure.

3. CRITICAL — Synthesiser automation compatibility

ChatGPT identified a compatibility gap in PW.21.

The current project compatibility detection appears to consider the stored synthesiser settings but not necessarily automation assignments targeting ENV START or OSC PHASE.

Consequently, a project with both controls initially set to AS NOW, but automated elsewhere, could be opened by an older version that silently ignores those changes.

Correct this.

* Include relevant saved automation and modulation assignments in compatibility detection.
* Ensure projects using the new behaviour carry the required compatibility marker.
* Ensure older versions cannot silently discard sound-changing settings.
* Preserve byte-identical saving of unaffected existing projects.
* Verify saving and reopening automation-only configurations.
* Define valid behaviour for these discrete controls rather than treating them as ordinary continuous modulation destinations.

Do not introduce another legacy compatibility system.

4. NEW-126 — PAD voice-stealing clicks

Approve a targeted correction to PAD’s voice-stealing behaviour.

When the voice limit is reached, the outgoing voice should fade smoothly over approximately 4 ms rather than being terminated abruptly.

Requirements:

* Preserve the incoming note’s attack.
* Do not introduce an unnecessary fade-in on the incoming voice.
* Preserve existing project behaviour through a compatibility-safe or opt-in implementation.
* Avoid unnecessary CPU consumption, latency or audio-thread allocation.
* Verify rapid rolls, overlapping notes and repeated voice stealing.

Do not extend this into another extensive anti-click redesign.

5. NEW-127 — GRANULAR layout

Correct the unreadable controls when the GRANULAR interface is displayed at smaller window sizes with the modulation dock open.

* Preserve approved POLAR styling.
* Retain every existing control.
* Maintain sensible minimum dial and text sizes.
* Use the existing adaptive layout approach.
* Do not redesign other synthesiser pages.

6. HELIX, CRAFTY and MUTATOR

Defer additional envelope and oscillator starting changes to HELIX and CRAFTY.

Their existing measured behaviour should remain unchanged until a separate DSP review establishes the appropriate implementation.

Keep the MUTATOR core, performance development branch and JUCE upgrade separate from PW.21.

Do not introduce unrelated integration work.

7. Break Lab routing

Retain the PW.21 shared-instrument MIX preview correction.

The preview may use the existing instrument effects chain where another sequencer track is already using it, provided this is clearly indicated and the existing song’s routing is not disturbed.

Check that stopping the preview returns normal operation correctly, including when effects have longer tails.

Do not create duplicate hosted plug-in instances simply to support preview routing.

8. Build and testing authorisation

The owner authorises:

1. The targeted corrections described above.
2. Relevant local compilation and regression checks.
3. One Apple Silicon GitHub-hosted studio build following successful local checks.
4. Application launch, signature, build identity and DMG verification.
5. Publication of the downloadable studio artifact.

Do not request additional routine approval between successful stages.

Build reliability remains important, but testing must be proportionate.

* Reuse the successful PW.20 build process.
* Reuse compatible compiler caches.
* Avoid unnecessary recompilation.
* Do not introduce new preflight frameworks.
* Do not run multiple paid Mac builds.
* Do not require the owner’s MacBook to become a development machine.
* Distinguish genuine functional failures from non-critical visual measurement differences.
* Preserve useful diagnostic evidence if something fails.
* Do not conceal failures or automatically retry unsuccessful builds.

9. Studio acceptance

Produce one consolidated, editable walkthrough checklist with comments fields covering:

* Outstanding PW.19 acceptance.
* Outstanding PW.20 acceptance.
* New PW.21 synthesiser controls.
* Live Break Lab layering and routing.
* Mac saving and reopening with stretched samples.
* PAD voice-stealing correction.
* GRANULAR layout correction.
* FX cursor alignment.

Do not ask the owner to repeat previously accepted tests unless the relevant functionality has materially changed.

The owner should be able to complete the checklist through normal studio use wherever possible.

No further hour-long diagnostic session is required at this stage.

10. Delivery

Return:

* PW.21 version and source commit.
* Summary of the stretched-sample saving bug and correction.
* Engineering results.
* Native Mac results.
* Verified DMG download link.
* SHA-256 checksum.
* Consolidated owner checklist.
* Remaining limitations and updated roadmap position.

Keep RC1 available as the accepted private fallback.

Do not merge to main or publish a production release.

The priority is to deliver a reliable PW.21 studio build, protect the owner’s projects and continue progressing through the roadmap without unnecessary delays.

Proceed now.