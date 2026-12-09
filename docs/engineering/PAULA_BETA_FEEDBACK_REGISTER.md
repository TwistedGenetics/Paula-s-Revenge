# Paula's Revenge — beta feedback register

Generated from [`paula_beta_feedback.json`](paula_beta_feedback.json) by `make_feedback_register.py` — edit the JSON, not this file.
Owner feedback arrives through ChatGPT (*Paula Bug / Feature / GUI / Performance*), which classifies and consolidates it; Claude
records, reproduces and implements what is approved; ChatGPT verifies; the owner confirms. Governance: [GOVERNANCE.md](GOVERNANCE.md).

**Identifiers.** PB-nnn functional bugs · PF-nnn feature requests · PG-nnn GUI and usability · PP-nnn performance and resource use.
Engineering audit IDs (PR-…, NEW-…) are unchanged; feedback that matches an audit finding names it in *Related finding* instead of
duplicating the investigation. Missing information is written *unknown*. The owner's wording is kept beside the technical reading.

**Lifecycle.** Reported → Triaged → Reproduction pending → Reproduced → Approved for implementation → In development → Correction implemented → Automated validation complete → Awaiting independent verification → Awaiting owner confirmation → Closed. Also: Duplicate, Deferred, Not reproducible, Blocked, Rejected with justification.
A reported bug is not automatically a confirmed defect; a feature request is not authorised work until the owner approves it;
nothing is closed because a fix was committed.

**Release priority** (bugs): P0 critical (data loss, corruption, repeatable serious crash, memory corruption, unsafe audio, failure to
save or recover — escalate; may justify a maintenance build of Beta 1, see GOVERNANCE) · P1 major (broken essential workflow, repeated
dropouts, wrong sequencing, stuck notes, significant instrument / mixer / plug-in malfunction — next maintenance or major beta) ·
P2 normal (consolidated into planned updates) · P3 minor (cosmetic; suitable milestones). The reviewer may adjust priorities on evidence.

## Summary

| Kind | Status | Items |
|---|---|---|
| PB | Awaiting independent verification | 7 |
| PB | Not reproducible | 1 |
| PB | Reproduction pending | 1 |
| PF | Awaiting independent verification | 14 |
| PF | Triaged | 8 |
| PG | Awaiting independent verification | 12 |
| PG | Triaged | 2 |
| **All** | | **45** |

## Bugs (PB)

| ID | Reported | Owner's words | Technical description | Version / OS | Component | Sev | Priority | Related finding | Target | Status | Commit | Test | Verified | Owner |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| PB-001 | 2026-12-02 | (As relayed by the independent reviewer in 'Independent review checkpoint 1 response', item 8 - the owner's own wording was not passed on to engineering:) "Investigate the newly reported offline WAV export issue, where failed writes could be incorrectly reported as successful. Preserve existing output files when exports fail." | RENDER WAV, its stems and CV files, and sample export ignored the WAV writer's results, never checked the header written on close, and deleted the target before writing. On a full disk the render returned success with no error and the earlier file of that name was replaced by a cut-short one. | unknown (reported after 1.01.0-beta.1.1; the code is the same in Beta 1 and Beta 1.1) / unknown | Offline render / WAV export (Source/SongFile.cpp) | Major | P1 | NEW-025 | Private Beta 2 | Awaiting independent verification | 8a6829e (reliability/beta-2; in integration/beta-2 from f8381a6) | ctest files.robustness - FileTest NEW-025 (every step forced to fail for render, stems and sample export; the real full disk with PRV_FULL_DIR) | Pending | Pending |
| PB-002 | 2026-12-08 | (As given in the 'Beta 3 Engineering Handover' of 8 Dec 2026 - the owner's own wording was not passed on to engineering:) Incorrect keyboard focus and deletion targeting. | Beta 3.1: section-specific keyboard focus. A click in the SEQUENCE list, the ARRANGER or the BLOCK section gives that section the keyboard (a thin line round it in the skin's highlight colour; nothing is drawn while the page has it). SEQUENCE / ARRANGER: Delete and Backspace take the highlighted position(s) out of the song - positions only, the blocks are kept - with cut, copy, paste, duplicate and the arrows as before. BLOCK: Delete asks before deleting the block itself (and says how many positions play it); copy, cut, paste and the arrows work on blocks. A key the focused section doesn't use stops at the window: nothing reaches the pattern (the window's own keys - play, undo, save - still work). Return or Esc, or a click in the pattern, gives the keyboard back to the page. Every removal is one undo step. DECISION TAKEN BY ENGINEERING, FOR THE OWNER TO CONFIRM: the INSTRUMENTS list stays a picker - choosing an instrument leaves the keyboard with the pattern, so notes can be typed straight after (Delete there is the pattern's and never clears the instrument, as in Beta 3). | unknown (reported after 1.01.0-beta.2) / unknown | PaulaEditor (focus sections), SequencePanel, ArrangeLane, BlockPanel | Major | P1 | unknown | Beta 3.1 | Awaiting independent verification | c3e86e2 (b3/a-reliability) | prv_processor_test defect-pb-002 (ctest app.pb002), rewritten to the reopened definition: 16 checks; ui2_test (click-to-focus, key stops at the window, BLOCK asks) | Pending | Pending |
| PB-003 | 2026-12-08 | (As given in the 'Beta 3 Engineering Handover' of 8 Dec 2026 - the owner's own wording was not passed on to engineering:) Missing sequencer track-view functionality in modern skins, linked to PF-008. | Reproduced: in the four modern skins the normal (BIG VIEW off) page showed 'as many tracks as fit' - 4 of 8 at 1440x940 with the side panels - so the 8-track view could not be had, and banks were uneven. Now 8 tracks a page (4 in BIG VIEW) in every skin; when a header is too narrow for a name it shows the track's number. | unknown (reported after 1.01.0-beta.2) / unknown | PatternEditor track pages / BIG VIEW; EditorModern.cpp button row | unknown | unknown | unknown | Beta 3 (proposed; scope under review) | Awaiting independent verification | 3303c90 (b3/b-sequencer) | ui2_test S1 (5 skins): before '8 tracks, normal view: 1-8 shown (4 shown)' failed in skins 21-24 (docs/engineering/evidence/beta3_2026-12-08/ui2_sequencer_before.txt). | Pending | Pending |
| PB-004 | 2026-12-08 | (As given in the 'Beta 3 Engineering Handover' of 8 Dec 2026 - the owner's own wording was not passed on to engineering:) Undo operations unexpectedly stopping playback. | UNDO / REDO of any arrangement-level step (a song position added, moved or removed, a new or cloned block, sections, recorded automation, multi-block edits) stopped playback on purpose in History::apply; the same edits made forwards do not. Correction: playback carries on; the player already puts its position back inside the song at its next tick, as it does for forward edits. | unknown (reported after 1.01.0-beta.2) / unknown | History.cpp apply / PluginEditor undo-redo; Player | Normal | P1 | unknown | Beta 3 (proposed; scope under review) | Awaiting independent verification | c3e86e2 (b3/a-reliability) | ctest app.pb004 | Pending | Pending |
| PB-005 | 2026-12-08 | (As given in the 'Beta 3 Engineering Handover' of 8 Dec 2026 - the owner's own wording was not passed on to engineering:) Unwanted clicking in the 808 synthesiser. | The 808's ringing drums (kick, toms, rim shot) hit again while still sounding: the envelope jumped back to full with the wave carrying on mid-cycle - a step several times the drum's own attack (kick 0.208 of full scale against its own 0.024; toms about 20 times). A single hit was clean. Correction: the old ring fades out in 3 ms under the new hit, which starts exactly as a first hit does. A drum hit once is bit-for-bit unchanged; hats, cymbals, snare, clap, cowbell and clave are untouched. Checkpoint 2 (5616e1a): validated over rolls from 16ths at 170 BPM to a 1 ms buzz against the old re-hit, DSP-Lab's 2 ms tail and envelope smoothing (docs/engineering/evidence/beta3_2026-12-08/drums_study.txt). The study found a fault in the first correction - hits closer than the fade, or the same drum twice at one instant while ringing, cut a ring that had not faded (up to 26.8x the drum's own attack) - corrected: four fading rings per drum. Open for DSP-Lab and the owner: with TAIL, fast rolls peak up to 4.7 dB above a single hit (the new attack over the fading ring); with RAMP the level is as before but the 909 kick's re-hit attack edge is 0.2x its own. Checkpoint 3: the roll peak investigated (owner's request). Cause: the new attack sits on the old ring while it is still near full level. Per-drum fade times (808 kick 3 ms, toms 1.5 / 1.5 / 1; 909 kick 0.25, toms 1.5 / 0.5 / 0.5, rim 2) bring a roll's peak to within 0.9 dB of a single hit (3 ms: +4.7 dB) with the fade's edge at most 2.0x the drum's own attack and the attack unchanged; DSP-Lab's hand-off check on it: 288 cases, worst 1.75x. PROPOSAL ONLY (test switch Rehit::TailFit): the build still runs 3 ms, the owner's current candidate. | unknown (reported after 1.01.0-beta.2) / unknown | Source/engine/DrumSynth.cpp (808 voices) | Normal | P1 | unknown | Beta 3 (proposed; scope under review) | Awaiting independent verification | c3e86e2, 5616e1a (integration/beta-3) | ctest drums.rehit: re-hit edge, DSP-Lab hand-off check (288 cases), close hits (60 cases), no allocation, block-size independence, single-hit hash | Pending | Pending |
| PB-006 | 2026-12-08 | (As given in the 'Beta 3 Engineering Handover' of 8 Dec 2026 - the owner's own wording was not passed on to engineering:) Unwanted clicking in the 909 synthesiser. | As PB-005, for the 909 (toms and rim shot measured; the kick treated the same way): same cause, same correction. Checkpoint 2 (5616e1a): validated over rolls from 16ths at 170 BPM to a 1 ms buzz against the old re-hit, DSP-Lab's 2 ms tail and envelope smoothing (docs/engineering/evidence/beta3_2026-12-08/drums_study.txt). The study found a fault in the first correction - hits closer than the fade, or the same drum twice at one instant while ringing, cut a ring that had not faded (up to 26.8x the drum's own attack) - corrected: four fading rings per drum. Open for DSP-Lab and the owner: with TAIL, fast rolls peak up to 4.7 dB above a single hit (the new attack over the fading ring); with RAMP the level is as before but the 909 kick's re-hit attack edge is 0.2x its own. Checkpoint 3: the roll peak investigated (owner's request). Cause: the new attack sits on the old ring while it is still near full level. Per-drum fade times (808 kick 3 ms, toms 1.5 / 1.5 / 1; 909 kick 0.25, toms 1.5 / 0.5 / 0.5, rim 2) bring a roll's peak to within 0.9 dB of a single hit (3 ms: +4.7 dB) with the fade's edge at most 2.0x the drum's own attack and the attack unchanged; DSP-Lab's hand-off check on it: 288 cases, worst 1.75x. PROPOSAL ONLY (test switch Rehit::TailFit): the build still runs 3 ms, the owner's current candidate. | unknown (reported after 1.01.0-beta.2) / unknown | Source/engine/DrumSynth.cpp (909 voices) | Normal | P1 | unknown | Beta 3 (proposed; scope under review) | Awaiting independent verification | c3e86e2, 5616e1a (integration/beta-3) | ctest drums.rehit: re-hit edge, DSP-Lab hand-off check (288 cases), close hits (60 cases), no allocation, block-size independence, single-hit hash | Pending | Pending |
| PB-007 | 2026-12-09 | Beta 3.1 Owner Testing Handover, 9 Dec 2026 (the owner's own wording was not passed on to engineering; quoted from the handover): 'During page looping, prevent the view from resizing when moving the selection between tracks, notes and FX columns. Apply consistent behaviour to all skins.' | Reproduced and corrected. The command help strip is shown only while the cursor is on an FX column, and in a block view (FULL, 1/2, 1/4, 1/8) the rows share out the height left after it - so every row, and on the modern skins the text, changed size each time the cursor crossed between the note and FX columns. All skins. A block view now keeps the strip's room at all times; the scrolling view is unchanged. | 1.01.0-beta.3 / macOS (as far as stated) | PatternEditor | unknown | unknown | PF-004, PF-005 | Beta 3.1 | Awaiting independent verification | none | ui2_test (rows and text the same size over 7 columns of 3 tracks, page loop on) | Pending | Pending |
| PB-008 | 2026-12-09 | Beta 3.1 Owner Testing Handover, 9 Dec 2026 (the owner's own wording was not passed on to engineering; quoted from the handover): 'Clicking at the beginning of triggered samples.' (Phase B: 'Establish reproducible evidence before changing DSP. Distinguish unwanted clicks from intentional drum attacks and vintage playback characteristics. Do not automatically smooth or correct intentional Amiga, Akai or 8-bit characteristics.') | Investigated, nothing changed. Measured through the real player (prv_trigger_study; PHASE_B_AUDIO_EVIDENCE.md section 1): a sample that starts at zero starts with no step larger than its own running steps in any model (0.87-1.22x) - the engine adds no click at a clean start. Two things do put a step at a trigger: (a) a sample that does not start at zero (cut mid-wave, or with a DC offset) starts with that step - it is in the sample, and the hardware played it the same; (b) a note triggered on a track whose previous note still sounds cuts the old note where it is - 9 to 45 times the running step - which is what Paula does, in every model here including CLEAN. Which of these the owner hears is not known: the song or sample and the playback model were not given. Whether CLEAN (not a heritage model) should have an optional short fade at a cut is a decision for the owner after DSP-Lab; the Amiga, Akai and 8-bit models are not to be smoothed. | 1.01.0-beta.3 / macOS (as far as stated) | Player (sample voices) | unknown | unknown | PB-005, PB-006 | Beta 3.1 | Reproduction pending | none | none (a measurement tool: prv_trigger_study) | Not started | Not started |
| PB-009 | 2026-12-09 | Beta 3.1 Owner Testing Handover, 9 Dec 2026 (the owner's own wording was not passed on to engineering; quoted from the handover): 'Suspected deterioration in Amiga 8-bit playback.' | Investigated, not reproduced, nothing changed. (1) Source: between Private Beta 1 (a9ab385) and this branch, git diff over Source/engine and Source/dsp lists seven files - DrumSynth (the re-hit tails), Mixer (which effects are cleared when a song loads), Song.h (track names) and SongOps (editing). The player and every sample playback path are byte-identical to Beta 1. (2) Renders: the 152 heritage reference renders (A500 / A1200 / A4000 / CLEAN with STEPPED, 8-BIT, 8CH GRIT, LED; S950 / S1000), made on 1 Dec 2026, are unchanged to the last bit on Linux and within -100 dBFS on macOS and Windows in the Beta 3 build. So the engine plays 8-bit Amiga material as Beta 1 did. Not excluded, and not checkable from here: a setting that differs on the owner's machine (model, STEPPED, 8-BIT, 8CH GRIT, LED, the mixer or master effects in the song), the audio device's sample rate, or a comparison against a memory of an earlier build. Needed from the owner: the song, the settings shown on the bottom row, and if possible a RENDER WAV from Beta 3 and from the earlier beta that sounded right. | 1.01.0-beta.3 / macOS (as far as stated) | Player (Paula models) | unknown | unknown | HERITAGE_DSP_POLICY | Beta 3.1 | Not reproducible | none | ctest heritage.baseline (existing) | Not started | Not started |

### PB-001

- **Reproduction:** FileTest NEW-025 with PRV_FULL_DIR set to a 1 MB filesystem holding an earlier MIX.wav: render a song longer than the disk holds.
- **Expected:** The render reports that it failed; the earlier file stays as it was.
- **Actual:** Before the correction: 'render returned TRUE', no error, MIX.wav changed (evidence/reliability_beta2_2026-12-02/new025_before.txt).
- **Notes:** Present in Private Beta 1 and Beta 1.1 (not corrected there: both are frozen). Workaround in those builds: check a render's length after exporting to a nearly full or removable disk, and render to a new file name.
- **History:** 2026-12-02 Reported (Through the independent review (checkpoint 1 response, item 8).); 2026-12-02 Reproduced (On a real full disk; registered as NEW-025.); 2026-12-02 Correction implemented (8a6829e.); 2026-12-02 Automated validation complete (ctest 15/15 at integration f8381a6; CI 46880450188 green on macOS and Windows.); 2026-12-02 Awaiting independent verification (Submitted with Beta 2 checkpoint 2.)

### PB-002

- **Reproduction:** prv_processor_test defect-pb-002 (ctest app.pb002): before, 5 of 7 checks fail (docs/engineering/evidence/beta3_2026-12-08/pb002_before.txt).
- **Expected:** Delete clears what is under the pattern's cursor.
- **Actual:** The instrument was cleared / the song position removed (both could be undone).
- **Notes:** Work package A. Which views, which key and what was deleted are not stated: needed to reproduce. Related open decision from Beta 2: keyboard focus traversal of the main window. Reproduced from the code and a test; whether this is everything the owner saw is for the owner to confirm (the original description was not passed on). No project corruption: both wrong deletions were undo steps.
- **History:** 2026-12-08 Reported (Beta 3 Engineering Handover; identifier as given there.); 2026-12-08 Reproduction pending (Registered; reported, not reproduced.); 2026-12-08 Reproduced (prv_processor_test defect-pb-002 (ctest app.pb002): before, 5 of 7 checks fail (docs/engineering/evidence/beta3_2026-12-08/pb002_before.txt).); 2026-12-08 Correction implemented (b3/a-reliability.); 2026-12-08 Automated validation complete (ctest 17/17 (heritage 152/152 unchanged) on the package branch.); 2026-12-08 Awaiting independent verification (Not verified; not confirmed by the owner.); 2026-12-09 Reported (REOPENED by owner testing of Beta 3. Beta 3.1 Owner Testing Handover, 9 Dec 2026 (the owner's own wording was not passed on to engineering; quoted from the handover): 'This remains a critical issue. When the owner selects the Block section and presses Delete on macOS, notes elsewhere are deleted.'); 2026-12-09 Reproduced (By the code and by Beta 3's own test: Beta 3 passed a plain Delete / Backspace from the SEQUENCE list and the ARRANGER on to the pattern (its test asserted 'the note under the pattern's cursor is cleared'), and the BLOCK section never took the keyboard, so there too the key went to the pattern. The Beta 3 correction was the wrong rule, not a regression of it.); 2026-12-09 Correction implemented (integration/beta-3.1 (checkpoint 1; not pushed for a build).); 2026-12-09 Automated validation complete (Linux: see BETA_3_1_CHECKPOINT_1.md.); 2026-12-09 Awaiting independent verification (Not verified; not confirmed by the owner. Not run on macOS or Windows.)

### PB-003

- **Reproduction:** ui2_test S1 (5 skins): before '8 tracks, normal view: 1-8 shown (4 shown)' failed in skins 21-24 (docs/engineering/evidence/beta3_2026-12-08/ui2_sequencer_before.txt).
- **Expected:** unknown
- **Actual:** unknown
- **Notes:** Work package B. Linked to PF-008. Code reading only (not a reproduction): BIG VIEW is placed in the modern skins' button row; what is missing has to be established on the owner's description.
- **History:** 2026-12-08 Reported (Beta 3 Engineering Handover; identifier as given there.); 2026-12-08 Reproduction pending (Registered; reported, not reproduced.); 2026-12-08 Reproduced (ui2_test S1 (5 skins): before '8 tracks, normal view: 1-8 shown (4 shown)' failed in skins 21-24 (docs/engineering/evidence/beta3_2026-12-08/ui2_sequencer_before.txt).); 2026-12-08 Correction implemented (b3/b-sequencer.); 2026-12-08 Automated validation complete (ui2_test 205/205.); 2026-12-08 Awaiting independent verification (Not verified; not confirmed by the owner.)

### PB-004

- **Reproduction:** prv_processor_test defect-pb-004 (ctest app.pb004): before, 3 of 7 kinds of step stop playback (docs/engineering/evidence/beta3_2026-12-08/pb004_before.txt).
- **Expected:** Playback carries on through UNDO / REDO.
- **Actual:** Playback stopped.
- **Notes:** Work package A. Which kind of undo step (pattern, instrument, mixer, song-wide) is not stated.
- **History:** 2026-12-08 Reported (Beta 3 Engineering Handover; identifier as given there.); 2026-12-08 Reproduction pending (Registered; reported, not reproduced.); 2026-12-08 Reproduced (prv_processor_test defect-pb-004 (ctest app.pb004): before, 3 of 7 kinds of step stop playback (docs/engineering/evidence/beta3_2026-12-08/pb004_before.txt).); 2026-12-08 Correction implemented (b3/a-reliability.); 2026-12-08 Automated validation complete (ctest 17/17 (heritage 152/152 unchanged) on the package branch.); 2026-12-08 Awaiting independent verification (Not verified; not confirmed by the owner.)

### PB-005

- **Reproduction:** prv_drum_click_test (ctest drums.rehit): before, 9 ringing drums across both machines click on a re-hit (docs/engineering/evidence/beta3_2026-12-08/drums_rehit_before.txt); listening files in docs/engineering/evidence/beta3_2026-12-08/drum_wavs/.
- **Expected:** No click beyond the drum's own attack.
- **Actual:** A click on a re-hit while ringing.
- **Notes:** Work package A. Character DSP: any change needs measurement first and explicit acceptance (HERITAGE_DSP_POLICY; handover section 2: preserve the intended attack, no indiscriminate smoothing). Which voices, at note start / retrigger / end, and at what buffer size are not stated. A change to a character synth: offered for evaluation by ear and explicit acceptance, not accepted. If the owner's clicks are elsewhere (a first hit, the end of a sound, a particular buffer size), that is not yet reproduced.
- **History:** 2026-12-08 Reported (Beta 3 Engineering Handover; identifier as given there.); 2026-12-08 Reproduction pending (Registered; reported, not reproduced.); 2026-12-08 Reproduced (prv_drum_click_test (ctest drums.rehit): before, 9 ringing drums across both machines click on a re-hit (docs/engineering/evidence/beta3_2026-12-08/drums_rehit_before.txt); listening files in docs/engineering/evidence/beta3_2026-12-08/drum_wavs/.); 2026-12-08 Correction implemented (b3/a-reliability.); 2026-12-08 Automated validation complete (ctest 17/17 (heritage 152/152 unchanged) on the package branch.); 2026-12-08 Awaiting independent verification (Not verified; not confirmed by the owner.); 2026-12-08 Awaiting independent verification (Checkpoint 2: 5616e1a (roll study, four rings, hand-off check). Still not verified; TAIL against RAMP is for DSP-Lab and the owner.); 2026-12-08 Awaiting independent verification (Checkpoint 3: peak investigation and per-drum fade proposal recorded; product unchanged (3 ms).); 2026-12-08 Awaiting independent verification (Checkpoint 4: proposal written up for DSP-Lab (docs/engineering/DSP_LAB_SUBMISSION_DRUM_REHIT.md). Product unchanged (3 ms).); 2026-12-09 Awaiting independent verification (Owner report in Beta 3 testing: 'Remaining transients on the 808 and 909.' Not reproduced as a defect: which drum, single hits or repeats, and at what tempo were not given. Measurements gathered (PHASE_B_AUDIO_EVIDENCE.md section 2). No DSP changed; 3 ms kept.)

### PB-006

- **Reproduction:** prv_drum_click_test (ctest drums.rehit): before, 9 ringing drums across both machines click on a re-hit (docs/engineering/evidence/beta3_2026-12-08/drums_rehit_before.txt); listening files in docs/engineering/evidence/beta3_2026-12-08/drum_wavs/.
- **Expected:** No click beyond the drum's own attack.
- **Actual:** A click on a re-hit while ringing.
- **Notes:** Work package A. As PB-005. A change to a character synth: offered for evaluation by ear and explicit acceptance, not accepted. If the owner's clicks are elsewhere (a first hit, the end of a sound, a particular buffer size), that is not yet reproduced.
- **History:** 2026-12-08 Reported (Beta 3 Engineering Handover; identifier as given there.); 2026-12-08 Reproduction pending (Registered; reported, not reproduced.); 2026-12-08 Reproduced (prv_drum_click_test (ctest drums.rehit): before, 9 ringing drums across both machines click on a re-hit (docs/engineering/evidence/beta3_2026-12-08/drums_rehit_before.txt); listening files in docs/engineering/evidence/beta3_2026-12-08/drum_wavs/.); 2026-12-08 Correction implemented (b3/a-reliability.); 2026-12-08 Automated validation complete (ctest 17/17 (heritage 152/152 unchanged) on the package branch.); 2026-12-08 Awaiting independent verification (Not verified; not confirmed by the owner.); 2026-12-08 Awaiting independent verification (Checkpoint 2: 5616e1a (roll study, four rings, hand-off check). Still not verified; TAIL against RAMP is for DSP-Lab and the owner.); 2026-12-08 Awaiting independent verification (Checkpoint 3: peak investigation and per-drum fade proposal recorded; product unchanged (3 ms).); 2026-12-08 Awaiting independent verification (Checkpoint 4: proposal written up for DSP-Lab (docs/engineering/DSP_LAB_SUBMISSION_DRUM_REHIT.md). Product unchanged (3 ms).); 2026-12-09 Awaiting independent verification (Owner report in Beta 3 testing: 'Remaining transients on the 808 and 909.' Not reproduced as a defect: which drum, single hits or repeats, and at what tempo were not given. Measurements gathered (PHASE_B_AUDIO_EVIDENCE.md section 2). No DSP changed; 3 ms kept.)

### PB-007

- **Reproduction:** unknown
- **Expected:** unknown
- **Actual:** unknown
- **Notes:** Beta 3.1.
- **History:** 2026-12-09 Reported (Beta 3.1 Owner Testing Handover.); 2026-12-09 Reproduced (PatternEditor::helpHeight() depends on the cursor column and fed rowH(), viewFitsPage() and fontPx() in block views.); 2026-12-09 Correction implemented (integration/beta-3.1 (checkpoint 1; not pushed for a build).); 2026-12-09 Automated validation complete (Linux: see BETA_3_1_CHECKPOINT_1.md.); 2026-12-09 Awaiting independent verification (Not verified; not confirmed by the owner. Not run on macOS or Windows.)

### PB-008

- **Reproduction:** unknown
- **Expected:** unknown
- **Actual:** unknown
- **Notes:** Beta 3.1.
- **History:** 2026-12-09 Reported (Beta 3.1 Owner Testing Handover.); 2026-12-09 Reproduction pending (Phase B: evidence first; no DSP changed.)

### PB-009

- **Reproduction:** unknown
- **Expected:** unknown
- **Actual:** unknown
- **Notes:** Beta 3.1.
- **History:** 2026-12-09 Reported (Beta 3.1 Owner Testing Handover.); 2026-12-09 Reproduction pending (Phase B: evidence first; no DSP changed.); 2026-12-09 Not reproducible (Evidence in PHASE_B_AUDIO_EVIDENCE.md section 3; open to a specific example.)

## Feature requests (PF)

| ID | Reported | Owner's words | Technical description | Version / OS | Component | Sev | Priority | Related finding | Target | Status | Commit | Test | Verified | Owner |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| PF-001 | 2026-12-08 | (As given in the 'Beta 3 Engineering Handover' of 8 Dec 2026 - the owner's own wording was not passed on to engineering:) Select, cut, copy, paste and duplicate arrangement sections. | Implemented: in the ARRANGER, click / shift-click / drag to highlight positions, a click on a section's name selects the section; Cmd+C / X / V / D / A. Cut, copy, paste and duplicate now carry the section dividers that start inside the run (SEQUENCE list and SONG VIEW too); music a marked run is pasted in front of keeps its own section. A position is an instance: none of these copy or delete a block. | unknown (reported after 1.01.0-beta.2) / unknown | ArrangePage, sequence list, SongOps | unknown | unknown | unknown | Beta 3 (proposed; scope under review) | Awaiting independent verification | ad35de1 (integration/beta-3) | prv_engine_test testPositionRuns (model: every position's section); ui2_test A1 | Pending | unknown |
| PF-002 | 2026-12-08 | (As given in the 'Beta 3 Engineering Handover' of 8 Dec 2026 - the owner's own wording was not passed on to engineering:) Drag and rearrange sections. | Implemented: drag a highlighted run (or section) along the ARRANGER to a new place (a bar shows where it will go); Alt+Left / Right moves it one place. Section dividers move with their music (also for the existing moves in the SEQUENCE list and SONG VIEW, which used to leave the dividers where they were). | unknown (reported after 1.01.0-beta.2) / unknown | ArrangePage | unknown | unknown | unknown | Beta 3 (proposed; scope under review) | Awaiting independent verification | ad35de1 (integration/beta-3) | prv_engine_test testPositionRuns (every run to every place); ui2_test A1 | Pending | unknown |
| PF-003 | 2026-12-08 | (As given in the 'Beta 3 Engineering Handover' of 8 Dec 2026 - the owner's own wording was not passed on to engineering:) Bidirectional synchronisation between Block Menu, sequencer and arrangement. | Implemented: arrangement to block was already so (a position selected shows its block in the Block Menu and the pattern). New: a block picked in the Block Menu or the sequencer takes the song position to the next place in the song that plays it, so the ARRANGER, SEQUENCE list and SONG VIEW show it; a block the song does not play leaves the position alone. Not while the song plays, not on LIVE. Note: this moves where SONG play starts. | unknown (reported after 1.01.0-beta.2) / unknown | Block panel, PatternEditor, ArrangePage, editorState | unknown | unknown | unknown | Beta 3 (proposed; scope under review) | Awaiting independent verification | ad35de1 (integration/beta-3) | ui2_test A1 (3 skins) | Pending | unknown |
| PF-004 | 2026-12-08 | (As given in the 'Beta 3 Engineering Handover' of 8 Dec 2026 - the owner's own wording was not passed on to engineering:) Full, half, quarter and eighth block views, automatic vertical sizing, page navigation and scrollbar. | Implemented (checkpoint 3) and revised at checkpoint 4 on the owner's response: VIEW FULL on MUTATOR / POLAR now fits all 64 rows at 1440 x 940 - the pattern takes the spectrum's room while FULL is on and the block would not otherwise fit, and the smallest text is about 7 px type (rows 8 px or more). 1/4 and 1/8 (and every paged view) now share out the whole height among a page's rows. Unchanged: VIEW key, page keys, scrollbar, SCROLL as the default. | unknown (reported after 1.01.0-beta.2) / unknown | PatternEditor layout and scrolling | unknown | unknown | unknown | Beta 3 (proposed; scope under review) | Awaiting independent verification | integration/beta-3, checkpoint 4 commit | ui2_test P1 (3 skins); screens/view_full_skin21.png | Pending | unknown |
| PF-005 | 2026-12-08 | (As given in the 'Beta 3 Engineering Handover' of 8 Dec 2026 - the owner's own wording was not passed on to engineering:) Selected page looping. | Implemented: LOOP PAGE (the VIEW key's right-click menu, Cmd+K, or LOOP pressed with nothing marked while a paged view is shown): block play loops the lines of the page shown; another page picked, the loop goes with it (while playing, the play line gets there at the loop's or block's end). LOOP off turns it off. Uses the existing line loop. | unknown (reported after 1.01.0-beta.2) / unknown | PatternEditor, Player line loop | unknown | unknown | unknown | Beta 3 (proposed; scope under review) | Awaiting independent verification | da877dc (integration/beta-3) | ui2_test P1 (play line stays on the page; follows a page change) | Pending | unknown |
| PF-006 | 2026-12-08 | (As given in the 'Beta 3 Engineering Handover' of 8 Dec 2026 - the owner's own wording was not passed on to engineering:) Create and insert blocks directly from Song View. | Implemented: NEW BLOCK on SONG VIEW and NEW EMPTY BLOCK AFTER THIS in the shared right-click menu: a new empty block (as long as the current one) played by a new position after the highlight; one undo step. (The SEQUENCE panel's NEW already did this.) | unknown (reported after 1.01.0-beta.2) / unknown | Sequence list / ArrangePage, SongOps | unknown | unknown | unknown | Beta 3 (proposed; scope under review) | Awaiting independent verification | ad35de1 (integration/beta-3) | ui2_test A1 (3 skins) | Pending | unknown |
| PF-007 | 2026-12-08 | (As given in the 'Beta 3 Engineering Handover' of 8 Dec 2026 - the owner's own wording was not passed on to engineering:) Non-destructive sequencer sample fade-out and retrigger anti-click functionality. | unknown (not yet designed) | unknown (reported after 1.01.0-beta.2) / unknown | Player sample voices (Player.cpp) | unknown | unknown | unknown | Beta 3 (proposed; scope under review) | Triaged | unknown | unknown | unknown | unknown |
| PF-008 | 2026-12-08 | (As given in the 'Beta 3 Engineering Handover' of 8 Dec 2026 - the owner's own wording was not passed on to engineering:) Default eight tracks, maximum sixteen. Restore normal eight-track banking and use BIG VIEW for four-track presentation. Four-track banks: 1-4, 5-8, 9-12 and 13-16. Keep horizontal track banking independent of vertical zoom. Hidden tracks must continue playing. | Implemented: 8 tracks a page and banks 1-8 / 9-16; BIG VIEW 4 a page, banks 1-4, 5-8, 9-12, 13-16; a new set-up starts in the normal view (a saved choice is kept); songs already start with 8 tracks, 16 at most. Hidden tracks keep playing (notes counted on tracks 1-4 with bank 13-16 shown). Vertical zoom (PF-004) not yet built. | unknown (reported after 1.01.0-beta.2) / unknown | PatternEditor track pages; editorState.fourTrackView default | unknown | unknown | unknown | Beta 3 (proposed; scope under review) | Awaiting independent verification | 3303c90 (b3/b-sequencer) | ui2_test S1 (5 skins) | Pending | Pending |
| PF-009 | 2026-12-08 | (As given in the 'Beta 3 Engineering Handover' of 8 Dec 2026 - the owner's own wording was not passed on to engineering:) Integrate MUTATOR as a built-in instrument. Follow the approved Twisted Genetics shared development architecture. Use versioned shared DSP code and stable parameter identifiers. Do not create divergent copies of the DSP engine. Independent DSP-Lab validation and shared-core readiness are mandatory prerequisites for final integration acceptance. | unknown (not yet designed) | unknown (reported after 1.01.0-beta.2) / unknown | Built-in synths (BuiltinSynths), a shared MUTATOR DSP core from outside this repository | unknown | unknown | unknown | unknown (prerequisites / design approval first) | Triaged | unknown | unknown | unknown | unknown |
| PF-010 | 2026-12-08 | (As given in the 'Beta 3 Engineering Handover' of 8 Dec 2026 - the owner's own wording was not passed on to engineering:) Rename Paula's Revenge to Twisted Tracker. Retain the existing DNA double-helix logo used in MUTATOR and POLAR. Reuse the same logo in future branding. Do not redesign the logo. Preserve existing file compatibility, internal identifiers, automation IDs and plug-in compatibility. Repository renaming requires separate approval. | Implemented to the owner's checkpoint 4 decision: the standalone application is Twisted Tracker (Twisted Tracker.app / Twisted Tracker.exe, window title, title bar of every skin, MUTATOR / POLAR wordmark beside the unchanged DNA logo, HELP, diagnostics, messages, install notes, package names TwistedTracker-macOS / -Windows). Kept for compatibility: bundle identifier, plug-in and manufacturer codes, the .prv / .prvi extensions, and the Paula's Revenge folders and settings file (Documents, settings, logs, autosave, stem models). Repository not renamed. The manual PDFs keep their Paula's Revenge titles for this beta. Not checked natively until the Beta 3 build: that the renamed app finds the existing settings on macOS and Windows. | unknown (reported after 1.01.0-beta.2) / unknown | Product name: CMake, window title, about, docs; user folders named "Paula's Revenge" | unknown | unknown | unknown | Beta 3 (proposed; scope under review) | Awaiting independent verification | integration/beta-3, release-candidate commit (see PRIVATE_BETA_3.md) | prv_file_test (message text); CI package steps; CHOPPAGE comparison 25/25 | Pending | unknown |
| PF-011 | 2026-12-08 | (As given in the 'Beta 3 Engineering Handover' of 8 Dec 2026 - the owner's own wording was not passed on to engineering:) Introduce consistent user preset saving and loading for built-in synthesisers. Preserve complete sound-defining state and factory presets. Investigate interoperability with corresponding standalone AU/VST versions without assuming compatibility. | Implemented: user presets for the built-in synths existed (PRESETS... > SAVE THESE SETTINGS AS MY PRESET; kept on this computer for any song; factory presets listed first and untouched). Added: a user preset now holds the synth's whole settings block, not only its numbered controls - so HELIX's own tables come back with it (they were dropped before); and presets as files (EXPORT / IMPORT A PRESET FILE, .ttpreset: readable JSON with each control under its name, the values in order, and the settings block). Not covered by a preset: a sample the synth plays (GRANULAR, PAD) - SAVE INSTRUMENT keeps that. Interoperability with the stand-alone AU / VST synths: NOT assessed - their repositories are outside this session's permission to read; the file format is documented and self-describing so it can be assessed. No compatibility is claimed. | unknown (reported after 1.01.0-beta.2) / unknown | EnginePage presets, BuiltinSynths state | unknown | unknown | unknown | Beta 3 (proposed; scope under review) | Awaiting independent verification | integration/beta-3, checkpoint 4 commit | ui2_test I1: save, factory load, user load (controls and table), undo, export, import, a non-preset file refused | Pending | unknown |
| PF-012 | 2026-12-08 | (As given in the 'Beta 3 Engineering Handover' of 8 Dec 2026 - the owner's own wording was not passed on to engineering:) Real-time FX command editing. Reopening an existing FX command must display its current parameters. Changes must be audible on the next scheduled trigger while the block or song plays, without closing the command window or restarting playback. Support both FX columns, undo and safe parameter updates. | Implemented: the command window opened on a cell that already holds a command shows its value (it did) and now edits it in place: every change (a value, a digit, an example, another command) is written to the cell at once under the song lock, in either effect column, with the window open and playback running, so it is heard on the command's next trigger. One undo step for the visit; Return or a click outside keeps it; Esc puts back what the cell held. An empty cell is not written while the list is browsed (INSERT writes it). Chord commands keep their own list. 'Safe parameter updates': whole bytes written under the lock the player reads under. Beta 3.1: a double-click on an FX command (either column) opens the editor on that command with the cell's value, edited in place and heard as before; on a chord cell it opens the chord list. | unknown (reported after 1.01.0-beta.2) / unknown | CommandPicker, PatternEditor command entry, Player command reads | unknown | unknown | unknown | Beta 3.1 | Awaiting independent verification | HEAD of integration/beta-3 (checkpoint 3) | ui2_test F1 (2 skins): value shown, cell written with window open and block playing, peak before / after the next trigger, both columns, undo, Esc | Pending | Pending |
| PF-013 | 2026-12-08 | (As given in the 'Beta 3 Engineering Handover' of 8 Dec 2026 - the owner's own wording was not passed on to engineering:) Additional reverb and delay FX commands. Preserve existing DUB THROW functionality. Introduce a dedicated reverb throw. Introduce another delay type. Stereo ping-pong is the proposed additional delay, pending final design approval. Support real-time FX editing. Preserve effect tails and existing command compatibility. Review return routing and command-character availability before implementation. | unknown (not yet designed) | unknown (reported after 1.01.0-beta.2) / unknown | Commands.cpp, Player, Mixer sends / returns | unknown | unknown | unknown | Beta 3 (proposed; scope under review) | Triaged | unknown | unknown | unknown | unknown |
| PF-014 | 2026-12-08 | (As given in the 'Beta 3 Engineering Handover' of 8 Dec 2026 - the owner's own wording was not passed on to engineering:) Paste to Block, with a keyboard shortcut. Preserve normal Paste into the timeline. Proposed shortcut: Cmd/Ctrl+Shift+V, subject to conflict checks. | CORRECTED at checkpoint 3 after the owner's checkpoint 2 response (the checkpoint 2 implementation - pasting the copied positions as new copies of their blocks - was a misreading and is removed). Now: copy a block (COPY on its song position, COPY BLOCK in the Block Menu, Cmd+Shift+C in the pattern), select another block, PASTE TO BLOCK (Cmd/Ctrl+Shift+V; the SEQUENCE EDIT menu; the right-click menus; the Block Menu; a key on SONG VIEW). Every cell of all 16 tracks (note, instrument, both effect columns - so volume commands) and the block's automation go into the destination, which keeps its number, its name and every song position that plays it; no block and no position is made; one undo step, redo. Different lengths: it asks first (take the copy's length / keep this one's, saying how many of the lines left out hold notes or commands / cancel). Tracks: a copy with notes on tracks the song doesn't show keeps them and says so. Plain Paste unchanged. Engineering's additions not in the owner's list: the automation is copied too; the pattern's old PASTE BLOCK (which also replaced the name) is now this command. | unknown (reported after 1.01.0-beta.2) / unknown | ArrangePage / sequence clipboard, shortcut table | unknown | unknown | unknown | Beta 3 (proposed; scope under review) | Awaiting independent verification | da877dc (integration/beta-3) | prv_engine_test (pasteBlockContents: lengths, tracks, name, automation); ui2_test A1 (15 checks x 3 skins) | Pending | unknown |
| PF-015 | 2026-12-08 | (As given in the 'Beta 3 Engineering Handover' of 8 Dec 2026 - the owner's own wording was not passed on to engineering:) Purge Unused Instruments. Delete genuinely unused instruments, compact remaining hexadecimal instrument numbers and update every affected reference throughout the project. Requires: preview of affected items, confirmation before deletion, atomic reference remapping, undo and redo, referential-integrity checks, save/reopen regression testing, preservation of musical playback, no deletion of external sample files or saved presets. | Implemented: PURGE UNUSED INSTRUMENTS (the instrument's right-click, MORE, and the command list). What holds an instrument number in a song (audited in the code, all moved together): every cell's instrument column in every block; $xx TABLE commands in cells and in instruments' own TABLE rows; automation and modulation targets in three forms (an instrument's insert slot, its knobs, its MACROs) held by block lanes, track AUTO knobs, the modulators' routes, the instruments' MACRO routes and instrument knobs; a GRANULAR synth's sample-from instrument; and the three per-instrument arrays (the instruments, their mixer inserts, their MACROs). MIDI-learn holds control numbers on the slot, which moves with its instrument. 'Used' means: named by a note or $ command, aimed at by a lane / AUTO / modulator (an instrument's own knobs and MACROs don't count), a LAYER, or - followed down the chain - named by a used instrument's TABLE or GRANULAR. Preview: each unused instrument in hex with its name, how many stay and how many change number. Confirm or cancel. Applied on a copy of the song, re-planned (a stale plan is refused), checked by a reference checker (instruments and blocks), then exchanged for the song whole, so hosted plug-ins are made again from their saved settings at their new numbers, as when a song is opened. One undo step holds the whole song (plug-in settings captured first); redo likewise. Refused while playing. Nothing on disk is touched. NOT tested with a real VST / AU instrument loaded: the test rigs here cannot host one; the plug-in settings bytes are shown to travel with the instrument. Needs a native check with a plug-in instrument before acceptance. | unknown (reported after 1.01.0-beta.2) / unknown | SongOps, History (whole-song step), PaulaProcessor::exchangeSong, Instrument panel | unknown | unknown | unknown | Beta 3 (proposed; scope under review) | Awaiting independent verification | integration/beta-3, release-candidate commit (see PRIVATE_BETA_3.md) | prv_engine_test testInstrumentPurge (250 random songs against a name-based model: every note, $ command, table row, lane, AUTO, modulator and MACRO route names the same instrument after; inserts and MACRO values travel; a second purge finds nothing; a stale plan is refused); ui2_test I1 (preview, cancel, apply, selection follows, save and read back, undo, redo, nothing unused, refused while playing) | Pending | unknown |
| PF-016 | 2026-12-08 | (As given in the 'Beta 3 Engineering Handover' of 8 Dec 2026 - the owner's own wording was not passed on to engineering:) Purge Unused Blocks. Delete unused blocks, compact remaining block numbers and update all arrangement and dependent references. Same requirements as PF-015. | Implemented: PURGE UNUSED BLOCKS (the Block panel's right-click and MORE, Cmd+K). References to a block number in a song: the song's positions and the instruments' phrases (audited: nothing else). Preview: the blocks nothing plays, by number and name, each marked EMPTY or HAS NOTES. Confirmation: delete all, delete only the empty ones, or cancel. Applied on a copy, every reference checked against the plan before anything moves, the result checked by a reference checker, then swapped in under the lock as one undo step; refused while playing. The editor's block and loop follow. Nothing on disk is touched. Found on the way and corrected: the structure undo did not hold phrases, so UNDO of the existing DELETE BLOCK brought the blocks back but left phrases renumbered; it now holds them. | unknown (reported after 1.01.0-beta.2) / unknown | SongOps (new), sequence, sections, lane, editor state | unknown | unknown | unknown | Beta 3 (proposed; scope under review) | Awaiting independent verification | integration/beta-3, checkpoint 4 commit | prv_engine_test testBlockPurge (300 random songs against a model: what every position and phrase plays is unchanged; plan for another song or a block in use refused); ui2_test I1 (preview, cancel, empty-only, all, undo / redo, save and reopen, refused while playing) | Pending | unknown |
| PF-017 | 2026-12-09 | Beta 3.1 Owner Testing Handover, 9 Dec 2026 (the owner's own wording was not passed on to engineering; quoted from the handover): 'The owner has clarified that the separate SONG VIEW is not wanted. Consolidate its useful functionality into ARRANGER and the Block section before removing it.' (cut / copy / paste / rearrange; single and multiple selection; drag and drop; synchronised arrangement and block changes; new blocks in ARRANGER; markers made by highlighting and clicking the marker area; double-click block and marker names to rename inline; right-click menus instead of extra buttons) 'Correct the existing marker interaction, which jumps to the previous section name instead of creating a new marker. Improve Arranger scrolling and navigation.' | Implemented. SONG VIEW: its key is gone from the SEQUENCE panel and the command list; anything that still asks for the page gets the pattern with the ARRANGER (the page's source is still in the tree, unreachable; to be deleted once this is accepted). What it had and the ARRANGER lacked: nothing that isn't now there or in the SEQUENCE panel (its minimap -> the ARRANGER's scroll bar; SET -> the SEQUENCE panel's BLOCK box). ARRANGER: three header rows - marker, position number, block name (its number when unnamed). Markers: positions highlighted, then a click in the marker row over them -> a box for a NEW marker that covers the highlight (the marker it was inside carries on after it); a double-click on a marker's name edits it; a double-click elsewhere in the marker row makes a new marker AT THAT POSITION (reproduced defect: Beta 3 opened the name of the section the position was in - the previous marker). Block names: a double-click on the name, the number or a clip. New blocks: a + cell after the last position (and the right-click menu, as before). Scrolling: a scroll bar under the clips (drag, or click beside it for a page), Home / End / Page Up / Page Down, the wheel as before. SEQUENCE list: a marker's name is typed in its row (was a dialog). Selection, drag, cut / copy / paste / duplicate and the shared right-click menu are Beta 3's, unchanged. | 1.01.0-beta.3 / macOS (as far as stated) | ArrangeLane, SequencePanel, PaulaEditor | unknown | unknown | PF-001, PF-002, PF-006, PG-003, PG-005, PG-009 | Beta 3.1 | Awaiting independent verification | none | ui2_test (markers from a highlight, new marker where clicked, block rename in ARRANGER and SEQUENCE, + cell, Home / End, SONG VIEW redirect) | Pending | Pending |
| PF-018 | 2026-12-09 | Beta 3.1 Owner Testing Handover, 9 Dec 2026 (the owner's own wording was not passed on to engineering; quoted from the handover): 'Fit hosted AU/VST plugin interfaces within the available window space where supported by the plugin. Preserve aspect ratio and readability. Provide scrolling or appropriate fallback for fixed-size editors. Add a Back button to plugin and EQ windows that returns to the previous relevant page.' | Not started. | 1.01.0-beta.3 / macOS (as far as stated) | SynthPage (hosted editors), EQ / FX page | unknown | unknown | none | Beta 3.1 | Triaged | none | none yet | Not started | Not started |
| PF-019 | 2026-12-09 | Beta 3.1 Owner Testing Handover, 9 Dec 2026 (the owner's own wording was not passed on to engineering; quoted from the handover): 'Provide an accessible autosave enable/disable control and clearly indicate its current state. Preserve existing crash recovery functionality.' | Not started. | 1.01.0-beta.3 / macOS (as far as stated) | Autosave, settings | unknown | unknown | none | Beta 3.1 | Triaged | none | none yet | Not started | Not started |
| PF-020 | 2026-12-09 | Beta 3.1 Owner Testing Handover, 9 Dec 2026 (the owner's own wording was not passed on to engineering; quoted from the handover): 'Add MP3 as an optional format for full-song export. Retain WAV and existing stem export behaviour. Review encoder dependencies and licensing before implementation.' | Not started. The licence and dependency review comes first, as instructed. | 1.01.0-beta.3 / macOS (as far as stated) | Render / export | unknown | unknown | none | Beta 3.1 | Triaged | none | none yet | Not started | Not started |
| PF-021 | 2026-12-09 | Beta 3.1 Owner Testing Handover, 9 Dec 2026 (the owner's own wording was not passed on to engineering; quoted from the handover): 'Add a notepad for recording notes about the current song or project. Notes must persist when the project is saved and reopened.' | Not started. Needs a new song-file section (a format version step, as track names were: older betas would not open a song that has notes). | 1.01.0-beta.3 / macOS (as far as stated) | Song file, a new page or panel | unknown | unknown | none | Beta 3.1 | Triaged | none | none yet | Not started | Not started |
| PF-022 | 2026-12-09 | Beta 3.1 Owner Testing Handover, 9 Dec 2026 (the owner's own wording was not passed on to engineering; quoted from the handover): 'Add a separate application-wide area for recording bugs, feature requests and GUI suggestions. This must remain accessible across different songs and projects. Provide a straightforward way to copy or export feedback for engineering review.' | Not started. | 1.01.0-beta.3 / macOS (as far as stated) | Application settings / data folder | unknown | unknown | none | Beta 3.1 | Triaged | none | none yet | Not started | Not started |

### PF-001

- **Reproduction:** unknown
- **Expected:** unknown
- **Actual:** unknown
- **Notes:** Work package C. Preserve shared block references; removing an arrangement instance is not deleting its block (handover section 4).
- **History:** 2026-12-08 Reported (Beta 3 Engineering Handover; identifier as given there.); 2026-12-08 Triaged (Registered; registered request, not approved for implementation and not implemented.); 2026-12-08 Approved for implementation (Owner's checkpoint 1 response: 'Complete the Arranger and block-editing improvements'; approved to continue without further planning stages.); 2026-12-08 Correction implemented (integration/beta-3 ad35de1.); 2026-12-08 Automated validation complete (ui2_test 310/310, ctest 18/18 (heritage 152/152), CHOPPAGE 25/25. Linux only: not built on macOS / Windows.); 2026-12-08 Awaiting independent verification (Not verified; not confirmed by the owner.)

### PF-002

- **Reproduction:** unknown
- **Expected:** unknown
- **Actual:** unknown
- **Notes:** Work package C. Depends on PF-001's selection model.
- **History:** 2026-12-08 Reported (Beta 3 Engineering Handover; identifier as given there.); 2026-12-08 Triaged (Registered; registered request, not approved for implementation and not implemented.); 2026-12-08 Approved for implementation (Owner's checkpoint 1 response: 'Complete the Arranger and block-editing improvements'; approved to continue without further planning stages.); 2026-12-08 Correction implemented (integration/beta-3 ad35de1.); 2026-12-08 Automated validation complete (ui2_test 310/310, ctest 18/18 (heritage 152/152), CHOPPAGE 25/25. Linux only: not built on macOS / Windows.); 2026-12-08 Awaiting independent verification (Not verified; not confirmed by the owner.)

### PF-003

- **Reproduction:** unknown
- **Expected:** unknown
- **Actual:** unknown
- **Notes:** Work package C. Foundation for PF-001 / 002 / 006 and PG-005.
- **History:** 2026-12-08 Reported (Beta 3 Engineering Handover; identifier as given there.); 2026-12-08 Triaged (Registered; registered request, not approved for implementation and not implemented.); 2026-12-08 Approved for implementation (Owner's checkpoint 1 response: 'Complete the Arranger and block-editing improvements'; approved to continue without further planning stages.); 2026-12-08 Correction implemented (integration/beta-3 ad35de1.); 2026-12-08 Automated validation complete (ui2_test 310/310, ctest 18/18 (heritage 152/152), CHOPPAGE 25/25. Linux only: not built on macOS / Windows.); 2026-12-08 Awaiting independent verification (Not verified; not confirmed by the owner.)

### PF-004

- **Reproduction:** unknown
- **Expected:** unknown
- **Actual:** unknown
- **Notes:** Work package B. Vertical zoom; must stay independent of horizontal track banking (PF-008).
- **History:** 2026-12-08 Reported (Beta 3 Engineering Handover; identifier as given there.); 2026-12-08 Triaged (Registered; registered request, not approved for implementation and not implemented.); 2026-12-08 Approved for implementation (Owner's checkpoint 1 and 2 responses: continue remaining development.); 2026-12-08 Correction implemented (integration/beta-3 da877dc (integration/beta-3).); 2026-12-08 Automated validation complete (ui2_test 427/427, ctest 18/18 (heritage 152/152), CHOPPAGE 25/25. Linux only.); 2026-12-08 Awaiting independent verification (Not verified; not confirmed by the owner.); 2026-12-08 Awaiting independent verification (Checkpoint 4: FULL fits on the modern skins; quarter and eighth views fill the height.)

### PF-005

- **Reproduction:** unknown
- **Expected:** unknown
- **Actual:** unknown
- **Notes:** Work package B. Depends on PF-004's pages.
- **History:** 2026-12-08 Reported (Beta 3 Engineering Handover; identifier as given there.); 2026-12-08 Triaged (Registered; registered request, not approved for implementation and not implemented.); 2026-12-08 Approved for implementation (Owner's checkpoint 1 and 2 responses: continue remaining development.); 2026-12-08 Correction implemented (integration/beta-3 da877dc (integration/beta-3).); 2026-12-08 Automated validation complete (ui2_test 427/427, ctest 18/18 (heritage 152/152), CHOPPAGE 25/25. Linux only.); 2026-12-08 Awaiting independent verification (Not verified; not confirmed by the owner.)

### PF-006

- **Reproduction:** unknown
- **Expected:** unknown
- **Actual:** unknown
- **Notes:** Work package C.
- **History:** 2026-12-08 Reported (Beta 3 Engineering Handover; identifier as given there.); 2026-12-08 Triaged (Registered; registered request, not approved for implementation and not implemented.); 2026-12-08 Approved for implementation (Owner's checkpoint 1 response: 'Complete the Arranger and block-editing improvements'; approved to continue without further planning stages.); 2026-12-08 Correction implemented (integration/beta-3 ad35de1.); 2026-12-08 Automated validation complete (ui2_test 310/310, ctest 18/18 (heritage 152/152), CHOPPAGE 25/25. Linux only: not built on macOS / Windows.); 2026-12-08 Awaiting independent verification (Not verified; not confirmed by the owner.)

### PF-007

- **Reproduction:** unknown
- **Expected:** unknown
- **Actual:** unknown
- **Notes:** Work package B. Touches sample playback: must be optional and off by default, with the heritage baseline (152 renders) unchanged when off; needs design review and explicit acceptance as a DSP change.
- **History:** 2026-12-08 Reported (Beta 3 Engineering Handover; identifier as given there.); 2026-12-08 Triaged (Registered; registered request, not approved for implementation and not implemented.)

### PF-008

- **Reproduction:** unknown
- **Expected:** unknown
- **Actual:** unknown
- **Notes:** Work package B. Linked to PB-003. Code reading: songs already start with 8 tracks (max 16); BIG VIEW currently starts on.
- **History:** 2026-12-08 Reported (Beta 3 Engineering Handover; identifier as given there.); 2026-12-08 Triaged (Registered; registered request, not approved for implementation and not implemented.); 2026-12-08 Approved for implementation (Owner's direction of 8 Dec 2026 (checkpoint 0 response): proceed with the agreed sequencer, transport, Arranger and instrument improvements.); 2026-12-08 Correction implemented (b3/b-sequencer.); 2026-12-08 Automated validation complete (ui2_test 205/205.); 2026-12-08 Awaiting independent verification (Not verified; not confirmed by the owner.)

### PF-009

- **Reproduction:** unknown
- **Expected:** unknown
- **Actual:** unknown
- **Notes:** Work package D. Blocked on prerequisites outside this repository (shared core, DSP-Lab validation); reading another Twisted Genetics repository needs authorisation.
- **History:** 2026-12-08 Reported (Beta 3 Engineering Handover; identifier as given there.); 2026-12-08 Triaged (Registered; registered request, not approved for implementation and not implemented.)

### PF-010

- **Reproduction:** unknown
- **Expected:** unknown
- **Actual:** unknown
- **Notes:** Work package F. The user's Documents and application-data folders (Songs, Instruments, Autosave, settings, logs, stem models) are named "Paula's Revenge": they must keep working. The Amiga-era skins' own title art needs a decision.
- **History:** 2026-12-08 Reported (Beta 3 Engineering Handover; identifier as given there.); 2026-12-08 Triaged (Registered; registered request, not approved for implementation and not implemented.); 2026-12-08 Approved for implementation (Owner's checkpoint responses 1-3: complete the remaining Beta 3 requirements.); 2026-12-08 In development (Checkpoint 4: display name done; application / plug-in file names and folders unchanged pending the owner.); 2026-12-09 Correction implemented (Beta 3 release candidate.); 2026-12-09 Automated validation complete (ui2_test 520/520, ctest 18/18 (Linux; see PRIVATE_BETA_3.md for the native builds). Renamed packages not yet built natively at the time of this entry.); 2026-12-09 Awaiting independent verification (Not verified; not confirmed by the owner.)

### PF-011

- **Reproduction:** unknown
- **Expected:** unknown
- **Actual:** unknown
- **Notes:** Work package D. Code reading: the synth page already has a preset save; what is inconsistent or missing per synth has to be surveyed. Interoperability is an investigation, not a commitment.
- **History:** 2026-12-08 Reported (Beta 3 Engineering Handover; identifier as given there.); 2026-12-08 Triaged (Registered; registered request, not approved for implementation and not implemented.); 2026-12-08 Approved for implementation (Owner's checkpoint responses 1-3: complete the remaining Beta 3 requirements.); 2026-12-08 Correction implemented (Checkpoint 4.); 2026-12-08 Automated validation complete (ui2_test 483/483, prv_engine_test, ctest (see BETA_3_CHECKPOINT_4.md). Linux only.); 2026-12-08 Awaiting independent verification (Not verified; not confirmed by the owner.); 2026-12-09 Awaiting independent verification (Extended (Phase C item 7, not started). Beta 3.1 Owner Testing Handover, 9 Dec 2026 (the owner's own wording was not passed on to engineering; quoted from the handover): 'Provide a consistent preset control for built-in synthesisers: current preset name, previous and next preset arrows, preset selection menu, factory and user presets, Save Preset and Save As, live auditioning while browsing. Save Preset saves the synthesiser patch. Save Instrument saves the complete instrument, including the patch, associated effects, hosted plugins and instrument settings.')

### PF-012

- **Reproduction:** unknown
- **Expected:** unknown
- **Actual:** unknown
- **Notes:** Work package E.
- **History:** 2026-12-08 Reported (Beta 3 Engineering Handover; identifier as given there.); 2026-12-08 Triaged (Registered; registered request, not approved for implementation and not implemented.); 2026-12-08 Approved for implementation (Owner's checkpoint 1 and 2 responses: continue remaining development.); 2026-12-08 Correction implemented (integration/beta-3 HEAD of integration/beta-3 (checkpoint 3).); 2026-12-08 Automated validation complete (ui2_test 427/427, ctest 18/18 (heritage 152/152), CHOPPAGE 25/25. Linux only.); 2026-12-08 Awaiting independent verification (Not verified; not confirmed by the owner.); 2026-12-09 Reported (ADDITION. Beta 3.1 Owner Testing Handover, 9 Dec 2026 (the owner's own wording was not passed on to engineering; quoted from the handover): 'Double-clicking an existing FX command must open its editor with that command already selected and its current value displayed. Retain real-time auditioning and editing during playback.'); 2026-12-09 Reproduced (PatternEditor::mouseDoubleClick returned at once for any click below the track headers: a double-click on a command did nothing (the editor was the right-click's).); 2026-12-09 Correction implemented (integration/beta-3.1 (checkpoint 1; not pushed for a build).); 2026-12-09 Automated validation complete (Linux: see BETA_3_1_CHECKPOINT_1.md.); 2026-12-09 Awaiting independent verification (Not verified; not confirmed by the owner. Not run on macOS or Windows.)

### PF-013

- **Reproduction:** unknown
- **Expected:** unknown
- **Actual:** unknown
- **Notes:** Work package E. Depends on PF-012. Design approval pending (delay type, routing, command characters). File format: new commands must not change the meaning of existing songs.
- **History:** 2026-12-08 Reported (Beta 3 Engineering Handover; identifier as given there.); 2026-12-08 Triaged (Registered; registered request, not approved for implementation and not implemented.)

### PF-014

- **Reproduction:** unknown
- **Expected:** unknown
- **Actual:** unknown
- **Notes:** Work package C. Depends on PF-001's clipboard.
- **History:** 2026-12-08 Reported (Beta 3 Engineering Handover; identifier as given there.); 2026-12-08 Triaged (Registered; registered request, not approved for implementation and not implemented.); 2026-12-08 Approved for implementation (Owner's checkpoint 1 response: 'Complete the Arranger and block-editing improvements'; approved to continue without further planning stages.); 2026-12-08 Correction implemented (integration/beta-3 ad35de1.); 2026-12-08 Automated validation complete (ui2_test 310/310, ctest 18/18 (heritage 152/152), CHOPPAGE 25/25. Linux only: not built on macOS / Windows.); 2026-12-08 Awaiting independent verification (Not verified; not confirmed by the owner.); 2026-12-08 Correction implemented (Corrected implementation, da877dc. The checkpoint 2 version (ad35de1) is withdrawn.); 2026-12-08 Automated validation complete (ui2_test 427/427, ctest 18/18 (heritage 152/152), CHOPPAGE 25/25. Linux only.); 2026-12-08 Awaiting independent verification (Not verified; not confirmed by the owner.)

### PF-015

- **Reproduction:** unknown
- **Expected:** unknown
- **Actual:** unknown
- **Notes:** Work package C. High-risk structural edit: needs a complete inventory of instrument references first, and independent validation.
- **History:** 2026-12-08 Reported (Beta 3 Engineering Handover; identifier as given there.); 2026-12-08 Triaged (Registered; registered request, not approved for implementation and not implemented.); 2026-12-08 Triaged (Checkpoint 4: reference audit recorded; implementation not started. Next, on its own.); 2026-12-09 Approved for implementation (Owner's checkpoint 4 response: 'Complete Purge Unused Instruments with comprehensive reference remapping, plugin state preservation, integrity checking and atomic undo/redo.'); 2026-12-09 Correction implemented (Beta 3 release candidate.); 2026-12-09 Automated validation complete (ui2_test 520/520, ctest 18/18 (Linux; see PRIVATE_BETA_3.md for the native builds). Not exercised with a hosted plug-in.); 2026-12-09 Awaiting independent verification (Not verified; not confirmed by the owner.)

### PF-016

- **Reproduction:** unknown
- **Expected:** unknown
- **Actual:** unknown
- **Notes:** Work package C. High-risk structural edit; shares the remapping and integrity checker with PF-015.
- **History:** 2026-12-08 Reported (Beta 3 Engineering Handover; identifier as given there.); 2026-12-08 Triaged (Registered; registered request, not approved for implementation and not implemented.); 2026-12-08 Approved for implementation (Owner's checkpoint responses 1-3: complete the remaining Beta 3 requirements.); 2026-12-08 Correction implemented (Checkpoint 4.); 2026-12-08 Automated validation complete (ui2_test 483/483, prv_engine_test, ctest (see BETA_3_CHECKPOINT_4.md). Linux only.); 2026-12-08 Awaiting independent verification (Not verified; not confirmed by the owner.)

### PF-017

- **Reproduction:** unknown
- **Expected:** unknown
- **Actual:** unknown
- **Notes:** Beta 3.1.
- **History:** 2026-12-09 Reported (Beta 3.1 Owner Testing Handover.); 2026-12-09 Reproduced (The marker defect: ArrangeLane::renameSectionAt edited the section enclosing the clicked position.); 2026-12-09 Approved for implementation (The handover instructs it (Phase A).); 2026-12-09 Correction implemented (integration/beta-3.1 (checkpoint 1; not pushed for a build).); 2026-12-09 Automated validation complete (Linux: see BETA_3_1_CHECKPOINT_1.md.); 2026-12-09 Awaiting independent verification (Not verified; not confirmed by the owner. Not run on macOS or Windows.)

### PF-018

- **Reproduction:** unknown
- **Expected:** unknown
- **Actual:** unknown
- **Notes:** Beta 3.1.
- **History:** 2026-12-09 Reported (Beta 3.1 Owner Testing Handover.); 2026-12-09 Triaged (Phase C: registered, not started (the handover puts Phase A and the audio investigations first).)

### PF-019

- **Reproduction:** unknown
- **Expected:** unknown
- **Actual:** unknown
- **Notes:** Beta 3.1.
- **History:** 2026-12-09 Reported (Beta 3.1 Owner Testing Handover.); 2026-12-09 Triaged (Phase C: registered, not started (the handover puts Phase A and the audio investigations first).)

### PF-020

- **Reproduction:** unknown
- **Expected:** unknown
- **Actual:** unknown
- **Notes:** Beta 3.1.
- **History:** 2026-12-09 Reported (Beta 3.1 Owner Testing Handover.); 2026-12-09 Triaged (Phase C: registered, not started (the handover puts Phase A and the audio investigations first).)

### PF-021

- **Reproduction:** unknown
- **Expected:** unknown
- **Actual:** unknown
- **Notes:** Beta 3.1.
- **History:** 2026-12-09 Reported (Beta 3.1 Owner Testing Handover.); 2026-12-09 Triaged (Phase C: registered, not started (the handover puts Phase A and the audio investigations first).)

### PF-022

- **Reproduction:** unknown
- **Expected:** unknown
- **Actual:** unknown
- **Notes:** Beta 3.1.
- **History:** 2026-12-09 Reported (Beta 3.1 Owner Testing Handover.); 2026-12-09 Triaged (Phase C: registered, not started (the handover puts Phase A and the audio investigations first).)

## GUI and usability (PG)

| ID | Reported | Owner's words | Technical description | Version / OS | Component | Sev | Priority | Related finding | Target | Status | Commit | Test | Verified | Owner |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| PG-001 | 2026-12-08 | (As given in the 'Beta 3 Engineering Handover' of 8 Dec 2026 - the owner's own wording was not passed on to engineering:) Display actual bar count per block. | Implemented: the Block Menu's title gives the block's length in bars (16 lines to the bar: 64 lines = 4 BARS, 24 = 1.5 BARS), after the name when both fit. The right-click menu's title gives it for a song position's block. Not taken from tempo or speed commands: a block that changes speed is still counted at 16 lines to the bar. | unknown (reported after 1.01.0-beta.2) / unknown | Block panel (Panels.cpp BlockPanel), sequence list | unknown | unknown | unknown | Beta 3 (proposed; scope under review) | Awaiting independent verification | ad35de1 (integration/beta-3) | prv_engine_test testPositionRuns (blockBarsText); ui2_test A1 | Pending | unknown |
| PG-002 | 2026-12-08 | (As given in the 'Beta 3 Engineering Handover' of 8 Dec 2026 - the owner's own wording was not passed on to engineering:) Inline block-name editing using double-click. | Implemented: a double-click on the Block Menu's title (or BLOCK NAME in its right-click menu) opens the name in a box where it stands; Return or a click elsewhere keeps it, Esc leaves it; one undo step. The double-click on a row of the SEQUENCE list / SONG VIEW still opens that block in the pattern (not taken away). Beta 3.1: a block's name is edited in place by a double-click on it in the SEQUENCE list (in its row) and in the ARRANGER (shown under the position number; a double-click there or on a clip), as well as in the BLOCK panel's title. | unknown (reported after 1.01.0-beta.2) / unknown | Block panel / sequence list (Panels.cpp) | unknown | unknown | unknown | Beta 3.1 | Awaiting independent verification | ad35de1 (integration/beta-3) | ui2_test A1 (3 skins) | Pending | Pending |
| PG-003 | 2026-12-08 | (As given in the 'Beta 3 Engineering Handover' of 8 Dec 2026 - the owner's own wording was not passed on to engineering:) Inline marker-name editing using double-click. | Implemented: a double-click on a section's name in the ARRANGER's header, or in the label zone of a SONG VIEW row, edits it where it stands (an empty name removes the divider; where there is none, a new section starts there); one undo step. In SONG VIEW a single click in the label zone no longer opens the dialog (SECTION and the right-click still do). The SEQUENCE list's label click still opens the dialog. | unknown (reported after 1.01.0-beta.2) / unknown | Section markers: sequence list / arranger | unknown | unknown | unknown | Beta 3 (proposed; scope under review) | Awaiting independent verification | ad35de1 (integration/beta-3) | ui2_test A1 (3 skins) | Pending | unknown |
| PG-004 | 2026-12-08 | (As given in the 'Beta 3 Engineering Handover' of 8 Dec 2026 - the owner's own wording was not passed on to engineering:) Automatic capitalisation of names, preserving manual overrides where appropriate. | Implemented to the owner's checkpoint 4 rule: a name typed in lower case gets the first letter of each word capitalised (Title Case); a name typed with any capital letter in it is kept exactly as typed (the manual override). Covers block, section, instrument, track and song-name boxes. Shown as stored on MUTATOR; the 21 retro skins and POLAR show capitals only, as their typography always has - the stored name is not changed by that. Beta 3.1: the capital goes in as the letter is typed, at the start of each word, in every name box (block, marker, instrument, track, song) - also when a word is added to a name that already has capitals. The override: Backspace straight after an automatic capital takes it out and leaves the rest of that name exactly as typed. A name set without typing (pasted whole) follows the Beta 3 rule. Retro skins and POLAR still show capitals only. | unknown (reported after 1.01.0-beta.2) / unknown | Name entry (blocks, markers, instruments, songs) | unknown | unknown | unknown | Beta 3.1 | Awaiting independent verification | integration/beta-3, release-candidate commit (see PRIVATE_BETA_3.md) | ui2_test A1, I1 (Title Case, override kept as typed, shown-name rule per skin) | Pending | Pending |
| PG-005 | 2026-12-08 | (As given in the 'Beta 3 Engineering Handover' of 8 Dec 2026 - the owner's own wording was not passed on to engineering:) Contextual right-click editing menus. | Implemented: one right-click menu for a song position, the same in the ARRANGER, the SEQUENCE list and SONG VIEW: COPY, CUT, PASTE, PASTE TO BLOCK, DUPLICATE, REMOVE FROM THE SONG (THE BLOCK STAYS), SELECT THE WHOLE SECTION, PLAY BLOCK AGAIN, NEW EMPTY BLOCK, SECTION NAME, BLOCK NAME, CLONE IN PLACE, COMBINE, LOOP SELECTION. | unknown (reported after 1.01.0-beta.2) / unknown | Arranger and Song View (ArrangePage, sequence list); ChoiceBox menus | unknown | unknown | unknown | Beta 3 (proposed; scope under review) | Awaiting independent verification | ad35de1 (integration/beta-3) | ui2_test A1 (3 skins) | Pending | unknown |
| PG-006 | 2026-12-08 | (As given in the 'Beta 3 Engineering Handover' of 8 Dec 2026 - the owner's own wording was not passed on to engineering:) Double-click to edit or rename wherever appropriate. | Implemented for block names (Block panel title), section names (ARRANGER header, SONG VIEW), instrument names (a double-click on the name in its row; NAME..., Cmd+R and the right-click now edit there too; a double-click on the number or picture still opens the instrument) and the song's name (a double-click on it in the title area: an unsaved song takes the name; a saved one goes to SAVE AS under the new name - no file is renamed or deleted). Track names (owner's checkpoint 4 decision): a double-click on a track's name area in its header edits it there, in every skin; up to 16 characters; one undo step. Stored in a new song-file section, version 38. A song with no track names is still written as version 37 and opens in Beta 1 and Beta 2; the first track name in a song says that the saved file won't open in them, the SAVED message repeats it, and a save that would replace an older-format file first keeps the original beside it as '<name> (before track names).prv'. Older songs open unchanged (COMPAT-001 frozen v37 file). | unknown (reported after 1.01.0-beta.2) / unknown | Application-wide: lists and name fields | unknown | unknown | unknown | Beta 3 (proposed; scope under review) | Awaiting independent verification | integration/beta-3, release-candidate commit (see PRIVATE_BETA_3.md) | ui2_test A1, I1 (track rename, version 37 / 38, the warning, undo); prv_file_test COMPAT-001, COMPAT-002 | Pending | unknown |
| PG-007 | 2026-12-08 | (As given in the 'Beta 3 Engineering Handover' of 8 Dec 2026 - the owner's own wording was not passed on to engineering:) Modernise all 21 original skins using the quality and usability standards established by MUTATOR and POLAR. Retain each skin's original colours, identity and general appearance. Do not redesign the mixer. Preserve CHOPPAGE's appearance and functionality. Submit representative designs for owner approval before committing to the full skin programme. | unknown (not yet designed) | unknown (reported after 1.01.0-beta.2) / unknown | Theme / Widgets / every page's retro drawing | unknown | unknown | unknown | unknown (prerequisites / design approval first) | Triaged | unknown | unknown | unknown | unknown |
| PG-008 | 2026-12-08 | (As given in the 'Beta 3 Engineering Handover' of 8 Dec 2026 - the owner's own wording was not passed on to engineering:) Clicking track names must not mute tracks. Retain dedicated Mute and Solo buttons. | Implemented: a click on a track's name selects the track and no longer mutes it. Mute / solo: the M and S keys (modern skins); in the retro skins the scopes under the name (click: mute; right-click or Alt: solo) and the mixer's MUTE / SOLO. The retro skins' headers have no M / S keys of their own (their drawing is unchanged). | unknown (reported after 1.01.0-beta.2) / unknown | PatternEditor track header (muteRect); MixerPage strip name | unknown | unknown | unknown | Beta 3 (proposed; scope under review) | Awaiting independent verification | 3303c90 (b3/b-sequencer) | ui2_test S1 (5 skins) | Pending | Pending |
| PG-009 | 2026-12-08 | (As given in the 'Beta 3 Engineering Handover' of 8 Dec 2026 - the owner's own wording was not passed on to engineering:) Rename The Lane to Arranger and provide direct ARRANGER access from the main window. | Implemented: THE LANE is named ARRANGER everywhere it is shown; the ARRANGE page is SONG VIEW. An ARRANGER key is on the main window in the SEQUENCE panel's title bar (every skin): the transport, view and title rows have no room for another key at the default window size (tried: 41 px wide on the retro skins, and it crushed the BPM / SPD / OCT / STEP boxes on MUTATOR). From another page the key returns to the pattern with the arranger open. Reading taken: THE LANE (the song as clips) is the ARRANGER, the list page is SONG VIEW - told to the owner at checkpoint 1, not objected to; not expressly confirmed. | unknown (reported after 1.01.0-beta.2) / unknown | PluginEditor (THE LANE view option), ArrangePage / ARRANGE button | unknown | unknown | unknown | Beta 3 (proposed; scope under review) | Awaiting independent verification | ad35de1 (integration/beta-3) | ui2_test A1 (3 skins) | Pending | unknown |
| PG-010 | 2026-12-08 | (As given in the 'Beta 3 Engineering Handover' of 8 Dec 2026 - the owner's own wording was not passed on to engineering:) Retain LOAD and MORE buttons. LOAD opens the existing sample browser. Preserve navigation from the sample browser to other instruments. Right-clicking an instrument provides access to the original instrument-opening functionality. MORE includes Save Instrument and Load Instrument. Preserve other useful existing MORE functions. | Implemented: LOAD opens the sample browser directly (its SAMPLES / SYNTHS / VST-AU / MIDI OUT / CV OUT tabs lead on to the other kinds). The WHAT KIND? list LOAD used to open is on the instrument's right-click (OPEN / LOAD: WHAT KIND?...) and in MORE. MORE is on the panel in every skin (the original skins had none): SAVE INSTRUMENT, LOAD INSTRUMENT, NAME, CLEAR, the WHAT KIND? list. The right-click menu keeps all it had. | unknown (reported after 1.01.0-beta.2) / unknown | Instrument panel (Panels.cpp), SampleBrowser, instrument right-click menu | unknown | unknown | unknown | Beta 3 (proposed; scope under review) | Awaiting independent verification | integration/beta-3, checkpoint 4 commit | ui2_test I1 (2 skins): LOAD goes to the browser with tabs; MORE's lines; right-click; save then load an instrument | Pending | unknown |
| PG-011 | 2026-12-08 | (As given in the 'Beta 3 Engineering Handover' of 8 Dec 2026 - the owner's own wording was not passed on to engineering:) Exchange Spacebar and Return functions. Spacebar starts playback only; Return performs the existing record-and-play toggle. | Implemented: Space plays / stops and never changes EDIT; Return is the play-and-record toggle (EDIT on / off); Shift: the song; Cmd+Return still plays from the cursor's line without recording. Decided by engineering: Space also stops. Pages with their own Space / Return (tables, chords, lists, dialogs) unchanged. README updated. | unknown (reported after 1.01.0-beta.2) / unknown | Transport keys: PluginEditor.cpp, PatternEditor::togglePlayStop, pages with their own Space / Return | unknown | unknown | unknown | Beta 3 (proposed; scope under review) | Awaiting independent verification | 3303c90 (b3/b-sequencer) | ui2_test S1 (5 skins) | Pending | Pending |
| PG-012 | 2026-12-08 | (As given in the 'Beta 3 Engineering Handover' of 8 Dec 2026 - the owner's own wording was not passed on to engineering:) Double-press SONG to restart playback from the beginning. | Implemented: SONG pressed twice within 450 ms plays the song from its first position (once: from the position selected, as before). | unknown (reported after 1.01.0-beta.2) / unknown | Transport buttons (PluginEditor) | unknown | unknown | unknown | Beta 3 (proposed; scope under review) | Awaiting independent verification | 3303c90 (b3/b-sequencer) | ui2_test S1 (5 skins) | Pending | Pending |
| PG-013 | 2026-12-09 | Beta 3.1 Owner Testing Handover, 9 Dec 2026 (the owner's own wording was not passed on to engineering; quoted from the handover): 'Correct or improve the visibility of track banking controls on MUTATOR and POLAR. Normal view: TRACKS 1-8 / 9-16 switching. BIG VIEW: Direct access to 1-4, 5-8, 9-12 and 13-16.' | Implemented. On the modern skins the only bank control was a 12.5-point muted '1-8 / 16' under the block number, with no sign it could be clicked. Now, in every skin, when the song has more tracks than a page shows, a TRACKS bar sits over the pattern with a key for each page, the one shown lit: 1-8 / 9-16, or in BIG VIEW 1-4, 5-8, 9-12, 13-16. No bar with 8 tracks or fewer in the normal view. The retro skins' tall TRACKS tab in BIG VIEW is kept as it was. | 1.01.0-beta.3 / macOS (as far as stated) | TrackBankBar (new), PaulaEditor layout | unknown | unknown | PB-003, PF-008 | Beta 3.1 | Awaiting independent verification | none | ui2_test (bar appears with 16 tracks, direct bank picks in both views) | Pending | Pending |
| PG-014 | 2026-12-09 | Beta 3.1 Owner Testing Handover, 9 Dec 2026 (the owner's own wording was not passed on to engineering; quoted from the handover): 'Transport controls - Option A approved. Introduce subtle vertical dividers between BPM, SPD, OCT, STEP and equivalent adjacent controls. Retain existing colours, typography, control positions and overall layout. MUTATOR and POLAR remain the modern GUI references.' | Not started. | 1.01.0-beta.3 / macOS (as far as stated) | Transport row | unknown | unknown | none | Beta 3.1 | Triaged | none | none yet | Not started | Not started |

### PG-001

- **Reproduction:** unknown
- **Expected:** unknown
- **Actual:** unknown
- **Notes:** Work package C.
- **History:** 2026-12-08 Reported (Beta 3 Engineering Handover; identifier as given there.); 2026-12-08 Triaged (Registered; registered request, not approved for implementation and not implemented.); 2026-12-08 Approved for implementation (Owner's checkpoint 1 response: 'Complete the Arranger and block-editing improvements'; approved to continue without further planning stages.); 2026-12-08 Correction implemented (integration/beta-3 ad35de1.); 2026-12-08 Automated validation complete (ui2_test 310/310, ctest 18/18 (heritage 152/152), CHOPPAGE 25/25. Linux only: not built on macOS / Windows.); 2026-12-08 Awaiting independent verification (Not verified; not confirmed by the owner.)

### PG-002

- **Reproduction:** unknown
- **Expected:** unknown
- **Actual:** unknown
- **Notes:** Work package C. Shares an inline text editor with PG-003 and PG-006.
- **History:** 2026-12-08 Reported (Beta 3 Engineering Handover; identifier as given there.); 2026-12-08 Triaged (Registered; registered request, not approved for implementation and not implemented.); 2026-12-08 Approved for implementation (Owner's checkpoint 1 response: 'Complete the Arranger and block-editing improvements'; approved to continue without further planning stages.); 2026-12-08 Correction implemented (integration/beta-3 ad35de1.); 2026-12-08 Automated validation complete (ui2_test 310/310, ctest 18/18 (heritage 152/152), CHOPPAGE 25/25. Linux only: not built on macOS / Windows.); 2026-12-08 Awaiting independent verification (Not verified; not confirmed by the owner.); 2026-12-09 Reported (REOPENED with PG-004: 'double-clicking block names does nothing'.); 2026-12-09 Reproduced (A double-click on a block's name in the SEQUENCE list only went to that block's pattern (nothing visible when already there), and in the ARRANGER a block's name was not shown at all; only the BLOCK panel's title could be edited in place.); 2026-12-09 Correction implemented (integration/beta-3.1 (checkpoint 1; not pushed for a build).); 2026-12-09 Automated validation complete (Linux: see BETA_3_1_CHECKPOINT_1.md.); 2026-12-09 Awaiting independent verification (Not verified; not confirmed by the owner. Not run on macOS or Windows.)

### PG-003

- **Reproduction:** unknown
- **Expected:** unknown
- **Actual:** unknown
- **Notes:** Work package C. Shares an inline text editor with PG-002 and PG-006.
- **History:** 2026-12-08 Reported (Beta 3 Engineering Handover; identifier as given there.); 2026-12-08 Triaged (Registered; registered request, not approved for implementation and not implemented.); 2026-12-08 Approved for implementation (Owner's checkpoint 1 response: 'Complete the Arranger and block-editing improvements'; approved to continue without further planning stages.); 2026-12-08 Correction implemented (integration/beta-3 ad35de1.); 2026-12-08 Automated validation complete (ui2_test 310/310, ctest 18/18 (heritage 152/152), CHOPPAGE 25/25. Linux only: not built on macOS / Windows.); 2026-12-08 Awaiting independent verification (Not verified; not confirmed by the owner.)

### PG-004

- **Reproduction:** unknown
- **Expected:** unknown
- **Actual:** unknown
- **Notes:** Work package C.
- **History:** 2026-12-08 Reported (Beta 3 Engineering Handover; identifier as given there.); 2026-12-08 Triaged (Registered; registered request, not approved for implementation and not implemented.); 2026-12-08 Approved for implementation (Owner's checkpoint 1 response: 'Complete the Arranger and block-editing improvements'; approved to continue without further planning stages.); 2026-12-08 In development (Part implemented in ad35de1; see the technical description for what is not.); 2026-12-09 Correction implemented (Beta 3 release candidate.); 2026-12-09 Automated validation complete (ui2_test 520/520, ctest 18/18 (Linux; see PRIVATE_BETA_3.md for the native builds).); 2026-12-09 Awaiting independent verification (Not verified; not confirmed by the owner.); 2026-12-09 Reported (REOPENED. Beta 3.1 Owner Testing Handover, 9 Dec 2026 (the owner's own wording was not passed on to engineering; quoted from the handover): 'The owner reports that automatic capitalisation is not working and double-clicking block names does nothing. Correct these behaviours across all applicable naming fields. Preserve manual capitalisation overrides.'); 2026-12-09 Reproduction pending (Not reproduced as a failure of the Beta 3 rule (a name typed all in lower case was capitalised when kept). Two things about it were found that would look like 'not working': the capital only appeared after Return, never while typing; and a name that already had a capital in it (KICK, any older name) got none for added words.); 2026-12-09 Correction implemented (integration/beta-3.1 (checkpoint 1; not pushed for a build).); 2026-12-09 Automated validation complete (Linux: see BETA_3_1_CHECKPOINT_1.md.); 2026-12-09 Awaiting independent verification (Not verified; not confirmed by the owner. Not run on macOS or Windows.)

### PG-005

- **Reproduction:** unknown
- **Expected:** unknown
- **Actual:** unknown
- **Notes:** Work package C. Arranger and Song View section of the handover.
- **History:** 2026-12-08 Reported (Beta 3 Engineering Handover; identifier as given there.); 2026-12-08 Triaged (Registered; registered request, not approved for implementation and not implemented.); 2026-12-08 Approved for implementation (Owner's checkpoint 1 response: 'Complete the Arranger and block-editing improvements'; approved to continue without further planning stages.); 2026-12-08 Correction implemented (integration/beta-3 ad35de1.); 2026-12-08 Automated validation complete (ui2_test 310/310, ctest 18/18 (heritage 152/152), CHOPPAGE 25/25. Linux only: not built on macOS / Windows.); 2026-12-08 Awaiting independent verification (Not verified; not confirmed by the owner.)

### PG-006

- **Reproduction:** unknown
- **Expected:** unknown
- **Actual:** unknown
- **Notes:** Work package C. Cross-cutting; built on the inline editor of PG-002 / PG-003. Existing double-click actions (e.g. a double-click opens the instrument) must be listed first so none is taken away unknowingly.
- **History:** 2026-12-08 Reported (Beta 3 Engineering Handover; identifier as given there.); 2026-12-08 Triaged (Registered; registered request, not approved for implementation and not implemented.); 2026-12-08 Approved for implementation (Owner's checkpoint 1 response: 'Complete the Arranger and block-editing improvements'; approved to continue without further planning stages.); 2026-12-08 In development (Part implemented in ad35de1; see the technical description for what is not.); 2026-12-08 In development (Checkpoint 4: instruments and the song done; tracks wait for the file-format decision.); 2026-12-09 Correction implemented (Beta 3 release candidate.); 2026-12-09 Automated validation complete (ui2_test 520/520, ctest 18/18 (Linux; see PRIVATE_BETA_3.md for the native builds).); 2026-12-09 Awaiting independent verification (Not verified; not confirmed by the owner.)

### PG-007

- **Reproduction:** unknown
- **Expected:** unknown
- **Actual:** unknown
- **Notes:** Work package F. Replaces, for this request only and only once designs are approved, the standing rule that the 21 retro skins stay pixel-identical. Designs first; no code before approval.
- **History:** 2026-12-08 Reported (Beta 3 Engineering Handover; identifier as given there.); 2026-12-08 Triaged (Registered; registered request, not approved for implementation and not implemented.); 2026-12-09 Triaged (Extended. Beta 3.1 Owner Testing Handover, 9 Dec 2026 (the owner's own wording was not passed on to engineering; quoted from the handover): 'Extend PG-007 so that all 21 original skins receive the approved modernisation and corresponding Heritage variants. MUTATOR and POLAR remain the reference designs. Do not redesign the mixer or CHOPPAGE. Do not delay the corrective Beta 3.1 build for the full skin modernisation programme.' Not started.)

### PG-008

- **Reproduction:** unknown
- **Expected:** unknown
- **Actual:** unknown
- **Notes:** Work package B.
- **History:** 2026-12-08 Reported (Beta 3 Engineering Handover; identifier as given there.); 2026-12-08 Triaged (Registered; registered request, not approved for implementation and not implemented.); 2026-12-08 Approved for implementation (Owner's direction of 8 Dec 2026 (checkpoint 0 response): proceed with the agreed sequencer, transport, Arranger and instrument improvements.); 2026-12-08 Correction implemented (b3/b-sequencer.); 2026-12-08 Automated validation complete (ui2_test 205/205.); 2026-12-08 Awaiting independent verification (Not verified; not confirmed by the owner.)

### PG-009

- **Reproduction:** unknown
- **Expected:** unknown
- **Actual:** unknown
- **Notes:** Work package C. The app has both THE LANE (the song as clips over the pattern) and an ARRANGE page: which one becomes ARRANGER, and what happens to the other name, needs confirming.
- **History:** 2026-12-08 Reported (Beta 3 Engineering Handover; identifier as given there.); 2026-12-08 Triaged (Registered; registered request, not approved for implementation and not implemented.); 2026-12-08 Approved for implementation (Owner's checkpoint 1 response: 'Complete the Arranger and block-editing improvements'; approved to continue without further planning stages.); 2026-12-08 Correction implemented (integration/beta-3 ad35de1.); 2026-12-08 Automated validation complete (ui2_test 310/310, ctest 18/18 (heritage 152/152), CHOPPAGE 25/25. Linux only: not built on macOS / Windows.); 2026-12-08 Awaiting independent verification (Not verified; not confirmed by the owner.)

### PG-010

- **Reproduction:** unknown
- **Expected:** unknown
- **Actual:** unknown
- **Notes:** Work package D.
- **History:** 2026-12-08 Reported (Beta 3 Engineering Handover; identifier as given there.); 2026-12-08 Triaged (Registered; registered request, not approved for implementation and not implemented.); 2026-12-08 Approved for implementation (Owner's checkpoint responses 1-3: complete the remaining Beta 3 requirements.); 2026-12-08 Correction implemented (Checkpoint 4.); 2026-12-08 Automated validation complete (ui2_test 483/483, prv_engine_test, ctest (see BETA_3_CHECKPOINT_4.md). Linux only.); 2026-12-08 Awaiting independent verification (Not verified; not confirmed by the owner.)

### PG-011

- **Reproduction:** unknown
- **Expected:** unknown
- **Actual:** unknown
- **Notes:** Work package B. Open point: whether Space also stops playback. Pages that use Space / Return themselves (tables, chords, lists, dialogs) must keep text entry and their own behaviour.
- **History:** 2026-12-08 Reported (Beta 3 Engineering Handover; identifier as given there.); 2026-12-08 Triaged (Registered; registered request, not approved for implementation and not implemented.); 2026-12-08 Approved for implementation (Owner's direction of 8 Dec 2026 (checkpoint 0 response): proceed with the agreed sequencer, transport, Arranger and instrument improvements.); 2026-12-08 Correction implemented (b3/b-sequencer.); 2026-12-08 Automated validation complete (ui2_test 205/205.); 2026-12-08 Awaiting independent verification (Not verified; not confirmed by the owner.)

### PG-012

- **Reproduction:** unknown
- **Expected:** unknown
- **Actual:** unknown
- **Notes:** Work package B.
- **History:** 2026-12-08 Reported (Beta 3 Engineering Handover; identifier as given there.); 2026-12-08 Triaged (Registered; registered request, not approved for implementation and not implemented.); 2026-12-08 Approved for implementation (Owner's direction of 8 Dec 2026 (checkpoint 0 response): proceed with the agreed sequencer, transport, Arranger and instrument improvements.); 2026-12-08 Correction implemented (b3/b-sequencer.); 2026-12-08 Automated validation complete (ui2_test 205/205.); 2026-12-08 Awaiting independent verification (Not verified; not confirmed by the owner.)

### PG-013

- **Reproduction:** unknown
- **Expected:** unknown
- **Actual:** unknown
- **Notes:** Beta 3.1.
- **History:** 2026-12-09 Reported (Beta 3.1 Owner Testing Handover.); 2026-12-09 Approved for implementation (The handover instructs it (Phase A).); 2026-12-09 Correction implemented (integration/beta-3.1 (checkpoint 1; not pushed for a build).); 2026-12-09 Automated validation complete (Linux: see BETA_3_1_CHECKPOINT_1.md.); 2026-12-09 Awaiting independent verification (Not verified; not confirmed by the owner. Not run on macOS or Windows.)

### PG-014

- **Reproduction:** unknown
- **Expected:** unknown
- **Actual:** unknown
- **Notes:** Beta 3.1.
- **History:** 2026-12-09 Reported (Beta 3.1 Owner Testing Handover.); 2026-12-09 Approved for implementation (The handover: 'Option A approved'.); 2026-12-09 Triaged (Phase C: registered, not started (the handover puts Phase A and the audio investigations first).)

## Performance (PP)

None yet.

## Entry template (JSON)

```json
{
  "id": "PB-001",
  "date_reported": "unknown",
  "owner_description": "(the owner's words, verbatim)",
  "technical_description": "unknown",
  "category": "Bug",
  "app_version": "unknown",
  "os": "unknown",
  "component": "unknown",
  "reproduction": "unknown",
  "expected": "unknown",
  "actual": "unknown",
  "severity": "unknown",
  "release_priority": "unknown",
  "related_finding": "unknown",
  "target_release": "unknown",
  "status": "Reported",
  "corrective_commit": "unknown",
  "regression_test": "unknown",
  "independent_verification": "unknown",
  "owner_confirmation": "unknown",
  "notes": "unknown",
  "history": [
    {
      "date": "YYYY-MM-DD",
      "status": "Reported",
      "note": "via ChatGPT"
    }
  ]
}
```
