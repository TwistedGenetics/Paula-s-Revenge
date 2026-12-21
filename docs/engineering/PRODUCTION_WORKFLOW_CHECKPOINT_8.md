# Paula's Revenge - Production Workflow Programme, Checkpoint 8

21 Dec 2026, after the CP7 independent review (docs/tasks/PW_CP7_INDEPENDENT_REVIEW.md).
**Linux only - nothing here is native validation. No GitHub Actions build; nothing merged to main; TASK.md untouched; the deferred
appearance programme untouched; POLAR the only interface target.**

## Summary
- **Correction A (review s2A) - the v43 chunk reader hardened.** Section header {count, required count}; REQUIRED chunks first; each
  chunk {tag (4 of A-Z 0-9), flags (bit 0 required, the others must be 0), length, CRC-32, data}; at most 64 chunks and 64 MB a chunk
  (nothing larger is allocated). Every outcome is named: a missing section, a cut header or cut data inside a REQUIRED chunk, wrong or
  inconsistent counts, an invalid name, an out-of-order chunk, an oversized length, a damaged (checksum) or duplicated REQUIRED chunk ->
  the song is refused ("This song's file is damaged: ..."); unknown flag bits or an unknown REQUIRED chunk -> "saved by a newer version";
  a cut-off optional chunk (a partly synced file) -> the song opens marked incomplete (it can't be saved over until saved again, as
  NEW-020) with "THE FILE ENDS EARLY: SOME OPTIONAL DATA IS MISSING"; a damaged optional chunk or a second copy -> left out and said;
  an unknown optional chunk -> passed over. SRCP's own contents are parsed all-or-nothing. Required data is never dropped quietly.
- **Correction B (review s2B) - no format upgrade without a checked backup.** Saving an older file in a newer format first copies it
  ("... (before sample folders).prv" / "(before effect ids)" / "(before notes)" / "(before track names)") and checks the copy (it
  exists, same size, reads as the old version). If the copy can't be made or checked (a failed copy, no permission, the storage gone),
  the part-copy is deleted, **nothing is written over the older file**, and the status says "NOT SAVED: ... USE SAVE AS TO SAVE UNDER
  ANOTHER NAME". An interrupted save leaves the older file and its copy as they were (the write goes to a temporary file first, as
  before). The Mac R3-compatible file is therefore always kept.
- **Mixer stage 1 (review decision 1) - persistent effect ids** (`Source/engine/FxIdentity.h`). Every effect in a slot has an id; every
  slot target (automation lane, AUTO A / B knob, modulator route, instrument MACRO route) holds the id of the effect it was set to.
  Rules: a new effect, a REPLACE, a paste of a copy or a DUPLICATE gets a **new** id; RESET keeps it; **CUT + PASTE moves** the effect -
  its id and every target follow it to the new slot; REMOVE keeps the targets (UNDO brings the effect back with its id); a target whose
  effect isn't in its slot is **not played** - never redirected to whatever is there now; the FX-slot menu lists what a removed effect
  left on a slot ("CLEAR WHAT A REMOVED EFFECT LEFT HERE (n) - NOT PLAYED") apart from the current effect's automation. **Legacy:** a song
  read without ids gets id = slot + 1 for every effect and binds every target to its slot's effect, so it plays exactly as before; a
  new effect takes slot + 1 when no target still holds it, so a song that never moves or orphans anything keeps that mapping and is
  **written exactly as before** (no new data, its old version). Only a song whose ids differ from the mapping is written as v43 with
  the REQUIRED chunk **FXID** (each effect's slot and id, each target's id), which an older v43 reader refuses ("saved by a newer
  version") instead of playing automation on the wrong effect; a damaged FXID (an id 0, an effect without an id, a slot with no
  effect, wrong counts) refuses the song. The audio thread only compares ids (no allocation, no lock).
  MIDI learn maps a controller to a knob; an AUTO knob's target holds the effect id, so a learned controller follows the effect too.

Screenshots: none new - the change is the FX-slot menu's wording and the status line (shared menu, drawn by the menu itself; the
listing is in INTERFACE_ALIGNMENT_REGISTER.md IA-053). Before / after menus:

    before: ... CLEAR ITS AUTOMATION (n ...) - THE EFFECT STAYS | CLEAR ITS MODULATION (n ROUTES) - THE EFFECT STAYS | REMOVE THE EFFECT (EMPTY SLOT)
            (counted every target on the slot, whichever effect it was drawn for; REMOVE: "... STAY ..., UNUSED UNTIL AN EFFECT IS BACK")
    after:  ... CLEAR ITS AUTOMATION (n ...) - THE EFFECT STAYS | CLEAR ITS MODULATION (n ROUTES) - THE EFFECT STAYS |
            CLEAR WHAT A REMOVED EFFECT LEFT HERE (n) - NOT PLAYED | REMOVE THE EFFECT (EMPTY SLOT)
            (each counts by effect id; REMOVE: "... STAY WITH IT, NEVER GIVEN TO A NEW EFFECT HERE"; PASTE after CUT: "... CAME WITH IT")

## 1. Branch and commits
`pw/programme`, after `1fd986f` (Checkpoint 7): the CP8 code commit and this `[skip ci]` documentation commit.

## 2. Tests (Linux)
- FileTest **COMPAT-012** (correction A): 20 reader cases (each status, error and note as specified) and whole songs (a cut-off SRCP
  opens incomplete with the note, a damaged one opens with the note, a malformed one is left out whole; the samples always kept);
  **control:** the CP7 reader's loop, kept in the test, calls 6 of 6 damaged sections complete.
- FileTest **COMPAT-013** (stage 1): legacy song -> written v41 as before, read with the slot mapping, plays identically; moved (insert
  1 -> 3): automation and modulation follow, plays identically to the effect made at insert 3, v43 with FXID, reopened the same
  (**control:** moving by slot number alone loses the automation - audible); removed + a new filter: the old lane / route kept but
  silent, plays as the filter with no automation, v43, reopened the same (**control:** the lane handed to the new effect is audible);
  REPLACE -> new id; RESET -> same id, plays the same, not v43; a copy -> its own id (the slot's legacy id when free: still written as
  before); a lane drawn later binds to its effect; damaged FXID refused 6 of 6; an older reader refuses FXID.
- FileTest "newer than this build": v44 (as in CP7).
- ui2_test PW **99 / 99**: CP7 review s2B (copy fails -> part-copy removed, older file untouched, NOT SAVED; interrupted save; the good
  path); **planted control** (the check that the copy was made disabled): the s2B test fails, evidence
  `evidence/pw_2026-12-21/ui2_test_planted_control_cp8_backup.txt`; effect ids through the menu (CUT + PASTE moves with the lane and route,
  undo / redo, a second paste and DUPLICATE are copies, REMOVE keeps them, a new effect never gets them, CLEAR offered and undoable, saved
  v43 and reopened the same); items 5 + 36 updated: after REMOVE the lane and route are counted as the removed effect's (and none as the
  empty slot's own) - the same retention, now classified by identity.
- Permission errors and unavailable storage are simulated through a test hook on the backup copy (the tests run as root, so a real
  permission error can't be made with chmod) - a native check with a read-only folder remains NOT RUN.
- Full suites (idle): ctest **41 / 41** incl. heritage 152 / 152 (`evidence/pw_2026-12-21/ctest_linux_full_cp8.txt`), FileTest output
  (`file_test_linux_cp8.txt`), ui2_test **1790 / 1790** (`ui2_test_linux_full_cp8.txt`).

## 3. Compatibility
| Song | Written as | Opens in Test Build 6 / Mac R3 |
|---|---|---|
| No sample origins, effects never moved or orphaned | its old version (v37-v42), byte-identical to before | yes |
| Remembers sample origins (item 30) | v43 (SRCP) | no - the first save keeps the older file beside it (checked; else not saved) |
| An effect moved, or a removed effect's automation kept beside a new effect | v43 (FXID, required) | no - same safeguard |
| A v43 file with a chunk this build doesn't know | optional: opened without it; required: refused as newer | - |

## 4. Next (the review's sequence, continuing)
Stage 3 routing graph in the mixer with every destination = master (legacy default) and stage 4 bit-identical legacy playback; then
groups + GROUPS page, 8 / 4 inserts, nested routing, pre / post sends, mute / solo table, shared metering, PDC / VDC through the graph,
automation / modulation, save / reopen / undo / performance. In parallel: D16 STUDIO / PERFORMANCE and DIAGNOSTIC additions, D8
mod-to-mod, track reorder, D4 bounce, EQ A/B + presets, MONO/POLY, Drum Lab, storage + COLLECT ALL & SAVE, the remaining PW items.

## 5. Still open (carried, not dropped)
Everything listed in Checkpoint 7 s4 and s5 (unchanged rows not repeated here); native: VDC, activity CPU, DIAGNOSTIC figures on
CoreAudio / ASIO, a real read-only folder for s2B, plug-in editor release.

| Item | Requirement | ID | Change at Checkpoint 8 |
|---|---|---|---|
| 5 | FX slot right-click menu | PF-029 | Counts / clears by effect identity; left-over automation listed apart (Linux-tested) |
| 10 | Eight inserts per mixer channel, master included | PF-034 | Architecture approved (CP7 review); stage 1 FX ids + stage 2 chunk reader done (Linux); In development |
| 13 | Eight subgroups, GROUPS page, single destination, no cycles | PF-035 | Approved (decisions 2 and 4); In development from stage 3 |
| 30 | Sample origins kept in the song | PG-036 | v43 reader hardened; the upgrade backup checked (Linux-tested) |

## 6. Risks
1. **v43 by FXID:** moving an effect, or removing one and putting another in its slot while its automation is kept, makes the song
   v43 (it won't open in Test Build 6 / Mac R3). The first such save keeps the older file (checked). CLEAR WHAT A REMOVED EFFECT LEFT
   HERE puts the song back on the legacy mapping when nothing else differs.
2. A target that pointed at an effect another build later replaced in the same slot (a v42 file edited elsewhere) is read with the
   legacy mapping and plays on what is there - as it always did; ids can't be recovered for files written without them.
3. Native: the backup with a real read-only folder or a disconnected drive is NOT RUN; DIAGNOSTIC device figures, VDC and activity CPU
   still wait for the next authorised build.
