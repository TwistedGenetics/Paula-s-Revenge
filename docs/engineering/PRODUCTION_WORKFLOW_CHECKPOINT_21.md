# Paula's Revenge — Production Workflow Programme, Checkpoint 21 (23 Dec 2026)

Instruction: `docs/tasks/PW_CP21_INSTRUCTION_2026-12-23.md` (pw.3 approved for owner testing; items 28, 41, 29, 57, 32). Branch
`pw/programme`. **For ChatGPT's independent review. Claude does not accept its own work.** Linux only: nothing was built natively and
no GitHub Actions run was started. pw.3 (run 51194705217) stays the owner-testing build and the fallback, untouched.

## 1. Summary

| Item | Requirement | Commit | State |
|---|---|---|---|
| 28 | MONO / POLY per instrument | `1aaaa25` | Implemented; automated tests passed (Linux) |
| 29 | Instrument OUT after its EQ and FX | `95f4144` | Implemented; automated tests passed (Linux) |
| 41 | SOLO by instrument identity | `880d1b0` | Implemented; automated tests passed (Linux) |
| 57 | REPLACE INSTRUMENT - KEEP SETTINGS | `8b41d47` | Implemented; automated tests passed (Linux) |
| 32 | Note-triggered FX envelopes (AUTO, keys included) | `792dbcb` | Implemented; automated tests passed (Linux) |

Programme: **38 of 52 implemented (73.1 %)** - the CP21 target. Native validation and owner acceptance of these five: pending.
Also this checkpoint (owner direction relayed 23 Dec, 01:51): the Modulation V4 audit and staged plan,
`MODULATION_V4_PLAN.md` - plan only, not started; it waits for this review and the owner's authorisation.

## 2. The items

**28 - MONO / POLY** (`IMNO`). PARAMS has POLY / MONO (POLAR: the right of the VOL ENVELOPE header; other skins beside AMIGA L/R). POLY
(every instrument to start with) is the old behaviour. MONO: a new note of the instrument takes over from the instrument's other notes
everywhere, on any track or the keys. A sample's old note fades over 5 ms, the ON switch's fade; the new note is never touched.
A synth's or plug-in's old note gets its note-off, and its own release follows. A track's own note replacing its last note is the old
heritage cut, unchanged. One undo step; saved with the instrument (and in `.prvi` files, which are mini-songs).

**29 - OUT after EQ and FX** (`IOUT`). The gain architecture was reviewed first: VOL is applied at the voice, before the
instrument's EQ, UTILITY and inserts, and it drives them. A distortion, saturation or compression reacts to it. Changing what VOL
means would change every older song. Implemented instead: a separate **OUT** (-INF .. +12 dB, 0.0 dB to start). It is the final gain
after the instrument's processing, on the instrument's bus. With no bus (no EQ, UTILITY or inserts), it is in the voices' and the synth's
gain, which is the same thing there. A change glides across one block on each path: the bus, the voices sample by sample, and the
synth (the bus ramp is tested exactly; the voice and synth ramps came with item 41 and are tested there). POLAR: OUT is VOLUME's second knob. VOLUME uses two rows (WIDTH MONO PAN / VOL OUT) where the page has the height, and one row
where height is short, whichever gives the larger knobs. A first version in one row made every PARAMS knob smaller and failed MF-006;
its thresholds were not touched, and the layout was corrected instead. Other skins: in the UTILITY row. Bounce mode B copies OUT with the processing (tested);
mode C keeps it and a raw render clears it (in the code, not separately tested). **No migration:** OUT 0 dB is exact unity, so every older song plays
bit-identically.

**41 - SOLO by instrument** (runtime; not saved). SOLO sits beside LOOP, as in the owner's image p11_41; MORE and the right-click carry
it in every skin. The soloed instruments are heard wherever they play: every track, the keys, their tracks' inserts, groups, sends
and returns. Every other instrument goes silent at OUT's place, after its own EQ and effects, so their reverbs and delays don't ring
on. The silencing is ramped over a block (no click). Their notes go on unheard, so SOLO off brings them straight back. A click is
exclusive and CMD / CTRL adds, as the mixer's SOLO keys do. Indication: the soloed row says SOLO, every other row (and its waveform) is
dimmed, the key is lit, and the status line names the soloed instruments. External instruments (MIDI / CV OUT) soloed out send no
notes, and their sounding notes get note-offs. Loading another song clears it.

**57 - REPLACE - KEEP SETTINGS** (`SongOps planReplaceKeep / applyReplaceKeep`). The instrument's right-click and MORE offer a sample file
(the chooser opens where its sample came from), a built-in synth or a VST / AU synth in the slot.
- **Kept:** every setting that isn't the source's own: VOL, OUT, MONO, tuning, pan / AMIGA L/R, both envelopes and the filter, EQ,
  UTILITY, inserts with their ids (so their automation and modulation still bind), MACROs, TABLE, phrases, LAYER, BEAT SYNC / STRETCH
  and slice settings, ON / OFF. The pattern is untouched: the notes still name the slot.
- **Not kept:** the old source's own things: a sample's data, loop, START / END and slices, or a synth's state.
- **Incompatible types:** when the new source numbers its parameters differently (another kind or another plug-in), whatever was
  learned on the old source's parameters can't carry over. Its knobs L / Q / H / W and the track knobs V / J on them are cleared.
  Automation lanes on them are **bypassed**: kept with their points, not played. ON / OFF targets stay. The status line names what didn't
  carry over.
- **Not offered:** MIDI OUT and CV OUT (no sound for these settings to shape). An empty instrument is refused, because it has nothing
  to keep.
- **Undo:** one step, which redo repeats. It is the instrument's step, or the whole song's when lanes or track knobs change.
- **Sample for sample:** exactly item 17's LOAD SAMPLE (the test proves the two are byte-identical).

**32 - AUTO note triggers** (`MNIN`). A modulator that follows notes (LFO, ENV, MSEG, STEPPER, KEY, VELOCITY) can be on **AUTO**: one
instrument's notes trigger it.
- **Which notes:** the instrument's notes on every track it plays on, and the keys (MIDI or the computer keyboard) while you play it.
  Two tracks using the instrument both trigger it; a track's notes of another instrument don't.
- **Retrigger and gate:** each note retriggers it. The gate is held while any of the instrument's notes is held, and released after the
  last one ends: a note-off, a cut, another instrument taking the track, or STOP.
- **Engine:** the ModEngine has instrument note sources beside the 16 tracks and ANY. NOTES FROM is a saved choice, so AUTO is a new
  setting (`ModExt::notesInstr`) and NOTES FROM keeps its 17 choices.
- **Default:** a new modulator on an instrument's insert starts on AUTO, as the owner asked ("the source of note triggering should be
  set to auto"). Existing songs keep their settings (opt-in).
- **Interface:** WHOSE NOTES TRIGGER IT? lists AUTO first there, and the key reads AUTO: 01. PURGE renumbers it; an instrument that goes
  puts the modulator back on NOTES FROM.
- **Unchanged:** ANY TRACK and TRACK 1-16 are exactly as before, and the keys reach ANY TRACK as before, not a TRACK n (decision C21-2).
  Timing is the existing engine's: AUTO is bit-identical to TRACK 1 fed the same notes at 64 / 128 / 480 / 512-sample buffers, and the
  attack starts in the block that holds the note. With modulator links the shared 32-sample grid serves AUTO's note stamps as it does
  the tracks' (the same code path; not tested separately).

## 3. Compatibility

- **Gated data.** Three new REQUIRED v43 chunks are written only when used: `IMNO` (MONO), `IOUT` (OUT not 0 dB) and `MNIN` (AUTO).
  Every other song saves as before and still opens in earlier builds. An earlier build refuses a song that uses them instead of playing
  it wrongly.
- **Damaged files.** Damaged or optional-marked chunks are refused: COMPAT-025, -026 and -027 test 4 / 5 / 5 damage cases each.
- **Legacy renders.** Five renders were written by the player before CP21 (0b504d2, Linux x86-64 GCC): overlap, gain, env-track,
  jam-any and jam-track. All five are bit-identical after all five items.
- **Heritage.** The 152 heritage renders are unchanged; the heritage DSP was not touched.
- **Finding (item 29, measured, not asserted).** Under 8CH GRIT an instrument takes part in Paula's 8-bit channel mixing at its VOL,
  before its effects and OUT, as its effects always did. At OUT -INF a rounding residue of 6.1e-03 (-44 dBFS) stays on the track that
  shares its Paula channel. VOL 0 or the ON key silence it completely. This is heritage behaviour, kept and documented (README).
- **MONO's cross-track takeover** uses the ON switch's 5 ms fade. A track's own note-for-note cut is the old heritage cut, untouched;
  hosted synths keep their own releases.
- **SOLO is runtime.** It is not saved and leaves no undo step; no file change.
- **REPLACE - KEEP SETTINGS** never deletes automation: lanes are bypassed, which the format has supported since v40.

## 4. Regression (Linux, idle; evidence `docs/engineering/evidence/pw_2026-12-23/`)

| Suite | Result |
|---|---|
| ctest (1-34, 36-41, then engine.all alone) | **41 / 41** (engine.all now runs the CP21 tests too) |
| heritage.baseline | **152 / 152 unchanged** (largest difference 0) |
| ui2_test full | **1877 / 1877** (CP20A: 1865; +12 instrumentWorkflow; macFeedback 332 / 332 with MF-006 unchanged) |
| prv_file_test | ALL PASSED: COMPAT-025 (IMNO), COMPAT-026 (IOUT), COMPAT-027 (MNIN, purge), INST-057 |
| prv_engine_test instworkflow | 0 failed (legacy goldens 5 / 5; items 28, 29, 41, 32 with planted controls) |
| clang (Apple-like warnings) on every changed file | 0 warnings |
| Native (macOS / Windows) | **NOT RUN** (no build authorised) |

Planted controls, each shown to fail: the same level drop made with VOL instead of OUT (0.208, told apart); a plain LOAD of a synth
losing the settings; the hat's own sound in a full render (SOLO); taking a soloed-out instrument's notes out instead of silencing them
(a different song, 0.079); ANY TRACK hearing the other instrument's key (AUTO). Corrections made on the way: the item 41 voice-path test
reference was refined, because Paula's band-limited steps spread the ramp over a few dozen samples (the tolerance is documented in the
test, and the bus path is exact). No threshold was weakened.

## 5. Screenshots

`docs/design/production-workflow/PW03_instrument_workflow/cp21/` (README there):
- before / after pairs of PARAMS (filter LOW / OFF) and a modulated effect, at four sizes
- MONO on, OUT -6.0 dB, SOLO at 1024 and 1440, REPLACE - KEEP SETTINGS before and after, and an ENV on AUTO: 01

Linux renders; native screenshots come with the next authorised build.

## 6. Registers and documents

- PRODUCTION_WORKFLOW_REGISTER.md: rows 28 / 29 / 32 / 41 / 57, counts and progress
- Feedback register: PF-044, PB-012, PB-013, PF-049 and PF-057, each with an Automated validation complete entry and the CP21 approval
  recorded in its history (regenerated)
- INTERFACE_ALIGNMENT_REGISTER.md: IA-073, IA-074 and IA-075
- README: POLY / MONO, OUT, SOLO, REPLACE - KEEP SETTINGS and AUTO, all of them implemented
- ROADMAP, STATUS and GOVERNANCE: updated

Owner walkthrough and checklist: `PW_OWNER_WALKTHROUGH_CP21.md`.

## 7. Concurrent owner testing

No owner testing report on pw.3 arrived during CP21, so nothing was classified. The revised policy (critical / significant / minor) is
recorded for when one does.

## 8. Proposal: the next Mac build (pw.4) - **for the owner's approval; not started**

- **Scope:** CP21's five items on top of pw.3 (`pw/programme` at the CP21 docs commit), Mac only (`[mac only]` on a new
  `integration/pw-cp21-mac` branch with a commit no other branch has), label `1.01.0-beta.3.1-pw.4`.
- **Cost:** one macOS job, about 55 minutes (pw.3 took 55 min 21 s), no repeat runs. The automated mandatory gates are engine, profile
  and ui2_test with its `N / N PASSED` summary; the DMG is the deliverable once they pass.
- **Fallback:** pw.3 stays as it is.
- **Windows:** not in this build; Windows is distributed only when every Windows gate passes.

## 9. Owner decisions (genuine)

| # | Decision | What CP21 does |
|---|---|---|
| C21-1 | Instrument SOLO and the mixer's MUTEs: should a track MUTE (or a group MUTE) still win while an instrument is soloed? | A MUTE still wins, as for every SOLO (MuteSolo rules 3 / 4); the mixer's own SOLOs wait. Alternative: instrument SOLO overrides MUTEs |
| C21-2 | Should the keys also reach a TRACK n modulator when they play through that track? | No: TRACK n stays exactly as before (instruction: preserve it); the keys reach AUTO and ANY TRACK. Alternative: keys count as the track's notes while playing through it (live only) |

Engineering defaults that need no decision unless the owner wants otherwise:
- SOLO is not saved with the song.
- AUTO is the default only for new modulators on instrument inserts.
- REPLACE doesn't offer CHOPPAGE, MIDI OUT or CV OUT.
- The 8CH GRIT residue stays as heritage.

## 10. Backlog (non-critical, per the revised policy)

- While an instrument SOLO is on, the track headers' S keys of a waiting mixer SOLO stay lit (IA-074).
- At 1024 x 700 the status line shortens the longer CP21 messages.
- REPLACE's VST / AU list is a plain list; a searchable picker can come later.

## Addendum - CP21 independent review (23 Dec 2026, docs/tasks/PW_CP21_REVIEW_MOD_V4_2026-12-23.md)

**AUTO gate: two defects, reproduced first, then corrected** (`bdd341e`).
- **Before:** 4 of 14 cases failed (`evidence/pw_2026-12-23/cp21_review_auto_gate_BEFORE_correction.txt`).
- **After:** 14 / 14 (`..._AFTER_correction.txt`).

1. *The review's suspicion, confirmed.* The same key pressed again with another instrument dropped the first instrument's count
   without recounting its gate. After the key was let go, the first instrument's envelope held at its sustain (0.500) for good. This
   happens both in the engine and through the player's keys path, which the computer keyboard, the on-screen keys and MIDI share;
   MIDI notes below 24 clamp to one key. Corrected: each key keeps the set of instruments it plays, as the player releases a key's
   every voice together. Each instrument is counted once and recounted on release.
2. *Found while reviewing.* A track reorder swapped each track's instrument but not the instruments' track bits. A held note's
   instrument then never released when its moved track let go. Corrected: the bits are rebuilt after a reorder; the counts and gates
   are unchanged.

Cases checked:
- the key moved between instruments
- repeated and overlapping keys
- switching instruments
- STOP: track notes released, held keys kept, as ANY TRACK's always were
- all notes off
- reorder
- a track note and a key held together
- MONO takeover
- the keys' path
- the song swap that PURGE and UNDO use (stop, then keys off), with AUTO renumbered

**ANY TRACK and TRACK 1** gave the same output through all cases before and after the correction (hash 82a6ac418edf5854, written by
the code before it).

**Regression after the correction (Linux, idle)**

| Suite | Result |
|---|---|
| ctest | 41 / 41 |
| heritage | 152 / 152 unchanged |
| ui2_test | 1877 / 1877 |
| modlinks / modbuffers | 0 failed |
| clang | 0 warnings |

**PW.4 readiness:** ready at `bdd341e` (CP21 + this correction), Mac only, label `1.01.0-beta.3.1-pw.4`, on a new
`integration/pw-cp21-mac`. Estimate: one macOS run of about 55 min; pw.3 reported 0 billable minutes, and the same is expected.
Waiting on the owner's authorisation; pw.3 is kept as the fallback.

The Modulation V4 plan is now revision 2: the specification reconciled and four work packages with hours.
