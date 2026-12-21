# Paula's Revenge - Production Workflow architecture proposals (Checkpoint 2, for independent review)

20 Dec 2026, branch `pw/programme`. The PW Checkpoint 1 review (s5) asked to progress the architecture and isolated prototypes for
nine subjects, keeping automation and modulation slot identities stable, gating any song-format change, and preserving heritage DSP,
CHOPPAGE and previous playback. **Nothing below is implemented in the engine or the song format.** Each section: what exists, the
proposal, the format impact, tests, and what needs a decision. CP1 s12-s14 (subgroups, storage, Drum Lab) are the starting point;
this document carries them forward rather than repeating them.

## 0. The identity rule every proposal keeps

Saved songs name things by number: a mixer slot (`trackSlot`, `returnSlot`, `masterSlot`, `instrumentSlot` - MixerTypes.h; tracks
9-16 after the instruments' range), an automation target (`AutoTarget { target, param }`; plug-in instruments at
`kAutoInstrumentBase + index`), a modulation route (`ModRoute { target, param }`), a follower's or a NOTES FROM's track number, a
plug-in synth's output track, the block numbers in the sequence. **No proposal renumbers an existing identity.** New things get new
ranges after `kTotalSlots`; moved things keep their identity and change only what is shown where (an indirection table), or are
remapped once, explicitly, in a single undoable song edit that rewrites every reference (checked by a reference census test).

## 1. Mixer subgroups and routing (items 10, 11, 13, 39; D2, D3)

CP1 s12 stands (one DAG, one primary destination per node, sends as separate edges, cycle check on edit, topological order built
off the audio thread and swapped atomically, PDC generalised to every summing point). Progress:
- **Identities**: 8 groups get slot numbers in a new range `kGroupSlotBase = kTotalSlots` (8 groups x inserts); nothing existing
  moves. A track's destination is a new per-strip field (`dest`: -1 master, 0-7 group); absent = master (every existing song).
- **Format**: v-next gated: written only by a song that routes a track to a group or puts an effect on a group (the gated-version
  rule); every other song saves as before and opens in earlier builds.
- **Audio thread**: group buffers preallocated (8 x stereo x kMaxBlock); an unused group is skipped (no processing); the order
  array is double-buffered and swapped with one atomic pointer.
- **Prototype**: an engine-only `RoutingGraph` with its own tests (cycles refused, order, alignment per node) before any UI.
- **F3 link** (PW_ITEM55_TIMING_ARCHITECTURE.md): where keys enter the graph must be decided with groups (today: after the strips).

## 2. Expanded mixer and instrument FX slots (item 10)

Today `kInserts = 3`, shared by instruments and the mixer; slot numbers are dense (`track * kInserts + k`). Changing kInserts would
renumber every saved slot - **rejected**. Proposal: inserts 4-8 of every channel get a second, sparse range after the groups:
`extraSlot (channelId, k)` for k = 3..7, with `channelId` a stable channel number (tracks 0-15, returns, master, instruments 0-62,
groups). Inserts 1-3 keep their numbers. The effect page and the signal path show 8 places; a channel's chain is inserts 1-3 then
4-8. Format: gated (only a song using insert 4+ is written at the new version). CPU: unused slots cost nothing (as today). Tests: a
census that every saved slot number of a v-current song is unchanged after a load / save round trip at v-next; automation and
modulation on insert 2 still move insert 2.

## 3. Modulation-to-modulation routing (D11 / PDF modulation items)

Today a route targets a mixer slot's parameter, a strip parameter or a plug-in parameter. Proposal: a route target range
`kModTargetBase + modulator * kModParams + param` (above every existing target number) moving another modulator's control (rate,
depth via the route amount, phase, ...). Evaluation: modulators are computed in index order each block; a modulator moved by
another reads the mover's value from the **previous** block (one block of delay, no ordering problem, no cycle risk); the UI shows it
("MOD 3 MOVES MOD 1's RATE - one block later"). Alternative for review: topological order with cycles refused (zero delay, more
code). Format: gated (a song with such a route only). Tests: deterministic modulated-rate render; a cycle (A moves B, B moves A)
stays bounded and finite; old songs' modulation renders bit-identical.

## 4. Track reordering (PDF track items)

What is keyed by track index: block columns, the strip (`mixer.track[t]`) and its slot numbers, automation / modulation targets on
track slots, track names, mute / solo, sends, followers' and NOTES FROM track numbers, plug-in synths' output track, sidechain
sources, `jamTrack`. Two designs for review:
- **A - display order** (proposed): a per-song `trackOrder[16]` permutation used only by the views (pattern columns, mixer strips,
  arranger). Nothing in the song's data moves; no identity changes; undo is trivial; old builds ignore it (gated field, written only
  when the order isn't the identity). Cost: every view maps through it (one table).
- **B - physical move**: move the columns and remap every reference in one edit (the census above). Simpler afterwards, riskier now.
Recommendation A. Tests: every view shows the permuted order; playback, automation and modulation unchanged (bit-identical render).

## 5. Bouncing and resampling (PDF items on bounce / resample)

`Bounce.cpp` already renders with or without effects and removes the compensated latency once (`lead = latencySamples()`; F4 of the
item 55 document). Proposal: (a) **bounce in place** - render a track / instrument / selection to a new instrument slot (never
overwrite), the source muted, one undo step; (b) **resample** - the master or a track's post-fader signal recorded while playing into
a new instrument (the record path the app has for sampling, fed from a mixer tap instead of the input). Both offline-first
(deterministic), real-time resample second. Heritage: bounce renders through the same engine (the 152 reference renders untouched).
Format: none (results are ordinary instruments). Tests: bounce of a known song against a golden render; latency removed exactly once
with a latent plug-in (this checkpoint's test effect).

## 6. Project archives and cloud notes (items 6, 7, 46, 47; D5, D14)

CP1 s13 stands. Progress for review: the notes sidecar (`Song Notes.md`) and `Project.json` are written atomically (temp + rename) by
a small `ProjectStore` component with no UI dependency, tested alone; the archive writer is a separate tool path (ZIP + manifest,
SHA-256 per file) that reads only through `ProjectStore`. Cloud notes: no network code in the app - the project folder can live in a
cloud-synced folder; conflicts are detected by revision + hash (never timestamps). Format: none (sidecars).

## 7. Twisted Drum Lab (item 34; D9, D10)

CP1 s14 stands: an isolated prototype (no song format), a POLAR page component over a standalone model, the Player's sample voice
reused. Progress: the model's data structure (16 lanes x 8 banks x up to 8 bars x 16 steps; per step: on, velocity, a tracker
command and parameter) and its tracker export (lanes to tracks, never overwriting a non-empty cell, a capacity warning) are the first
isolated deliverable, with unit tests, before any UI. Owner approval before production integration.

## 8. Instrument activity indicators (PDF instrument-list items)

The Player already publishes `uiTrackInstr[16]` (each track's last instrument). Proposal: `uiInstrumentHit[63]` - a per-instrument
counter the audio thread increments on every note-on (tracks, keys, MIDI, TABLE steps), read by the instrument list at 60 Hz: a
changed counter lights the row's activity LED for ~150 ms (decay drawn by the GUI). Lock-free (relaxed atomics), no allocation, no
song data. Tests: counts per instrument for a known song; TSan run with the list reading while playing (the WP15 pattern).

## 9. Reused block indicators (PDF sequence / arranger items)

Pure UI: the sequence list and arranger count how many sequence positions use each block (`song.sequence`) and mark blocks used more
than once ("x3"), so an edit's reach is visible; editing a reused block can offer CLONE IN PLACE first (exists). No engine or format
change. Tests: counts for a known sequence; the mark follows edits and undo.

## 9a. Outcome of the review (PW CP2 review, 20 Dec 2026)
Identifier architecture approved (s0-s2; isolated routing prototype first - done: Source/engine/RoutingGraph.h, CP3 s5); mod-to-mod:
**ordered evaluation with dependency checks and cycle refusal**, not a one-block delay (D8); track reorder: **option A**; bounce: D4 kept -
a bounced instrument never mutes or replaces notes by itself; activity: five distinct states (selected, used in the song, used in this
block, triggered, sounding - sounding from the voices). Keys enter the graph at the selected track (live audition, CP3 s4).

## 10. Review questions
1. Identity rule (s0) and the sparse ranges for groups (s1) and inserts 4-8 (s2): approve the numbering approach.
2. Mod-to-mod (s3): one-block delay vs ordered evaluation.
3. Track reorder (s4): display order (A) or physical move (B).
4. Keys' entry point in the routing graph (s1, item 55 F3).
