# How each built-in synth starts a note (PW.21)
2 January 2027 · measured by `engine.pw21` (Tests/Pw21Test.cpp), which fails if one of them changes · Brief: docs/tasks/PW21_DEVELOPMENT_AUTHORISATION_2027-01-02.md s3 to s5

## 1. Today, and what "AS NOW" keeps
**Tied:** the last note is let go as the next one starts, as on a tracker's track, or `Rxy`. **Overlapping:** it is still held. Level: 10 to 25 ms into the new note with an attack of 400 ms, against the level before it. Near 100%: the envelope goes on. Near 0: it starts again.

| Synth | MODE | Tied | Overlapping | Waves |
|---|---|---|---|---|
| SUB | LEGATO, ALWAYS | 100%, no new attack | 100%, no new attack | One voice, run on |
| SUB | OFF | 103%, a new attack from where it is | the same | Run on |
| SUB | POLY | 5%: a new voice | A new voice beside the old | From their zero |
| REESE | LEGATO, ALWAYS, OFF | 103 to 104%, as SUB | the same | Run on |
| REESE | POLY | 5%: a new voice | A new voice beside | Where that voice last stood |
| ACID | - | 100%, a new attack from where it is | 109%: a slide, no new attack | Run on |
| TG 101 | - | 97%, a new attack from where it is | 97%, the same (TRIGGER: GATE ONLY: none) | Run on |
| RAVE, MORPH, PAD | - | 3 to 4%: new voices | New voices beside | Anywhere, at random. RAVE's sines from zero |
| ROM | - | 5%: a new voice | A new voice beside | Samples, from their start |
| GRANULAR | - | 3%: a new note. The same key again: from where it is | A new note beside | Grains |
| **HELIX** | POLY | 22%: a new voice | A new voice beside | Its own PHASE and RAND; PHASE LOCK in some presets |
| **HELIX** | MONO, LEGATO | 16%: starts again | 97%: goes on (MONO with a new attack) | As above |
| **CRAFTY** | one voice | 99%: goes on | 99%: goes on | Run on |
| 808, 909 | - | Each hit starts as the first. The old ring goes in 3 ms (PB-005, PB-006) | - | From zero |
| DRUM LAB, CHOPPAGE | - | They play samples; not part of this | - | - |

HELIX and CRAFTY were only measured. The shared MUTATOR core (PF-009) isn't in the app yet, so there is nothing of it here to measure.

## 2. What was added
| Synth | ENV START | OSC PHASE | Left out, because it does that already |
|---|---|---|---|
| SUB | FROM ZERO, LEGATO | RUN ON, RESTART | RUN ON matters in POLY only |
| REESE | FROM ZERO, LEGATO | RESTART | RUN ON |
| TG 101 | FROM ZERO, LEGATO | RESTART | RUN ON |
| ACID | FROM ZERO | RESTART | RUN ON. LEGATO is its slide |
| RAVE, MORPH, PAD | LEGATO | RUN ON, RESTART | FROM ZERO |
| ROM | LEGATO | - | FROM ZERO. No oscillators |
| GRANULAR | FROM ZERO, LEGATO | - | No oscillators |

## 3. Rules
- **FROM ZERO:** every new note, in every MODE; GLIDE still follows MODE. Going back to a key still held isn't a new note. ACID's slides stay slides.
- **LEGATO:** a note that overlaps, or comes within 3 ms of the last one let go. Notes that start on the same sample are a chord, not legato. An instrument is one keyboard: its notes on other tracks count too.
- **RESTART:** wherever the envelope starts again. Notes that carry on keep their waves running. With MODE on LEGATO (SUB, REESE), notes that follow at once carry on, so RESTART is heard after rests, or with ENV START on FROM ZERO or MODE on OFF.
- The two are independent, and each is a setting of the instrument.

## 4. Clicks
| | |
|---|---|
| FROM ZERO on a sounding note | The old level goes down in a straight line over 4 ms; what is heard is the higher of the two. The new attack isn't touched: with 0.5 ms it is there in 0.5 ms |
| RESTART on SUB, REESE | The sounding voice goes in 4 ms as a voice of its own, as POLY always did; the new one starts at once |
| RESTART on ACID, TG 101 | The step between the old wave and the new goes into the filter over 1 ms. From silence the filter starts at rest |
| LEGATO on many voices | The new voice takes over the envelopes and comes up over 3 ms; the one let go fades in 4 |

Checked with a retrigger every 37 ms on dark, low sounds, in all pairs of choices: no step larger than the waves' own or than the synth makes today.
