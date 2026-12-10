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
