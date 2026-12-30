PAULA PW.14 — INDEPENDENT ENGINEERING REVIEW

ChatGPT has reviewed PW14_REPORT.md, PB_008_REVIEW_PACKAGE.md, ACCEPTANCE_REGISTER.md, the supporting measurements and relevant source code at commit 8e9278a.

Continue development with the following engineering review findings and recommendations.

1. PB-008 anti-click protection

The proposed approach is approved in principle for further engineering preparation.

* CLEAN playback mode only.
* Preserve all heritage playback engines.
* Per-song setting.
* Existing songs remain OFF.
* No automatic activation before owner listening approval.
* Provisionally recommend 1 ms note-replacement fades, subject to Jamie’s listening comparison with 2 ms.
* Retain the proposed note-off, STOP, sample-ending and browser audition fades.
* Complete safe song-replacement behaviour.
* Verify transient preservation, overlapping peaks, clipping risk, voice exhaustion and real-time safety.
* Validate the supported sample-rate range before enabling the feature.
* A 96 kHz upper limit is acceptable if validated. Above that limit, clearly communicate that the feature is unavailable; never silently change the saved preference.

The synthetic measurements are promising, but they are not a substitute for listening approval.

Production activation remains pending Jamie’s decision.

2. NEW-108 — Export versus live playback

Treat this as a release-critical correction.

Proceed with the proposed playback-buffer-matching solution as the immediate correction.

* Capture the active playback buffer configuration at the beginning of an export.
* Apply a consistent rendering policy across WAV, MP3, stems and bounce operations.
* Preserve latency compensation.
* Define the fallback when no audio device is active.
* Handle different export sample rates explicitly.
* Verify modulation, automation, synthesis, plug-in processing and routed mixer playback.
* Measure the remaining differences against live playback.

Do not claim complete buffer-independent rendering has been achieved if it has not.

Keep the exact modulation timing research separate.

3. CHOPPAGE — NEW-106, NEW-107 and NEW-079

The direction of the protected CHOPPAGE changes is accepted in principle, subject to these findings.

Finding A — Missing assets during export

PluginSynthImpl::waitLoaded() currently checks completion of loading, but completion alone does not establish that every required break is ready.

Check missing, unreadable, substituted and timed-out assets individually.

Never silently deliver an export with missing or incorrectly substituted breaks. Clearly identify the affected assets and allow the owner to resolve them.

Finding B — Saving during relinking

Review Session::saveState() and Session::relink().

While a replacement break is loading, the retained unread state may still contain its previous file path.

Ensure saving during relinking preserves the intended project state, including the selected replacement path and original chops, patterns and memories.

Add focused tests for missing files, unreadable files, same-name substitutions, immediate saving during relinking and successful recovery.

Verify actual export results and warnings, not only loading completion.

4. NEW-065 — 8CH GRIT leakage

ChatGPT recommends correcting the muted-group leakage.

Preserve the existing behaviour in older songs unless the owner opts into the correction.

Recommend corrected behaviour for newly created songs, subject to Jamie’s approval.

Validate nested groups, pre-fader sends, instrument inserts, muted tracks, automation and modulation of faders and sends.

Do not suppress an audible routed signal based only on a static fader setting.

5. Retired skins

Jamie is completing the first four entries in ACCEPTANCE_REGISTER.md.

Once all four are accepted, proceed with removal of the retired skin code under the existing scope.

Preserve every instrument, effect, DSP model, preset, project format and archived instrument appearance reference.

POLAR remains the only application interface.

6. Delivery

Continue routine engineering without stopping.

Do not trigger another paid Mac build until the corrections are consolidated and the owner has authorised it.

Retain the streamlined studio-beta delivery process and focused incremental acceptance checklist.

Do not repeat previously accepted studio tests or delay development for unrelated research.

Prepare the next consolidated candidate for independent review.