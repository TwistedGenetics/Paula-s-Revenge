# Mixer transitions while playing (CP11 independent review, corrections A and B)

Engineering name: Paula's Revenge. Branch `pw/programme`. Linux-validated only: native behaviour is NOT RUN until the next
owner-approved macOS build (see PRODUCTION_WORKFLOW_CHECKPOINT_12.md, native checklist).

This file defines what the mixer does when routing or latency changes while audio is flowing, and what the shared meters show
meanwhile. It describes only what is implemented. Steady playback is unchanged: with nothing changing, every line below is a plain
delay line and the output is bit-identical to before (legacy render hash `3c4c1b36663f5659` unchanged).

## 1. Two kinds of change

Every compensation line (each track's lining up, the dry mix's, the returns', every routed path: a track into its destination, a group
into its, a group's sends, the tracks' sends, the instruments' and the samples' lines) is an `XLine` (Source/engine/DelayLine.h). It
reads its history through up to eight taps (`kTaps`; four until the CP12 review), each covering a stretch of its input with
raised-cosine edges of `kEdge` = 256 samples (5.3 ms at 48 kHz). A tap's gain is the difference of two edges, `F(u - from) - F(u - to)`:
neighbouring taps share their boundary, so their gains add up to exactly 1 however close two changes come - also closer than `kEdge`
(CP12 review A; the earlier product of the two edges did not, and doubled audio in a burst every 64 samples). Every input sample comes
out once in total weight. The edge table is a constant built when the program starts (`xEdgeTable`), never on the audio thread.

| Change | What is heard |
|---|---|
| **Latency** rises by D (a latent plug-in inserted, a plug-in's latency rising, PERFORMANCE left, a latent effect added to a group) | The whole mix **pauses** D samples: each path's old read position fades out over 256 samples, silence, and D later the new one fades in from exactly where the old one stopped. Nothing is repeated or lost; a sample inside the fades comes out in two parts that add up to it. |
| **Latency** falls by D (a latent plug-in removed, its latency falling, PERFORMANCE entered) | The whole mix **skips** D samples, crossfaded over 256 samples. The skipped audio (and the removed plug-in's own pipeline) is not heard: this is the unavoidable cost of becoming less late. |
| **Routing** (a track or group moved to another group or to the master, nested groups restructured, undo / redo of a move, routing switched on or off) | A **handover**. Each route line hands over at the point where the audio already on its way when the change happened has passed it (the tracks' lining up for a track's line; that plus the group's own arrival for a group's line). Everything before that point finishes the way it was going, at its old delay, into its old destination; everything after takes the new way, crossfaded over the 256 samples after the point. Nothing is duplicated, nothing is lost. Where the routing leaves the total latency unchanged the handover is seamless; where it changes it, the old and new paths arrive at different times: a gap (crossfaded) when the mix becomes later, an overlap of the two paths (crossfaded, no sample twice) when it becomes earlier. |

**Capacity (CP12 review A).** A change that finds all eight taps busy is never forced in: it **waits**, deterministically, and the
line plays on exactly as it is going. Further changes asked for meanwhile are merged into the one waiting (the latest delay and
destination, the earliest handover point asked); it is made as soon as a tap has finished - its handover then at the point asked, or
where the line has read to if that has passed (nothing plays twice). A wait that ends with the line asked back to where it already is
makes no change. So a full line can never drop the oldest tap (stale or duplicated audio, a cut) - that old rule is kept only as the
planted control `plantDropOldest`. Counted (`deferrals`, the longest wait in samples) and shown on the DIAGNOSTIC page under
TRANSITIONS: changes that waited (lines, slots), waiting now, the longest wait, modulator links ignored, group deliveries carried.
Memory is fixed (8 taps and one waiting change per line, 16 slot fades); nothing is allocated, locked or destroyed on the audio thread.

A group's own effects keep what they hold: after a routing change, what is inside a group's plug-ins finishes the way the group's output
was going (its line hands over only after the group's own latency). A group left with nothing reaching it keeps playing - its echoes and
reverb ring on and die away as they would have (test 12: 0.6, 0.36, 0.216, ...).

## 2. Effects inserted, removed, replaced; PERFORMANCE; BYPASS

| Change | What is heard |
|---|---|
| Inserted while playing | The slot's previous output (straight through) fades out; the new effect starts empty and fades in once its own latency has passed (a pause by that latency, in step with the other paths). |
| Replaced while playing | The old effect keeps playing what it already holds (up to the new one's latency, or all of it if the new one is slower), then the two crossfade over 256 samples: a pause or skip by the difference. |
| Removed while playing | The old effect's output crossfades into straight-through: a skip by its latency. |
| PERFORMANCE takes an effect out / puts it back | As removed / inserted. Put back, the effect is reset first (on the audio thread, as the non-finite containment already does): nothing it held from before it was taken out plays. |
| BYPASS on a latent effect | Its BYPASS line hears everything the effect hears, and while bypassed the effect keeps running on a copy of its input (output unused): switching either way continues from the audio just played, never from what either held long before. |
| BYPASS on an effect with no latency | As always (legacy): straight switch, no change to established playback. |

A slot still fading from its last change, or a change when all 16 slot fades are busy, **waits** (CP12 review A): the slot plays on
exactly as it was - its effect, on or bypassed, with the controls it last had, and its latency still counted - and the change is made at
the next effects sync once its fade has finished (the editor's timer asks, `changesDeferred`). PERFORMANCE taking effects out and putting
them back is made at the start of a block, before the latencies are added up, a slot at a time: one still fading waits the same way.
Never a fade cut short (the old cut is the planted control `plantCutFades`).

A removed or replaced effect is kept alive until it has faded out, then handed back and freed on the message thread
(`MixerEngine::collectFaded`, called by `PaulaProcessor::collectFadedEffects` from the editor's timer and every effects sync): nothing is
allocated, locked or destroyed on the audio thread. A slot that hasn't played since it was last changed (nothing playing, a song just
set up) takes the new effect at once; a song replaced or exchanged swaps everything at once (`apply (..., false)`); a mixer reset ends
every fade.

## 3. The routed path starting and stopping

- Routing switched off: the routed path keeps running until every route line has come down to no delay and finished its transitions,
  so audio on its way is never dropped; the switch back to the direct sum is then seamless (at no delay they are the same sum).
- Routing switched on again: its track and send lines start afresh (nothing they held from before plays) from where the direct path
  was, then hand over like any other change. Playing from nothing (after a reset) takes the routing as it is, with no transition.
- The Player keeps running the mixer while it still holds audio (`MixerEngine::holdsAudio`): routed audio in flight, a transition, a
  slot's fade, or a group's or return's tail above -120 dB - even once the settings alone no longer need the mixer. Before this, a song
  whose settings became "flat" (routing switched off, a group's effect left ringing) skipped the mixer at once: the audio on its way and
  the tail were cut (found while testing correction B; recorded as NEW-059).

## 4. Two groups that swap places

A nested pair reversed (G2 into G1 becomes G1 into G2) needs G2's old output to reach G1 while G1 starts feeding G2. The groups normally
run in the routing's order (every group after those feeding it). A group still delivering to its old destination runs before it where
any order allows (`orderForHandovers`); where it cannot (the two swapped places), the new delivery waits - its handover is put off a
block at a time, the old one carrying on meanwhile - until the old delivery has finished. Only if that still left a circle would a
delivery to a group that has already run arrive at the start of the next block (`orderCarries` counts it; not reached in the tests).
The audio between the two groups is re-timed by the moved groups' latencies, crossfaded; nothing is duplicated or lost (case 4).

## 5. The shared meters (correction B)

Every rendered chunk's meter values are stamped with the delay each one is heard after (`Player::stampMeters`); a screen frame reads
the loudest of everything heard in its span (`Player::meterSpan`).

- **Defect corrected:** the scan, newest first, ended at the first chunk whose own delay put it before the span. After the latency
  falls (or a route hands over), older chunks are heard later than newer ones, so that ending missed them: the meter went dark while
  their sound was heard (planted control: 15 frames heard but dark in the scenario test, 139 of 2,240 random spans differing from a
  full read).
- **Now:** each stamp carries `reach`, the latest anything of that chunk *or any older one* is heard (a running maximum kept by the
  audio thread); the scan ends only where `reach` is before the span. A mixer reset (a song replaced) cuts the history: nothing
  measured before it is placed after it.
- **What the meters show during transitions (defined):** a chunk is shown at the delay it was measured with. Within a latency change's
  pause / skip, a chunk already on its way may be shown up to the change early or late; within a handover's 256-sample crossfade, the
  part heard the old way is shown the new way. A meter chunk (up to 512 samples) shows its loudest over its whole length, so a meter can
  be lit up to one chunk before the sound starts or after it ends. Everywhere else the meter is lit exactly while its sound is heard.
- The tracker's and the mixer's meters read the same function (`PaulaProcessor::heardMeters` over `meterSpan`): they cannot disagree.

## 6. Tests and measurements (Linux; native NOT RUN)

`PRV_ONLY=transitions ./prv_engine_test` - eleven cases, each run once per impulse (392 runs, each holding one uniquely sized impulse,
some in flight in lines and plug-ins at each change) and with a continuous 220 Hz tone on every track it uses; the whole output of
every run captured and analysed, no sample discarded. Per impulse: total weight exactly once (never more: no duplication; never less:
nothing missing - except where the mix becomes shorter by a latency change, which skips), within its transition, and exactly on time
with nothing else when no change is near. Per tone: no step between samples beyond the tones' own plus what the fades allow
(tracks x (2 x own step + level x pi / 256)). Planted controls: everything switching at once (the pre-review hard switch: steps of
0.21 - 0.90, caught in 8 cases), and a latent effect's BYPASS line / pipeline left stale (caught). Zero allocations while processing.
Case 12: a group left with its tail. Full output: docs/engineering/evidence/pw_2026-12-21/transitions_cp12.txt; every impulse near a
change - where each part landed and its weight - in transitions_trace_cp12.txt (`PRV_TRANS_SPIKES=1`).

`PRV_ONLY=meterhistory ./prv_engine_test` - a played track through a latent group: moved to the master and back as its notes stop,
the plug-in's latency down and up, PERFORMANCE in and out, a second latent effect inserted, the transport stopped and started further
on, a final move; render sizes 64 / 256 / 480 / 512 in turn; every screen frame's meter against that frame's output: 0 frames heard but
dark, 0 lit in silence outside the defined windows; planted old scan caught. And the read against a full reference read with delays
rising and falling: 0 of 2,240 spans differ (old scan: 139). Output: meterhistory_cp12.txt.

`PRV_ONLY=transitionstress ./prv_engine_test` (CP12 review A) - rapid changes, each case run once per impulse (23 runs) and with a
tone, twice to show it deterministic: S1 a track re-routed every block (G1 at 2000 samples, G2 at 700, the master); S2 undo / redo every
64 samples; S3 a plug-in's latency changed every block (2000 / 100 / 1500 / 50); S4 three groups re-parented at once every block; S7 a
2000-sample group re-parented every block; S8 a track's plug-in replaced every block (2000 <-> 700), re-synced each block; S5 PERFORMANCE
in and out every block; S6 everything at once. Results: duplicated 0, stale 0, missing 0 in every case, exact after the storm, the
tone's second difference within what the fades allow, identical twice. Capacity reached in S7 (lines, 5 waits, longest 5.3 ms), S8
(slots, 20, 42.7 ms), S5 (PERFORMANCE, 30, 32.0 ms), S6 (6, 5.3 ms); the planted old rules (drop the oldest tap, cut a fade) caught in
all four. Zero allocations while processing. Output: transitionstress_cp13.txt.

`PRV_ONLY=routepdc` case 7 (a routed path stopped with audio in its lines, then running again: nothing old plays; planted
"not forgotten" control caught) - kept, redefined for the drain (a routing loop stops the routed path at once).

## 7. Linked modulators and how the audio is split into blocks (D8; CP12 review B)

Without links (every song before D8, and any song that doesn't use them) the modulators run once a block, exactly as before (the
engine's output against the trace written before the extension, `mod_legacy_trace.f32`: 24,600 / 24,600 values identical; the legacy
render hashes unchanged).

With links, the modulators work in steps of `kLinkStep` = 32 samples on one fixed grid of the engine's own sample count (0.7 ms at
44.1 kHz, 0.3 ms at 96 kHz). A step is computed when a block reaches it - so up to 31 samples ahead of the block's end - and its value is
the one at its end. Nothing in a step depends on how the host's buffers or the tracker's ticks split the audio:

- a note, its KEY and VELOCITY, a gate opening or closing, and automation arriving at sample T (the player says where in its block a note
  comes: `ModEngine::notePos`) are seen from the first step starting at or after T;
- a synced source reads the song's position at its step's end (from where the block ends, at the song's tempo);
- what the routes apply at a block's last sample lies between the step before and the last step computed, in proportion - not a step
  early.

**Exact (bit for bit):** every modulator's value at every step, whatever the partition - 1, 37, 64, 441, 1000 samples, random 1 - 1024,
and 64 / 480 / 17 / 512 in turn - at 44.1, 48 and 96 kHz, with notes and automation arriving inside blocks (46,537 step values
compared); what each block applies at its last sample equals the two grid steps either side in proportion (218,960 block ends, largest
difference 0).

**Control-rate tolerances (defined, the same rules every modulation has always had):**

1. The mixer applies a modulated value once per mixer chunk (a host block, split at `MixerEngine::kMaxBlock` = 512 samples) and glides
   linearly across the chunk from where the last one ended. So two partitions of the same song differ by that glide: for the test song
   (two tracks' volumes moved by linked LFOs and an envelope; 2 s at each rate) up to 0.058 against a peak of 0.71, where an envelope's
   attack turns inside a long chunk. Rendered audio equals the reference rendered in 32-sample blocks with each chunk's glide drawn
   between its ends to 3.2e-5 (rounding) over 3,009,600 samples.
2. Automation lanes are read at the start of each mixer chunk, as all automation always has been. A lane moving a modulator's control
   therefore follows its readings: between two partitions a reading can be up to one chunk (512 samples) plus one tick apart in time
   (the tick: NEW-062 below). Measured 0.0012 at the output for a lane moving a link's AMOUNT; within that bound everywhere.
3. Steps of 32 samples: a modulator moved by another changes at most every 32 samples (and a note is seen up to 31 samples after it
   comes). Without links, once a block, as before.

**Found while measuring tolerance 2 (NEW-062):** the automation lanes' position ran one tick ahead of the playing row and held at the
line's end through the last tick of each line (`Player::applyEnvelopes` used `rowTicks + frac` after `doTick` had already counted the
tick; `playPos()`, the display, is right). **Option B, approved at the CP13 review, implemented in Checkpoint 14:** the timing is the
song's (`Song::automationLegacy`): a new song reads its lanes at `playPos()`'s position; a song from before with lanes opens legacy and
plays bit-identically (hash e53431477af8893b) until its owner corrects it (right-click SONG, asked, one undo step); a corrected song with
lanes is saved with the REQUIRED v43 chunk ATIM. Corrected: 4.7e-7 lines from the heard position over ticks, rows, speeds 6 / 3, a break,
block changes, a tempo change and the jump back (PRV_ONLY=autotiming); the lane-moving-a-link check of tolerance 2 drops from 0.0012 to
0.0006. Chunk sampling (tolerance 2's "a chunk") is unchanged.

Tests: `PRV_ONLY=modbuffers` (planted: once a block - drift 0.50 in the values, 0.057 in the audio; the step ahead applied as it is -
0.052; notes seen by the block's step - 0.041; all caught) and `PRV_ONLY=modlinks` (test 7: never-linked songs one step a block, never
ahead; a link come and gone leaves the wave where it would be). Output: modbuffers_cp13.txt.
