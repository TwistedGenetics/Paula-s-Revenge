# PAULA — CONSOLIDATED PW.19 REVIEW AND REVISED PW.20 ROADMAP

**Owner:** Jamie  
**Independent engineering reviewer:** ChatGPT  
**Current development branch:** `pw/pw19`  
**Reviewed commit:** `a8223056`

The owner approves the revised Break Lab development direction described below.

Complete the current PW.19 stage and prepare PW.20 as a separate, focused development stage. Do not allow the new features to delay PW.19 indefinitely.

## 1. Retain completed PW.19 development

ChatGPT has reviewed the PW.19 report, relevant source changes and test implementations.

Retain:

- The approved BREAK LAB design.
- Existing slice processing and timestretch.
- Groove extraction and application.
- Existing drum classification and matched-break layering.
- Pattern tools and tracker integration.
- VIEW dropdown correction.
- Block page navigation shortcuts.
- FX character, placeholder and cursor alignment.
- Individual instrument anti-click controls.
- Updated integrated help and manuals.

The reported Linux results are encouraging:

- 1,898/1,898 interface checks passed.
- 30/30 engine suites passed using GCC and Clang.
- 300/300 existing project audio comparisons passed.
- 400/400 damaged Break Lab data recovery cases opened successfully.

Do not unnecessarily repeat development or redesign features that have already been approved.

These results do not constitute Mac studio acceptance.

## 2. PW.19 — independent engineering findings

### Finding A — KEEP SLICES protection

In `Source/ui/BreakPage.cpp`, approximately lines 347–353, KEEP SLICES can bypass its warning when an occupied instrument is not already in slice-key mode.

Enabling slice-key playback can change how existing tracker notes sound, even if the instrument previously had no slice-key mapping.

Correct this so:

- Existing song usage is considered before changing playback or slice behaviour.
- The warning applies whenever the change could affect existing notes.
- The owner can retain the existing instrument and create a new one instead.
- Cancel leaves everything unchanged.
- Undo restores the original state.

Use a focused regression test.

### Finding B — Break Lab rendering performance

The current preview and processed-sample rendering can perform significant work on large samples, particularly with extreme timestretch settings.

Review `BreakPage::soundReady`, `labRender` and the relevant stretch processing paths.

Establish that:

- Large legitimate samples remain usable.
- Extreme processing settings cannot cause uncontrolled memory growth.
- Preview generation does not unnecessarily freeze the interface.
- Existing song playback continues without avoidable interruption.
- Failed or cancelled rendering leaves the instrument and project intact.

Use proportionate corrections and focused tests. Do not introduce an elaborate new processing framework merely to satisfy this review.

## 3. PW.19 — restore complete rhythmic LENGTH options

The owner wants the rhythmic slice length choices available in his Twisted Polyend Tracker Break Lab.

Include:

| Straight | Triplet | Dotted |
|---|---|---|
| 1/32 | 1/32T | 1/32D |
| 1/16 | 1/16T | 1/16D |
| 1/8 | 1/8T | 1/8D |
| 1/4 | 1/4T | 1/4D |
| 1/2 | 1/2T | 1/2D |

Retain:

- SOURCE
- 1 BAR
- 2 BARS

Preserve existing saved LENGTH values and their meanings.

Inform the owner if a requested duration cannot be achieved within the supported stretch range rather than silently producing an incorrect length.

These are slice-duration options only.

**The previously rejected independent track grid feature remains permanently removed. Do not reintroduce it.**

## 4. RC1 — owner diagnostic report

ChatGPT independently inspected the owner's diagnostic report:

`Paula's Revenge Diagnostics 2027-01-01 1747.txt`

Build: **1.01.0-RC1 / 8b18a55b2de7**

Recorded environment:

- MacBook Pro M2 Max.
- 44.1 kHz.
- 512-sample buffer.
- 16-track project.
- 19 samples.
- 11 plug-in instruments.
- 12 plug-in effects.

Session results:

| Measurement | Result |
|---|---:|
| Audio blocks | 1,302,005 |
| Average processing load | 25% |
| Maximum load | 118% |
| Missed processing deadlines | 2 |
| Nearly missed deadlines | 2 |
| Song lock waits | 0 |
| Driver-reported dropouts | 63 |
| Window stalls | 15 |

### Important independent finding

Of the 63 driver-reported dropouts:

- **60 occurred in the same logged second as an audio-device change event.**
- A further two occurred within two seconds of such an event.
- The remaining one coincided with the 118% processing deadline overrun.

There were 38 logged audio-device change events during the RC1 session.

The two processing overruns occurred:

- During loading of the owner's project, with a recorded processing time of 11.65 ms against an 11.61 ms deadline.
- Later during the session, with a recorded processing time of 13.69 ms against an 11.61 ms deadline.

The report therefore does not support treating all 63 reported dropouts as independent Paula engine failures.

Investigate:

- Repeated CoreAudio device-change notifications.
- Whether these represent actual restarts, configuration notifications or another device-related event.
- Input/output device configuration and possible clock-domain differences.
- Whether driver dropout accounting includes device transitions or repeats.
- Unnecessary audio-device reinitialisation within Paula, if present.

Temporal correlation does not establish the root cause. Preserve the original evidence and report what is established and what remains uncertain.

Do not suppress genuine dropout reporting.

Do not undertake a broad engine rewrite based solely on these figures.

Update PR-AUD-001 and the RC1 readiness records with this evidence. The owner has completed the requested long-session exercise. Do not require another hour-long session without a specific, evidenced reason.

## 5. PW.19 delivery boundary

Complete the focused findings and the LENGTH correction.

Then prepare one Mac studio delivery candidate using the existing build infrastructure.

Do not:

- Include the entire PW.20 advanced-layering feature in PW.19.
- Trigger multiple builds for individual corrections.
- Change the approved POLAR appearance.
- Introduce another testing framework.
- Reinstate retired skins or legacy modulation systems.
- Merge to main.
- Publish a production release.

Preserve RC1 as the available fallback.

Request one consolidated native build authorisation when ready, unless the owner has separately authorised that specific build.

The owner will receive a focused checklist covering only new or changed functionality.

---

# PW.20 — BREAK LAB ADVANCED LIVE LAYERING

## 6. Approved visual design

The owner will provide:

`Paula_POLAR_Break_Lab_Dual_Layers_POC.html`

This is the approved design direction.

Use the supplied HTML as the visual reference for the new LAYER tab. Match its POLAR panels, controls, typography, spacing, dials, colours and layout.

Do not invent a different interface.

The prototype demonstrates the intended interaction and visual arrangement. The following requirements are authoritative for production functionality, particularly the additional live-layering requirements agreed after the prototype was produced.

Retain the existing matched-break layering mode. The new four-slot mode must not remove existing approved functionality.

## 7. Four independent layer slots

Provide:

- KICK 1
- KICK 2
- SNARE 1
- SNARE 2

Each slot can be empty or contain a sample independently loaded from Paula's sample browser.

The original break remains the primary sound.

Automatically classified kick slices trigger the enabled kick layers. Snare slices trigger the enabled snare layers.

Manual correction of slice classification must be respected.

Each layer has:

- Load and replace.
- Clear.
- Enable/mute.
- Solo audition.
- Independent waveform preview.
- Independent sample settings.

Use the existing sample browser and saved favourite locations rather than building an unnecessary second browser.

Selecting a layer displays its own controls in the shared editing area.

## 8. Independent sample processing

Every layer must provide its own:

### Sample playback

- Sample start.
- Sample end.
- One-shot/gated playback.
- Sample waveform.
- Fine timing alignment.

### Level and tuning

- Volume.
- Coarse pitch.
- Fine pitch.
- Pan.

### Amplitude envelope

- Attack.
- Decay.
- Sustain.
- Release.

One-shot and gated behaviour must be clearly defined and follow the appropriate envelope semantics.

### Filter

- OFF.
- Low-pass.
- High-pass.
- Band-pass.
- Cutoff.
- Resonance.

### Additional controls

- Polarity inversion.
- Follow hit velocity or fixed velocity.
- Positive and negative timing alignment.

### Combined controls

- Original break level.
- Combined output trim.
- Audition of the original break.
- Audition of the layered break.
- Individual layer audition.

Prevent unintended clipping through sensible gain staging and peak indication. Do not introduce automatic compression, limiting or normalisation that changes the sound without the owner's instruction.

## 9. CRITICAL — live non-destructive layers

**The owner explicitly does not want to bounce the break whenever he adjusts a layer.**

The four layers must operate as a live, editable composite drum instrument.

They must be associated with the corresponding slice or hit classification, not a fixed sequencer row or a separately running pattern.

The layer triggers must derive from the same scheduled note event as the original break slice.

When the owner:

- Moves a kick or snare to another tracker row.
- Copies or moves notes.
- Rearranges blocks.
- Shuffles a break.
- Mutates a pattern.
- Extracts or applies groove.
- Uses swing or micro-timing.
- Retriggers a hit.
- Creates rolls or ratchets.
- Changes the song tempo.

The associated layers must continue to follow that hit correctly.

A kick moved to another row carries both enabled kick layers with it.

A snare moved to another row carries both enabled snare layers with it.

Layer voices must not drift out of time with the break.

Independent user-defined alignment offsets are intentionally permitted. Handle negative offsets correctly within the existing scheduling and latency architecture, including playback starts, seeks and loops. Do not silently compromise timing.

Layer tuning must not unintentionally change when the song's BPM changes.

Where the underlying slice settings require particular pitch or stretch behaviour, retain the existing approved Break Lab semantics.

## 10. One tracker and mixer channel

The owner wants to build layered breaks without consuming multiple tracker channels.

The combined instrument should route:

ORIGINAL BREAK + MATCHING DRUM LAYERS → ONE INSTRUMENT OUTPUT → ONE TRACKER/MIXER CHANNEL

No automatic allocation of additional mixer channels.

No duplication of notes across several tracker channels just to play the layers.

Tracker notes should remain conventionally editable.

The underlying composite instrument must resolve the appropriate slice and its associated live layers.

This is the default workflow.

## 11. DRY and MIX preview

The current Break Lab preview bypasses instrument effects, track effects and sends.

Add two audition paths:

### DRY

Hear the processed source break and its layers without the instrument or mixer effect chains.

### MIX — default

Hear the composite break through the existing project signal path:

- Instrument processing and insert effects.
- Selected destination track.
- Track effects and mixer controls.
- Sends and returns.
- Subgroups.
- Master processing.
- Monitor path.

The preview should reflect how the break will sound when used in the project.

Use the existing mixer and latency compensation architecture. Do not create a second competing mixer engine.

Prevent double processing, duplicate playback, accidental feedback loops or changes to existing project routing.

The preview must not modify tracker notes or destructively alter instruments.

Where the original break or existing project is also playing, audition behaviour must be deliberate and predictable.

