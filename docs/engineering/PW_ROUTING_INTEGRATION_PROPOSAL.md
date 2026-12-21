# Paula's Revenge - routing and expanded inserts: production integration proposal (for independent review)

21 Dec 2026, Checkpoint 7. PW CP5/CP6 review s4A: "Submit significant audio architecture and song-format changes for independent
review before production integration." Nothing here is built into production yet; the isolated prototype (`Source/engine/RoutingGraph.h`,
CP3 / CP4, `PRV_ONLY=routing`, sanitizer-checked) stays isolated until this is reviewed.

## 1. What the review asks for (s4A)
Eight mixer subgroups; eight inserts per mixer channel, master included; four instrument inserts; a dedicated GROUPS page; one primary
destination per channel; selectable pre / post-fader sends; circular routing prevented; PDC through tracks, groups, returns and master;
consistent track and mixer metering; stable FX identifiers; existing automation and modulation still working; the routing graph's
audio-thread lifetime guarantees kept. Validate nested routing, mute, solo, send levels, automation, undo, latency changes, legacy
loading and save / reopen.

## 2. Today (v43)
- 16 tracks x 3 inserts, 2 sends (pre / post already stored per send), 2 returns x 3 inserts, master x 3 inserts, 63 instruments x 3
  inserts. Every track goes to the master.
- An effect slot is addressed by a **slot number** (`trackSlot`, `returnSlot`, `masterSlot`, `instrumentSlot`): automation lanes, AUTO A /
  B knobs, modulation routes, MIDI learn and the FX-slot menu all hold slot numbers. Slot numbers are dense and their layout is history
  (tracks 1-8's slots first, tracks 9-16's after the instruments').

## 3. Proposal
### 3.1 Stable FX identifiers (first, on its own)
- Every effect gets a 32-bit **FX id** when it is put in a slot (never reused within a song; 0 = none). Saved in a REQUIRED v43 chunk
  `FXID` (slot -> id). Automation, AUTO knobs, modulation routes and MIDI learn keep their slot numbers on disk (old songs and old
  readers unchanged) and are **resolved through the id at load** (a lookup table), so a later move of the effect (reorder, routing
  change, insert moved) keeps every target - the CP2 identity rule.
- Prepared alone and reviewed alone; no sound changes; FileTest: every target survives a slot move.

### 3.2 More inserts
- Mixer channels (tracks, groups, returns, master): **8 inserts**; instruments: **4**. New slots get new numbers **after** today's
  (today's 0..N-1 keep their meaning, so nothing already saved is renumbered). A REQUIRED chunk `INS8` holds the extra slots' records
  (written only when one is used - a song with only today's 3 stays v43 without it, or v42 and older as before).
- The channel page and the effect tabs get 8 (4 for an instrument); the strips show the first 3 and a "+n" key for the rest (POLAR),
  so the strip width does not change. (Layout work: today these are laid out for 3.)

### 3.3 Groups and destinations
- 8 **groups**, each a mixer channel (fader, pan, mute, solo, 8 inserts, 2 sends, meters) whose destination is the master or another
  group. Every track and every instrument with its own output has **one destination**: the master (default) or a group. Sends stay as
  today (2 returns), with pre / post per send (already in the song). A REQUIRED chunk `ROUT` holds the destinations and the groups'
  strips; a song with every destination = master writes nothing new.
- **Cycles refused** where they are made (the GROUPS page and the menus never offer a group that would loop; a damaged file's loop is
  broken at load with a warning) - the prototype's `Graph::setDestination` / `setSend` refuse a loop (with the reason) and `hasCycle` checks a whole graph.
- The engine runs the prototype's **compiled plan** (topological order, per-node delay for PDC, buffers per node) built on the message
  thread and published with the prototype's acknowledged hand-over (the audio thread never frees or allocates; an old plan is freed
  only after the audio thread acknowledged the new one - CP4's lifecycle checks and planted control).
- **PDC**: each node's latency = its inserts' (reported, capped as today); paths are aligned at every merge (group input, master input),
  so tracks, groups and returns arrive together; the total feeds VDC and the DIAGNOSTIC page (per group too).
- **Mute / solo**: solo on a group solos its sources; solo on a track keeps the groups it passes through audible (DAW convention); the
  rules are written as a table in the tests.
- **Meters**: one meter per node, taken after its fader (track meters in the pattern use the same values - item 39's disagreement).
- **GROUPS page** (POLAR): a page beside MIXER with the 8 groups as strips and a destination chooser on every track strip.

### 3.4 Heritage, sound and compatibility
- A song with no routing data plays **bit-identically** (golden renders before and after, as for every engine extension; the 152
  heritage renders unchanged).
- Old songs load unchanged; a song that uses groups / extra inserts is written with the REQUIRED chunks, which v43 readers that don't know
  them refuse cleanly ("saved by a newer version") - never played wrongly.
- Export, stems and bounce follow the same graph (stems per track keep the per-track offsets they have today).

## 4. Order of work after the review
1. FX ids (3.1) + tests; 2. the compiled graph replacing the fixed track -> master sum, with every destination = master (bit-identical
check); 3. groups + GROUPS page; 4. extra inserts; 5. solo / mute table, meters, DIAGNOSTIC per group; 6. legacy / save / reopen / undo /
latency-change suites; then a native build for timing and CPU.

## 5. Questions for the reviewer
1. FX ids resolved at load (old slot numbers kept on disk) - or targets rewritten to ids on disk?
2. Solo convention through groups (above) - agreed?
3. Strips with "+n" for inserts 4-8 - or all 8 on the strip at large window sizes?
4. Groups feeding groups (nested) - allowed (the prototype allows it, cycles refused) or one level only?
