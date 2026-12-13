# Twisted Tracker — Beta 3.1 Test Build 6, Phase 1: inventory and specifications (Paula's Revenge)

12 December 2026. Programme: **TABLE & FX modernisation** (TASK.md, WP1-WP15; registered as PF-028, owner FX feedback PG-027).
Branch `b3.1/checkpoint-7`, source as of `a34cb08` (= Test Build 5's corrected source `1093d1d` + docs). Written by engineering
(Claude) from the source; nothing here is independently verified. **Nothing in `Source/` changed in Phase 1.** Test Build 5
(`integration/beta-3.1-test-5r`, run 49026099317) and Test Builds 1-4 are untouched fallbacks.

Phase 1's deliverables (TASK.md "Development sequence"): s1 sequencer command audit and TABLE compatibility matrix (WP2), s2
TABLE execution and precedence (WP3), s3 built-in FX capability audit (WP5), s4 shared modulation architecture assessment
(WP6), s5 POLAR FX device standard (WP4 / WP8), s6 effect-upgrade reconciliation (WP7), s7 preset libraries (WP9-WP11), s8
compatibility risk assessment, **s9 decisions needed from the owner**, s10 what proceeds now.

---

## 1. Sequencer command audit and TABLE compatibility matrix (WP2)

Sources: the registry `Source/engine/Commands.cpp` `commandList()` (56 entries: 0-F, the E sub-commands, G-Z, `# @ $ & ! ?`),
the codes in `Source/engine/Song.h` (0-35, 36-41, 44; **42 reserved by PF-007, 43 by PF-013**, both unapproved: never used
here), the pattern paths `Player::applyRowCommand` (line start) and `Player::tickCommand` / `tickEffects` (every tick), and the
TABLE path `Player::applyTableRow` (a row's two FX columns, run once when the row lands).

**How a TABLE row runs today.** Row 0 is applied inside `triggerNote` with the note; then a row every SPEED ticks
(`stepTable`; SPEED 0 = a row a line). Each FX column goes through `applyTableRow::run`: a short whitelist calls the pattern's
`applyRowCommand` **once**; everything else hits `default: return` and does nothing. There is **no per-tick table state**:
a TABLE cannot run a command that works tick by tick (vibrato, slides, arpeggio, tremolo). The TABLE editor lets any command
be typed (`TablePage::typeKey` → `commandFromChar`) and shows "NOT USED IN A TABLE" for the inert ones (NEW-035); they are
saved with the song (**see NEW-044, s2.3**).

Classes (TASK.md WP2): **A** already supported · **B** directly compatible (the existing row path works unchanged) ·
**C** needs TABLE-specific execution semantics · **D** inappropriate for TABLE execution. Scope: V = the voice the table runs
on, T = the voice's track, I = the instrument, G = global.

| Code | Name | Pattern timing | Scope | TABLE today | Class | TB6 action |
|---|---|---|---|---|---|---|
| `0xy` | ARPEGGIO | every tick | V | inert | C | per-tick table lane (s2.2); arps by rows stay the primary way |
| `1xx` / `2xx` | SLIDE UP / DOWN | every tick | V | once a row (period step) | A | keep; optional per-tick mode only through the C lane (s2.2) |
| `3xx` | SLIDE TO NOTE | every tick | V | inert | C | glide to the row's NOTE (table target) at speed xx |
| `4xy` | VIBRATO | every tick | V | inert | C | per-tick table lane, own phase |
| `5xy` / `6xy` | SLIDE / VIBRATO + VOL | every tick | V | inert | C | per-tick table lane |
| `7xy` | TREMOLO | every tick | V | inert | C | per-tick table lane, own phase |
| `8xx` | PAN | line start | V | once a row | A | keep |
| `9xx` | SAMPLE OFFSET | at the note | V | RETRIGGER from xx×256 | A | keep (TABLE meaning documented) |
| `Axy` | VOLUME SLIDE | every tick | V | inert | C | per-tick table lane |
| `Bxx` | JUMP TO POSITION | line start | G | inert | D | song flow |
| `Cxx` | SET VOLUME | line start | V | once a row | A | keep |
| `Dxx` | NEXT BLOCK | line start | G | inert | D | pattern flow |
| `E0y` | LED FILTER | line start | G | inert | D | global output stage (heritage) |
| `E1y` / `E2y` | FINE SLIDE | line start | V | once a row | A | keep |
| `E4y` / `E7y` | VIBRATO / TREMOLO WAVE | line start | V | inert | B | enable with 4 / 7 (state only) |
| `E5y` | FINETUNE | at the note | V | inert | C | applies from the next (re)trigger |
| `E6y` | PATTERN LOOP | line start | G | inert | D | pattern flow (`>xy` is the table's loop) |
| `E8y` | COARSE PAN | line start | V | once a row | A | keep |
| `E9y` | RETRIGGER | every Y ticks | V | once, on the row | A | keep; repeat-every-Y via the C lane is a **new meaning** (s9 D1) |
| `EAy` / `EBy` | FINE VOLUME | line start | V | once a row | A | keep |
| `ECy` | NOTE CUT | at tick Y | V | cut on the row | A | keep; tick-Y via the C lane is a new meaning (D1) |
| `EDy` | NOTE DELAY | at tick Y | V | inert | C | delay the row's retrigger by Y ticks (≤ SPEED-1) |
| `EEy` | LINE DELAY | line start | G | inert | D | transport |
| `Fxx` | SPEED / TEMPO | line start | G | inert | D | transport |
| `Gxx` | GLIDE | at the note | V | inert | C | glide to the row's NOTE over xx ticks |
| `Hxx` `Lxx` `Wxx` `Qxx` | FILTER | line start | V (synth: I lanes) | once a row | A | keep; FX-parameter targets via WP12 |
| `Ixx` | TRANSPOSE | at the note | V | inert | D | the NOTE column already does this |
| `Jxx` / `Vxx` | AUTO B / A | line start | T | once a row (track voices only) | A | keep |
| `Kxx` | CHANCE | at the note | V | inert | C | the row's commands happen xx/FF of the time (deterministic RNG) |
| `Mxx` | MICRO-MOVE | at the note | V | inert | D | sub-tick timing of the incoming note (anti-click rule: never moves it) |
| `Nxx` | NOTE LENGTH | ticks | V | once a row | A | keep |
| `Oxx` | OVERDRIVE | line start | V (synth: mod wheel) | once a row | A | keep |
| `Pxx` | POSITION | at the note | V | RETRIGGER part-way | A | keep |
| `Rxy` | ROLL | every X ticks | V | once a row (NEW-034 guard) | A | keep |
| `Sxx` | SLICE | at the note | V | slice from here on | A | keep |
| `Txx` | MICRO-TUNE | line start | V | once a row | A | keep |
| `Uxx` | REVERSE | line start | V | once a row | A | keep |
| `Xxy` | RANDOMISE | line start | V | X1 / X2 only | A / C | X0 (note), X3 (start): C - apply at the row's retrigger |
| `Yxx` | KNOB GLIDE | next V / J | T | inert (the table forces glide 0) | C | V / J in a table glide over xx ticks |
| `Zxx` | BIT CRUSH | line start | V | once a row | A | keep |
| `#xy` | CHORD | at the note | V (plug-in / MIDI) | inert | D | voice allocation change |
| `@xx` | PHRASE | at the note | T | inert | D | a phrase inside a table: recursion |
| `$xx` | TABLE | at the note | V | inert | D | table selection inside a table: recursion |
| `&xx` | TABLE BANK | at the note | V | inert | D | as `$` |
| `!xy` | DUB THROW | lines | T (SEND B) | inert | C | track voices only (as V / J); y counts table rows; reconcile with PF-013 |
| `?xy` | CONDITION | at the note | block pass | inert | D | block passes have no meaning in a table; a loop-pass meaning would be a new command semantic |
| `>xy` | HOP | (TABLE only) | V | supported | A | keep |

**Totals:** A 29 (counting the paired rows once each: 1/2, E1/E2, EA/EB, H/L/W/Q, J/V separately as in the registry), B 2
(E4, E7), C 13 (0, 3, 4, 5, 6, 7, A, E5, ED, G, K, X0/X3, Y, !), D 14 (B, D, E0, E6, EE, F, I, M, #, @, $, &, ?, and the
E9 / EC "every tick" readings). No new command symbol or code is needed for WP2: every candidate in the brief's list is an
existing command (pitch slides 1/2/3/G, portamento 3/G, vibrato 4, tremolo 7, arpeggio 0, volume C/A/EA/EB, pan 8/E8, offset
9/P, direction U, retrigger E9/P/9, rolls R, gating N/EC, cutoff L/H/W, resonance Q, instrument modulation O/T/Z and the
lanes, FX-parameter modulation V/J (WP12), macros through V/J on a MACRO).

**Regression coverage today:** engine tests cover the A set's table path (Tests/, `previewTable`, NEW-033 / NEW-034 / NEW-035
checks, ui2_test TB*). Every C / B command gets new deterministic engine tests in Phase 2 (WP15).

## 2. TABLE execution and precedence (WP3)

### 2.1 Current order (measured from the source; preserved)

Tick 0 of a line: `processRow` → per track `processCell`: the note (`triggerNote`: the voice's **table source** is chosen -
`&xx` bank slot, else `$xx`, else the instrument's own table if ON - and **row 0 is applied**), **then the pattern's FX1, then
FX2** (`applyRowCommand`). So on tick 0 the **pattern wins** over the table's row 0 for the same parameter. Ticks 1..n:
`tickEffects` (the pattern's per-tick commands), **then** `stepTable` (a table row when it is due) - so a row landing mid-line
**wins** for that tick. NOTE OFF / N / a live key up set `tblReleased`: rows still step, nothing retriggers (NEW-034). Past
row 16 or no next row: the table stops and **holds what it set**. `>xy` loops. The table's VOL scales the note's level
(`tblVol`), its NOTE moves the pitch (synths: bend, then re-note beyond BEND range). MIDI-out and plug-in instruments: VOL →
velocity, NOTE → bend / re-note, L/Q/H/W/O → the instrument's lanes. `$xx` / `&xx` (approved, Test Build 4) are unchanged.

### 2.2 Proposed TABLE-specific semantics (class C; implemented only with D1 approved)

- **Table per-tick lane.** Each voice gets a table effect state (`tblCmd[2]`, `tblParam[2]`, own vibrato / tremolo phases),
  separate from the pattern's `v.cmd` / `v.cmd2`. A per-tick command in a row runs on every tick **while that row lasts**
  (SPEED ticks), after the pattern's `tickEffects`. Pitch and level offsets from the pattern and the table **add** (both
  clamped to the existing period / volume ranges); set-type commands (C, 8, filter) keep the last-writer rule of 2.1.
- **Glides** (3, G): the target is the row's NOTE (or the played note when the row has none).
- **K**: decided per row from the player's existing deterministic RNG (`nextRandom`), so renders repeat exactly.
- **ED**: the row's retrigger waits Y ticks (clamped below the row's length).
- **Y / V / J**: glide only on the voice's own track (as today: tables on key-played voices never touch track lanes).
- **!xy** (track voices only): y counts table rows; **PF-013's open questions are not decided here** (s9 D6).
- **Parameter persistence / reset**: as today, a table's settings persist until the next note restarts the table
  (`startTable` resets tblSemis / tblVol / pitch and now the lane); the pattern's own per-tick state is never reset by a table.
- **Precedence model (WP12, full):** base value → manual change → automation lane (`applyEnvelopes`) → modulation
  (`ModEngine` offsets, additive, clamped) → sequencer FX command (line start) → TABLE row (when it lands) → macro routes. With
  the new modulation off, every path is the current one (bit-identical; s8).

### 2.3 Compatibility (NEW-044)

Existing tables **can contain** the inert commands (the editor accepts them; they are saved). Making class C / B commands
execute would change how such a saved table sounds - the brief's "do not silently reinterpret existing commands". It is
cheap to detect: a song whose tables (instrument tables and the 255 bank slots) hold none of the newly executed commands cannot
change. **Decision D1 (s9).**

## 3. Built-in FX capability audit (WP5)

25 built-in effects (`FxType`, `Source/engine/MixerTypes.h`; numbers are in songs, new ones go at the end), each in any of the
**3 insert slots** of an instrument, a track, SEND A / B or the master (signal flow unchanged). Parameters: 0..1 floats in
`FxSlot::p[12]` (all 12 saved since v24). **116 factory presets** today (`fxFactoryPresets`), user presets (MY PRESETS) in the
app's settings (`ui/FxPresets.h`). Song-level modulation (s4) can already move **any** of these parameters.

| Effect | Category (menu) | Params (count: names) | Internal modulation | Smoothing | Sync | Other |
|---|---|---|---|---|---|---|
| FILTER | Filter/Dyn | 4: MODE, CUTOFF, RESO, MIX | none | **none** (block-constant coefficients) | - | TPT SVF, stereo |
| DRIVE | Drive/Crush | 5: DRIVE, BITS, RATE, TONE, MIX | none | **none** | - | tanh + quantiser + hold-every-N (**RATE is samples, so sample-rate dependent**: NEW-046) |
| COMPRESSOR | Filter/Dyn | 6: THRESH, RATIO, ATTACK, RELEASE, MAKEUP, MIX | none | **none** | - | peak detector, gain-reduction value kept (`lastReductionDb`) |
| DELAY | Delay | 6: TIME, SYNC, FEEDBACK, TONE, PING, MIX | none | **none** | BPM | ping-pong switch |
| REVERB | Reverb | 5: SIZE, DAMP, WIDTH, PREDELAY, MIX | none | **none** | - | Freeverb-style |
| CHORUS | Modulation | 5: RATE, DEPTH, DELAY, FEEDBACK, MIX | sine LFO | **none** | - | |
| VAST | Reverb | 12 | mod LFO + wander | yes | BPM | the 12-parameter limit is reached |
| SPACE | Reverb | 12 (FREEZE, SHIMMER...) | mod LFO | yes | - | 12 used |
| TAPE ECHO | Delay | 11 | wow / flutter (wander) | yes | BPM | oversampled saturation |
| ENSEMBLE | Modulation | 7 | 3-phase LFOs | yes | - | |
| ROOMS | Reverb | 11 | mod LFO | yes | - | |
| SPRING | Reverb | 8 | drip | yes | - | oversampled drive |
| DUB DELAY | Delay | 10 (FILTER, RESO, HOLD, WOBBLE) | wobble LFO | yes | BPM | the `!xy` throw target (SEND B) |
| BBD DELAY | Delay | 9 (MOD RATE, MOD DEPTH, AGE) | LFO | yes | BPM | |
| GRAIN | Delay | 9 | - | yes | BPM | reverse / grains |
| MULTI-TAP | Delay | 9 (PATTERN, TAPS) | - | yes | BPM | |
| FLANGER | Modulation | 7 (THRU-ZERO) | sine LFO | yes | - | **no LFO shape / sync** |
| PHASER | Modulation | 7 (STAGES, CENTRE) | sine LFO | yes | - | **no LFO shape / sync** |
| ROTARY | Modulation | 6 | horn / drum rotors | yes | - | oversampled drive |
| TREMOLO | Modulation | 6: MODE (TREMOLO / AUTO-PAN / HARMONIC), RATE, SYNC, DEPTH, SHAPE, STEREO | LFO with shapes | yes | BPM | the auto-pan of WP7.10 exists |
| FREQ SHIFTER | Modulation | 6: MODE (SHIFT / RING MOD), FREQ, FINE, FEEDBACK, STEREO, MIX | Hilbert / carrier | yes | - | the ring modulator of WP7.9 exists (sine carrier only) |
| AUTO-FILTER | Filter/Dyn | 10: ..., LFO RATE, SYNC, LFO DEPTH, ENV AMOUNT, ENV SPEED, DRIVE | LFO + envelope follower | yes | BPM | the nearest existing "MOD FILTER" |
| DIMENSION | Modulation | 3 | fixed | yes | - | |
| MORPH | Filter/Dyn | 11: MODEL, MORPH, FREQ, EMPHASIS, LFO RATE, SYNC, LFO DEPTH, ENV AMOUNT, ENV SPEED, DRIVE, MIX | LFO + follower | yes | BPM | oversampled |
| PHAT CRUSHER | Drive/Crush | 8 | - | yes | - | oversampled; **dry delayed to line up** (reported latency 0 to the host graph) |

Latency: no built-in effect reports latency (`Effect::latency()` is for plug-ins); PHAT CRUSHER aligns its own dry path.
CPU, memory and stability evidence: DSP-Lab holds the Beta 3.1 audio submissions (DSP_LAB_SUBMISSION_BETA_3_1_AUDIO.md); no
per-effect CPU figures exist yet - **measured in Phase 5** (s10). The EQ is the separate channel EQ page (8 points), not an
insert; it stays as it is.

**Findings:** NEW-045 - the six classic effects have **no parameter smoothing**: their parameters are read once a block, so
today's automation and modulation of FILTER CUTOFF, DELAY TIME, etc. step at the block rate. Any new modulation of them needs
smoothing, and adding smoothing changes the output of existing songs that move these parameters (s9 D3). NEW-046 - DRIVE's
RATE is a hold of N samples, so the same setting reduces less at 96 / 192 kHz than at 44.1 / 48 (measured in Phase 5; the
existing behaviour is not changed without approval).

## 4. Shared modulation architecture (WP6)

**What exists (do not duplicate).** `Source/engine/ModTypes.h` / `Modulation.{h,cpp}`: the song's **MODULATION** page -
16 modulators, each an LFO (SINE, TRIANGLE, SAW UP, SAW DOWN, SQUARE, RANDOM S&H; RATE free or synced 1/32 .. 4 BARS incl.
T / D; RETRIG; PHASE; NOTES FROM), FOLLOWER (track, ATTACK, RELEASE, GAIN), STEPPER (16 steps, RATE, STEPS, GLIDE, RETRIG),
RANDOM (RATE, SYNC, SMOOTH), KEY, VELOCITY or MACRO, with **8 routes each** to any built-in FX parameter (any slot), a plug-in
parameter or a track's VOLUME / SENDS, with a signed amount (polarity) per route. Instrument MACROs (4 x 4 routes), V / J and
automation lanes drive them. `ModEngine` runs once a mixer block on the audio thread, allocation-free; the knobs already show
a modulation ring (`PixSlider::modDepth`). **So the brief's routing (source, destination, amount, polarity, several
destinations per source, visual indication) already exists**; what WP6 adds is:

| Wanted (TASK.md) | Exists | Needed |
|---|---|---|
| LFO shapes incl. smooth random | 6 shapes; smooth random = RANDOM + SMOOTH | expose as one LFO shape list in the device panel |
| Rate Hz / synced / dotted / triplet, phase, retrigger | yes | - |
| Depth, bipolar | route amount (signed) | - |
| Offset, delay, fade-in, unipolar, one-shot | no | new LFO fields (D2) |
| ADSR envelope, multi-stage envelope (points, curves, loop, sync) | no (instrument VOL / FILTER envelopes are per voice, not routable) | new sources ENV, MSEG (D2) |
| Envelope follower (sensitivity, attack, release, polarity, source) | FOLLOWER (track source) | sidechain-style source choice (another track) exists; return / master sources: new |
| Steps 8 / 16 / 32, swing, smoothing, reset, one-shot | 16 steps, GLIDE, RETRIG | 32 steps, swing, one-shot (D2) |
| Per-device LFO 1 / 2, ENV 1 / 2 panels | no (one page for all) | the **device panel is a view of the song's modulators routed to that slot** (s4.1) |
| Undo / redo, clear | MODULATION page edits are undoable | reuse |

### 4.1 Recommendation

**Extend `ModEngine`; build no second framework.** A device's LFO 1 / LFO 2 / ENV 1 / ENV 2 / FOLLOWER / STEP tabs show and edit
song modulators whose routes point at that slot (the device "owns" a modulator when it created it; the MODULATION page still
lists every one, so nothing is hidden or duplicated). Unchanged songs stay bit-identical: no modulator, no offset. Costs: the
song keeps 16 modulators (a busy song could run out: the device panel says so, no silent stealing); `ModEngine` updates
**once a block**, so fast LFOs on DELAY TIME or FILTER CUTOFF need per-sample interpolation in the effect (with NEW-045's
smoothing) - otherwise stepping and zipper noise.

### 4.2 Trigger scope

Built-in effects run on summed signals: instrument inserts (all of that instrument's voices), track inserts, returns, master.
There is **no per-voice effect processing**, and adding it would be the voice-architecture migration the brief forbids
without approval. So: **per-FX-instance** (free LFOs, steppers, followers) everywhere; **note-triggered** (ENV, retriggered
LFO / STEP) only on **instrument and track inserts**, retriggered by any note of that instrument / track (the existing NOTES
FROM rule), never on returns or master (the panel hides note triggers there); **audio-driven** (follower) everywhere.
Per-voice modulation stays what the instruments already have (their own envelopes, the TABLE, the pattern commands).

## 5. POLAR built-in FX device standard (WP4 / WP8)

**Root cause of the owner's feedback (PG-027).** `MixerPage::layoutEffect` (POLAR branch, ~line 2881) divides the page width
by the number of parameters (at most 6 columns) and `PixSlider::paint` draws the dial at **0.9 x the cell's smaller side** -
so a 3-parameter DIMENSION gets three huge dials and a 12-parameter VAST small ones. Nothing caps the size.

**Measured POLAR proportions.** The UI unit `Theme::px` follows the window (`PluginEditor.cpp`: min(H / 300, W / 480), snapped
to 0.5, 1.5..5; **3.0 at the 1440 x 940 test size**). The POLAR synth pages' dials are `dialPx` font units: **19** by default
(57 logical px at px 3), 24-28 on engine pages. The brief's proposed **36 logical px is 12 units at px 3** - smaller than any
POLAR knob today.

**Standard (implemented in Phase 2 as one shared component, `FxDevice`, POLAR only, IA-017):**
- One dial size for every built-in effect: `kFxDialUnits`, scaling only with `Theme::px` (the app's display scaling) - never
  with the number of parameters. Default **19 units (the POLAR synth dial)**; Phase 2's screenshots also show 12 units (the
  brief's 36 px) so the owner picks from pictures (s9 D4). Fixed column width, label (name over, value under) sizes,
  spacing and section padding from the same units; more parameters wrap to further rows, never larger knobs to fill space.
- Fixed header: effect name, BYPASS / ON, PRESETS selector, DEFAULTS, LEARN / MODULATE - in the same places for every effect.
- Modulation section below the knobs, collapsible, tabs only for the sources the effect supports (s6); graphs a fixed height.
- Module border: the existing POLAR module border with a **restrained per-type accent** - filters (FILTER, AUTO-FILTER, MORPH) cyan,
  distortion / saturation (PHAT CRUSHER) amber, delays blue, reverbs violet, modulation turquoise, dynamics (COMPRESSOR) muted
  gold, EQ blue-green (the EQ page is not changed in Test Build 6), vintage degradation (DRIVE / CRUSH) muted orange - drawn at the existing border strength; stronger light only on the selected / active
  control (cyan as today). The 5 menu categories are unchanged.
- Unchanged: 3 slots, routing, macros, automation (stars only in the AUTOMATION list), the EQ page, the instrument workflow,
  hosted plug-in editors (never stretched / cropped / scaled; PluginEditorArea untouched), other skins (classic layout kept).

## 6. Effect upgrades reconciled with the inventory (WP7)

| Brief | Existing effect(s) | Already there | New work (Phase 3, after D2 / D3) |
|---|---|---|---|
| 7.1 MOD FILTER | FILTER, AUTO-FILTER, MORPH | AUTO-FILTER: LFO, sync, follower, drive | FILTER: smoothing (D3); modes via its existing MODE; device LFO / ENV / FOLLOWER / STEP on CUTOFF, RESO, (AUTO-FILTER) DRIVE |
| 7.2 MOD DELAY | DELAY, DUB, TAPE, BBD, MULTI-TAP | sync, ping-pong, tape wow, the `!xy` throw | time modulation with per-sample interpolation; follower ducking of MIX; PF-013 reconciled (D6) |
| 7.3 MOD DISTORTION | DRIVE, PHAT CRUSHER | drive, tone, mix | modulation targets; level compensation as an option, default as today; no oversampling change by default |
| 7.4 MOD CRUSHER | DRIVE (BITS, RATE), PHAT | crush | modulation of BITS / RATE; NEW-046 reported, not changed; heritage engines untouched |
| 7.5 MOD REVERB | REVERB, VAST, SPACE, ROOMS, SPRING | | DAMP / MIX / decay (bounded) modulation, follower ducking, gate (a STEP / ENV on MIX); no unbounded feedback modulation |
| 7.6 CHORUS | CHORUS, ENSEMBLE, DIMENSION | rate / depth | device LFO (shape, sync) as the modulation of RATE / DEPTH; the internal sine kept as the default |
| 7.7 FLANGER / 7.8 PHASER | FLANGER, PHASER | sine LFO | LFO shape and sync: the internal LFO kept by default, an optional shape / sync choice (new parameters inside p[12]: D2) |
| 7.9 RING MOD | FREQ SHIFTER (RING MOD) | sine carrier | carrier wave (new parameter: D2); modulation of FREQ / MIX |
| 7.10 AUTO-PAN / GATE | TREMOLO (AUTO-PAN) | LFO, sync, shapes | **rhythmic gate: new** - a GATE mode driven by a STEP pattern (D7) |
| 7.11 DYNAMICS | COMPRESSOR | detector, gain reduction | gain-reduction meter on the device; sidechain filter (new parameter: D2); the experimental limiter stays off |
| 7.12 EQ | the channel EQ page | 8 points | **not changed in TB6 beyond** routing modulation to band frequency / gain where stable (deferred until the device work is accepted) |

## 7. Preset libraries (WP9-WP11)

Today: **14 factory TABLE presets** (TablePage), **116 factory FX presets**, MY PRESETS for FX, 255 TABLE BANK slots per song
with file import / export (`TableBankFile`). Both 512-preset libraries are **app resources** (data files built into the app),
never song data: loading one copies it into an instrument TABLE, a free bank slot (never an occupied one) or an FX slot - the
copy is the user's, the factory original never changes. No song-format change. The TABLE library uses only commands that
exist when it is written; presets that need class C commands wait for D1. Quality before count: each preset is validated by
an engine test (values, row count, hops terminate or loop on purpose, no command outside the registry, output level within
limits) and the report states honestly how many were auditioned by ear (by the owner) - none by engineering.

## 8. Compatibility risk assessment

| Risk | Where | Mitigation |
|---|---|---|
| Old tables with inert commands start to sound | WP2 / WP3 | D1 (detect + gate) |
| New FX / modulation fields read by older builds | WP6 / WP7 | one gated **v41**: written only by a song that uses a new field (D2) |
| Smoothing changes automated classic effects | NEW-045 | D3; static settings bit-identical (null test) |
| Modulators run out (16 a song) | WP6 | panel shows it; no stealing |
| Block-rate modulation of delay time / cutoff | WP6 / WP7 | per-sample interpolation; DSP-Lab measurement |
| Heritage renders | all | the 152 renders and the heritage tests run at every validation; no change to the 8-bit / Amiga / Akai engines or the output stage (E0 stays D) |
| Audio-thread allocation / locking | WP6 | all state fixed-size in the song and the engine; ASan / UBSan / TSan with planted controls |
| GUI regressions in other skins | WP4 | FxDevice is POLAR-only; classic layout untouched; IA register |
| Actions budget / Music Production Protection | delivery | Linux validation first; one consolidated TB6 packaging run after review and approval; nothing on the owner's MacBook |

## 9. Decisions needed (owner; with ChatGPT's review)

- **D1 - TABLE command compatibility (NEW-044).** Recommended: a song keeps today's TABLE behaviour unless it opts in. Old
  songs whose tables contain none of the newly executed commands (B / C set) opt in automatically on load (they cannot
  change); songs that do contain some open with them inert and the TABLE page offers USE NEW TABLE COMMANDS (undoable). The
  opt-in is saved only in songs that use it (gated v41). The E9 / EC "every Y ticks" readings stay as today (once on the row).
- **D2 - gated v41 for FX modulation data.** Recommended: device modulation uses the song's existing modulators (no format
  change for LFO / FOLLOWER / STEPPER / RANDOM); new data - ENV / MSEG sources, LFO offset / delay / fade / one-shot /
  unipolar, 32 steps, swing, and new effect parameters inside `p[12]` (FLANGER / PHASER LFO shape and sync, RING carrier wave,
  COMPRESSOR sidechain filter) - is written as **v41, only by songs that use it**, and refused by earlier builds as `&` was.
- **D3 - smoothing for FILTER / DRIVE / COMPRESSOR / DELAY / REVERB / CHORUS (NEW-045).** Recommended: per-sample smoothing
  (~5 ms) of the parameters that move; settings that do not move stay bit-identical. Existing songs that automate or modulate
  these effects lose their block-rate steps (a measurable change). Alternative: smoothing only when a TB6 modulator drives the
  parameter (bit-identical everywhere else, zipper kept in old songs).
- **D4 - FX dial size.** 19 units (the POLAR synth dial; 57 px at the default size) or the brief's 36 px (12 units):
  screenshots of both come with Phase 2; one constant.
- **D5 - accent colours** per s5 (restrained, existing border strength): confirm from the Phase 2 screenshots.
- **D6 - PF-013** (from Checkpoint 11, still open): its six questions decide reverb throws; TB6 does delay modulation and the
  existing `!` throw only.
- **D7 - rhythmic gate.** Recommended: a GATE mode in TREMOLO driven by a device STEP pattern (no new effect type); the
  alternative, a new GATE effect type, is new song data (v41).

## 10. What proceeds now (no decision needed)

Phase 2, in this order: **WP4 FxDevice** (fixed dial size, header, accents, POLAR only; screenshots at 12 and 19 units) ·
**WP1** TABLE command entry through the shared registry (`commandList()`, the CommandPicker / right-click menu, help text from
the registry, copy / paste / undo as the pattern) - TABLE-specific meanings kept in one place, no duplicated definitions ·
**WP2 test scaffolding** for the A set (deterministic engine tests of every supported table command). Then the class C lane
behind D1, the device modulation panel behind D2, smoothing behind D3. DSP-Lab: a request note for the WP14 measurements
(read-only coordination; no DSP-Lab code changes). No native build until the consolidated TB6 candidate is reviewed and its
packaging approved.
