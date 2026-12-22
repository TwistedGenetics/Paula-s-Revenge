# Subgroup ducking - rule 1, the detailed implementation design (CP17 review s4 / s5)

Status: **approved and implemented** (owner decisions D1 = A and D2 = A; CP18 review s2 / s3 approved this architecture for implementation).
Implemented at Checkpoint 19 (`pw/programme` 41a2cf3, fb85853): `Source/engine/DuckRules.h` (the rule, the placement, the explanations,
suspension), the mixer (group duck point after its inserts, lined up at alignNow + gOut, per-way-out dips with glides), the DUCK panel
(G1 - G8, LINE UP, the reason in full), DKGR. Measurements: PRV_ONLY=duckgroups, COMPAT-024, ui2 "CP18 review s2 / s3".

**Implementation choices within the approved design** (for the independent review):

* Routes counted: a destination; a send above zero or one an automation lane or a modulator (on or off) can move - as section 2 says - and,
  in addition, **every track's way into return B, because DUB THROW can send any track there at any moment**. So a return B routed into a
  ducked group is refused while any trigger exists (the trigger could throw into it).
* The engine plays the placement worked out from the routes it actually has each block - always a subset of what the edit was checked
  against, which cannot dip anything twice; should it ever meet a configuration rule 1 refuses (it never should), it leaves the group ducks
  out (never a double) and the editor suspends them within a fraction of a second, saying why.
* A suspended group duck is shown as **!Gn**; clicking it turns that duck off (one undo step); clicking again asks for it afresh (checked).
* Undo / redo restore states that were valid when made; should a restored part meet a part changed since, the conflicting group ducks are
  suspended and said (never refused - an undo must work).
* A refusal shows its short form in the status line and the whole explanation (the tracks, groups and returns, and what to change) under
  the DUCK panel until the next duck step.

## 1. What the user gets

* The DUCK panel keeps its two rows (the triggers on top, what dips underneath) and adds the **groups** to the bottom row: G1-G8 keys, so
  "duck the bass group from the kick" is one key - the normal workflow stays one step.
* A ducked group dips **after its inserts** (its EQ and effects see the full signal), before its fader and sends, **lined up** with the
  trigger as heard (its output time, gOut, through nested groups and returns routed into groups).
* Everything a ducked track or group sends on, and everything heard through a ducked group, dips **exactly once**.
* A choice that can't be ducked exactly once is **not made**, and the panel says why and what to change.

## 2. The rule

For the routing as it is plus every send that automation or a modulator can move (the same `moved` edges as the loop rule), every path
from a track to the master that passes a destination is ducked once at the **outermost destination on it**, at that destination's duck
point; no other path is ducked. A configuration is **accepted** only if, with that placement, every path is ducked exactly the right number
of times and no trigger's own sound passes a ducked group. Otherwise the edit that would create it is **refused**, with the reason.

## 3. Where it is checked (message thread, before anything changes)

`prv::duckrules::check (const MixerSettings&, uint32_t moved, Conflict*)` - the study's path enumeration made a production module
(27 nodes; the worst routing has a few hundred paths; measured in microseconds), run on a copy of the settings **before** applying:

| Edit | Checked |
|---|---|
| a duck trigger or destination chosen (track or group) | yes |
| a track's or group's destination (G keys, GROUPS page) | yes |
| a return's destination | yes |
| a group's or track's send raised from zero | yes |
| an automation lane or a modulator's route put on a group send (an edge even at zero) | yes |
| a modulator edit / paste, a mixer preset, RESET STRIP, undo / redo | the states undo / redo restore were valid when made; presets and pastes are checked like an edit |

Refused edits change nothing (no undo step). The engine never meets an invalid configuration, so it needs no decision of its own: per block
it applies the gains the message thread computed (a small table: per node and outgoing edge, ducked or not), handed over with the mixer's
existing transitions (a changed placement crossfades over XLine::kEdge - no step).

## 4. The messages (specific, naming the parts, with the fix)

Examples (the solver names the first conflicting path and picks the suggestions that would resolve it):

* **Double:** "NOT DUCKED: TRACK 2 ALSO GOES THROUGH GROUP 2, WHICH IS DUCKED - IT WOULD DIP TWICE THERE. DUCK GROUP 1 (WHERE TRACK 2 AND
  ITS REVERB SEND MEET) INSTEAD, OR TAKE TRACK 2 OUT OF THE DUCK AND LET GROUP 2 DO IT."
* **Escape:** "NOT DUCKED: GROUP 1'S SEND A TAKES TRACK 2 AROUND GROUP 2 (SEND A GOES TO THE MASTER). ROUTE SEND A INTO GROUP 2, DUCK
  GROUP 1, OR TAKE THE SEND OFF."
* **Trigger:** "NOT DUCKED: THE KICK (TRACK 1) GOES INTO BASS (GROUP 3) - A DUCKED GROUP CAN'T HOLD ITS OWN TRIGGER. ROUTE THE KICK
  ELSEWHERE, OR DUCK THE BASS TRACKS INSTEAD OF THE GROUP." - the same through nested groups, a send into a return routed into the group,
  or a send automation / a modulator can move.
* A routing edit refused for the same reasons says which duck it would break: "NOT MOVED: THIS WOULD PUT THE KICK (THE DUCK'S TRIGGER)
  INTO BASS, WHICH IS DUCKED."

## 5. Files

* `DuckSettings` gains `toGroups` (8 bits) and `aligned`. **DKGR** (REQUIRED, gated): layout 1, toGroups, aligned - written only when
  either is set; songs without them are written exactly as before.
* A file whose group ducking can't be applied exactly once (only a hand-edited file or a future version could hold one) is **not called
  damaged**: it opens, the conflicting group ducks are **suspended** and the panel and a load notice say which and why ("GROUP 2'S DUCK IS
  SUSPENDED: ..."); the file itself is not changed unless the user saves. Nothing is silently doubled or escaped.

## 6. Timing and compatibility

* Track duck point: the envelope read `alignNow` samples back (implemented, inactive). Group duck point: read `alignNow + gOut[g]` back
  (the group's output time through nested groups and returns, from the graph's longest path), crossfaded when it changes.
* **Legacy (owner decision pending - the review's recommendation, not approved):** songs saved before keep their timing (the dip early by
  the track alignment) with a per-song **LINE UP** key in the DUCK panel (an undo step, saved in DKGR); new songs lined up by default;
  a song whose tracks have no latent inserts sounds the same either way, so it isn't asked. Group ducking is always lined up (new).

## 7. Tests planned (deterministic, planted controls)

The study's 14 routings through `check` (accepted / refused as the exhaustive search says); the timing table for group destinations (a
latent group, nested 300 / 500, a return into a ducked group): on time; a ducked track in a ducked group: depth measured once (planted:
twice - caught); a trigger through a ducked group refused by every route kind; automation / modulation edges; placement changes while
playing (no step beyond the envelope's slope; planted hard switch caught); allocation-free; DKGR only when used, older readers refuse, a
conflicting file opens with the ducks suspended and the file unchanged.

## 8. Decisions needed

1. **Owner**: agree rule 1's restrictions (sections 2-5): refused choices with an explanation; triggers can't pass a ducked group.
2. **Owner**: legacy timing (section 6).
