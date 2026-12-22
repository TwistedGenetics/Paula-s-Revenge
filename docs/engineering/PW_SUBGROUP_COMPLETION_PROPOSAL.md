# Item 13 completion - group EQ, return routing, ducking groups: proposal for independent review

Owner testing corrections of 22 Dec 2026 (docs/tasks/PW_OWNER_TESTING_CORRECTIONS_2026-12-22.md), priority 3: "Review the engine and
song-format implications before implementation. Submit significant architectural decisions for independent engineering review."
Nothing here is implemented. The GROUPS view shows "EQ: PROPOSED" in each group strip's EQ row and "TO MASTER" under each return until
this is reviewed. Owner PDF item 13 (the requirement in full): groups with "the same functionality as the mixer channel"; "the FX sends
and return channels should also act the same and can be routed to the 8 subgroups"; "the 8 subgroups need to be a ducked destination in
the duck menu"; "plug-in compensation will have to be considered".

## Where the mixer is now (Source/engine/Mixer.cpp, MixerEngine::process)

1. Tracks, each: EQ, inserts, alignment to the slowest track (`trackAlign`), DUCK (when ducked), fader, sends (pre / post), then into the
   master or one group (`routeTrack`, an XLine per track: delay + destination, handed over without clicks).
2. Groups, in an order where every group runs after the groups feeding it (`mixroute::order`): inserts, sends (pre / post), fader,
   balance, mute, then into the master or another group (`routeGroupOut`). Compensation by stages: each group's input time `gIn` (its
   slowest feeder), output `gOut = gIn + its latency`; the master's routed input `routeM` and the sends' `routeS` are the latest outputs.
3. Returns: the tracks' and groups' sends lined up at `routeS`, inserts, lined up with each other, fader, balance, into the master.
4. Master inserts, fader. Ducking: the trigger tracks' level as they come in (before anything) sets one gain curve for the block, applied
   to each ducked track after its alignment and before its fader.

The fixed order (tracks, groups, returns, master) is what makes cycles through the returns impossible today - and what return routing
changes.

## A. Group EQ

| Decision | Proposal |
|---|---|
| Where | the group's input, before its inserts - as a track (EQ, then inserts) |
| What | `ChannelEq eq` in `GroupStrip`, the track's EQ code (`ChannelEqProcessor`), zero latency; processed only while `eq.anyOn()` (no cost for a flat group) |
| Songs without it | flat EQ, not processed: bit-identical (the routinglegacy / modext / heritage checks, plus a group-EQ-off hash) |
| File | REQUIRED v43 chunk **GREQ** (layout 1; per group with any band on: its number and its bands as the track EQ is saved), written only when one is on. An earlier build would play the group flat: it refuses the song |
| Bounce / stems | in the group's own processing, so in every render path that runs the mixer (group stems, bounces through groups, group bounces) |
| UI | the group strip's EQ key opens the EQ-only page (item 12) on that group; its spectrum from the group's input |
| Undo | one step per edit, as a track's EQ |

Risk: low - no routing or timing change. Needs review only as a song-format addition.

## B. Returns routed to the master or a group

| Decision | Proposal |
|---|---|
| Data | `int dest` in `ReturnStrip` (0 = the master, g + 1 = group g) |
| Graph | one directed graph of the 8 groups and the 2 returns: g -> its destination group; **g -> return r while group g's send r is above 0**; r -> its destination group. Tracks are sources only (their sends feed the returns but nothing feeds a track) |
| Cycles | refused when editing, with the reason, for every edit that adds an edge: a group's destination, a return's destination, **raising a group's send from 0** (the send stays at 0 and the status says which loop it would close). A damaged file with a cycle is refused (as ROUT today) |
| Automation / modulation of group sends | group sends have no automation or modulation targets today; when they get them, a send that is part of a cycle-prone path counts as an edge whatever its value (proposal: automating a group send is allowed only where its edge would not close a cycle) |
| Order | the groups and returns in one topological order (a return runs after every group sending to it, before the group it goes into) - replacing "all groups, then the returns" only when a return goes to a group |
| Compensation | the same rule, generalised to the graph: every node's input time is its latest feeder's output time (tracks: the aligned track time; a return: its senders' times), its output time adds its latency; where branches meet they are lined up by XLines (`routeGroupOut` / `routeGroupSend` / `routeRetIn` as now, plus one `routeRetOut` per return). Computed as the longest path in the graph each block (10 nodes) |
| Songs without it | every return to the master: today's order and compensation exactly (hash checks) |
| File | REQUIRED v43 chunk **RDST** (layout 1; each return's destination), written only when a return goes to a group |
| UI | the returns' strips get G1-G8 like a group's (none lit: the master; a key that would close a loop greyed, with the loop in its tooltip) |
| Mute / solo | a group SOLO keeps the returns whose path reaches it, as today's table (MIXER_MUTE_SOLO.md) extended to return edges |

Risk: medium - it changes the processing order and the compensation graph when used. Questions for the review:
1. Send edges by value (above 0) - so that an unused send never blocks a route - versus every group send always counting as an edge
   (simplest, but then no return could ever go into a group that sends anywhere). The proposal is by value, refusing the raise.
2. One topological order including the returns, versus a fixed "return pass" between group passes.

## C. Groups as DUCK destinations

| Decision | Proposal |
|---|---|
| Data | `uint8_t toGroups` in `DuckSettings` (groups that dip); triggers stay tracks (`from`) |
| Where a group dips | its output after its inserts, before its fader - as a track (after alignment, before its fader) |
| Double ducking | a ducked track routed (directly or through nested groups) into a ducked group is dipped once: at the outermost ducked point on its path; the inner bits are kept in the song but skipped while an outer one dips (the DUCK panel marks them "IN A DUCKED GROUP") |
| Trigger timing | the trigger's gain curve is computed from the triggers as they come in; a ducked track gets it after `trackAlign` (today); a ducked group gets it delayed to the group's input time (`gIn`) so the dip meets the sound it is meant for - **to be measured first**: today's track ducking applies the curve at the aligned time without delaying it (an existing offset of up to the alignment, to be checked with an impulse test before deciding) |
| File | the DUCK record's group byte in a REQUIRED v43 chunk **DKGR**, only when a group is ducked |
| UI | the DUCK panel's DUCKED row gets G1-G8 after the tracks |

Risk: medium-low; the timing audit (above) is a precondition.

## Capacity and performance

- Group EQ: 8 EQ processors (state only, allocated at prepare); cost only for groups with EQ on.
- Return routing: 2 more XLines (sized as the others, allocated at prepare); the ordering of 10 nodes per block is negligible.
- Ducking groups: one multiply per ducked group per sample.
- No allocation on the audio thread; graph changes through the existing transition / handover machinery.

## Validation planned (after approval)

Deterministic engine tests with planted controls: group EQ = the same EQ on the track feeding a unity group; group-EQ-off bit-identical;
return into a group = the return's output summed into the group (impulse timing at every merge, with latent effects on every branch);
every cycle refused (direct, through a send, through nested groups and two returns) with the reason; a damaged file with a cycle refused;
ducking a group = ducking its tracks (once, not twice); trigger alignment measured with impulses; save / reopen, older reader refuses,
damaged chunks refused; stems and bounces through the new paths; CPU and allocation counts.
