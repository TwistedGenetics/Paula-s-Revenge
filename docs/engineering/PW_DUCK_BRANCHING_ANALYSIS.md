# Subgroup ducking - branching paths, the trigger inside a ducked group, shared nonlinear processing (CP16 review s6)

Status: **analysis and study measurements, for independent review. Nothing in the app changed** - group ducking is not implemented and
proposal C's timing is not applied. Study code: `Source/engine/DuckPaths.h` (included by the engine tests only). Measurements:
`PRV_ONLY=duckpaths ./prv_engine_test`, raw output in `docs/engineering/evidence/pw_2026-12-22/cp17/duck_paths_linux.txt`.

## 1. The question

Proposal C (`PW_DUCK_PROPOSAL_C_REVISED.md`) asks for every audible path from a track to the master to be ducked **at most once**, at the
outermost destination on it, with the gain after that destination's inserts (its duck point). The review asks whether that holds when
paths branch - a ducked track going into an unducked group that goes into a ducked group **and** sends to a return heard at the master -
and when a trigger's own sound passes through a ducked group.

## 2. The model

The mixer is a small graph: 16 tracks, 8 groups, 2 returns, the master. Every track and group has a main route and two sends; a return
has a main route. A send is an edge when it is above zero or when automation or modulation can move it (the routing rule, now used for
group sends too - CP16 review s7). A **path** is any route from a track to the master. A path **needs** one duck if it passes a duck
destination (a ducked track or a ducked group), and none otherwise ("ducking a group ducks everything heard through it").

The gain can only sit on a destination's outgoing edges (its main route, send A, send B), after its inserts - the only duck points
proposal C allows. For each routing the study enumerates every path and checks:

* **outermost** - proposal C's rule: each path ducked at the outermost destination on it;
* **any** - every assignment of gains to the candidate edges (the destinations' outgoing edges any path uses), exhaustively: whether
  *any* placement gives every path exactly what it needs;
* **trigger** - whether a trigger's own sound passes a ducked group.

A planted control (the innermost destination instead of the outermost) must report a path ducked twice: caught.

## 3. Results (Linux, deterministic)

T1 is the kick (the trigger); T2 is ducked unless said; G = group; RA = return A.

| Case | Paths | Outermost rule | Any placement | Trigger |
|---|---|---|---|---|
| A  T2 ducked, its send to RA > master (today's ducking) | 5 | once | exists | - |
| B  ducked T2 in ducked G1 with T3; T2 send > RA > master | 5 | once | exists | - |
| **C  ducked T2 > unducked G1 > ducked G2; G1 send > RA > master; unducked T3 in G1 (the review's case)** | 6 | **T2>G1>G2>M twice** | **none** | - |
| D1 as C without T3, nothing else in G2 | 5 | twice | exists: the gain at T2 only, G2's unity | - |
| D2 as D1 with unducked T4 straight into G2 | 5 | twice | **none** | - |
| E  as C without G1's send | 4 | once | exists | - |
| F  as C with RA routed into G2 (the parallel path passes G2 too) | 6 | once | exists | - |
| G  nested ducked groups T2 > G1 > G2, T3 > G2 | 4 | once | exists | - |
| H  as C, G1's send at zero but automated (an edge even at zero) | 6 | twice | **none** | - |
| I  as H, the send at zero and not moved (no edge) | 4 | once | exists | - |
| J  the kick inside ducked G1 with T2 | 4 | once | exists | **conflict** |
| K  the kick's send > RA > ducked G2 | 5 | once | exists | **conflict** |
| L  the kick in unducked G3; ducked G1 holds T2 | 4 | once | exists | - |
| M  ducked T2 > ducked G1 > unducked G2; G2 send > RA > master | 5 | once | exists | - |

The outermost rule never misses a path and never ducks a path that passes no destination: its only failure is **ducking twice**.

### Why C has no answer

In C, G1 mixes T2 (ducked) with T3 (not), and G1's mix reaches the master two ways: through G2 (ducked) and through RA (not). Every
path's need: T2 through G2 once, T2 through RA once, T3 through G2 once, T3 through RA never. The T3-through-RA path forces every edge
on it to carry no gain (T3's, G1's send, RA's). Then T2-through-RA can only be ducked on T2's own edge into G1 - which is also on
T2-through-G2, so G2's edge must carry no gain - but then T3-through-G2 has no gain at all. No placement satisfies all four: once G1 has
mixed a ducked and an unducked sound and sends that mix both through and around a ducked group, **one common gain cannot be right for
both**. D2 is the same with the unducked sound joining at G2. D1 has an answer only because G2 carries nothing but T2 - and that answer
moves T2's dip in front of G2's inserts, which proposal C's group duck point doesn't allow (section 5).

### The trigger inside a ducked group (J, K)

A ducked group's gain acts on its mix, and its mix holds the trigger: the kick would duck itself - at its own onset, since the corrected
timing lines the dip up with the trigger as heard. Nothing after the mix can leave the kick out. The same holds when the kick reaches the
group through a send and a return (K).

## 4. Shared nonlinear processing

Where the dip sits relative to an insert is part of the sound, not only how many times it is applied. A -12.0 dB dip measured at the
output (110 Hz, -6 dBFS, one second, the second half measured):

| Insert | Dip before the insert | Dip after the insert |
|---|---|---|
| DRIVE 70 % | the output drops **1.1 dB** | 12.0 dB |
| COMPRESSOR (its defaults) | **1.8 dB** | 12.0 dB |

So "duck the track instead, before the shared group" is not a neutral substitute for "duck the group": a group with saturation or
compression in it largely undoes a dip that arrives in front of it. This is also why splitting a shared group's mix after the fact
(subtracting the unducked part) is not possible: after nonlinear processing the parts no longer add up.

## 5. Ways forward (for the independent review; owner approval where marked)

1. **Refuse the routings that can't be ducked exactly once** *(recommended)*. Keep proposal C (outermost destination, gain after its
   inserts, timing lined up). Before any edit is applied - a duck destination or trigger chosen, a track's or group's destination, a
   return's destination, a group send raised, or automation / modulation put on a group send (an edge even at zero) - the solver runs on
   the message thread (27 nodes; microseconds) and refuses, with the reason, an edit that would make a path ducked twice, or put a
   trigger's sound through a ducked group. Exactly the way circles are refused today. A file holding such a combination is refused as
   damaged (only new files can hold group ducking: DKGR is REQUIRED). Never twice, never silently missed; the user changes the routing
   (e.g. ducks G1 instead of T2, routes RA into G2, or takes G1's send off). Cost: some routings and duck choices are not available
   together - the panel names the path ("TRACK 2 > GROUP 1 > SEND A WOULD ESCAPE GROUP 2'S DUCK").
2. **Duck once where possible, let the parallel path escape** - the gain stays where proposal C puts it; a path around the ducked group
   isn't ducked (in C: G1's reverb send of T2 stays up). Deterministic and never doubles, but a destination is then not fully ducked, which
   the user didn't ask for; the panel would have to say so. *Product decision (owner).*
3. **Accept double ducking where paths join** (d squared: a 12 dB dip becomes 24 dB on that path). Simple, audible; the review rejects it.
4. **Duck at the sources only** (a ducked group becomes "duck every track that reaches it", at the tracks' points) - moves the dip in
   front of the group's inserts (section 4: 1.1 dB left of 12 after a DRIVE), over-ducks the parallel paths of unducked tracks (T3's
   reverb in C) and changes what a group duck means. Rejected.
5. **Run a shared group twice** (one copy per duck class) - doubles its CPU, can't duplicate a hosted plug-in's state, and two copies of a
   stateful effect drift apart. Rejected.
6. **Triggers**: under 1, a group can't be a destination while a trigger reaches it (directly, nested, or through a return routed into
   it), and a trigger can't be routed into a ducked group; the reason is shown. *(The alternative - letting the kick duck itself - is a
   product decision; not recommended.)*

D1-type routings (the ducked group carries nothing else) have an exact placement at the track, but it changes where the dip sits
relative to the group's inserts; rule 1 refuses them too, so that a group's duck always acts after its inserts.

## 6. Compatibility

Nothing changes for existing songs: today only tracks are destinations, and every track destination is ducked exactly once (case A - the
study confirms it for every routing with no ducked group). Rule 1 only constrains new group ducking (DKGR, REQUIRED). The **legacy
timing** decision is unchanged and still open: the review recommends existing songs keep their historical (early) timing with a per-song
LINE UP choice, and new songs lined up by default - **owner approval needed before the compatibility behaviour is finalised**.

## 7. What is not claimed

Exactly-once ducking is **not** claimed solved: the study proves which routings have an exact placement and which have none (C, D2, H),
by exhaustive search on the allowed duck points, and that the outermost rule only ever fails by doubling. The audio measurements cover
the dip's position relative to a nonlinear insert. Group ducking itself, the lined-up timing, the refusal UI and the deterministic audio
tests of section 7 of proposal C wait for the independent review of this analysis (and the owner's choice among 1, 2 and 6).
