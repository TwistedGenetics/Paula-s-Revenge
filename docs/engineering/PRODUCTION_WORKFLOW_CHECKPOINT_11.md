# Paula's Revenge - Production Workflow Programme, Checkpoint 11

21 Dec 2026. After the **Checkpoint 10 independent review** (docs/tasks/PW_CP10_INDEPENDENT_REVIEW.md; Checkpoints 9 and 10 provisionally
accepted): **mixer stages 6-13** and the **D16 STUDIO / PERFORMANCE / DIAGNOSTIC** modes. Single development stream, no subagents. **Linux only -
nothing here is native validation. No GitHub Actions build; nothing merged to main; TASK.md untouched; the deferred appearance programme
untouched; POLAR the only interface target.**

## 1. Completed work (by stage)

**Stage 6 - expanded inserts (items 10 and 15).**
- 8 inserts on every track, return, **group** and the master; 4 on every instrument. The first 3 of each keep their slot numbers and their
  records in the song exactly as before; the new ones are numbered after all of the old (`kLegacySlots` 246 .. `kTotalSlots` 468, below
  the other target kinds at 1000), so nothing saved is renumbered. `slotNumber` / `slotPlace` (MixerTypes.h) map both ways.
- The new slots' effects are saved in a **REQUIRED INS8 chunk (v43)**, written only when one holds an effect: a song using only the old
  slots is written exactly as before (and opens in earlier builds); an older reader refuses an INS8 song as saved by a newer version (never
  plays it without its effects). INS8 is read strictly: a layout, count, slot (old or past the last), duplicate, unknown or empty effect,
  out-of-range control 7-12, cut-short record, or INS8 marked optional - each refused as damaged (11 cases).
- The format-upgrading save keeps the older file first ("(before more inserts)"), checked byte for byte as in CP10.
- **POLAR, adaptive:** a strip shows as many inserts as fit with a fader at least 5 rows tall, then **+n** (lit, with how many hidden ones
  hold effects); +n opens all 8 on **every** strip together (the faders stay level; sends and pan step aside where the fader would
  otherwise vanish); **LESS** folds them. A window tall enough shows all 8 and no key. The GROUPS page puts each group's inserts in a
  column beside its fader (same +n / LESS). The channel page shows 8 (two columns where 8 rows don't fit), an instrument's page and row 4.
- Every key: click opens the effect, SHIFT-click bypasses, right-click the shared FX-slot menu (copy / cut / paste / duplicate / presets /
  clear its automation or modulation) - the clipboard and FX identities work across all 8. **A** / **M** marks (automated / modulated).
- Automation lists the inserts of the groups a track passes through; prev / next on the effect page steps through all 8 and the groups'.

**Stages 7 / 8 / 11 - nested groups, sends, delay compensation through the whole graph** (extending stage 3-5's implementation).
- Groups run their inserts; **every summing point is lined up**: each group's output is ready at its slowest input plus its own inserts;
  everything reaching the master directly waits for the slowest fed group; the tracks' sends wait for the slowest group, each group's sends
  for the difference; each group's output for its destination's slowest input; the returns and the dry mix then line up as before.
- New compensation lines (`CompLine`, DelayLine.h): allocated once with the mixer; **forgotten instantly** (no clearing on the audio thread)
  when a routed path starts afresh or the mixer resets, so a path never plays old audio. A group with effects keeps playing while nothing
  reaches it (its tail dies away as a bus's does) and never resumes with old sound.
- A song with no routing and no group effects takes exactly the old path (render hash unchanged, 152 heritage renders unchanged).
- Over-limit latency (more than a routed path can be delayed) is counted and reported as before (PR-AUD-008).

**Stage 9 - MUTE and SOLO through the groups, DAW-style** (docs/engineering/MIXER_MUTE_SOLO.md, `MuteSolo.h`).
- MUTEs and SOLOs kept apart (track MUTE, track SOLO, group SOLO); what each track plays worked out from them (the Player's mute flags, as
  before). SOLO on a group hears every track reaching it (nested too); a soloed track keeps its groups and the master; returns are
  solo-safe; a MUTE always wins; SOLO never adds a path. A click is exclusive (as the track SOLO was); CMD / CTRL adds. Leaving SOLO brings
  the MUTEs back (before, ending a SOLO un-muted everything). The GROUPS page has MUTE | SOLO. The full table (15 cases) is a test.

**Stage 10 - shared metering (item 39).**
- One meter source for every view (`Player::meterSpan`, stamped each chunk): a track after its strip - the pattern's track meters and the
  mixer's strips now read the same values; groups and returns after their faders; the output. A track's **input** (before its strip) kept
  apart: an **IN** mark on the strip when it goes over 0 dBFS (an overload inside the channel, not mistaken for one at its output).
- Each value is placed on the **output's** clock (its delay compensation still to come added), so a meter lights with the sound it measures.

**Stage 11 - VDC:** the play line, rows and activity follow what is heard (CP3/CP7); the meters now do too; the routed compensation is part
of the total the screen subtracts.

**Stage 12 - automation and modulation:** lanes, AUTO knobs, modulator and MACRO routes reach every new slot (a group's, a track's 8th, the
master's 8th, an instrument's 4th) and follow their effect (FX ids) when it moves into a new slot.

**Stage 13 - persistence, undo, performance:** save / reopen (COMPAT-016, a song with all 468 slots filled), undo (CUT / PASTE across the 8,
group insert bypass, routing), performance and lock holds measured (s5).

**D16 - STUDIO / PERFORMANCE / DIAGNOSTIC.**
- STUDIO (every start): full compensation, the screen with what's heard. PERFORMANCE: the keys straight out (DIRECT) for the least playing
  latency; the song's tracks stay lined up; effects later than 5 ms are taken out **only if the owner chooses** (named, with their latency)
  - by identity, so another effect put in that slot is never taken out - and everything is put back on leaving (keys, effects). The status
  line gives the playing latency and a buffer for playing. SONG's right-click and the command list.
- DIAGNOSTIC: the mode, the playing latency (and what it is made of), buffer advice, the device's input latency (beside the output and the
  buffer, apart - no double count), each group's latency and when it is ready, where the master and the returns line up, each effect's
  reported and compensated latency, what is uncompensated.

## 2. Branch and commits
`pw/programme`, after `60efff7` (Checkpoint 10): `61d6cbb` (code) and this `[skip ci]` documentation commit.

## 3. Tests (Linux)
- Engine (`prv_engine_test`): **inserts8** (468 slots each once, owners both ways, old numbers unchanged; all 25 built-in effects in 7 new
  positions = 175 runs; a plug-in in every new kind of slot heard; order 1..8; a full mixer - 16 x 8 track, 8 x 8 group, 2 x 8 return, 8
  master, 63 instrument 4ths, nested groups - 0 allocations in 50 blocks, planted counter control); **routepdc** (one group, nested,
  parallel, sends + returns, track and master inserts, a latency change while playing, routing off and on, a reset, 0 allocations, no
  routing; planted controls: no lining up - the clicks apart; no forgetting - old audio played); **mutesolo** (15 cases right; planted
  control: SOLO not following the groups - 8 of 15); **meters** (input 1.58 shown apart, output 0.079 = the strip's own point; with the master
  2400 samples late the shared meter lights in the block the sound is heard; planted control: the old meter 9 blocks ahead); **stage12**.
- FileTest **COMPAT-016**: old slots only as before; new slots read back the same; moved into a new slot keeps its id; played the same;
  an older reader refuses; 11 of 11 damaged INS8 refused; all 468 slots filled: written / read and the same.
- ui2_test PW: stage 6 (fold / +n / LESS, all 8 together, each key opens its slot, the menu, CUT / PASTE across the 8 with its lane and
  undo, A / M, all 8 in a tall window, channel page 8, instrument 4, the row, GROUPS the same); stage 9 (GROUPS SOLO, mixer S exclusive, the
  MUTE back) + shared meters; D16 (modes, consent, identity, DIAGNOSTIC, restore).
- Full suites (idle): ctest **41 / 41** incl. heritage 152 / 152 (`evidence/pw_2026-12-21/ctest_linux_full_cp11.txt`), ui2_test **1797 / 1797**
  (`ui2_test_linux_full_cp11.txt`; PW section 106 / 106), the stage tests' own output `engine_cp11_stages6to13.txt`.

## 4. Audio timing measurements (Linux, the engine tests)
| Case | Where the clicks land |
|---|---|
| track 1 -> G1 (plug-in 100 late), track 2 -> master | one click at 100 (planted: 0 and 100) |
| nested: track 1 -> G2 (50) -> G1 (70), track 2 -> G1, track 3 -> master | one at 120 |
| parallel: G1 100, G2 300 | one at 300 |
| G1 (200) pre-fader send to return A, track 2 send to A, return A 30 late | one at 230 (dry and returned together) |
| track 1 insert 8 (40) -> G1 (100), master insert 8 (25) | one at 165 |
| a latency change while playing (100 -> 250) | 100 before, 250 after |
| routing off and on / a reset | nothing old played (planted: the old click at 290) |
Meters: with the master 2400 samples late, the shared track meter lights in the block the sound is heard (the old meter 9 blocks early).

## 5. Performance (Linux, this machine - measurements, not limits)
- A full mixer (279 effects: every track, group, return and master insert, every instrument's 4th; nested groups) **7.5 ms per
  512-sample block** (10.7 ms of audio at 48 kHz), 0 allocations; the routed paths' lining up 0 allocations.
- Save / read with all 468 slots filled: written in 0.9 ms (18,232 bytes), read in 0.5 ms (FileTest COMPAT-016).
- Lock holds (CP8 review s3, now with all 8 inserts on every track): ensure, CUT, PASTE (a move), REMOVE, a save - each under 0.5 ms (no hold
  recorded).
- Memory: a slot's delay line (a bypassed effect keeps its delay, 128 KB) is now made with the slot's first effect, off the audio thread
  (before: one for each of the 57 mixer slots from the start, about 7 MB) - a song pays for the slots it uses; the 34 routed-path lines,
  made once with the mixer, about 9 MB; the shared meter ring about 1 MB.

## 6. Compatibility
- Songs without the new slots, routing, moved effects or sample origins: written as before (v37-v42), open in Test Build 6 / Mac R3; the
  legacy mixer render hash and the 152 heritage renders unchanged.
- A song using a new slot: v43 with INS8; the older file kept first, checked byte for byte; older builds refuse it cleanly.
- CP8-CP10 builds' v43 files (never in an owner build) open; their FX ids above 246 can't collide (a fresh id skips any in use).

## 7. Screenshots (POLAR)
- docs/design/production-workflow/PW05_mixer_subgroups/poc/inserts8/ (README there): strips folded and with all 8 at 1280 x 800, 1440 x 940,
  1920 x 1200 and 2560 x 1440; the GROUPS page (DRUMS soloed) folded and with all 8; a channel page; an instrument's 4th - before:
  ../groups/after_*.png (Checkpoint 9).
- docs/design/production-workflow/PW01_audio_timing/poc/d16_diagnostic/after_cp11_d16_studio / _performance_1440x940.png (before:
  after_d16_timing_1440x940.png, CP7).

## 8. Outstanding risks
1. **Native:** nothing here ran on macOS / Windows. CoreAudio / ASIO latency figures, the meters' line-up with a real device, CPU with many
   inserts, GUI layout on the native fonts - the next authorised build.
2. A full mixer (279 effects) uses most of a 512-sample block on this machine; real songs use far fewer, but the native profile decides.
3. Stems of a routed song are taken from the tracks (lined up with the output) - a group has no stem of its own yet (bounce work, item 8).
4. PERFORMANCE takes effects out by identity and kind; a slot whose effect is changed while performing keeps it in (by design); leaving
   restores. The choice isn't remembered between runs (every start is STUDIO).
5. The track SOLO's ending now restores MUTEs (before: un-muted all) - a behaviour change the owner should confirm; CMD-click adds.
6. Memory: the routed-path lines (about 9 MB per Player) exist even in a song that never routes - made once rather than on the audio thread.

## 9. Requirement-by-requirement (changed at this checkpoint)
| Item | Requirement | Status |
|---|---|---|
| 10 | 8 inserts per mixer channel | **Implemented, automated tests passed (Linux)**; native / review / owner pending |
| 13 | 8 subgroups, GROUPS page | **Implemented (CP9) + group inserts, compensation, SOLO, meters (CP11)**, Linux; native / owner pending |
| 15 | Four instrument FX slots | **Implemented, automated tests passed (Linux)**; owner pending |
| 39 | Track meter vs mixer meter | **Implemented (one shared source, input apart), Linux**; owner confirmation pending (owner-reported) |
| 55 | PDC / VDC, D16 | **Compensation through the routed graph, meters with VDC, STUDIO / PERFORMANCE, DIAGNOSTIC (Linux)**; native CoreAudio / ASIO NOT RUN |

Every other item as in Checkpoint 7 s5 / 9 s5 / 10 s5. **Remaining (not started or partly done):** 6 storage locations, 7 COLLECT ALL &
SAVE, 8 bounce modes (audit), 9 track reorder, 12 mixer EQ page only EQ, 16 + 50 section jump, 21 shortcuts inventory, 23 + 49 instrument
column editing, 24 note mute, 25 animated logo, 27 triplets / per-track grid, 28 MONO / POLY, 29 instrument volume after EQ / FX (audit),
32 note-triggered FX envelopes (audit), 33 modulator-to-modulator (D8), 34 Drum Lab (concept), 38 keyboard focus (part done), 40 EQ A / B
and presets (audit), 41 instrument SOLO, 42 clone in place for several (audit), 45 BUGS & REQUESTS, 47 cloud folders / notes, 48 fill
operations (audit), 57 REPLACE INSTRUMENT - KEEP SETTINGS. Item 19 is blank in the PDF (kept). Native validation and owner testing for
everything implemented.

## 10. Owner decisions
None needed to continue. For information: the track SOLO's end now brings MUTEs back (risk 5) and SOLO can be added with CMD / CTRL-click.
