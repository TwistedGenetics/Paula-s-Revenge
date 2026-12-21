# Paula's Revenge - MUTE and SOLO through the groups (mixer stage 9)

Production Workflow Programme, CP7 review decision 2, CP10 review s2. Implemented in `Source/engine/MuteSolo.h` (the model),
`PaulaProcessor::applyMuteSolo` (what each track plays: the Player's mute flags, read by the audio thread as before), the mixer strips'
M / S, the pattern header's M / S and the GROUPS page's MUTE / SOLO. MUTE and SOLO are runtime state, as the track mutes always were:
not saved in the song. A group's own MUTE is the song's (GROUPS page) and is saved, as in stage 5.

## Rules

1. No SOLO anywhere: a track is heard unless its own MUTE is on.
2. Any SOLO on: a track is heard only if it is soloed itself, or it reaches a soloed group - straight in or through groups (nested).
3. A track's own MUTE always wins: a muted track stays silent, soloed or not.
4. A group's MUTE silences what passes through it, soloed or not (the mixer applies it).
5. SOLO never mutes a group, a return or the master: a soloed track keeps every group it passes through and the master; the returns
   hear the sends of whatever is heard (solo-safe), and nothing else.
6. SOLO never adds a path: a track goes only where its one destination takes it (no duplicated primary path).
7. A click on SOLO is exclusive - that one alone, again: no solo (as the track SOLO always was); CMD / CTRL-click adds or removes that
   one, so several tracks and groups can be soloed together. Leaving SOLO brings the MUTEs back as they were (before stage 9 the track
   SOLO muted every other track and un-muted them all when it ended - a MUTE set before was lost).
8. While anything is soloed, what it reaches follows the routing as it is now (a destination changed, UNDO, a song loaded).

## The table (Tests/EngineTest.cpp, PRV_ONLY=mutesolo)

Routing under test: tracks 1 and 2 -> G1; track 3 -> G2 -> G1 (nested); track 4 -> master; track 5 -> G3 (G3's MUTE on); track 6 ->
master and 100% pre-fader to return A. Each track plays a click of its own size (1, 2, 4, 8, 16, 32), so the output names the tracks heard;
return A passes what it hears (track 6's send: another 32).

| Case | Heard (model) | Output |
|---|---|---|
| no solo | 1 2 3 4 5 6 | 79 (track 5 silenced by G3's MUTE) |
| SOLO track 1 | 1 | 1 |
| SOLO track 3 (G2 -> G1 -> master kept) | 3 | 4 |
| SOLO G1 | 1 2 3 | 7 |
| SOLO G2 (nested) | 3 | 4 |
| SOLO G3 (muted group) | 5 | 0 (rule 4) |
| SOLO track 4 + CMD SOLO G2 | 3 4 | 12 |
| MUTE track 2 + SOLO G1 | 1 3 | 5 |
| MUTE track 1 + SOLO track 1 | none | 0 (rule 3) |
| SOLO track 6 | 6 | 64 (its return stays heard: rule 5) |
| SOLO track 1, then SOLO track 4 | 4 | 8 (exclusive) |
| MUTE track 2, SOLO track 4, SOLO track 4 again | 1 3 4 5 6 | 77 (the MUTE back: rule 7) |
| SOLO track 1, CMD track 2, CMD track 1 | 2 | 2 (additive) |
| SOLO G1, then track 4 routed into G1 | 1 2 3 4 | 15 (rule 8) |
| SOLO G2, then G2 sent to the master | 3 | 4 |

Planted control: a rule that doesn't follow the groups (only soloed tracks heard) fails the table.

Native: NOT RUN (Linux only). Owner testing pending.
