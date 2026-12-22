# Subgroup ducking - proposal C revised (CP15 review s6), with measurements

Status: **for independent review before implementation**. Nothing here changes the sound. Measured on Linux (x86-64, GCC), deterministic
(`PRV_ONLY=ducktiming`, in engine.all; output: evidence/pw_2026-12-22/cp16/duck_timing_linux.txt). Native NOT RUN.

## 1. What the measurements show

A trigger track's 64-sample burst ducks a steady 3 kHz tone on another track (depth 0.8, release 80 ms). The trigger's own output is off
(the duck listens to its input), so the output is the ducked tone alone; where its dip starts is compared with where the trigger is heard
(a second run: the trigger alone). "On time" = within the 1 ms attack.

| Case | Total latency | Trigger heard | Dip starts | Result |
|---|---|---|---|---|
| A no latency anywhere | 0 | 6000 | 6006 | on time (attack, 6 samples) |
| B the trigger's insert latent (400) | 400 | 6400 | 6006 | **early by 394** |
| C the ducked track's insert latent (400) | 400 | 6400 | 6006 | **early by 394** |
| D a third track's insert latent (700) | 700 | 6700 | 6009 | **early by 691** |
| E the ducked track into a latent group (300) | 300 | 6300 | 6306 | on time |
| F the trigger into a latent group (500) | 500 | 6500 | 6506 | on time |
| G nested: ducked -> G1 (300) -> G2 (500) | 800 | 6800 | 6806 | on time |
| H the ducked track's post-fader send -> return A | 0 | 6000 | 6006 | on time (the send is ducked) |
| I the ducked track's pre-fader send -> return A | 0 | 6000 | 6006 | on time (the send is ducked) |
| J pre-fader send -> return A (250) into G1 (300) | 550 | 6550 | 6556 | on time |

Group, return and master latencies come **after** the track duck point and delay the trigger and the ducked sound alike - no error. The
error is the tracks' lining-up delay `A = maxLat + extraDelay`: the envelope is made from the trigger's input as it arrives (time 0) but
applied to the ducked track after it has been lined up (time A) - **the dip leads by A** whenever any track has a latent insert (B, C, D).
Today's songs with ducking and a latent track insert play it so.

Where a group's duck would act (after its inserts, before its fader): measured G1's output at routed time 300 (its input at 0, inserts 300),
nested G2's at 800 (its input at 300). **A group's input time (gIn) is not where its gain acts** - proposal C's original alignment to gIn
would have been early by the group's own insert latency (300 / 500 here). Corrected below.

## 2. Timing - the corrected rule

The envelope is made once per block from the triggers' inputs (as now: before their EQ and inserts) and kept in a short history (a mono
float ring, allocated at prepare, `kMaxTrackDelay + kMaxRouteDelay` long). Each duck point reads it **at its own processing time**:

| Duck point | Where the gain acts | Envelope read delayed by |
|---|---|---|
| a track | after its lining up, before its fader and sends (as now) | `A` (today: 0 - the error) |
| a group g | after its EQ and inserts, before its fader and sends | `A + gOut[g]` (not `gIn[g]`) |

Nested groups and returns routed into groups need nothing more: each group's `gOut` already includes everything before it (longest path).
When a latency changes, the read position moves with the mixer's own transition (the delay steps like a line's: no jump larger than the
envelope's slope over the change; a crossfade between the two read positions over XLine::kEdge where they differ).

## 3. Once per path - the rule

**Every audible path from a track to the master is attenuated by the duck at most once, at the outermost duck point it passes.**

A path is the track's main route (track -> its groups -> master) or one of its send paths (track -> send -> return -> the return's route).

1. A track's **main path** is ducked at the **outermost ducked group** on its route; if none, at the track itself if the track is a duck
   destination; otherwise not at all.
2. A track's **send path** (send A / B, pre or post fader) is ducked at the outermost ducked group on **that return's** route; if none, at
   the track if the track is a destination; otherwise not at all. (A send leaving a ducked track carries the duck - as measured today, H / I
   - unless its return goes into a ducked group, which then does it.)
3. A **group's** own duck point is used only if no ducked group lies further on its route (nested ducked groups: the outer one acts; the
   inner one's gain stays at unity for everything passing it).
4. A **group's send paths** follow 2 from the group's duck point.
5. Returns are not destinations; a return routed into a ducked group is ducked there, as everything heard through that group is.

Consequences, and why: ducking a group means "duck everything heard through it, once"; ducking a track means "duck everything that comes
from it" - unless a ducked group further on already does. No path is ducked twice (a ducked track in a ducked group: once, by the group; its
send into a return that goes to the master: once, at the track). Independently audible parallel paths behave as their own route says: a
send from a track of a ducked group to a return heard straight at the master is not ducked by that group (it doesn't pass through it) - and
is ducked if the track itself is a destination.

Mechanically: per track up to three gains at its duck point - main, send A, send B - each the envelope (read at A) or unity; per group the
same at its point (read at A + gOut). Decided once per block from the routing (no allocation); a routing change hands over with the
mixer's existing transitions (the gains never jump: a changed decision crossfades over kEdge).

## 4. Trigger timing - tracks with latent inserts as triggers, destinations or neither

With the rule in 2 the dip meets the trigger as heard in every case of the table (B, C, D included). Trigger tracks are never ducked by
their own envelope (a track in both is only a trigger - kept).

## 5. Compatibility - not silently changing legacy songs

Correcting 2 changes how a song sounds when it ducks and any track has a latent insert (cases B-D). Proposed, as NEW-062 Option B did for
automation timing:

* A song saved before (no DKGR / duck-timing flag) keeps today's timing - its dip leads by A, exactly as it played. Opt-in per song: the
  DUCK panel says "TIMING: AS BEFORE (EARLY BY n MS)" when it differs, with "LINE UP" (an undo step; saved).
* New songs, and any song using group ducking, use the lined-up timing (flag saved in the gated DKGR chunk, REQUIRED - an older reader
  refuses rather than playing groups unducked or the timing changed).
* Songs whose tracks have no latent inserts sound identical either way (A = 0): nothing to choose.

**Owner decision needed**: the opt-in for legacy songs (above), or correct all songs (changes the sound of existing songs that duck with a
latent track insert - by A samples, typically 5-50 ms).

## 6. Format

`DuckSettings` gains `toGroups` (8 bits) and `aligned` (bool). DKGR (REQUIRED, gated): layout 1, toGroups, aligned - written only when
either is set. No change to the existing duck chunk for songs without them.

## 7. Validation planned (after review)

Deterministic: the table above for every case with the corrected timing (all on time) and the legacy timing kept for a song without the
flag (bit-identical renders); group destinations: a group with latent inserts (300), nested (300 / 500), a return into a ducked group, a
ducked track inside a ducked group (once - the dip depth measured, not squared), a send of a ducked track into a return heard at the master
(ducked once) and into a return routed into a ducked group (once); pre / post sends; latency changes during playback (no gain step beyond
the envelope's slope); PERFORMANCE skips; allocation-free audio thread; planted controls: the envelope read at gIn (early by the group's
inserts - caught), double ducking (depth squared - caught).
