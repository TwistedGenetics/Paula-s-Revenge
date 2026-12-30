# OctaMED-authentic playback — engineering review of DSP-Lab's round 13 model (preparation only)

10 December 2026 (Beta 3.1, after checkpoint 5). Written by engineering (Claude) in answer to the Checkpoint 5 review,
section 9. **Nothing in the product changes.** The A500 model and 8CH GRIT stay exactly as they are, and so do existing
projects and the 152 heritage renders. Any OctaMED-authentic option would be separate, and would need historical
verification, listening comparisons and the owner's approval first. The Heritage DSP Protection Policy applies.

Source: DSP-Lab `docs/OCTAMED_SPLIT_CHANNEL_RESEARCH_R13.md`, `scripts/research/octamed_split_model.py` and
`results/research/octamed_r13/` (round 13, read only).

## 1. DSP-Lab's findings, checked against the product's code

The product's GRIT is in `Source/engine/Player.cpp`: the `grit()` helper (halve, round to 8 bits, double) and two mixing
paths, the mixer path and the plain path.

| Finding (DSP-Lab) | What the product's code does | Agrees? |
|---|---|---|
| OctaMED mixes nothing in 4-channel mode | Every track is gritted. In a 4-track song the pairs' partners do not exist, and each track is gritted on its own (the `b >= nt` branch in the mixer path). The plain path does the same with an empty partner | **Yes**: the product applies GRIT where OctaMED would not |
| In 5–8 channel modes only the pairs the track count implies are split | The pairs are (1+5, 2+6, 3+7, 4+8). An unpaired track is still gritted alone, where OctaMED plays it unsplit through DMA | **Yes** (same difference as above) |
| One volume register per pair, applied by Paula after the mix | The track's volume is in its signal **before** `grit()` rounds it | **Yes**: this is the low-volume loss DSP-Lab measured (4 to 8.5 dB of SER per halving; a sub at volume 16 lost) |
| The pair is mixed at the mixing rate (15 768 Hz, or 28 867 Hz HQ) with no interpolation | GRIT runs at the host rate, sample by sample. There is no mixing rate | **Yes** |
| Quantised before stereo separation (each Paula channel is hard-panned) | The pair is rounded after `sidePan()`, so with stereo separation below 1 each side holds some of both channels. At separation 1 it is equivalent | **Partly**: they match only at full separation |
| Samples halved on load in split mode | `grit()` halves the pair's sum, then rounds once, then doubles. DSP-Lab's model floors each track's halving separately ([A], an assumption) | Different roundings; neither is verified against hardware |
| Pairs beyond 8 tracks | The product continues the pattern (9+13, 10+14 …). OctaMED has no such channels | Extension, not authentic (expected) |

Engineering's view: DSP-Lab's description of what GRIT does is **accurate for the product's code**, and the differences
it lists are real. Whether they are heard is for listening.

## 2. What an OctaMED-authentic option would need in the engine (not proposed for implementation yet)

- **A separate option, never a change to GRIT.** For example, a third value of the 8-channel mode: OFF / 8CH GRIT /
  OCTAMED SPLIT. It must be stored so that every existing song keeps GRIT or OFF exactly as it has it. A new option saved
  in a song means a song-format version, coordinated with PF-007's v40, and the same rule applies: only songs that use it
  are written in the newer format.
- **Per-pair mixing before stereo.** The split pair is rendered at the mixing rate, as zero-order holds with no
  interpolation, then decimated to the host rate. That is a new resampler stage for the split channels only. Unsplit
  channels stay on today's path.
- **Track count decides the split.** No split at four tracks or fewer. In 5–8 track songs only the implied pairs are
  split. Beyond 8 tracks there is no authentic behaviour, so the option would be unavailable (or fall back, documented).
- **Volume after the mix,** one register per pair. Authentic behaviour changes the music of a song that sets different
  volumes on the two tracks of a pair, so it needs the owner's decision (section 3).
- **8-bit only.** 16-bit samples played through the option are an extension, not authentic, and would be labelled so.
- **Cost:** two extra resampling stages per pair, at most four pairs. Small against the voices. Not measured.

## 3. Decisions and evidence needed first

1. **Owner:** pursue an OctaMED-authentic option as a separate experiment at all? 8CH GRIT stays either way.
2. **Owner:** shared volume per pair (authentic, changes existing music), or per-track volume as a documented departure.
3. **Historical verification:**
   - the Soundstudio manual's mixing page, read in full (DSP-Lab saw it only through search indexing);
   - PAL or NTSC rates (15 625 / 28 604 Hz against 15 768 / 28 867 Hz);
   - the mixer's rounding and interpolation, which only hardware recordings or a reference emulator can settle;
   - the track sides in the V4 table (DSP-Lab's reading is unverified).
   Heritage policy: "Do not alter heritage algorithms based solely on secondary historical descriptions". That applies
   to a new option too: not built on secondary text alone.
4. **Listening comparisons** of GRIT against the model, on the owner's material, at low volumes and an octave up, where
   the measured differences are largest.

Engineering prepares nothing in `Source/` until 1–3 are answered.

## 4. PW.13: evidence added (29 Dec 2026; still nothing in `Source/`)

| Question | Now | Source |
|---|---|---|
| Mixing rates | **Settled.** 15,768 and 28,867 Hz are an NTSC Amiga's clock (3,579,545 / 227 and / 124). The same periods on a **PAL** Amiga (3,546,895 Hz) give **15,625** and **28,604 Hz**, which is what a UK machine played | Soundstudio documentation (as indexed), arithmetic |
| HQ | 5-8 channel mode at the higher rate, about twice the processor load; 7-8 channels asked for a 68020 | OctaMED V5 manual |
| Volume of a pair | One hardware volume per split channel; independent volumes came only with Soundstudio's Mix mode | Soundstudio documentation, V4 / V5 manuals, secondary accounts |
| How many channels split | 5 tracks: one; 8 tracks: all four | V4 manual |
| Sample depth in split channels | halved samples: 7 bits each | Soundstudio documentation |
| Tempo | with split channels the primary tempo only runs 1-10; the buffer length changes with it | V5 manual |
| **Which tracks pair, and on which side** | **Open** | the V4 table is unverified |
| **The mixer's rounding** | **Open** | needs a recording or a reference emulator |

Some pages (Aminet mirrors, forums) refuse automated access and were not read. **Next, in order:** DSP-Lab checks the model at the PAL rates and settles the two open lines; the owner
chooses a shared volume per pair (as the original) or one per track (a departure, said so); then engineering builds the option beside GRIT. No claim of authenticity before that.
