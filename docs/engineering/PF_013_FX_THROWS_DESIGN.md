# PF-013 — reverb and delay throws: design for review (checkpoint 11, 11 December 2026)

**Status: design only.** Nothing here is implemented, approved or scheduled. PF-013 stays *Triaged* in the feedback
register. The Test Build 3 independent review asked for PF-013's design to be prioritised; this is that design, for the
independent review and then the owner. Every statement about today's behaviour was read in the source at `b3.1/checkpoint-7`
(checkpoint 11); the files are named.

## 1. The request (as handed over, 8 Dec 2026; the owner's own wording was not passed on)

Additional reverb and delay FX commands. Preserve DUB THROW. A dedicated reverb throw. Another delay type, stereo
ping-pong proposed, pending design approval. Real-time FX editing. Preserve effect tails and command compatibility.
Review return routing and command-character availability before implementation. Depends on PF-012.

## 2. What exists today

| Part | Behaviour (source) |
|---|---|
| DUB THROW `!xy` | x (1–F): the track goes into **return B** at x/15, **pre-fader**, on top of its own SEND B, for y lines (0: until its next note). `!0y`: return B's echo feedback ridden to 0.35 + 0.6·y/15 (`!00`: back to its own). `Player.cpp:1655-1661`, `dubLine` closes it (`Player.cpp:1583`). |
| The throw in the mixer | One level per track, `throwTo[track]`, faded in and out over a few ms (no click); `dubEver` remembers that a throw was used. `Mixer.h:48-51`. |
| Returns | **Two** (`kReturns = 2`, `MixerTypes.h:19`), three inserts each. A new song has **A = reverb, B = delay**, silent until something is sent (`MixerTypes.h:196`). `setUpDub()` makes return B a dub echo (DUB DELAY, then SPRING) only if it is still as a new song has it. |
| Delay types | DELAY, DUB DELAY, BBD DELAY, TAPE ECHO, MULTI-TAP, GRAIN DELAY (`MixerTypes.h:41-44`). **DELAY already has a PING switch** (its fifth control): the input, summed to mono, goes in on the left and the repeats bounce between the sides (`Effects.cpp:156-176`). |
| Effect types in a file | Stored as a number; a number the reader does not know loads as **no effect** (`SongFile.cpp:84`). An older build would silently drop a new type. |
| Command characters | In use: `0`–`F`, `G`–`Z` (every letter), `#` CHORD, `?` CONDITION, `@` PHRASE, `!` DUB THROW, `$` TABLE; `>` (HOP) in TABLE rows only (`Song.h:38-46`; `kNumCommands = 42`, codes 0–41). PF-007's proposal reserves **code 42, shown `~`**, for "PT legacy" (`PF_007_FADE_COMMAND_SPEC.md` s9.3). Free printable characters: `%` `&` `*` `+` `=` `<` `^`. |
| An unknown command in a file | Cleared to no command (`SongFile.cpp:811-812, 1352-1353`); PF-007 s10 asks that its parameter be cleared with it everywhere (the arpeggio risk). |

## 3. Proposed design

### 3.1 REVERB THROW `&xy` (new command, code 43)

- `&xy`: the track goes into **return A** at x/15, pre-fader, for y lines (0: until its next note) — DUB THROW's rules
  exactly, on the other return. The same fade in and out, so no click.
- `&0y`: **proposed reserved in the first version** (no effect, shown as written). Options for later, for the review: ride the
  reverb's decay (only where return A's first insert has one: REVERB, VAST, SPACE, ROOMS, SPRING; each names it
  differently), or a "freeze" hold. Engineering recommends leaving it reserved until the owner picks one.
- **DUB THROW unchanged**: `!xy` keeps return B, its fade and its feedback ride, bit for bit (a regression render of a song
  with `!` commands before and after).
- Mixer: the throw level becomes one per track **per return** (`throwTo[kReturns][kMixTracks]`); DUB THROW writes index 1,
  REVERB THROW index 0. A "verb ready" helper, like `setUpDub`, gives return A a reverb only if it is still as a new song has
  it (it already is a reverb in a new song).
- Character: `&` recommended (free, reads as "and send"). Alternatives `%`, `*`. **Owner's choice.**

### 3.2 Stereo ping-pong delay

Two ways, for the review and the owner:

| | P1: the existing DELAY with PING (recommended first) | P2: a new PING-PONG type |
|---|---|---|
| What | A ready-made "PING-PONG" choice in the EFFECT menu that is DELAY with PING on | A new effect type: true stereo input (left into the left line, right into the right), adjustable spread, left / right time ratio |
| Files | Nothing new: older builds open it (it is a DELAY) | A new type number: older builds load it as no effect, so it needs the format gate (s3.4) |
| Sound | DELAY's: mono into the left, repeats bounce | Wider; keeps a stereo source's image |
| Cost | None | A new effect (two lines, as DELAY) |

**Where it lives.** With two returns, a ping-pong delay replaces what is on return B (the dub echo) or goes on a track's
own inserts. A **third return** would change the mixer, the mixer page and the file format; engineering does not
recommend it for PF-013. A delay throw into a ping-pong on return B is then DUB THROW itself (`!xy`) with return B set to
PING-PONG: no new command is needed for it.

### 3.3 Real-time FX editing and tails

- Editing the **command** in real time is PF-012's command window, already implemented: it edits a cell in place under the
  song lock, in either effect column, heard at the command's next trigger, one undo step. `&` joins its list (name, help
  text, the x / y fields) like `!`; nothing else is needed for it.
- Editing an effect's controls while it plays must not restart it: DELAY already glides its time (`smoothed`,
  `Effects.cpp:159`). Before any implementation: a test that edits TIME, FEEDBACK and MIX of each delay and reverb type
  while a throw's tail rings, and shows no reset (the tail continues) and no step larger than the tail's own.
- A throw that closes (its lines end, or its next note) fades the **send** only; the return goes on ringing. STOP,
  song changes and NEW-029's limiter question are unchanged by PF-013.
- Changing an effect's **type** necessarily restarts it; that stays as today.
- Mixer edits go through the existing lock (`withLock`); nothing in PF-013 adds a holder or work inside it.
  PR-AUD-001 is unaffected.

### 3.4 Files and compatibility

- `&` is a new command code: songs that use it are written in the **gated format** that PF-007 proposes (v40, with the
  warning before saving and the backup; PF-007 s9.3-9.4), and the unknown-command fix (PF-007 s10 item 1) comes first.
  PF-013 should **share PF-007's gate**, not add a second one. So PF-013 cannot ship before that gate is approved.
- P2 (a new effect type) needs the same gate; P1 needs none.
- SAVE MOD: `&` is not a ProTracker command; it is left out with the warning PF-007 s8.6 describes for its fades.
- Heritage: the throws act in the mixer after the voices; with no `&` in a song nothing changes a sample. The 152
  heritage renders stay identical (asserted).

### 3.5 Tests that come with an implementation

`&` opens and closes like `!` (lines, next note, the fade); `!` renders bit-identically before and after; both throws on
one track at once; a throw on every track; undo / redo of `&` cells; loading a v39 song (no change) and a v40 song; a
pre-v40 build refuses v40 (existing check); SAVE MOD warning; real-time edits during a tail (s3.3); heritage 152 / 152;
`profile.lockholds` shows no new lock holder.

## 4. Questions for the review and the owner

1. The character for REVERB THROW: `&` (recommended), `%` or `*`.
2. `&0y`: reserved in the first version (recommended), or a decay ride / freeze now.
3. Ping-pong: P1 (DELAY PING as a ready-made choice; no format change) first, P2 only if a stereo-input ping-pong is wanted.
4. No third return (recommended).
5. PF-013 shares PF-007's v40 gate and waits for it.
6. PF-012 (real-time FX command editing) is implemented; PF-013 depends on it only for editing `&` in the command window
   (s3.3), which it already supports. The dependency is met.

## 5. Risks

Format: a new command in a song makes it unreadable by Beta 1–3.1 builds (by design of the gate). Sound: none until a
song uses `&`. CPU: none for P1; P2 adds one effect where chosen. Real-time safety: the per-return throw adds one float per
track per return, read on the audio thread as `throwTo` is today.

## 6. As implemented (PW.9, 28 December 2026; the owner's brief of 27 December, s8 C)

REVERB THROW is **`%xy`** (code 43). The `&` proposed in 3.1 has been TABLE BANK since Test Build 4 (code 44), and `%` was this design's own alternative. Everything else is as 3.1: return A, x / 15,
pre-fader, y lines or to the next note, 4 ms in and out, `%0y` reserved. DUB THROW is unchanged (300 songs bit-identical to PW.8's engine, `!` among their commands). Songs that use it are v43 with a required
`RTHR` chunk. Ping-pong: P1 is in the FX library already (ECHO ... PING-PONG). No third return.

Ducking: while a REVERB THROW is open its track's send A counts as up. The editor's check of duck conflicts doesn't foresee it, as it does DUB THROW; the engine's own safety net covers that case (group ducks
left out, never doubled).
