<!-- written by Tests/Tb6Inventory.cpp (prv_tb6_inventory) from the code: do not edit by hand -->
# Paula's Revenge - Test Build 6: TABLE command compatibility matrix

Every command in the registry (`commandList`), and HOP. **Classic**: a TABLE row runs it in every song (as Test Build 4/5). **NEW TABLE COMMANDS**: it runs only in a song with that switch on (D1; songs from before have it off, new songs on). **No**: kept in the row, does nothing there (NEW-044). The row help is the TABLE's own text for the example value.

| Code | Name | Example | Classic | NEW TABLE COMMANDS | In a TABLE row (example) |
|---|---|---|---|---|---|
| > | HOP | 01 | yes | yes | >01: TABLE: BACK TO ROW 1, FOR EVER |
| # | CHORD | 01 | no | no | - |
| @ | PHRASE | 01 | no | no | - |
| $ | TABLE | 01 | no | no | - |
| & | TABLE BANK | 01 | no | no | - |
| ! | DUB THROW | C0 | no | **yes (new)** | !C0: THROW THIS TRACK INTO THE DUB ECHO AT 80%, TO ITS NEXT NOTE |
| ? | CONDITION | 12 | no | no | - |
| 0 | ARPEGGIO | 37 | no | **yes (new)** | 037: ARPEGGIO +3 +7 SEMITONES |
| 1 | SLIDE UP | 08 | yes | yes | 108: IN A TABLE: PITCH UP BY 08, ONCE, ON THIS ROW |
| 2 | SLIDE DOWN | 08 | yes | yes | 208: IN A TABLE: PITCH DOWN BY 08, ONCE, ON THIS ROW |
| 3 | SLIDE TO NOTE | 10 | no | **yes (new)** | 310: IN A TABLE: GLIDE TO THE ROW'S NOTE, 10 SIXTEENTHS OF A SEMITONE A TICK |
| 4 | VIBRATO | 44 | no | **yes (new)** | 444: VIBRATO SPEED 4 DEPTH 4 |
| 5 | SLIDE + VOL SLIDE | 04 | no | **yes (new)** | 504: SLIDE TO NOTE + VOLUME DOWN 4 |
| 6 | VIBRATO + VOL | 04 | no | **yes (new)** | 604: VIBRATO + VOLUME DOWN 4 |
| 7 | TREMOLO | 44 | no | **yes (new)** | 744: TREMOLO SPEED 4 DEPTH 4 |
| 8 | PAN | 80 | yes | yes | 880: PAN CENTRE |
| 9 | SAMPLE OFFSET | 10 | yes | yes | 910: IN A TABLE: PLAYS THE NOTE AGAIN, 4096 SAMPLES IN |
| A | VOLUME SLIDE | 04 | no | **yes (new)** | A04: IN A TABLE: ITS LEVEL DOWN 4 EVERY TICK |
| B | JUMP TO POSITION | 00 | no | no | - |
| C | SET VOLUME | 40 | yes | yes | C40: VOLUME 64 OF 64 |
| D | NEXT BLOCK | 00 | no | no | - |
| E0 | LED FILTER | 00 | no | no | - |
| E1 | FINE SLIDE UP | 11 | yes | yes | E11: FINE SLIDE UP 1 |
| E2 | FINE SLIDE DOWN | 21 | yes | yes | E21: FINE SLIDE DOWN 1 |
| E4 | VIBRATO WAVE | 40 | no | **yes (new)** | E40: VIBRATO WAVEFORM 0 |
| E5 | FINETUNE | 50 | no | no | - |
| E6 | PATTERN LOOP | 60 | no | no | - |
| E7 | TREMOLO WAVE | 70 | no | **yes (new)** | E70: TREMOLO WAVEFORM 0 |
| E8 | COARSE PAN | 88 | yes | yes | E88: COARSE PAN 8 |
| E9 | RETRIGGER | 93 | yes | yes | E93: IN A TABLE: PLAYS THE NOTE AGAIN FROM ITS START, ONCE, ON THIS ROW (Y IS NOT USED) |
| EA | FINE VOLUME UP | A1 | yes | yes | EA1: FINE VOLUME UP 1 |
| EB | FINE VOLUME DOWN | B1 | yes | yes | EB1: FINE VOLUME DOWN 1 |
| EC | NOTE CUT | C3 | yes | yes | EC3: IN A TABLE: CUTS THE NOTE ON THIS ROW (Y IS NOT USED) |
| ED | NOTE DELAY | D3 | no | **yes (new)** | ED3: IN A TABLE: THIS ROW 3 TICKS LATE |
| EE | LINE DELAY | E1 | no | no | - |
| F | SPEED / TEMPO | 06 | no | no | - |
| G | GLIDE | 06 | no | **yes (new)** | G06: IN A TABLE: GLIDE TO THE ROW'S NOTE OVER 6 TICKS |
| H | HIGH-PASS | 40 | yes | yes | H40: HIGH-PASS CUTOFF 25% (113 HZ) |
| I | TRANSPOSE | 8C | no | no | - |
| J | AUTO B | 80 | yes | yes | J80: SET THE TRACK'S AUTO B KNOB TO 50% |
| K | CHANCE | 80 | no | **yes (new)** | K80: IN A TABLE: THIS ROW PLAYS 50% OF THE TIME |
| L | LOW-PASS | 80 | yes | yes | L80: LOW-PASS CUTOFF 50% (641 HZ) |
| M | MICRO-MOVE | 20 | no | no | - |
| N | NOTE LENGTH | 03 | yes | yes | N03: RELEASE THE NOTE AFTER 3 TICKS |
| O | OVERDRIVE | 80 | yes | yes | O80: OVERDRIVE 50% |
| P | POSITION | 40 | yes | yes | P40: IN A TABLE: PLAYS THE NOTE AGAIN, 64/256 OF THE WAY IN |
| Q | RESONANCE | 80 | yes | yes | Q80: FILTER RESONANCE 50% |
| R | ROLL | 30 | yes | yes | R30: ROLL EVERY 3 TICKS |
| S | SLICE | 00 | yes | yes | S00: PLAY SLICE 1 (OF THE SAMPLE'S SLICES, ELSE OF 16) |
| T | MICRO-TUNE | 90 | yes | yes | T90: MICRO-TUNE +16 CENTS |
| U | REVERSE | 01 | yes | yes | U01: PLAY BACKWARDS |
| V | AUTO A | 80 | yes | yes | V80: SET THE TRACK'S AUTO A KNOB TO 50% |
| W | BAND-PASS | 80 | yes | yes | W80: BAND-PASS CUTOFF 50% (641 HZ) |
| X | RANDOMISE | 02 | no | **yes (new)** | X02: RANDOM NOTE +/-2 SEMITONES |
| Y | KNOB GLIDE | 08 | no | **yes (new)** | Y08: THE NEXT KNOB CHANGE GLIDES OVER 8 TICKS |
| Z | BIT CRUSH | 04 | yes | yes | Z04: CRUSH TO 4 BITS |
| E4 | E4 (its sub-command) | 42 | no | **yes (new)** | E42: VIBRATO WAVEFORM 2 |
| E7 | E7 (its sub-command) | 72 | no | **yes (new)** | E72: TREMOLO WAVEFORM 2 |
| ED | ED (its sub-command) | D3 | no | **yes (new)** | ED3: IN A TABLE: THIS ROW 3 TICKS LATE |

Classic 27, added by NEW TABLE COMMANDS 18, not run in a TABLE 14 (of the rows above).
