# NEW-024 — a 4-frame loop ending at END: what the originals do (research; nothing changed)

Instruction: independent review checkpoint 1, item 7 — research original Amiga Paula and ProTracker four-frame loop behaviour and
establish the expected behaviour separately for the heritage and clean playback models before proposing a correction.
**No code is changed.** Heritage playback: the owner decides (HERITAGE_DSP_POLICY).

## What Paula's Revenge does now

`Instrument::isLooped()` (Song.h:403) accepts a loop of **4 frames or more**. The voice (`Player::renderVoice`, Player.cpp:1809)
then requires `loopStart < re - 4` (`re` = END, normally the sample's end). A loop of exactly 4 frames that ends at END has
`loopStart == re - 4`, so it is **not looped: the sample plays once and stops**. Any 4-frame loop *not* touching END, and any loop of
5+ frames, loops. The same line serves all seven playback models (A500, A1200, A4000, CLEAN stepped, CLEAN interpolated, S950,
S1000). Found by `engine.all testSampleBoundaries` (231 / 231 cases as currently expected, this one recorded as "plays once").

## The originals

| Source | What it says | Consequence for a 4-byte (4-frame) loop |
|---|---|---|
| ProTracker / Noisetracker module format (Lars Hamre et al., `mod-form.txt`; aes.id.au copy) | repeat offset and length are in **words** (2 bytes); "Only loop if greater than 1" | a repeat length of 2 words = 4 bytes **loops**; 1 word (2 bytes) is the "no loop" convention |
| A. Pollak, *The MOD Format* | "The sample will loop if the repeat length is greater than 1 … i.e. if the loop is at least 4 bytes long" | the same: **4 bytes is the smallest real loop** |
| Amiga Hardware Reference Manual, audio DMA | "Each time the length counter reaches zero, both the location and length registers are reloaded with the same values to continue the audio output" | the hardware repeats whatever AUDxLEN (in words) holds — 2 words repeats as well as 2000; no minimum beyond 1 word |
| ProTracker player (via A. Michelle's port notes) | the loader turns a repeat length of 0 into 1 and clamps loops running past the sample end | a loop that *ends exactly at* the sample end is legal and kept |

A MOD sample is 8-bit, one byte per frame, so 4 bytes = 4 frames: in Paula's Revenge terms, `loopLength == 4` at the end of the sample.

## Expected behaviour, by playback model

| Model | Expected | Basis | Current |
|---|---|---|---|
| **A500 / A1200 / A4000** (heritage Amiga) | **loops** (a 4-frame buzz at the note's pitch: the chip-MOD idiom of tiny loops) | MOD format + Paula hardware above | plays once — **differs from the original** |
| **CLEAN stepped / CLEAN interpolated** | **loops** — the clean models play the same instrument data with modern interpolation; they don't define loops differently, and every tracker following the MOD rule (loop length ≥ 2 words) loops it | consistency with the file's meaning | plays once |
| **S950 / S1000** (heritage Akai) | **not established.** Akai samplers set loops by AT and LENGTH in samples; no published minimum loop length was found (the S950 manual's loop page gives the default, 2000, not a minimum). Paula's Revenge's Akai models are playback-character profiles (12-bit / 16-bit, their interpolation) applied to the same instrument data, not Akai's loop editor, so the instrument's loop meaning (the MOD rule) is the reasonable default | no primary source for a minimum | plays once |

## Proposal (for the owner; not applied)

Change Player.cpp:1809 from `in.loopStart < re - 4` to `in.loopStart <= re - 4` for every model: a loop of 4 frames or more,
cut at END, loops. Effects:

- Only instruments whose loop is exactly 4 frames long *and* ends exactly at END change: they loop instead of playing once (as on an
  Amiga). Nothing else moves.
- **Trial (2 Dec 2026, applied to a build only, then reverted):** `heritage.baseline` 152 / 152 unchanged; in
  `testSampleBoundaries` exactly the two NEW-024 cases (plain and reversed) change, in all seven models (14 runs), from "plays once" to
  "sustains"; every other boundary case as before (`evidence/reliability_beta2_2026-12-02/new024_trial.txt`). If applied, those two
  expectations change with it.
- The S950 / S1000 rows follow the instrument's loop meaning; if the owner wants Akai to differ, that is a separate, profile-specific
  rule.

Decision needed: **apply to all seven models / apply to the Amiga and CLEAN models only / leave as is.**

Sources: `mod-form.txt` (fileformat.info, aes.id.au), A. Pollak *The MOD Format* (pollak.thebe.de), Amiga Hardware Reference Manual
(Developer CD 2.1, audio DMA chapter), A. Michelle *ProTracker* port notes (github.com/andremichelle/ProTracker), Akai S950 Operator's
Manual p. 28 (manualslib).
