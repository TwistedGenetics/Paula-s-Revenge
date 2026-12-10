# PR-AUD-001 — audio reliability architecture: the song the audio thread plays (draft for independent review)

10 December 2026 (Beta 3.1, after checkpoint 5). Written by engineering (Claude) in answer to the Checkpoint 5 review,
section 12. **A design only.** Nothing in `Source/` changes for it, nothing is integrated, and it is kept apart from the
Beta 3.1 owner-testing build. The try-lock (scheme B) stays rejected. The prototype and its results are in
`PR_AUD_001_PROTOTYPE.md`; this document designs the edit queue for the real song structure, which the prototype did not
cover.

## 1. Today, in one paragraph

The song (`prv::Song`, `Source/engine/Song.h`) is one mutable object. The message thread changes it inside
`PaulaProcessor::withLock` (a spin lock), at **294 call sites in 28 files**. The audio thread takes the same lock for every
block, and the player reads the song through a `const Song*`. The audio waits whenever the message thread holds the lock,
and for as long as the operating system keeps the holder off a processor (18 ms in the Beta 3 soak; NEW-026's waits of up
to 110 ms on the Windows runner). Shortening holds cannot remove such waits; only taking the lock off the audio path can.

Sizes that matter below: a block is 256 rows × 16 tracks × 6-byte cells, about **24 KB**. There are up to 256 blocks and
63 instruments, and sample data can run to tens of megabytes.

## 2. The proposal: published song versions (copy on write), with a hand-back queue

Scheme C in the prototype applies edits on the audio thread, one entry at a time. For the real song that would mean
growing vectors and copying sample data on the audio thread, which is not allowed. It would also leave a user action
heard half-applied whenever it arrives as several entries. The proposal keeps scheme C's non-blocking hand-over, but what
crosses between the threads is **a complete version of the song**, never an edit.

```
message thread                                   audio thread
--------------                                   ------------
editable model (today's Song, as now)
  │ one user action = one transaction
  ▼
build SongVersion N  (shares every unchanged part with N-1)
  │
  └─► old = slot.exchange(N) ──────────────────►  block start: v = slot.exchange(null)
      (old != null: never taken; retire it)        if v != null: adopt v, hand current back
                                                   play the block from v (read-only)
  ◄── retired.push(N-1) ◄──────────────────────   (nothing on the audio thread reads N-1 after this)
free it (and its unshared parts)
```

### 2.1 What a version holds

| Part | Representation | Shared between versions |
|---|---|---|
| Header: tempo, speed, track count, names, sequence, sections, options | copied by value (a few KB) | no |
| Each block: rows and automation lanes | `const BlockData*` | yes; a block that is edited is copied (24 KB) |
| Each instrument's parameters: volume, envelopes, tables, phrases, slices, plug-in key | copied by value per instrument | no (small) |
| Each instrument's sample data (`data`, `dataR`, the stretch source) | `const SampleData*`, immutable once built | yes; a new recording, edit or load makes a new one |
| Mixer and automation targets | copied by value | no |
| Plug-in state blobs | not read by the audio thread (the plug-in instances own their live state) | — |

Every object in a version is **immutable once published**. The audio thread never writes to one. Its own state (voices,
tails, sequencer position, effect memories) stays in `Player`, the mixer engine and the effects, as now.

### 2.2 Ownership and reclamation

- **Only the message thread allocates or frees song data.** The audio thread holds raw pointers and owns nothing.
  In particular, no `std::shared_ptr` count is decremented on the audio thread, because the last decrement would free.
- **The audio reads only the version it adopted at the start of the block.** Voices and tails keep indices
  (instrument, block, row), not pointers into a version, and read through the current version, as they read through
  `song` today. A sample replaced while a note sounds therefore behaves as it does now: the note reads the new data from
  the next block. Keeping the old sample sounding instead would need per-voice protection of sample data (hazard
  pointers); that is an open question below, not part of the proposal.
- **Hand-back at adoption.** When the audio adopts version N it pushes N-1 onto the hand-back queue. Nothing on the
  audio thread reads N-1 after that point. The audit in section 4 step 1 must confirm that `Player` caches no pointer
  into song data across blocks.
- **Hand-back queue.** A fixed single-producer, single-consumer ring of 64 entries. The audio adopts at most one version
  a block, and only the message thread publishes. The message thread drains the ring before it publishes and publishes
  only when the ring has room, so the audio's push always succeeds. Once drained, the message thread frees each version
  it got back, together with every part that no other version or undo step still refers to.
- **The publication slot** holds one version. The audio takes it with an atomic exchange (leaving it empty), and the
  message thread publishes with an atomic exchange too. If that exchange returns a version, the audio never took it, so
  the message thread retires it itself.

### 2.3 The review's list

| Requirement (review s12) | In this design |
|---|---|
| Immutable or safely owned audio-thread data | Versions are immutable; audio-private state stays in `Player` and the mixer engine |
| Complete atomic user-edit transactions | One user action builds one version, published by one atomic exchange. A paste, a transpose of a selection or an undo of either is heard whole or not at all. The prototype's finding (streams of single edits are heard partly applied) cannot arise |
| Undo and redo | A history step keeps the version (or the parts) it restores. Undo publishes it again. Sharing keeps memory small: an edit to one block costs 24 KB, and sample data is never duplicated by an undo step |
| Pattern and block editing | Copy on write per block: copy the block, edit the copy, publish. Typing a note is one 24 KB copy on the message thread |
| Song replacement | Load or build the new song **outside any lock** (on the message thread or a worker), publish it with a "replaced" flag, and the player stops its voices at that block start, as `replaceSong` does now. The old song and its whole undo history are freed on the message thread afterwards, with nothing for the audio to wait on |
| Instrument and sample lifetime | Immutable `SampleData`, freed by the message thread once no version or undo step refers to it. The audio holds no version older than the current one (2.2) |
| Queue saturation | The publication slot cannot saturate: a newer version replaces an unadopted one, which the message thread retires itself. The hand-back ring always has room for the audio's push. When it is full, the **message thread** holds its next version back until it has drained the ring (2.2); the audio never waits |
| Burst editing | Coalesced by construction. The audio adopts the newest complete version at each block, and intermediate versions are never heard partly |
| Edit application latency | Heard at the next block start: one block, as in the prototype (2.9 ms at 128 samples, 44.1 kHz) |
| Safe reclamation of old objects | Hand-back at adoption (2.2). Nothing is freed while the audio can read it: the audio reads only its current version |
| Shutdown and project loading | Shutdown: the audio callback is stopped first, then the message thread frees every version. Loading is song replacement (above) |
| Error recovery | Publication is all or nothing: a load or edit that fails never publishes, and the audio keeps the last good version. In debug builds a version is checked for consistency before it is published (block indices, sequence range, sample lengths against loop points). If the message thread stalls, nothing is published and the audio carries on with the version it has |
| No blocking locks or allocation on the audio thread | Adoption is an atomic exchange. The hand-back is a lock-free push into fixed storage. Neither allocates |
| No skipped sequencer processing | The audio always has a complete version to play. Nothing is skipped (unlike the rejected try-lock) |

### 2.4 What stays as it is

- Parameters that move continuously (a fader being dragged): these become a new version at most once a block, or stay as
  atomics where they are atomics today. Either way the audio reads a consistent value.
- Plug-in instances: hosted and called as now. Their own thread-safety is the plug-in format's contract, not the song's.
- MIDI and recording input from the audio thread to the message thread already go through fixed FIFOs
  (`midiFifo` in `PluginProcessor`). The audit in step 1 below must confirm that the audio thread writes nothing into the song.

## 3. NEW-026

Opening a song is the case where this design matters most. Under it the message thread builds the new song and frees the
old one, with its undo history, while holding nothing the audio waits for. That makes **both** of NEW-026's candidate
causes harmless to the audio:
- the message thread failing to catch a lock that the audio takes every block;
- the cost of freeing the history.

This is **not** a reason to stop investigating NEW-026. Its cause still has to be shown (the diagnostic and the new paced
measurement run in the next scheduled native build). Beta 3.1 itself ships with the lock.

## 4. Migration, if the reviewer and the owner approve the design

Each step is separately reviewable. Each must leave the 152 heritage renders bit-identical and the lock profile no worse.

1. **Audit** the audio thread's writes to song data, if there are any (recording, automation write, live edits). Each one
   becomes a FIFO message to the message thread.
2. **Introduce the version types and the publish and hand-back mechanism.** At first the audio reads the version inside
   the existing lock, so no behaviour changes.
3. **Move the readers** (`Player`, the mixer engine, automation) from `const Song*` to the version.
4. **Move the writers by category:** pattern and block edits; instrument parameters; sample data (record, edit, load,
   stretch); mixer; automation; structural changes (track count, block length, sequence); song replacement. The 294
   `withLock` sites are counted per category before this starts.
5. **Remove the lock from the audio path.** The message thread may still use it among its own workers.

Measurements at each step:
- the edit-queue prototype's own figures (longest audio wait, half-applied edits, latency, reads after free, audio
  allocations), extended with a scheme D: versions as above;
- the lock profile and the aud018 study, natively;
- a run on the owner's Mac with real-time priority.

## 5. Open questions for the reviewer

1. Versions with copy on write (this document) or per-edit application on the audio thread (prototype scheme C). This
   document recommends versions, for the reasons in section 2.
2. Sounding notes follow a replaced sample, as now (2.2), or keep the old sample until they end? The second needs
   per-voice protection of sample data (one hazard slot per voice and tail, 84 in all) and changes behaviour.
3. Whether undo steps should keep whole versions (simplest) or only the parts they change (less memory with many large
   samples).
4. Where the prototype's scheme D should be measured before step 2, and on which machines.

## 6. Staged migration specification and acceptance criteria (checkpoint 7 review s17; for independent review)

Nothing here is approved, and nothing in `Source/` changes for it. The try-lock stays rejected. A stage starts only after the
design (sections 2–5) and that stage are approved. Every stage ends with the **standing gates**: the 152 heritage renders
bit-identical; the engine, processor, journey and GUI suites passing on macOS ARM64 and Windows x64; the lock profile and the
aud018 study no worse than the stage before (same runner image, three runs, medians compared).

**Rules that hold at every stage** (they make the review's concerns measurable):
- **Reference counting.** Only the message thread changes a count or destroys a version, a block or a `SampleData`. The audio
  thread holds `const` raw pointers to the version it adopted, never a `shared_ptr`. Debug builds count destructor calls per
  thread: an audio-thread destruction fails the build's soak test.
- **No hidden allocation on the audio thread.** The test builds' allocation hook (as in the edit-queue prototype) counts
  `new` / `malloc` on the audio thread: 0 is the criterion, over every soak.
- **No unbounded retry loops.** The audio thread's part is one atomic exchange (adopt) and one push into a ring that always has
  room (hand-back): no compare-and-swap loop, no wait. The message thread may wait for room in the ring; the audio never does.
- **No partial song state.** A version is published whole or not at all; a failed load or edit publishes nothing.

| Stage | Scope | Acceptance criteria (each measured, natively where marked) |
|---|---|---|
| 0. Measure the design | The edit-queue prototype gains scheme D (versions); no product code | Prototype, macOS ARM64 and Windows x64: longest audio wait 0 ms (no lock); half-applied edits 0 of 10 000 bursts; reads after free 0 (AddressSanitizer); audio-thread allocations 0; an edit heard within one block (2.9 ms at 128 samples, 44.1 kHz) |
| 1. Audit | Every audio-thread write to song data (recording, automation write, live edits) listed with file and line, each assigned a FIFO message; the 294 `withLock` sites counted per writer category | The list is complete (reviewed against a scan of `Player` and the mixer engine for non-const song access); no code change, so the standing gates hold trivially |
| 2. Versions inside the lock | Version types, publication slot, 64-entry hand-back ring; the audio still reads inside today's lock | Output bit-identical in every suite; audio-thread allocations 0 and destructions 0 over a 10-minute playback soak with editing; steady-state memory overhead at most one version beyond today (RSS measured on the 2 GB reference project; delta reported) |
| 3. Readers move | `Player`, the mixer engine and automation read the adopted version | As stage 2, plus: song replaced every 100 ms for 10 minutes while playing, under AddressSanitizer: 0 reads after free; ThreadSanitizer clean on adoption and hand-back; worst-case callback time (p99 and maximum, native, 48 kHz / 128 samples) within 5 % of stage 2 |
| 4. Writers move, one category at a time | Pattern and block edits; instrument parameters; sample data; mixer; automation; structure (tracks, block length, sequence); song replacement | Per category: 10 000 randomized edits during playback, each rendered output equal to "all before" or "all after" (0 partial); undo then redo bit-identical to the edit; memory per typed note at most one block copy (24 KB) plus bookkeeping, and the undo history's memory reported; **project loading during playback**: no audio wait over 1 ms and no driver dropouts at 128 samples / 48 kHz on the native runners (NEW-026's paced study) |
| 5. Lock leaves the audio path | The audio callback takes no lock | Lock audit (PR-QA-002): 0 audio-thread acquisitions; queue saturation: 10 000 versions published in 1 s while playing, audio never waits, ring occupancy logged, the message thread's hold-back counted; **shutdown**: audio stopped first, then every version freed, LeakSanitizer clean over 1 000 open / close cycles; worst-case processing latency (maximum callback time, native, 44.1 to 192 kHz, 32 to 512 samples) no worse than today; the owner's Mac with real-time priority: no dropouts in a 30-minute session with editing |

**Regression compatibility.** Song files, undo behaviour as the user sees it, and the sound of every song are unchanged at every
stage; the file format does not change for this work.

**Order with other work.** NEW-026's diagnostics stay in the builds until the stage 4 song-replacement criteria are met
natively; PF-007 and PF-023 do not depend on this work and are not held by it.

## 7. Checkpoint 8: stage 0 measured, stage 1 first pass, the stages against the review's ten points (checkpoint 7 review s7)

Isolated prototyping and source auditing only (review s7). No production code changed for it, and no stage beyond 0 and 1
has started. NEW-026 stays open.

### 7.1 Stage 0: scheme D measured (`Tests/prototypes/VersionPrototype.cpp`, stand-alone)

Evidence: `evidence/beta3_1_cp8_2026-12-10/version_prototype_{linux,asan,tsan}.txt`. The design of section 2 as a model: immutable versions; copy on write per block; sample data shared until replaced;
reference counts that only the message thread touches; publication by one exchange into a one-entry slot; a fixed
64-entry hand-back ring; undo / redo steps that hold the parts they restore; song replacement built on the message thread.
The load: random transactions, of which 15 % are three-block pastes, with bursts of 3 000 back to back and song
replacements; one busy thread per processor; an audio thread paced at 128 samples / 44.1 kHz.

| Check (s6 stage 0) | Linux, 2 CPUs, 8 s | AddressSanitizer, 6 s | ThreadSanitizer, 6 s |
|---|---|---|---|
| Versions published / adopted (the rest replaced in the slot, coalesced) | 46 118 / 2 276 | 38 805 / 1 672 | 35 014 / 1 449 |
| Longest audio adoption (exchange + push); waits | 14.0 µs (0.5 µs in an earlier run: the figure includes the thread being pre-empted inside the timed window); none (no lock, no retry loop) | 76.6 µs (instrumented) | 32.9 µs (instrumented); no data race reported |
| Partially applied transactions heard (three-block pastes: 9 655 / 6 458 / 6 332) | 0 | 0 | 0 |
| Reads after free | 0 | 0 (no ASan report) | — |
| Audio-thread allocations / destructions | 0 / 0 | 0 / 0 | 0 / 0 |
| Ring full on the audio's push | 0 | 0 | 0 |
| The audio's final song equals the message thread's after undo, redo and 165 replacements | yes | yes | yes |
| Objects alive after shutdown (audio stopped first) | 0 | 0 | 0 |
| Edit heard within one block | worst 1.33 blocks: 30 of 2 276 adoptions later than one block, all from the audio thread itself being pre-empted (no real-time priority here, every processor busy) | worst 1.35 | worst 1.39 |

Not done: the native runs (macOS ARM64, Windows x64) that s6 asks for. The prototype is not in ctest and nothing builds it
on CI; running it natively needs a build whose scope is approved (proposed for Test Build 3's profile run, s17 of the
checkpoint 8 report).

### 7.2 Stage 1: audit, first pass (read at checkpoint 8)

- **Audio-thread writes to song data: none found.** `Player` holds `const Song*`. `processChunk` reads `cvSources`,
  `instruments` and `cvDelayMs` and calls `songPositionAt` (reads). Recording goes to the recorder's own buffers and
  reaches the song on the message thread. REC AUTO is the editor's timer (`PaulaEditor::recordAutomation`). MIDI input
  reaches the pattern through `midiFifo`.
- **One write through the player's read-only view, on the message thread:** `Player::previewTable` (Player.cpp, the two
  `const_cast<Instrument&>` lines) switches the instrument's `table.on` on and back around `triggerNote`, called under the
  lock from `TablePage.cpp:159`. Under versions it would write into a published, immutable version. It must become a
  per-voice flag before stage 2.
- **`withLock` call sites: 297 in 30 files** (299 occurrences, less the declaration and one comment). Checkpoint 7 counted
  294 in 28. Per file: PatternEditor 46, PluginEditor 37, Panels 29, BreakPage 18, MixerPage 17, EnginePage 14,
  PluginProcessor 14, SampleEditor 13, SynthPage 11, MidiOutPage 11, AutomationPanel 11, ParamsPage 8, LivePage 8,
  CvPage 8, ChordsPage 8, EqGraph 7, PhraseView 6, SamplePage 5, History 5, SampleBrowser 4, SeqEditor 3, ModPage 3,
  UtilityStrip.h 2, TablePage 2, AkaiPanel 2, and one each in RadioPage, NotesPanel, LanePads, InstrumentFx.h and
  ArrangePage. The per-category count (pattern, instrument, sample, mixer, automation, structure, replacement) still needs
  each site read: it is the rest of stage 1.

### 7.3 Stages 0–5 against the review's ten points

| Point (review s7) | Where the design meets it | Stage that proves it | Open |
|---|---|---|---|
| Immutable published song states | s2.1: every part of a version immutable once published; audio-private state stays in `Player` | 0 (prototype), 2–3 | `previewTable`'s write (7.2) |
| Atomic publication | One exchange into a one-entry slot; a displaced version is retired by the message thread | 0, 5 (10 000 versions in 1 s) | — |
| Safe object ownership | Only the message thread changes counts or destroys; the audio holds `const` raw pointers | 0 (0 audio destructions), 2 (debug destructor count) | — |
| Bounded memory usage | Versions alive: current + slot + ring (≤ 66); parts shared; undo steps hold parts, not copies | 0 (at most 3 versions alive), 2 (RSS delta on the 2 GB project) | an undo history limit for large samples (s5 question 3) |
| Deterministic editing transactions | One user action = one version; heard whole or not at all | 0 (0 torn of 9 650 pastes), 4 (10 000 randomized edits a category) | — |
| Undo and redo | History steps hold the parts they restore; undo publishes them again | 0 (final song equal), 4 (undo + redo bit-identical) | — |
| Safe project replacement | Built outside any lock; old song and history freed on the message thread | 0 (165 replacements), 3 (every 100 ms for 10 minutes, ASan), 4 (no wait over 1 ms natively) | NEW-026's cause still to be shown |
| Deferred reclamation | Hand-back at adoption; the message thread drains and frees | 0, 3 (ASan, TSan) | — |
| No audio-thread destruction | As ownership; counted per thread | 0 (0), every stage's soak | — |
| No unbounded retries | The audio's part is one exchange and one push into a ring that always has room; only the message thread may wait | 0 (ring never full), 5 (saturation) | — |

Recommendation for review: the design meets the ten points in the model; the next decisions are the reviewer's and the
owner's (s5's questions, and whether stage 2 may start). Nothing here is a reason to begin the production migration.

## 8. Checkpoint 9: stage 1's per-category count, the `previewTable` alternative (Checkpoint 8 review s16)

Stage 0 is **not** fully accepted (review s16: the one-block adoption target was missed under contention); its native
validation rides Test Build 3. Nothing here migrates production code.

### 8.1 Stage 1: the 297 `withLock` sites by category

`tools/lock_categories.py` (new, read-only) puts every `withLock` body in Source/ in the categories the versions are built
from, by the data it names. The working sheet, one row per site:
`evidence/beta3_1_cp9_2026-12-10/pr_aud_001_stage1_withlock_categories.md`.

| Category | Sites (primary) | Sites naming it | What a version needs |
|---|---|---|---|
| Pattern (blocks, cells, lines) | 56 | 57 | a new block part per edit; undo holds the old block |
| Instrument (settings, tables, built-in synth state) | 56 | 76 | a new instrument part; the largest group with sample data |
| Mixer (strips, inserts, sends, EQ, track pan, the vintage stage) | 40 | 48 | a new mixer part; EQ edits are frequent and small (drags merge) |
| Structure (sequence, sections, tempo, chords, phrases, CV settings) | 29 | 40 | a new song-level part |
| Sample (sample data, loops, slices, stretch) | 25 | 25 | shared sample buffers: only the changed instrument's buffer is new |
| Automation (lanes, points, curves) | 8 | 11 | a new lane part |
| Player only (notes, play / stop, queueing; no song data) | 79 | 103 | not a song edit: a command to the audio thread (a queue), not a version |
| Devices (MIDI / CV out, hosted plug-ins) | 3 | 10 | not a song edit: stays a message-thread call, outside any version |
| Read-only (a save, an export, a copy taken under the lock) | 1 | 2 | reads the current version: no lock needed under versions |
| Whole-song replacement | 0 | 0 | not a `withLock` site: `replaceSong` / `exchangeSong`'s ScopedLock swap (PluginProcessor.cpp:277, :303) |

How it was checked: a random 20 of the 297 read by hand, 20 placed correctly. It is mechanical (names, not proven
writes), so a site naming several kinds of data counts once, under the first category in the table's order. Findings for
the design:

- **Player-only sites are the largest group (79).** They don't change the song, so they don't need versions. They need
  a bounded command queue from the message thread to the audio thread, as MIDI input already has (`midiFifo`). That is
  an addition to stage 2's scope, for review. It is not a change to the design's ten points.
- **62 sites name more than one category.** The commonest pairs are an instrument with its sample data (17), an
  instrument with the player told to stop its notes (9), and an instrument with its MIDI / CV device (6). One user action must still publish one version (s7.3, "deterministic transactions"), so
  such a site builds its parts together and publishes once.
- **No site writes song data from the audio thread** (confirmed again: every site is a message-thread lambda).

### 8.2 `Player::previewTable`: the alternative, prepared (not applied)

Today the TABLE page's preview switches the instrument's `table.on` on, triggers the note and switches it back (the two
`const_cast<Instrument&>` lines, message thread, under the lock). Under versions that would write into an immutable
published song. The alternative gives the note itself the information: `triggerNote` gains `bool ownTable = false`, and the
preview passes `true`. The note then plays its own instrument's table whenever the table has rows, whether the switch is on or
not, which is exactly what the switched-on `tableSource` returned for the preview's plain cell. The song is never written. Every other caller
passes nothing and is unchanged.

`proposals/PR_AUD_001_previewTable.patch` (Player.h, Player.cpp, and a test in EngineTest.cpp: the preview renders
identically with the table switched on or off, and the switch is untouched). At checkpoint 9 it was applied to the working
copy, built and tested, then taken out again:
- the engine suite passes, including the new check;
- the 152 heritage renders are unchanged (0 changed, largest difference 0).

**Not applied to the branch:** it goes to the reviewer first, and lands before stage 2.
