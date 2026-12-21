# Track order - moving tracks (Production Workflow item 9; CP12 independent review, priority 1)

Engineering name: Paula's Revenge. Branch `pw/programme`, Checkpoint 13. Linux-validated only: native behaviour is NOT RUN until the
next owner-approved macOS build. Owner confirmation pending. Describes only what is implemented.

## 1. What the user does

- Drag a track's name in the pattern's header left or right and let go where it should be. While dragging, the track's header is lit
  and outlined and a bar the height of the pattern shows where it will go; the status line says what letting go will do. **Esc**
  cancels. A drag reaches the tracks shown; across pages, MOVE THIS TRACK LEFT / RIGHT steps one place at a time.
- Or right-click a note: **MOVE THIS TRACK LEFT** / **MOVE THIS TRACK RIGHT (EVERYTHING WITH IT)**.
- One undo step (`MOVE TRACK 2 TO 5`); undo moves the tracks back, redo again.
- Not while the song plays: the move is refused (MOVE TRACK: STOP PLAYBACK FIRST - NOTHING MOVED). Undo or redo of a move while
  playing stops playback first, as a whole-song undo step does.

## 2. What moves with a track (SongOps `applyTrackOrder`)

`perm[t]` = the place track `t` goes to. Every one of these follows its track:

| What | Where it is held |
|---|---|
| Notes and commands, every line (also past a block's length), every block - the phrases' blocks too | `Block::rows` |
| A phrase's track | `Phrase::track` |
| Name (unnamed tracks are numbered by place, so they renumber), pan | `Song::trackNames`, `Song::trackPan` |
| The Paula channel it plays on (see 3) | `Song::trackChannel` |
| Mixer channel: EQ, the 8 inserts with their effects and effect ids, sends (pre / post), fader | `MixerSettings::ch` |
| Destination (master or a group) | `MixerSettings::trackDest` |
| AUTO A / B knobs | `MixerSettings::trackAuto` |
| Every target aimed at it - one of its insert slots, or its strip (`kModStripBase + t`) - and a target's label naming it as "TRACK n" | automation lanes, AUTO knobs, modulators' routes, instruments' MACRO routes |
| A FOLLOWER's TRACK, a modulator's NOTES FROM | `Modulator::p` |
| The SIDECHAIN DUCK's trigger and ducked tracks | `DuckSettings::from / to` |
| An instrument's OUTPUT track and LAYER tracks | `Instrument::pluginOutput / layerFrom / layerTrack` |
| CV sources' tracks | `CvSource::track` |
| MUTE and SOLO | `PaulaProcessor::muteSolo` (not saved) |
| The selected track (the cursor) | `EditorState::track` |

Nothing else holds a track number: groups, returns, the master, instruments' own inserts and MACROs, blocks, the sequence, sections,
chords and the tables don't; no command names another track; MIDI assignments are per instrument (its MIDI channel, its knobs' learned
CCs), so they are unaffected. Moving and moving back gives the song as it was, byte for byte when saved (FileTest COMPAT-018: four
moves and forty random orders).

## 3. The Paula channel - why a moved track sounds the same

Tracks share the Amiga's four channels by their places: tracks 1 + 5 channel 0, 2 + 6 channel 1, 3 + 7 channel 2, 4 + 8 channel 3 (9 - 16
the same, channels 4 - 7). The channel decides two things: a track's automatic side (channels 0 and 3 of each four left, 1 and 2
right - tracks 1, 4, 5, 8 left, as always), and, under **8CH GRIT** (A500 / A1200 / A4000 with 8-bit on - the default), which two tracks
are mixed into 8 bits together. A moved track keeps the channel it played on: `Song::trackChannel[place]` holds it where it differs from
the new place's own (-1 where it is the place's: a song whose tracks never moved stores nothing). So a moved track keeps its side and
its 8CH GRIT partner, and the song plays the same - to the rounding of summing the tracks in another order (1.2e-7 against a peak of
0.60 in COMPAT-018, default model; 0 in PRV_ONLY=trackorder's 8CH GRIT case). Planted control: the tracks on their places' channels, as
the hardware would pair them - 0.035 (default model) and 0.109 (8CH GRIT case): caught.

The mixer shows a kept side on the pan: **AUTO L** / **AUTO R** (a track that never moved: **AUTO**, as before). A song with any kept
channel is saved with the REQUIRED chunk **TCHN** (v43: layout 1, then 16 bytes, -1 or 0 - 7); an earlier build refuses such a song
rather than play its tracks on other channels; a damaged TCHN (unknown layout, a channel out of range, none set, marked optional) is
refused. Exporting a MOD warns that the pans can't be stored (a MOD's channels are fixed).

## 4. The engine's state moves with the track

`PaulaProcessor::applyTrackOrder`: the new song is made off the audio lock; under it, the song is swapped and
`Player::permuteTracks` moves, by swaps only (no allocation - measured 0), what the player and its mixer hold for each track: its voice
and band-limited channel, knob lanes, sample line, the instruments that last played on it; in the mixer its effects - **the same
instances** (a plug-in keeps its state; nothing is made again: `MixerEngine::plan` finds nothing to change), each slot's bookkeeping
(automation, fades, waits, PERFORMANCE), its EQ, its compensation and routing lines (audio on its way goes with it), its modulation
(what each track's notes and level were). An echo still ringing after STOP carries on from the track's new place, sample for sample
the same as the song moved before it was played (PRV_ONLY=trackorder: largest difference 0; planted - effects made again - 0.124).
Plug-in editor windows are attached back in their pages (their places are slots); no instance is made, reset or changed.

## 5. Tests

- FileTest **COMPAT-018**: every kind of reference moved and checked; moved and back - the same bytes; saved / read back; played the
  same (default model); TCHN only when a channel is kept; an older reader refuses; damaged TCHN refused 5 / 5.
- EngineTest **PRV_ONLY=trackorder**: a drag's order and its inverse; refusals (not a permutation, nothing moving, past the song's
  tracks); the engine's state after STOP (same instance, nothing to make, 0 allocations, the tail identical; planted caught); 8CH GRIT
  with paired tracks (identical; planted caught).
- ui2_test **POLAR: item 9**: the drag (marker), the move (notes, name, fader, effect instance, cursor), one undo step, undo / redo,
  Esc, refused while playing, the menu items. Screenshots: docs/design/production-workflow/PW07_arrangement_blocks/poc/item09_track_order/.
- The 152 heritage renders and the legacy routing hash unchanged (the Paula channels of a song whose tracks never moved are their
  places': the mixing is the same operations in the same order).
