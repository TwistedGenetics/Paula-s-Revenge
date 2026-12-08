# Beta 3 — engineering checkpoint 1 (8 December 2026)

Responds to the checkpoint 0 review ("proceed with bug reproduction and the agreed sequencer, transport, Arranger and instrument
improvements"). **Work in progress: no candidate, no packages, nothing independently verified, nothing confirmed by the owner.**
Private Beta 2 (`17dfb6e`), the earlier betas and `main` are untouched.

## Commits

| Branch | Commit | What |
|---|---|---|
| `b3/planning` | `962c679` | register and plan (checkpoint 0) |
| `b3/a-reliability` | `c3e86e2` | PB-002, PB-004, PB-005, PB-006 |
| `b3/b-sequencer` | `3303c90` | PB-003 / PF-008, PG-008, PG-011, PG-012 (on top of A: both change key handling) |
| `integration/beta-3` | this record, on `3303c90` | local; pushed for review as `b3/checkpoint-1` (not a build branch); **not built on GitHub yet** (see CI) |

## The five reported bugs — each reproduced before it was corrected

| | Reproduced as | Correction | Test (before → after) |
|---|---|---|---|
| **PB-002** focus / deletion | A click on an instrument or a song position moved the keyboard to that list with no sign of it; Delete or Backspace then **cleared the whole instrument** or **removed the song position** instead of the note under the cursor (both could be undone: no corruption) | Choosing an instrument no longer takes the keyboard; a plain Delete / Backspace in either list goes to the pattern. Removing positions: DEL, right-click, Cmd+X, Cmd+Backspace. Clearing an instrument: the right-click's CLEAR | ctest `app.pb002`: 5 of 7 checks failed → 7 / 7 |
| **PB-003** track view in modern skins | The modern skins' normal view showed "as many tracks as fit" — **4 of 8** at 1440×940 — so the 8-track view could not be had | With PF-008, below | ui2_test S1: failed in skins 21–24 → passes |
| **PB-004** undo stops playback | UNDO / REDO of any arrangement-level step (song positions, new or cloned blocks, sections, recorded automation) stopped playback on purpose; the same edits made forwards do not | Playback carries on; the player re-validates its position each tick, as for forward edits | ctest `app.pb004`: 3 of 7 kinds of step → 0 |
| **PB-005 / PB-006** 808 / 909 clicks | The ringing drums (kick, toms, rim shot) **hit again while still sounding**: the envelope jumped to full with the wave mid-cycle — a step several times the drum's own attack (808 kick 0.208 of full scale against its own 0.024; toms ~20×). A single hit was clean | The old ring fades out in 3 ms under the new hit, which starts exactly as a first hit does | ctest `drums.rehit`: 9 drums → 0; re-hit steps now at the drum's own attack level |

**808 / 909 — what was and wasn't changed (for evaluation; a character-synth change needs explicit acceptance):**
- A drum hit **once** is bit-for-bit what it was (the same SHA-256 over every drum of both machines, before and after): the attack is untouched, nothing is smoothed.
- Hats, cymbals, snare, clap, cowbell and clave are untouched (their oscillators run on between hits, as on the machines).
- Heritage baseline 152 / 152 unchanged; `beta.journeys` renders unchanged.
- Listening files, before and after: `evidence/beta3_2026-12-08/drum_wavs/`. Measurements: `drums_rehit_before.txt`, `drums_rehit_after.txt`.
- **Not covered:** if the owner's clicks are on a first hit, at the end of a sound or only at a particular buffer size, that has not been reproduced. The noise drums' re-hit figures (clap, rim on the 909) vary with the noise and are reported, not checked.

Whether PB-002 and PB-003 as reproduced are everything the owner saw cannot be known without the owner's own descriptions.

## Sequencer and transport

| | Done | Decided by engineering (minor; say if it should be otherwise) |
|---|---|---|
| **PF-008** | 8 tracks a page (banks 1–8 / 9–16); BIG VIEW 4 a page (1–4, 5–8, 9–12, 13–16); every skin; hidden tracks keep playing | A new set-up starts in the normal view (a saved BIG VIEW choice is kept). In the modern skins a narrow header shows the track's number instead of "TRACK n" |
| **PG-008** | A click on a track's name selects the track; it doesn't mute | Retro skins have no M / S keys in the pattern header (their drawing is unchanged): mute there is the scope under the name, or the mixer |
| **PG-011** | Space plays / stops, EDIT untouched; Return is play-and-record | Space also **stops**. Cmd+Return still plays from the cursor's line (Cmd+Space belongs to macOS) |
| **PG-012** | SONG twice within 450 ms: from the song's first position | |

Not started in package B: PF-004 (block views), PF-005 (page loop), PF-007 (fade-out: held for acceptance as a DSP change).

## Tests at this checkpoint

| Check | Result |
|---|---|
| ctest on `integration/beta-3` (`3303c90`, Linux), incl. the new `app.pb002`, `app.pb004`, `drums.rehit` | **18 / 18** |
| Heritage baseline | **152 cases, 0 changed, largest difference 0** |
| ui2_test (incl. S1 in skins 0, 21–24) | 205 / 205 (33 failed before the changes) |
| ui4_shots, skins 0, 21, 24 at 1440×940 | 52 / 52 each |
| CHOPPAGE, 25 skins, against Private Beta 1 | 25 / 25 identical |
| Retro skins 0–20, 10 views each, against Beta 1.1 | 210 / 210 identical |
| macOS / Windows | **not built** at this checkpoint |

## Parallel development — what actually happened

One developer, one 2-core machine, work in sequence; long test runs in the background. A second agent was started once on the Block
Menu items at the owner's request and stopped a minute later at the owner's request; it had changed nothing. Packages B and A were
sequenced on purpose (both change key handling).

## CI

No GitHub build has been run for Beta 3: nothing has been pushed to a build branch. Proposed: one build at the next checkpoint (after
the Arranger and instrument items), with the workflow changes of BETA_3_PLAN §10 in the same push.

## Next

C: PG-009 (Arranger naming and access), PG-001, inline renaming (PG-002 / 003 / 006), PF-003, then PF-001 / 002 / 006 / 014 / PG-005.
B: PF-004, PF-005. D: PG-010, PF-011. E: PF-012.

## Open — needs the owner

1. **PG-009:** the app has THE LANE (the song as clips over the pattern) and an ARRANGE page (the song's positions, full size).
   Engineering's reading: THE LANE becomes **ARRANGER** with a button in the main window, and the ARRANGE page becomes **SONG VIEW**
   (the handover's own term). Work proceeds on that reading unless told otherwise.
2. **808 / 909:** acceptance of the re-hit correction by ear; and whether the clicks heard were re-hits.
3. Unchanged from before: NEW-024, the Heritage mockups, PF-007's design, PF-013's design, Beta 2's acceptance.
