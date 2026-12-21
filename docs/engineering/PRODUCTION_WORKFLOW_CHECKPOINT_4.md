# Paula's Revenge - Production Workflow Programme, Checkpoint 4

21 Dec 2026. Continues Checkpoint 3 under ChatGPT's PW Checkpoint 3 review (provisionally accepted; relayed by the owner; saved word
for word as `docs/tasks/PW_CP3_INDEPENDENT_REVIEW.md`). **Linux only - nothing here is native validation. No GitHub Actions build;
nothing merged to main; TASK.md (the Windows task) untouched. The deferred appearance programme was not touched (review s7).**

## Summary
- **Live audition (review s3) made consistent.** Each key's track is fixed at its note-on (a held note and its release tail stay where
  they started when another track is selected). Built-in synths and hosted plug-in instruments - one shared processor each - follow the
  same rule as sample instruments: through the selected track, or out of the tracks with DIRECT AUDITION; a muted (or soloed-out)
  selected track plays the key direct. **Limitation, documented (s3 below):** while the song is playing such an instrument, its keys
  sound through the track the song uses - one processor has one output, and a second processor for the keys is not made.
  Tested: sample and REESE, computer keys and MIDI, quiet / normal / direct; held notes; a muted selection; the song's notes untouched
  (planted control - the old behaviour - drops them to 0.0005 and fails).
- **Routing graph lifecycle (review s4).** The publisher now bounds what it keeps with no acknowledgement (stopped, device gone: only
  the newest), refuses versions that don't rise, and frees nothing a running block may hold (a block marks itself before reading the
  pointer; release at its end). Tested; ASan / UBSan / TSan with the planted use-after-free.
- **VDC (review s2), Linux checks added:** after a change to 44.1 kHz every click is drawn within 8 samples of its sound; a 3,765-sample
  plug-in added on the master while playing - every click within 19 samples, before and after; the calibration is kept as a setting and
  loaded at start. Native items (CoreAudio / ASIO latency, whether the reported latency includes the buffer, device changes) NOT RUN.
- STATUS.md's GUI count corrected (CP3: 1757 / 1757).

## 1. Branch and commits
`pw/programme`; the CP4 code commit and the `[skip ci]` documentation commit after it (hashes in the push record). Pushes to `pw/**` start
no build.

## 2. Live audition - implementation and limits
- `Player::Voice::keyRoute` (a key voice's track, fixed at note-on; -1 direct) replaces the per-chunk track; the mixer sums each key voice
  into its own track's strip.
- `Player::routeKeysOf (instr)` for shared-processor instruments (built-in synths, hosted plug-ins, instruments with their own inserts):
  stopped (or the song not playing it): the selected track, or direct (`synthDirect`); playing and the song has put it on a track
  (`synthBySong`): unchanged. Their output goes to the dry bus when direct (both output paths).
- MIDI input reaches the same `jamNoteOn` as the computer keyboard (PluginProcessor::processBlock) - one path for both.
- The sample browser's preview is the processor's own voice (`prevPlaying`), not the player's keys: unchanged by this work.
- **Limitation and proposal:** a hosted plug-in or built-in synth has one processor and one output. While the song plays it, keys
  share that output (on the song's track). Making the keys independent would need a second instance (duplicate processor, state and
  CPU) - not done, as the review asks. Proposal for review: none needed beyond this rule; DIRECT AUDITION applies whenever the song is
  not playing the instrument.
- Mixer groups: keys follow the selected track's destination once groups exist (routing integration, s4 of the review).

## 3. VDC - verification status (review s2)
| Check | State |
|---|---|
| CoreAudio / ASIO output latency; whether it includes the buffer; no double counting | **NOT RUN** (native). The app adds the device's output latency **and** one buffer; to be checked against a loopback capture on the next authorised native build |
| Plug-in latency changing while playing | Linux: within 19 samples before and after adding 3,765 samples on the master |
| Playback, stop, seek, loop, tempo change | Linux engine test `PRV_ONLY=vdc` (CP3) |
| Device and sample-rate change | Linux: 44.1 kHz after 48 kHz, within 8 samples; device change = the app's latency refresh (native NOT RUN) |
| Manual calibration: accuracy, persistence | Linux: +10 ms moves the line 480 samples (CP3); kept as a setting and loaded at start |
| All playback indicators in step | play line, FOLLOW, sequence list, arranger, LIVE, lane pads, break page read the heard row; recording and REC ARRANGE keep the scheduled position (by design); the instrument activity states (s9) will read it when built |

## 4. Routing - lifecycle (review s4)
Done in the prototype: bounded retention without acknowledgements, monotonic versions, safe restart, no audio-thread allocation /
free / lock (acquire and release are atomics only), sanitizers with a planted control. Still for the production integration, before
review: 8 groups / 8 mixer inserts / 4 instrument inserts in the sparse slot ranges, nested groups and returns, mute / solo / meters /
automation, backward compatibility, shutdown with the audio device (the owner stops the audio before destroying the publisher).

## 5. Requirement-by-requirement progress (all 57 positions; item 19 blank)
| Item | Requirement | WP | ID | State at Checkpoint 4 (Linux only; none owner-accepted) |
|---|---|---|---|---|
| 1 | Adaptive FX control sizes (D1) | PW02 | PG-028 | In progress: implemented to option B, Linux-tested; native / owner pending |
| 2 | Morph Filter LFO SHAPE shown on the EQ page | PW04 | NEW-055 | Implemented, Linux-tested; native / review / owner pending |
| 3 | LOAD / EDIT / PARAMS selected outline like EQ / FX | PW02 | (PG-024 extended) | Implemented, Linux-tested; native / review / owner pending |
| 4 | Clear zero-amplitude line in the waveform editor | PW02 | PG-029 | Implemented, Linux-tested; native / review / owner pending |
| 5 | FX slot right-click menu (copy / cut / paste / clear ...) | PW04 | PF-029 | Audit done; not implemented |
| 6 | User-configurable storage locations | PW11 | PF-030 | Not started |
| 7 | COLLECT ALL & SAVE / project bundle (installer, D5) | PW11 | PF-031 | Not started |
| 8 | Three bounce modes A / B / C (D4) | PW08 | PF-032 | Audit done; not implemented |
| 9 | Drag tracks to reorder (all references move) | PW07 | PF-033 | Not started |
| 10 | Eight inserts per mixer channel, master included | PW05 | PF-034 | Architecture: isolated prototype, Linux-tested; integration after review |
| 11 | Shared track names; double-click mixer name = rename | PW05 | PG-030 | Not started |
| 12 | Mixer EQ page shows only EQ | PW04 | PG-031 | Reproduced from the owner image; not implemented |
| 13 | Eight subgroups, GROUPS page, single destination, no cycles (D2, D3) | PW05 | PF-035 | Architecture: isolated prototype, Linux-tested; integration after review |
| 14 | EQ hover: Hz, note, cents, dB | PW04 | PF-036 | Audit done; not implemented |
| 15 | Four instrument FX slots | PW04 | PF-037 | Audit done; not implemented |
| 16 + 50 | Song section jump: IMMEDIATE / END OF BLOCK (D11) | PW07 | PF-038 | Not started |
| 17 | Replacing a sample resets envelope / Amiga / settings | PW03 | PB-011 | Implemented, Linux-tested; native / review / owner pending |
| 18 | Popup drawn under the red outline | PW02 | PG-032 | Implemented, Linux-tested; native / review / owner pending |
| 19 | (blank in the PDF) | - | - | Blank in the PDF (kept) |
| 20 | CLEAR BLOCK in block edit menu, right-click, hamburger, commands | PW06 | PF-039 | Audit done; not implemented |
| 21 | Missing keyboard shortcuts: audit and inventory | PW06 | PF-040 | Not started |
| 22 + 54 | Instrument usage highlight + activity indicators | PW03 | PG-033 | Concept received; not implemented |
| 23 + 49 | Instrument-column selection, batch change, transpose | PW06 | PF-041 | Not started |
| 24 | Non-destructive note mute | PW06 | PF-042 | Not started |
| 25 | Animated genome logo (setting, reduced motion) | PW02 | PG-034 | Not started |
| 26 | Remove the track name from the title bar | PW02 | PG-035 | Implemented, Linux-tested; native / review / owner pending |
| 27 | Triplets: selected notes + per-track grid (D7) | PW06 | PF-043 | Not started |
| 28 | MONO / POLY per instrument (D6) | PW03 | PF-044 | Not started |
| 29 | Instrument volume = final instrument output after EQ / FX | PW05 | PB-012 | Audit done; not implemented |
| 30 | Replace sample opens the original sample's folder | PW03 | PG-036 | Not started |
| 31 + 52 | AUTO INST toggle, default OFF (D13) | PW03 | PG-037 | Implemented, Linux-tested; native / review / owner pending |
| 32 | Note-triggered FX envelopes from MIDI / keyboard audition; AUTO by instrument | PW09 | PB-013 | Audit done; not implemented |
| 33 | Modulator-to-modulator routing, knob right-click, automate mod params (D8) | PW09 | PF-045 | Not started |
| 34 | Twisted Drum Lab (D9, D10) | PW10 | PF-046 | Concept received; not implemented |
| 35 | Plugin favourite resets the browser scroll | PW04 | PB-014 | Not started |
| 36 | Remove a plugin from a slot | PW04 | PF-047 | Audit done; not implemented |
| 37 | Red (optionally flashing) outline on the recording track | PW02 | PG-038 | Not started |
| 38 | Keyboard focus: each area consumes its own keys | PW06 | (PB-010) | In progress: INSTRUMENTS list corrected, Linux-tested; wider audit continues |
| 39 | Track meter vs mixer meter disagree | PW05 | PB-015 | Not started |
| 40 | EQ bypass, A / B, named presets (D12) | PW04 | PF-048 | Audit done; not implemented |
| 41 | Instrument SOLO by instrument identity | PW03 | PF-049 | Not started |
| 42 | Clone in Place for several selected positions | PW07 | PF-050 | Audit done; not implemented |
| 43 | Reused-block indicators (link, xN, occurrences) | PW07 | PG-039 | Concept received; not implemented |
| 44 | FOLLOW moves to the top transport beside LOOP | PW02 | PG-040 | Audit done; not implemented |
| 45 | BUGS & REQUESTS: numbered entries, images, ZIP export | PW12 | PF-051 | Not started |
| 46 | NOTES button next to EDIT in the BLOCK section | PW11 | PG-041 | Not started |
| 47 | Optional cloud project folders + remote Song Notes.md (D14) | PW11 | PF-052; companion PF-053 (deferred, D14) | Not started |
| 48 | Fill operations (notes and FX) | PW06 | PF-054 | Audit done; not implemented |
| 49 | (combined with 23) | PW06 | PF-041 | Combined (row 23) |
| 50 | (combined with 16) | PW07 | PF-038 | Combined (row 16) |
| 51 | 16-channel track names scroll | PW02 | PG-042 | Not started |
| 52 | (combined with 31) | PW03 | PG-037 | Combined (row 31) |
| 53 | HOME button beside MIXER | PW02 | PG-043 | Not started |
| 54 | (combined with 22) | PW03 | PG-033 | Combined (row 22) |
| 55 | Display vs audible position; key-to-sound latency; PDC / VDC (D16) | PW01 | NEW-056 (investigation); PF-055 (VDC + modes) | In progress: VDC + live audition implemented, Linux-tested; modes next; native NOT RUN |
| 56 | Playback clock CURRENT / TOTAL (D15) | PW02 | PF-056 | Not started |
| 57 | REPLACE INSTRUMENT - KEEP SETTINGS | PW03 | PF-057 | Not started |

## 6. Automated results (Linux; timing suites with nothing else compiling)
- ui2_test full: **1761 / 1761 PASSED** (`evidence/pw_2026-12-21/ui2_test_linux_full_cp4.txt`).
- ctest: **41 / 41** (`ctest_linux_full_cp4.txt`), heritage.baseline passed (152 renders unchanged). **The first run failed 1 test**
  (`ctest_linux_cp4_run1_failed_app_processor.txt`): app.processor RT-003 - with no track selected (no editor; `jamTrack` -1) the new
  rule sent a built-in synth's keys out of the tracks, so its notes lost the mixer's reverb send and the test's tail comparison broke.
  Corrected in the app, not the test: with no track selected the synth keeps its own track as before (`routeKeysOf`); the app always
  has a selected track. Rerun idle: 41 / 41.
- Sanitizers (`sanitizers_cp4.txt`): ASan + UBSan `PRV_ONLY=routing / vdc / samplereplace` **0 reports**; TSan `routing` (lifecycle included) **0 reports**; planted `PRV_PLANT_ROUTING=uaf` - **AddressSanitizer heap-use-after-free** reported. (Run on `35f9fda`; the correction above touches only the synth key path with no selected track, which these tests don't use.)
- Section runs during development: productionWorkflow 70 / 70 (live audition and VDC checks included).

## 7. Next
PERFORMANCE / STUDIO / DIAGNOSTIC (review s5: live latency minimised with sequenced tracks aligned, optional high-latency bypass with
consent and restore, effective latency shown, buffer recommendations; DIAGNOSTIC: both positions, per-plug-in / instrument / track /
group / return / master latency, device, calibration, buffer, processing time, deadline misses) - needs the routing graph's per-node
latencies; routing production integration (after review of the prototype evidence); ordered mod-to-mod with cycle refusal (D8); track
reorder (option A); non-destructive bounce / resample (D4); the five activity states; the remaining items above in register order.

## 8. Risks
1. Native device latency unverified (the buffer may be counted twice on some drivers: the check above decides). 2. Keys on a synth the
song is playing sound on the song's track (documented limitation). 3. Routing integration touches saved slot numbers: the identity rule
and a reference census test are required before it lands. 4. 24 PDF items not started; 12 audited only.
