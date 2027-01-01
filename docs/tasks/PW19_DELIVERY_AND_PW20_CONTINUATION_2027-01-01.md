
# PAULA — PW.19 DELIVERY AND PW.20 CONTINUATION

**Owner:** Jamie  
**Independent engineering reviewer:** ChatGPT  
**Reviewed commit:** `6f9e5b2e`

## 1. PW.19 engineering review

ChatGPT has reviewed the latest source changes, PW19_REPORT.md and PW20_LIVE_LAYERS_PLAN.md.

Retain the completed corrections and development:

- Break Lab redesign.
- VIEW dropdown and keyboard shortcuts.
- FX character, placeholder and cursor alignment.
- Individual instrument anti-click.
- KEEP SLICES protection.
- Background rendering and memory protection.
- All 18 rhythmic LENGTH options.
- Improved audio-device and dropout diagnostics.
- Updated documentation and integrated help.

The reported Linux engineering results are accepted as sufficient preliminary evidence for native delivery.

## 2. Final PW.19 correction

ChatGPT identified one remaining concern in `Source/ui/BreakPage.cpp`.

Background rendering introduces the possibility of the owner changing instruments, blocks, tracks or projects before an operation completes.

Some completion callbacks continue to refer to the current editor selection rather than the original operation's context.

Correct this so that:

- Every asynchronous operation retains its original project, instrument, pattern and destination identity.
- A stale preview cannot start playing after switching instruments or projects.
- A completed render cannot overwrite or populate the wrong instrument, track or block.
- Export callbacks cannot reference expired local variables.
- Project changes and cancellation safely invalidate outstanding operations.
- No partially completed export leaves unexpected changes in the project.

Pay particular attention to `takeHear`, `takeBuild`, CHOP HERE, MAKE BLOCK, TO PHRASE and 4 VARIATIONS.

Use a focused regression check. Do not introduce another testing framework or expand this into unrelated refactoring.

## 3. PW.19 delivery authorisation

Following this correction, the owner authorises one normal Mac studio delivery cycle of PW.19 using the existing build infrastructure.

- Reuse compatible caches.
- Retain the successful RC1 build as a fallback.
- Do not repeat unnecessary historical tests.
- Do not initiate uncontrolled build retries.
- Provide the downloadable DMG, build identity and focused owner checklist.
- Do not merge to main or publish a production release.

No further routine approval is required between successful stages of this delivery cycle.

## 4. RC1 diagnostics

The owner's long-session diagnostic exercise is complete.

Retain ChatGPT's findings:

- 1,302,005 processed audio blocks.
- 25% average processing load.
- Two missed processing deadlines.
- Zero song lock waits.
- 63 driver-reported dropouts, 62 temporally associated with audio-device changes.
- The remaining dropout coincided with an engine processing overrun.

The association with device changes is not definitive proof of root cause.

Retain the improved diagnostic reporting without suppressing genuine dropouts.

The next diagnostic report should be collected during normal studio use.

**Do not ask the owner to repeat the hour-long test.**

---

# PW.20 — ADVANCED LIVE BREAK LAB

## 5. Development authorisation

The owner approves continuation of PW.20 on its own development branch while PW.19 undergoes studio acceptance.

Do not make PW.19 delivery dependent on completing PW.20.

Use the existing:

- `PW20_LIVE_LAYERS_PLAN.md`
- `PW19_REVIEW_AND_PW20_ROADMAP_2027-01-01.md`
- `Paula_POLAR_Break_Lab_Dual_Layers_POC.html`

The approved HTML is already present in the repository.

Follow the approved visual design closely. Do not invent another layout or redesign the existing BREAK LAB pages.

## 6. Owner design decisions

The following decisions resolve the outstanding questions in Claude's PW.20 engineering plan.

### D1 — Pitch effects

APPROVED: tracker pitch commands affect the original break by default.

The additional kick and snare layers retain their independently configured tuning.

Volume commands affect layers when FOLLOW HIT is enabled.

### D2 — Processed slice settings

APPROVED: if existing slice processing requires a separate processed source instrument, offer that operation clearly and non-destructively.

The four additional drum layers must remain live and independently editable.

Changing a layer must never require bouncing the entire break again.

### D3 — ONE SHOT and GATED

ONE SHOT:

- Plays through its configured sample range and envelope.
- Preserves natural drum tails.
- Uses controlled release when its voice must be replaced or explicitly stopped.

GATED:

- Follows the associated hit.
- Enters its release stage when that hit ends or is cut.

Respect the established individual anti-click and NOTE RELEASE settings.

Do not introduce unnecessary fade-ins that soften drum transients.

### D4 — MIX preview

APPROVED: MIX is the default audition mode.

When a song is playing, synchronise the Break Lab preview to the song and temporarily substitute playback on the selected destination track.

Clearly indicate that preview is active.

Restore ordinary track playback when preview stops, the page closes, the project changes or the transport stops.

Do not modify the original tracker notes, saved mute states or mixer routing.

### D5 — Timing alignment

APPROVED in principle: positive and negative alignment using the existing latency compensation architecture.

- Positive offsets delay the layer.
- Negative offsets advance it relative to the original break.
- Playback starts, seeks, loops and live keyboard audition must behave predictably.
- No cumulative timing drift.
- No unnecessary latency when negative alignment is unused.

If the existing architecture cannot support negative alignment correctly, report the limitation rather than introducing an unverified scheduling system.

## 7. Four live layer slots

Implement:

- KICK 1
- KICK 2
- SNARE 1
- SNARE 2

Each slot has its own sample and independent controls:

- LOAD, REPLACE and CLEAR.
- Enable, mute and solo audition.
- Sample waveform.
- Start and end.
- Volume and pan.
- Coarse and fine tuning.
- Attack, decay, sustain and release.
- Filter type, cutoff and resonance.
- ONE SHOT / GATED.
- Velocity response.
- Polarity inversion.
- Timing alignment.

Use the existing sample browser and favourite locations.

Retain the current MATCHED BREAK layering mode.

## 8. Mandatory live timing behaviour

The owner's primary requirement is a live, composite drum instrument.

The original break and its matching layers must derive their trigger from the same scheduled event.

When a kick or snare is moved to another tracker row, both of its associated layers must move with it automatically.

This also applies to:

- Copying and moving notes.
- Pattern rearrangement.
- Retriggers and rolls.
- Groove and swing.
- Micro-timing.
- Tempo changes.
- Mutations and variations.
- Live instrument audition.

Layers must be associated with the slice's drum classification, not a fixed sequencer row.

Manual classification changes must be respected.

## 9. One-channel workflow

The combined signal path is:

ORIGINAL BREAK + MATCHING LAYERS → INSTRUMENT PROCESSING → ONE TRACKER/MIXER CHANNEL → SENDS/GROUPS → MASTER → MONITOR

Do not automatically create additional mixer channels or duplicate tracker notes to trigger the layers.

The owner must be able to keep an entire layered break on one tracker channel.

## 10. LIVE and BAKE workflow

**LIVE is the default.**

CHOP HERE, MAKE BLOCK, TO PHRASE and 4 VARIATIONS must retain the composite instrument's live layers.

SAVE NEW may provide the deliberate option to render the combined result into a conventional sample instrument.

The HTML prototype's original render-only wording is superseded by this requirement.

Do not change the approved visual layout unnecessarily.

## 11. DRY and MIX audition

DRY:

- Hear the processed original break and its layers without the project effect chains.

MIX:

- Instrument processing.
- Instrument inserts.
- Selected track processing.
- Track effects.
- Sends and returns.
- Subgroups.
- Master effects.
- Monitor output.

Reuse the existing mixer and plugin delay compensation.

Prevent duplicate processing, unexpected feedback and doubled playback.

Do not automatically normalise, compress or limit the combined sound. Provide appropriate level controls and peak indication.

## 12. Persistence and compatibility

Support the full live-layer configuration through:

- Project save and reopen.
- Instrument save and load.
- Instrument duplication.
- Undo and redo.
- Collect All & Save.
- Project archives.
- Missing sample detection and recovery.

Songs that do not use live layers must retain their existing behaviour.

Where a new project format is necessary, warn before saving about compatibility with earlier builds.

Never silently strip live layers from a project.

## 13. Proportionate engineering verification

Use existing test infrastructure.

Focus verification on:

- Sample-accurate layer triggering.
- Moving notes and retriggers.
- Negative and positive alignment.
- Audio consistency between preview, sequencer and export.
- Natural drum transients and anti-click behaviour.
- Voice limits and realistic 16-track processing load.
- Save, reopen and duplication.
- Existing project compatibility.
- The approved interface at supported window sizes.

Provide screenshots of the actual implemented UI against the approved HTML.

Do not create another elaborate test framework.

## 14. Permanent scope boundaries

Do not reintroduce:

- Independent track grids.
- Retired legacy skins.
- Retired modulation systems.
- Unnecessary alternative mixer architectures.

Do not change unrelated approved functionality.

## 15. Continuation and reporting

Proceed with PW.19 delivery and PW.20 development as separate workstreams.

Return:

1. PW.19 verified DMG and focused acceptance checklist.
2. PW.20 implementation progress and engineering evidence.
3. Any actual limitations or unresolved findings.

PW.20 native packaging will be authorised separately when its development is complete.

The objective is continued practical development and studio use, not another prolonged build and testing cycle.

**Proceed.**
