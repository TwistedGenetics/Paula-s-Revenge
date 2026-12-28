# PF-007 — per-step sample fade-out: command mapping and behaviour, for review

9 December 2026 (Beta 3.1, checkpoint 3). Written by engineering (Claude). **A specification submitted for review. Nothing
is implemented**; PF-007 is not approved for implementation. The review asked for the mapping and behaviour "before final
implementation".

## 1. What it is, and what it is not

- **PF-007 (this document):** a fade the user **writes on a step**. A musical choice, saved in the song, visible where it
  acts, off unless written. Any playback model.
- **Automatic anti-click (PB-008, separate):** a fixed, very short release applied by the player whenever a sample is cut
  or replaced, with nothing written in the pattern. Proposed for CLEAN only, as a setting, off by default. See
  PB_008_VOICE_REPLACEMENT_EVIDENCE.md.

They share one mechanism (the preallocated release tail measured for PB-008) and nothing else. A song with no fade command
plays and renders exactly as it does today, in every model: that is the acceptance test (the 152 heritage renders, plus a
new render set with the command absent).

## 2. Command allocation

What is free: every letter command G–Z is in use. Of the extended commands, **E3x** and **EFx** are not implemented
(in ProTracker they are glissando control and invert loop; this player has always ignored both).

| Command | Name | Value | Unit | For |
|---|---|---|---|---|
| **EFx** | FADE OUT (TIME) | x = 1…F, table below | milliseconds — the same at any tempo | Anti-click and tight gating |
| **E3x** | FADE OUT (TICKS) | x = 1…F ticks; 0 = the whole step | ticks — follows SPD and BPM | Creative fades that stay in time with the song |

EFx table (x → ms): 1 = 0.5, 2 = 1, 3 = 2, 4 = 3, 5 = 5, 6 = 8, 7 = 12, 8 = 20, 9 = 30, A = 50, B = 75, C = 100, D = 150,
E = 250, F = 400. EF0 does nothing. The first five are the lengths measured for PB-008.

E3x at the default SPD 6, 125 BPM: one tick = 20 ms, so E31 = 20 ms … E3F = 300 ms, E30 = one step (120 ms).

Both fit the existing command and parameter bytes: **no song-file format change for the commands themselves.**

**Imported modules.** A ProTracker module may contain E3x or EFx with their original meanings, which this player ignores
today. So that an imported song keeps sounding as it does now, the two commands act only in songs that carry a "fade
commands" marker, set the first time the user enters one and never by an import. Following the established file-version
strategy, a song with the marker is written as the next file version and a song without it is written as it is today;
older builds opening the newer file get the existing "saved by a newer version" warning. This is the one format point for
the reviewer: accept the marker, or accept that imported E3x/EFx begin to fade.

Alternative mappings considered and not proposed: a new letter (none free); a single command with one unit (cannot serve
both a 1 ms anti-click and a tempo-locked fade); the volume column (would collide with existing volume values).

## 3. Behaviour

The fade always acts on **the sample already sounding on that track** when the step is reached. It never touches the note
written on the same step.

| Step contains | What happens |
|---|---|
| Fade command, **no note** | The sounding sample fades to silence from the start of the step over the given length, then the voice is free. A gate with a shaped end. |
| Fade command **and a note** (same instrument: a retrigger) | The old sound moves to a release tail and fades over the given length **under** the new note. The new note starts on time, at full level, with its attack untouched. |
| Fade command and a note of **another instrument** | The same: the old instrument's sample fades in the tail with its own instrument settings; the new instrument starts normally. |
| Fade command and an **instrument number without a note** | As "no note": the sounding sample fades; the instrument change then applies as today. |
| Fade command and a **note-off** | The fade replaces the cut (envelope OFF) or runs together with the release (envelope ON): whichever reaches silence first ends the sound. |
| Fade command and **ECx / C00** on the same step | The cut or the zero volume wins at its tick; the fade runs until then. |
| Fade command with **EDx** (note delay) | The fade starts when the delayed note starts, so the old sound is not thinned out before the new one arrives. |
| Nothing sounding on the track | Nothing. |
| A synth or plug-in instrument sounding | Ignored in the first version: those have their own release. (Reviewer: or should it send them a note-off?) |

Rules that hold in every case (the requirements of the Checkpoint 2 review):

- **No fade-in, ever.** Nothing in PF-007 shapes the start of a note.
- **No timing change.** The new note starts on the same sample as without the command.
- **Bounded.** Longest fade 400 ms (EFF) or 15 ticks (E3F). Two tails per track are preallocated; a third fade starting
  while both are busy takes over the older one with a 1 ms fade rather than cutting it. Nothing accumulates.
- **No allocation and no lock** on the audio thread.
- **Live and offline identical.** The fade is counted in samples from the step, so RENDER WAV, stems and playback agree.
- **Shape.** Raised cosine for lengths up to 5 ms (measured: 6–11 dB less click than linear at the same length). For longer,
  creative fades the shape is a question for review: raised cosine (smooth, sounds like a quick fader move) or a straight
  line in decibels (sounds like a natural decay). Proposal: raised cosine throughout in the first version, one shape, no
  setting.
- **Level.** A tail adds to the new note. Measured worst case (old and new in phase at full level): 0 dB up to 0.5 ms,
  +0.95 dB at 1 ms, +3.2 dB at 2 ms, +4.8 dB at 5 ms. With a written command this is the user's choice, as it is when two
  tracks play the same note; it is stated in HELP.

## 4. In the interface

- The command list (double-click an FX cell, or EFFECT COMMANDS…) gains two entries with the names above and a value list
  that shows the time: "EF2 — FADE OUT 1 MS", "E34 — FADE OUT 4 TICKS (80 MS AT THIS TEMPO)".
- HELP and the manual: one paragraph each; the difference from ECx (cut) and from the instrument envelope.
- No new setting, no change to any skin's layout.

## 5. Tests that would come with it

1. Heritage: 152 reference renders unchanged; every existing render test unchanged.
2. Each row of the table in section 3, rendered and compared sample by sample with a reference built from the two notes
   rendered separately (old × fade + new).
3. Incoming note identical with and without the command (difference ≤ float rounding).
4. Imported module containing E3x / EFx renders exactly as today.
5. Block sizes 1…2048 give the same output; no allocation while rendering.
6. Rapid retriggers with fades longer than the gap: bounded, no build-up beyond the sum of two tails.
7. Song file: round trip; a song without the commands is written in today's version.

## 6. Questions for the review

1. EFx and E3x as allocated — or other commands?
2. The EFx time table: are these the steps wanted?
3. The marker for imported modules (section 2).
4. The shape of long fades.
5. Synth and plug-in instruments: ignore, or note-off?
6. Should E3x have a longer range (for example through the second FX column) than 15 ticks?

## 7. Engineering's review of the mapping before implementation (checkpoint 4, 9 December 2026)

Asked for by the Checkpoint 3 review ("review EFx milliseconds and E3x ticks mapping, conflicts, resolution, semantics and
compatibility before implementation. No approval implied"). Checked against the source; nothing implemented.

**Are they free?** Yes. `Source/engine/Commands.cpp` lists E0, E1, E2, E4, E5, E6, E7, E8, E9, EA, EB, EC, ED, EE. E3 and
EF have no entry, and the player's two `case 0xE` switches (`Player.cpp`) have no branch for them: both are ignored today.
All twenty letter commands G–Z are taken.

**Conflicts found.**

| Where | What happens today | Consequence if E3x / EFx gain a meaning |
|---|---|---|
| ProTracker MOD **import** | E-commands are carried into the song unchanged | A module containing E3x (glissando) or EFx (invert loop) would start fading notes. Rare in practice, but real |
| MED / OctaMED import | The importer writes only E0, E1, E2, E5, E6, E9, EA, EB, EC, ED, EE | No conflict |
| **SAVE MOD (export)** | Commands 0–F are written to the MOD as they are | **New finding.** A song using the fade commands, saved as a MOD and opened in ProTracker or on an Amiga, would have its E3x read as glissando control and its **EFx read as invert loop — which rewrites the sample's loop data as it plays.** The export must leave both out (and say so in its existing "effects left out" note) |
| Second FX column | Works for every E-command | The fade commands should work in either column; SAVE MOD already keeps one column only |
| The command list and the FX double-click editor | Built from the same table | Two rows to add; the value names need a per-value text (the table has one line per command today) |

**Resolution.** EFx: fifteen fixed lengths from 0.5 to 400 ms cover the anti-click range in the steps measured for PB-008
(0.5, 1, 2, 3, 5 ms) and a usable gate range. E3x: 1–15 ticks. At SPD 6 that is up to two and a half steps; one tick is
2 500 / BPM ms (14.4 ms at 174 BPM, 20 ms at 125). A fade longer than 15 ticks is not reachable; whether that matters is a
musical question for the owner (the instrument envelope's release already does long fades).

**Semantics still open** (unchanged from section 6, plus two from this review): whether the tick-based fade should be
re-timed if SPD or BPM changes while it runs (proposal: no — its length is fixed when it starts, as ECx and EDx are fixed
in ticks at the step); and what EF0 / E30 mean on a step that also has a note (proposal as written: EF0 nothing, E30 the
whole step).

**Compatibility.** No song-file format change for the two commands. The marker that protects imported modules needs the
next file version for songs that use it, by the established rule (older builds warn; a song without the commands is
written as today). ~~Older builds opening such a song would ignore the commands and play hard cuts.~~ **Corrected at
checkpoint 5:** older builds do not open a song saved in a newer format at all ("This song was saved by a newer
version."). See section 8.

**Engineering's conclusion.** The mapping stands as proposed, with two additions it did not have: SAVE MOD must drop both
commands, and the marker (or an import-time clean-up of E3x / EFx) is needed, not optional. It remains a proposal awaiting
the owner's and the reviewer's decision.

## 8. Final mapping specification, for independent review before implementation (checkpoint 5, 9 December 2026)

This section supersedes sections 2 and 3 where they differ. It answers the Checkpoint 4 review's list. **Nothing is
implemented, and nothing here is approved.**

### 8.1 What the commands are, and what they are not

- **Creative, per-step, written by the user.** They are visible in the pattern and saved in the song, and they act only
  where written.
- **Separate from automatic anti-click protection (PB-008).** That protection is a player setting with nothing written in
  the pattern. The two share one mechanism (the release tail), and neither switches the other on.
- **No effect on heritage playback unless written.** A song without them plays and renders exactly as now, in every
  model, including the 152 reference renders.

### 8.2 The two commands

| Command | Name | Value | Length |
|---|---|---|---|
| **EFx** | FADE OUT (TIME) | x = 1…F | 0.5, 1, 2, 3, 5, 8, 12, 20, 30, 50, 75, 100, 150, 250, 400 ms; EF0 does nothing |
| **E3x** | FADE OUT (TICKS) | x = 1…F; 0 = the rest of the step | x ticks. One tick is 2 500 / BPM ms (20 ms at 125 BPM, 14.4 ms at 174) |

- **Millisecond fades (EFx)** have the same length at any tempo: for removing edges and for tight gates.
- **Tempo fades (E3x)** follow the song. Their length is fixed when the fade starts, so a tempo change in the middle
  doesn't stretch it (as ECx and EDx are fixed at their step).
- **Either FX column.** If both columns hold a fade on one step, the shorter one wins.

### 8.3 Conflicts with existing commands

- This player implements E0–E2 and E4–EE. **E3 and EF have no meaning in it today** (checked in `Commands.cpp` and both
  `case 0xE` switches in `Player.cpp`).
- In ProTracker, **E3x is glissando control and EFx is invert loop**. Invert loop rewrites the sample's loop data as it
  plays.
- All twenty letter commands G–Z are in use, so there is no free letter.

### 8.4 Imported modules and older songs: imported commands must never become fades

The meaning of E3x / EFx depends on where the cell came from:

| Source | What happens to E3x / EFx |
|---|---|
| A ProTracker MOD, at import | Removed, and the load note says how many and that they were not played before either ("N ProTracker E3 / EF commands (glissando / invert loop) were left out: Twisted Tracker never played them"). Nothing is removed silently |
| A MED / OctaMED module | The importer never produces them, so nothing to do |
| A Twisted Tracker song saved as v39 or earlier | Such a song can only hold E3x / EFx that came from an imported MOD (no build ever had fades). They are removed at load, with the same note |
| A song saved as v40 or later | These are fades |

So a fade can only exist because someone typed it in a build that has the commands. Alternatives considered:

- *A per-song "fades in use" marker that keeps imported E3 / EF inert:* rejected. The first fade typed into an imported
  song would activate every imported E3 / EF in it.
- *Keeping imported E3 / EF in an inert stored form so a MOD round trip keeps them:* possible, but it needs a new command
  code in the song format. It's only worth it if keeping glissando / invert loop through import → save MOD matters to the
  owner. Today those two commands survive a round trip because nothing touches them; under this specification they do
  not, and the load note says so.

### 8.5 Song-format identification

- A song with at least one fade is written as **v40**.
- Any other song is written as now (v37, v38 or v39, by the established rule: the lowest version that can hold it).
- When v40 is written, SAVE says so, as it does for song notes: "Uses fade commands: this song won't open in Beta 3.1 or
  earlier."
- Older builds refuse a v40 file ("saved by a newer version"). The file is not damaged, but it cannot be opened there.
  **This is a real cost for the owner to accept or reject:** one fade command locks the song to new builds. The
  alternative is no format change at all: E3 / EF stored as plain commands in a v39 file, which an older build would
  open and play with hard cuts. That only works because of 8.4, so a v39 file could never be told apart from an old
  imported one. Engineering's recommendation is v40.

### 8.6 SAVE MOD

- Fades are left out of the MOD in both columns, never written as E3x / EFx.
- The export's note says so with a count, as it already does for G–Z and second-column effects: "N fade commands (E3 /
  EF) were left out: ProTracker would play them as glissando / invert loop." Nothing is dropped without telling the user.

### 8.7 The instrument envelope

- The fade is a gain on the sound already sounding. It multiplies with the instrument's envelope and changes nothing in
  it.
- A note-off arriving during a fade: with the envelope ON, the release and the fade run together, and the sound ends
  when either reaches silence. With the envelope OFF, the note-off would cut; under a fade it does not, and the fade
  finishes.
- A fade on a step whose note is still in its attack starts from the level the envelope has reached.

### 8.8 Retriggers

- **A note on the same step as a fade:** the fade acts on the note that was sounding. It moves to a release tail and
  fades under the new note, which starts on time, at full level, untouched (as section 3).
- **E9x (retrigger every x ticks) on a fading note:** the fade goes on across the retriggers (a fading ratchet); E9x
  restarts the sample, not the fade.
- **Another fade arriving while one runs:** the shorter remaining time wins.
- **A third sound needing a tail while both tail slots are busy:** the older tail is taken over with a 1 ms fade, never
  cut (as section 3).

### 8.9 Backwards compatibility

- Songs without fades: written and played exactly as now.
- Imported MODs: E3 / EF left out, with a note.
- Older TT songs: imported E3 / EF left out at load, with a note; a re-save writes the same version as before.
- Heritage renders: unchanged (a test).

### 8.10 Tests that come with it

These are in addition to section 5:
- a MOD containing E3x / EFx imports with them removed, and its note says so;
- a v39 song containing them loads with them removed and the note;
- SAVE MOD of a song with fades contains no E3 / EF, and its note gives the count;
- a song with one fade saves as v40, with the warning; without fades it saves as before;
- the envelope, note-off and E9x cases above, rendered and compared with references.

## 9. Compatibility review against DSP-Lab round 13 (checkpoint 6, 10 December 2026)

Answers the Checkpoint 5 review, section 10. The reviewer provisionally supports v40 for songs with fades; **the owner's
approval is still outstanding, and nothing is implemented.** DSP-Lab's review: `docs/product/PF_007_REVIEW_R13.md` in
DSP-Lab, round 13 (read only). Where this section differs from section 8, it is a **proposed revision for review**.

### 9.1 The EFx table: from 1 ms (DSP-Lab's recommendation, the review's table)

| x | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 | 9 | A | B | C | D | E | F |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| ms | 1 | 2 | 3 | 4 | 5 | 8 | 12 | 20 | 30 | 50 | 75 | 100 | 150 | 250 | 400 |

- Against section 8.2: 0.5 ms is dropped and 4 ms is added. Everything from 8 ms up is unchanged.
- The reason is DSP-Lab's measurement: at 0.5 ms a sub-bass cut keeps about 22 dB more energy above 5 kHz than at 2 ms
  (note-off medians -50 against -72 dB re the note). The first five entries cover the anti-click lengths measured in
  rounds 12 and 13.
- Engineering agrees. 0.5 ms remains one of PB-008's comparison lengths; that is the automatic protection, not this
  command.

### 9.2 EF0 and E30, defined

- **EF0: no operation.** It starts no fade and does not cancel or shorten one that is running. It is shown dimmed in the
  pattern, like other parameter-less no-ops, and HELP says "EF0 does nothing". A zero-length fade would be a hard cut,
  which a note-off or C00 already writes.
- **E30: fade over the rest of the step.** The fade starts at the step's first tick (or at the EDx delay tick, if the
  step has one) and ends exactly where the next step starts. Its length is fixed when it starts: (speed - delay tick) ticks
  at the tempo of that moment, including the repeats an EEx pattern delay adds to the step. Two edge cases:
  - EDx at or beyond the step's last tick: there is no note to fade, so E30 does nothing.
  - A step cut short by a pattern break or a jump: the fade ends where playback leaves the step. The following note
    then takes over the tail as in 8.8, with a 1 ms take-over fade and never a cut.
- E3x with x = 1…F stays as in 8.2: x ticks, fixed when the fade starts.

### 9.3 Legacy E3x / EFx: format-gated interpretation instead of removal at load (proposed revision of 8.4)

The review asks whether interpreting legacy effects by format is better than removing them when loading. Section 8.4
removes them at import and at load. That deletes legacy data and loses a MOD round trip, which the review's
requirements ("avoid unnecessarily deleting or rewriting legacy effect data", "preserve the original imported files") now
argue against. **Engineering recommends a format gate:**

| Situation | Stored as | Played as |
|---|---|---|
| A MOD imported, or a song from a v39 or earlier file | E3x / EFx unchanged, in the song's existing format | **Nothing, exactly as today** (the song's fade gate is shut) |
| Such a song saved again, with no fade typed | Its existing format (v37–v39), the cells unchanged | Older builds open it and play it as before |
| A song from a v40 file, or one in which the user typed a fade | v40 | E3x / EFx are fades (the gate is open) |
| **The first fade typed into a song that holds legacy E3 / EF** | The legacy cells are re-coded to a new inert command, *PT legacy* (code 42, shown as `~E3x` / `~EFx`), before the gate opens | Nothing. The user is told once: "N imported ProTracker E3 / EF commands are kept as inert legacy marks" |
| SAVE MOD | Fades left out and counted (8.6). Legacy E3 / EF, raw or re-coded, are written back as the E3x / EFx they were imported as | ProTracker plays them with their original meaning. The export note lists both counts |

Why this is better than removal:
- No legacy data is deleted or rewritten unless a fade is introduced into that song. Even then they are re-coded, not
  removed, and only because the song is becoming v40 anyway, so the new code costs no further compatibility.
- Old songs open, play and save exactly as now, in their existing format.
- A MOD's E3 / EF survive import, editing and SAVE MOD. Section 8.4 lost them.
- The objection in 8.4 to a per-song marker (the first fade would activate every imported E3 / EF) no longer applies,
  because the legacy cells are re-coded before the gate opens.

Its costs are one new command code (42), the gate flag in memory, and a re-code step in the editor. The re-code step
must also run on paste: E3 / EF pasted from a gated song into an open one are re-coded too.

**Question for the reviewer and the owner:** should SAVE MOD write the legacy E3 / EF back? It restores the original
author's intent, but Twisted Tracker never played them. If the answer is no, they are left out and counted, like fades.

### 9.4 Saving in the newer format: warn first, keep a backup

- **Warn before, not after.** The first time a song becomes v40, SAVE asks before writing:
  "This song uses fade commands and will be saved in a format that Beta 3.1 and earlier cannot open. Save anyway?"
  Section 8.5 only told the user afterwards.
- **Backup.** If the file being overwritten is v39 or earlier, it is first copied beside itself as
  `<name> (v39 backup).prv`, so a version that older builds can open always remains. Never more than one such copy a
  song; it is never written again once it exists.
- Songs without fades keep their lowest compatible version (unchanged from 8.5).
- **Imported files are never written to.** An imported MOD or MED stays as it is on disk. Saving makes a new song file;
  SAVE MOD writes the file the user names.

### 9.5 Long fades and tail saturation (to be validated before implementation approval)

- Long fades use the release tails of the PB-008 study. DSP-Lab's active-tail candidate is integrated **test-only** at
  this checkpoint (busy masks, a 1 ms take-over fade in 24 shared slots, key-voice take-over). It now does what 8.8
  promises ("taken over with a 1 ms fade, never cut"), except when the slots are full (below).
- Measured with `prv_active_tail_study` (parts B and D; checkpoint 6 report section 3):
  - with 30, 100 and 400 ms fades on four tracks and a note every 9.8 ms, the sequencer **never** cuts a take-over
    (400 take-overs);
  - with 16 tracks and the four key voices retriggering on the same sample, 1 236 take-overs at up to 20 at once,
    nothing is cut either;
  - the take-over slots fill only when more than 24 take-overs fall inside 1 ms: about 50 keys a millisecond in these
    tests. There, the fallback cuts a sounding tail.
- Two points remain before implementation approval:
  - long fades under the owner's listening;
  - the cost of many simultaneous long fades on the owner's machines (part E's bound: at most 84 voice renders a sample).

### 9.6 Unchanged from section 8

- E3x for tempo-relative fades.
- The envelope rules (8.7) and retriggers (8.8). DSP-Lab adds a test: a release still running when a fade ends must stop
  at the fade's end, with no step.
- Creative fades stay separate from the automatic anti-click protection (8.1). They share only the tail mechanism.
- The 152 heritage renders stay unchanged.

## 10. Unknown-command encoding: the arpeggio risk (Checkpoint 8 review s18; checkpoint 9, 10 December 2026; for review)

**The risk (confirmed at checkpoint 7):** command 0 is arpeggio. Two of the product's three cell loaders turn a command they
don't know into 0 but **keep its parameter**: `SongFile.cpp`, the block cells at about lines 803–804 and the second reader at
1344–1345. A cell holding a command its loader doesn't know would therefore play as an arpeggio with that parameter. The third
loader, the TABLE rows at about line 1409, clears both.

**What already limits it:** a song file newer than the build refuses to open ("This song was saved by a newer version",
`SongFile.cpp` line 781). A Beta 1–3.1 build therefore never reads a v40 file. As long as every new command is written only in
the gated format (s9.3: v40, after the pre-save warning and the backup), an older build cannot misread one. The risk is left
for:
- a damaged or hand-edited file at a known version;
- any later format that adds a command without moving the version;
- data reaching the cell readers by another route (the instrument file `.prvi`'s TABLE, phrases, the clipboard, MOD import).

**Specified (to be implemented with PF-007 and its format increment, not before; no production change now):**
1. Every cell reader clears the parameter together with an unknown command (`cmd = 0, param = 0`; the same for `cmd2 /
   param2`), as the TABLE reader already does. An unknown command becomes "no command", never an arpeggio. This applies to the
   block cells, the second cell reader, the TABLE rows, phrases and anything else built on them. It is one helper used by all
   of them, so the paths can't drift apart again.
2. A fade command never relies on a loader's fallback. Legacy `E3x` / `EFx` keep their own command numbers and are read
   format-gated (s9.3). New fade commands exist only at v40 or later.
3. **MOD import** maps only the commands it knows. An unmapped MOD effect is reported in the import warnings and stored as no
   command, never as 0 with its parameter. **MOD export** reports a fade it cannot write (s8.6). A round trip keeps legacy
   `E3x` / `EFx` byte-identical (fixtures PF007-C01..C03).
4. **Tests that come with it:**
   - a file at the current version with an out-of-range command in each cell reader loads as "no command" with parameter 0;
   - the same through the `.prvi` TABLE and phrases;
   - a v40 file in a pre-v40 build is refused (the existing version check, asserted);
   - MOD import of an unmapped effect is reported and inert;
   - the round trip in point 3.
5. **Existing songs:** a song saved by the product never holds an out-of-range command, so this changes nothing in how any
   existing song plays. The heritage renders and the engine suite confirm it when it is implemented.

## 11. As implemented (PW.9, 28 December 2026; the owner's brief of 27 December, s8 B)

Built to sections 8 to 10, with the EFx table of 9.1. Differences, for the review:
1. **No gate while editing (9.3 simplified).** A MOD's E3x / EFx, and those in a song from before fades, become code 42 (`~3x`, `~Fx`) when they are read, not when the first fade is typed. In a song with
   no fade they are written back as the E3x / EFx they were, in the song's old version, so its file doesn't change. In memory E3x / EFx is always a fade, so no typing, paste or fill route can turn a legacy
   command into one.
2. **v43 with a required `FADE` chunk**, not v40: v40 to v43 were used by other features since. PW.8 and earlier refuse such a song.
3. **The warning is SAVE's usual line and the older file kept beside it** ("(before fades)"), as every newer format since has done, not a question before the first save.
4. **In phrases and TABLEs** a fade does nothing. It isn't offered in a TABLE.
5. **A faded sound under a new note** keeps its own pan and its own instrument's effects.
6. SAVE MOD writes a MOD's own E3x / EFx back (9.3's question): that is what it always did.
7. Every cell reader clears an unknown command's value with it (section 10).
