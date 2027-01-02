# PW.20: live drum layers. Engineering plan
**Carried out, 1 Jan 2027: PW20_REPORT.md. The decisions of s3 were made by Jamie (brief of 1 Jan, 19:55, s6); where they differ from this plan, they win: MIX joins at once, in step, not at the next bar.**

1 January 2027. Brief: docs/tasks/PW19_REVIEW_AND_PW20_ROADMAP_2027-01-01.md s6 to s11. Look: docs/design/approved-polar-break-lab-layers-2027-01-01/. Its own branch, `pw/pw20`, from `pw/pw19` once that is delivered. Nothing of it is in PW.19.

## 1. Where the brief and the prototype differ
The prototype bakes the layers into a new instrument on export ("Render a new sliced sample instrument"). The brief, s9, asks for live layers and says it is the authority. So: **CHOP HERE, MAKE BLOCK, TO PHRASE and 4 VARIATIONS write notes of this instrument, its layers live. Nothing is rendered.** SAVE NEW stays as the way to bake on purpose. The prototype's words on export change; its layout doesn't.

## 2. How
| | |
|---|---|
| **The layers** | Part of the instrument: four slots, each with its own sample and settings, and the drum of each slice. Changed by swapping a whole copy in, as Break Lab's state is: no work on the audio thread, one UNDO step |
| **What starts them** | The hit itself. A break's voice carries up to two layer voices, started in the same place in the engine and on the same sample: notes, slices by key, `Sxx`, `E9x`, rolls, `Mxx`, groove, live keys. Nothing is scheduled on its own, so nothing can drift |
| **One channel** | The layers are mixed into the break's own voice, before the instrument's effects and the track. No extra track, no extra note |
| **ALIGN later (+)** | The layer starts that many samples into the hit |
| **ALIGN earlier (-)** | The engine can't know of a live key beforehand. The instrument gets a fixed delay of the earliest layer (10 ms at most, as the prototype) and tells the delay compensation the song has already, so the song stays lined up at starts, seeks and loops. Only an instrument with a negative ALIGN has it; its live keys are that much later |
| **Tempo** | FIT TO TEMPO repitches or stretches the break only. Layers keep their tuning |
| **The same sounds, twice** | Songs without layers take the old path. Proof: 300 old songs against the engine before, and the heritage renders |

## 3. What needs a decision (my proposal is what gets built if nobody objects)
1. **Pitch commands on a hit** (slides, arpeggio, vibrato): the break only. Volume commands move the layers too, when VELOCITY is FOLLOW HIT.
2. **Slices with settings of their own** (GAIN, STRETCH, REVERSE...) can't be played live by notes today. CHOP HERE goes on offering to save the processed break, and the new instrument gets the **live** layers, still editable.
3. **GATED:** a layer lets go (RELEASE) when the hit is cut or the next one starts. **ONE SHOT:** it plays to its END through ATTACK, DECAY, SUSTAIN and RELEASE, and is cut only by the next hit of its own slot.
4. **MIX with the song playing:** the preview comes in at the next bar, in time, and the destination track's own notes are silent while it is heard. With the song stopped it just plays.

## 4. DRY and MIX
- **DRY** is today's preview.
- **MIX** plays the preview's notes through the song's own player, mixer and delay compensation on the chosen track, as keys played THROUGH THE TRACK are now. No second mixer. It never writes a note and never touches a route. MIX is the default.

## 5. Files
A new part, written only by a song that has layers; that song needs this version, and saving says so. RC1 refuses it instead of playing it without its layers. Other songs stay as they are. Samples go in the song, and with it into archives, missing-file checks and "where its samples came from".

## 6. Packages
| | | Tests |
|---|---|---|
| A | Engine: slots, voices, envelope, filter, align, file part | Sample-exact start with the hit for every way a hit can start; old songs the same; damaged files; a load measurement with 16 tracks |
| B | LAYER page as the prototype, 4 ONE-SHOTS and MATCHED BREAK, the app's own sample browser and favourites, peak light | Page at four window sizes, every control, UNDO |
| C | DRY and MIX | MIX against the same notes really on the track: the same sound |
| D | Manual, full checks, pictures | The whole suites |

Not in it: compression, limiting or normalising of any kind; extra tracks; independent grids (withdrawn for good).

## 7. Risks
- **Load:** up to three sample voices a hit instead of one. Measured in A before B starts.
- **Anti-click and NOTE RELEASE** work on the voice: layers must follow the same rules, or a cut hit leaves its layer ringing. Tested in A with each setting.
- The brief as received ends at s11. If ChatGPT wrote more, it hasn't arrived.
