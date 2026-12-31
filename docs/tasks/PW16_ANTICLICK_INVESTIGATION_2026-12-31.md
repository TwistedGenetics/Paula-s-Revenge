# PAULA PW.16 — Anti-Click and Transient Preservation Investigation

Continue the existing PW.16 development programme. Incorporate the following focused DSP investigation without triggering an additional Mac build or introducing unnecessary development infrastructure.

## 1. Existing evidence and owner observations

- The owner experienced clicking when retriggering a sampled bass instrument.
- POLY mode with a short release resolved the clicking during keyboard audition, but sequencer playback previously behaved differently.
- PW.15 introduced NOTE RELEASE corrections to address this discrepancy.
- The existing PB-008 anti-click implementation fades the outgoing voice rather than applying a fade-in to the incoming note.
- Previous PB-008 testing identified peak increases of up to approximately 2.9 dB when an outgoing tail overlapped another sound. The 1 ms option produced less overlap than 2 ms.
- Preserving drum transients is particularly important for Paula's intended jungle, drum & bass and breakbeat production workflows.

At 44.1 kHz, the following fade durations correspond approximately to:

| Duration | Samples |
|---|---:|
| 0.1 ms | 4–5 |
| 0.2 ms | 9 |
| 0.5 ms | 22 |
| 1 ms | 44 |
| 2 ms | 88 |
| 5 ms | 221 |

A 2 ms fade-in could significantly alter the initial transient of tightly trimmed percussion. Paula must avoid this wherever possible.

## 2. Fundamental sound design requirements

- Preserve the full attack of incoming notes.
- Prioritise smoothing the outgoing voice when a note is interrupted, retriggered, choked or stolen.
- Do not introduce a blanket fade-in across all samples.
- Preserve the original behaviour of the heritage audio engines.
- Preserve existing project compatibility.
- Do not confuse the instrument's amplitude release with anti-click processing.

## 3. Focused DSP-Lab investigation

Using the existing DSP-Lab infrastructure, compare outgoing-voice fade durations of:

- OFF — reference
- 0.2 ms
- 0.5 ms
- 1 ms
- 2 ms

Compare linear and raised-cosine fade shapes.

Do not assume that a cosine curve is automatically superior, or that a shorter fade will always be inaudible. Establish this through measurements and listening.

Use representative, authorised test samples or synthetic test signals covering:

- Kicks
- Snares
- Hi-hats
- Percussion
- Drum breaks
- Sub-bass
- Sustained bass
- Samples beginning at non-zero amplitudes
- Rapid retriggering and choke groups

## 4. Investigate context-sensitive anti-click

Determine whether Paula could avoid unnecessary processing when there is no significant discontinuity.

Investigate:

- Clean sample starts near zero amplitude.
- Non-zero sample start amplitudes.
- Interrupted voices.
- Voice stealing.
- MONO retriggering.
- POLY retriggering.
- Sample-offset commands.
- Loop boundaries.
- Drum Lab rolls.
- Tracker retrigger commands.

A zero crossing alone does not guarantee a click-free transition. Consider waveform continuity, amplitude discontinuities and stereo channels independently.

This is an investigation, not authorisation to implement an adaptive anti-click system.

## 5. Measure and report

For each relevant test, report:

- Incoming transient preservation.
- Click reduction.
- Peak amplitude changes.
- Outgoing voice overlap.
- Any audible loss of punch.
- Bass waveform discontinuities.
- Behaviour during rapid retriggering.
- Consistency between keyboard audition, sequencer, Drum Lab and offline export.
- CPU and real-time processing implications.

Separate measurements of the incoming voice from measurements of the combined output. An unchanged incoming transient does not necessarily mean overlapping voices cannot alter the resulting sound.

Use the owner's normal 44.1 kHz and 256-sample-buffer workflow as a representative configuration, with inexpensive checks at other supported sample rates where appropriate.

## 6. Listening comparison

Provide a small downloadable WAV listening pack containing matched comparisons of:

1. Anti-click OFF.
2. 0.2 ms outgoing fade.
3. 0.5 ms outgoing fade.
4. 1 ms outgoing fade.
5. 2 ms outgoing fade.

Include percussion, bass retriggering and a mixed drum/bass example using the same source material and playback settings for each comparison.

## 7. Recommendation

Establish the shortest effective outgoing-voice fade that eliminates or substantially reduces clicks while preserving drum attacks and minimising unwanted overlap.

Consider whether different interruption types genuinely require different fade durations, but avoid adding complexity unless the evidence justifies it.

The preferred outcome is a transparent, reliable sampler that retains the punch and character of the original samples.

## 8. Development authorisation

- Continue the existing PW.16 programme in parallel.
- Use existing DSP-Lab facilities.
- Do not introduce another testing framework.
- Do not trigger a separate paid Mac build.
- Do not change anti-click defaults or add new production controls without approval.
- Keep PB-008 anti-click and NOTE RELEASE behaviour separate.
- Do not block unrelated PW.16 development while awaiting listening approval.

Return the measured evidence, listening files, engineering recommendation and any limitations for independent ChatGPT review and owner approval.