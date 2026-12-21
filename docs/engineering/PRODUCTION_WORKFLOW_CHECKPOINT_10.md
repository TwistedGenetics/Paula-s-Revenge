# Paula's Revenge - Production Workflow Programme, Checkpoint 10

21 Dec 2026. The **Checkpoint 8 independent review** (docs/tasks/PW_CP8_INDEPENDENT_REVIEW.md) arrived after Checkpoint 9 had been
committed (mixer stages 3-5: destinations, bit-identical legacy playback, 8 nested groups, GROUPS page - docs/engineering/
PRODUCTION_WORKFLOW_CHECKPOINT_9.md). This checkpoint carries out that review's corrections A, B and C and its lock-duration request.
Single development stream, no subagents. **Linux only - nothing here is native validation. No GitHub Actions build; nothing merged to
main; TASK.md untouched; the deferred appearance programme untouched; POLAR the only interface target.**

## Summary
- **A - the FX clipboard knows which song an effect came from.** Each open song has a number no other song has had in this run of the app
  (`PaulaProcessor::songInstance`, new on every load, NEW SONG and reopen, in every window). The clipboard keeps the number of the song it
  was cut or copied from. A CUT pasted into that same song **moves** the effect (its id, automation and modulation follow, as in CP8); into
  any other song - another window, a song loaded or created since, the same file opened again - it is **a new effect with a new id**, so
  it can never wake that song's orphaned targets that hold the same number. A second paste, and a paste after UNDO brought the effect back,
  are copies.
- **B - identities read and set strictly.**
  - FXID refused as damaged for: a duplicate lane record (another then missing), a missing record (a count off), a duplicate effect id,
    an id past the allocator's limit (`fxid::kMaxFxId`, 2^30 - 1; the allocator never passes it), a target whose id names an effect in
    **another** slot (it would be redirected on a later move), FXID or ROUT marked optional (the section's counts catch it first; the
    reader refuses it by name behind that). Slot and range checks from CP8 stand.
  - **Changing a target binds it to the effect chosen now:** a new automation lane, modulator route or instrument-MACRO route is given the
    id of the effect in its slot at once (`fxid::bindNow`), so a later REPLACE or REMOVE never passes it to another effect. Where a removed
    effect left its own lane / route on the slot, the automation panel and the MOD page now work with the **current** effect's (a new
    lane / route beside the kept one) - before, they reused the removed one's, which stays silent.
  - A kept orphan reads back kept and silent.
- **C - backup checked byte for byte.** Before a save upgrades an older file, the copy is compared with the original byte for byte
  (a megabyte at a time, never the whole file in memory); size and version alone are no longer enough. A copy that can't be made or doesn't
  match is deleted, nothing is written over the original, and the status says which ("ITS COPY COULDN'T BE MADE (NO PERMISSION, NO ROOM, OR
  THE DRIVE IS GONE)" / "ITS COPY DIDN'T MATCH IT BYTE FOR BYTE (THE DISK OR THE DRIVE MAY BE FAILING)") and offers SAVE AS to another name
  or drive. The copy and the check run on the message thread with no audio lock held.
- **Lock durations (review s3):** in a large song (32 blocks x 40 lanes, every track insert filled, 32 modulators x 8 routes) the identity
  work - ensure, CUT, PASTE (a move), REMOVE, a save - held the audio lock under 0.5 ms each (the lock's own holder records report every
  hold over 0.5 ms; none was recorded). Linux; the native figures come from the next authorised build's profile.

No screen changed (status texts only); no screenshots.

## 1. Branch and commits
`pw/programme`, after `6401c1e` (Checkpoint 9): the CP10 code commit and this `[skip ci]` documentation commit.

## 2. Tests (Linux)
- ui2_test PW **103 / 103**: CP8 review A (same song moves; second paste a copy; into another window's song a new id, its orphan silent -
  **control:** the CP8 rule alone would have moved it and woken that orphan; after reopening a new id; after UNDO a copy); review B (a
  route and a lane made beside a removed effect's kept lane: bound to the new effect and live, the kept one silent; a REPLACE passes
  neither on); review C added to the backup test (a flipped byte - **control:** size + version alone passed it - and a short copy: both
  caught, not saved, the original byte-identical); the lock-hold measurement.
- FileTest **COMPAT-015**: a valid moved effect reads back; 7 of 7 damaged FXID cases refused; a kept orphan reads back silent.
- Full suites (idle): ctest **41 / 41** incl. heritage 152 / 152 (`evidence/pw_2026-12-21/ctest_linux_full_cp10.txt`), ui2_test
  **1794 / 1794** (`ui2_test_linux_full_cp10.txt`).

## 3. Compatibility
Unchanged from Checkpoint 9: songs without routing, moved effects or sample origins are written as before and open in Test Build 6 / Mac
R3; the first save that needs v43 keeps the older file, now checked byte for byte. Damaged FXID data refuses the song (never plays with
automation on the wrong effect).

## 4. Not done / limits
- A real read-only folder, a full disk and a pulled drive are planted on Linux (the copy fails or comes out different); on Linux the tests
  run as root, so permissions can't be shown there - **the native storage check stays required**.
- The reader's own "marked optional" refusal is defence in depth: a file marked that way is already refused by the section's counts.
- Mixer stages 6-13 (8 / 4 inserts, solo table, shared metering, PDC through groups, ...) continue next, as Checkpoint 9 s4 lists.

## 5. Requirement-by-requirement
No PDF item changes state at this checkpoint (corrections to items 10 / 13's identity and file-format groundwork and to item 30's backup);
the table in Checkpoint 9 s5 / Checkpoint 7 s5 stands.

## 6. Risks
1. Pasting an effect cut from one window into another now always makes a new effect - intended (ids are per song); its automation stays
   in the song it came from.
2. The byte-for-byte check reads the original and the copy once more (a large song with many samples: a few hundred MB more disk reading
   on a format-upgrading save, once per file).
