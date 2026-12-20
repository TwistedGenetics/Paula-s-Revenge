# Production Workflow Programme: visual references (PW01-PW12)

Programme brief: [docs/tasks/PRODUCTION_WORKFLOW_PROGRAMME_2026-12-17.md](../../tasks/PRODUCTION_WORKFLOW_PROGRAMME_2026-12-17.md).
Register: [docs/engineering/PRODUCTION_WORKFLOW_REGISTER.md](../../engineering/PRODUCTION_WORKFLOW_REGISTER.md).

Received 20 Dec 2026 as `Paula_Claude_Visual_References.zip` (34 files). Every file is stored here byte-identical (checked
with `cmp` when committed); nothing was resampled, renamed or edited.

## What the two kinds of image are

| Folder | Status | How to use it |
|---|---|---|
| `*/original/` | **Owner evidence.** Images extracted from the owner's PDF, which is authoritative for screenshots and numbered requirements. Pages 12-16 are labelled in the PDF as proposals (ChatGPT concepts), not screenshots. | Reproduce from these; compare fixes against them. |
| `*/concept/` | **Design guidance only.** Redraws of concepts discussed with ChatGPT (PNG at 2x from the SVG). Not screenshots, not implemented, not owner-approved pixel-perfect designs. | Visual direction for new POLAR layouts. Never claim them as implemented; never change protected DSP to match one. |
| `*/poc/` (created as work starts) | **Claude's proof-of-concept screenshots** from the running app (POLAR), before production integration of a major interface change. | Owner / reviewer approval before integration. |
| `source/` | The original PDF (`Original_Owner_Feedback.pdf`, 18 pages, items 1-57, item 19 blank) and the pack's `READ_ME_FIRST.md`. | The PDF keeps captions and full page context. |

Rules carried from the pack and the brief: POLAR style is kept; approved decisions D1-D16 govern behaviour; material layout and
architecture proposals are reviewed before integration; no unrelated redesigns; MUTATOR and the other skins are not redesigned
(deferred alignment goes in INTERFACE_ALIGNMENT_REGISTER.md).

## Cross-reference: PDF item -> image -> work package

PDF page numbers are from `source/Original_Owner_Feedback.pdf`. Observations are what the image itself shows (checked against
the source on `pw/programme`, base `495575e` = Mac feedback R3's code, where noted).

| PDF item | Page | Image | WP | What the image shows / cross-check against the requirement |
|---|---|---|---|---|
| 1 | 1 | `PW02_polar_interface/original/p01_01_PARAMS_layout_reference.png` | PW02 | PARAMS page of instrument 33 (POLAR): full-width FILTER SPECTRUM graph, large FILTER / FILTER ENVELOPE / VOLUME / VOL ENVELOPE dials (the owner's reference for using the space). |
| 1 | 1 | `PW02_polar_interface/original/p01_01_current_FX_layout.png` | PW02 / PW04 | FX page, slot 1 VAST: one row of small 12-unit dials, LFO / ENV / FOLLOWER / STEP tabs, most of the page empty. Three slot tabs (1: VAST, 2: EMPTY, 3: EMPTY); SIGNAL PATH shows FX 1-3. Conflicts with the standing D4 option B rule (one dial size) - see the register, item 1. |
| 1, 15 | - | `PW02_polar_interface/concept/A_Adaptive_FX.svg` / `.png` | PW02 / PW04 | Concept: four slot tabs (01 PHAT CRUSHER, 02 MORPH FILTER, 03 COMPRESSOR, 04 EMPTY), response graph across the width, FILTER / DRIVE-MIX sections with large dials, MODULATION / ENVELOPE section with an envelope graph and smaller dials. |
| 2 | 2 | `PW04_fx_eq_workflow/original/p02_02_Morph_Filter_LFO_in_EQ.png` | PW04 | EQ page of instrument 31 SERUM 2 with the MORPH FILTER's **LFO SHAPE** selector (six shape buttons) drawn in the middle of the EQ graph. Source: the selector (`LfoShapeSelector`, Mac feedback MF-001, `2ef95d2`) is hidden only by `refreshEffect()`; the page switch hides the effect's dials and `devMods` but not the selector, so it stays on the EQ page until another effect's page is refreshed - which matches the owner's "goes if you select another fx". |
| 3 | 2 | `PW02_polar_interface/original/p02_03_selected_buttons.png` | PW02 | Instrument panel buttons LOAD / EDIT / PARAMS / EQ / FX / LOOP / MORE: EQ has the selected outline and glow; the owner wants LOAD, EDIT and PARAMS to show it too (p01 shows PARAMS open but not outlined). |
| 4 | 3 | `PW02_polar_interface/original/p03_04_waveform_zero_crossing.png` | PW02 | Sample editor, stereo sample 0D: two channel waveforms with no visible centre (zero) line in either channel. |
| 5 | 3 | `PW04_fx_eq_workflow/original/p03_05_FX_context_menu.png` | PW04 | FX page with slots 1: VAST, 2: MORPH FILTER, 3: EMPTY - the slot tabs that need the right-click menu (copy / cut / paste / clear, etc.). |
| 12 | 5 | `PW04_fx_eq_workflow/original/p05_12_mixer_EQ_page.png` | PW04 / PW05 | MIXER - TRACK 1 CHANNEL EQ page: EQ graph plus a right-hand column of INSERTS (1-3: EMPTY), SENDS AND FADER (SEND A / B with **PRE** toggles, FADER) and AUTOMATION KNOBS - the "nothing else" the owner wants removed. The PRE toggles show a pre/post send choice already exists (relevant to D3 / item 13). |
| 14 | 6 | `PW04_fx_eq_workflow/original/p06_14_Ableton_EQ_hover.png` | PW04 | Ableton EQ hover box: frequency (51.4 Hz), note (G#0) and dB (3.53 dB) beside the point. |
| 15 | 6 | `PW04_fx_eq_workflow/original/p06_15_FX_slots.png` | PW04 | Instrument 0F HI-HAT_01 FX page: three slot tabs (1-3: EMPTY), "EMPTY SLOT - PICK ONE WITH EFFECT ABOVE"; signal path SAMPLE > FILTER > UTILITY > EQ > FX 1 > FX 2 > FX 3 > MIXER. |
| 16 | 6 | `PW07_arrangement_blocks/original/p06_16_song_section_navigation.png` | PW07 | 16-channel FULL view with the arranger strip at the top: sections INTRO, DROP A, DROP B, DROP C over positions 000-018 - the "top window" whose sections should be clickable during song playback. Title capsule shows the song name ("TWISTED TRACKER TESTING - TRACK MAKING (") - relevant to item 26. |
| 18 | 7 | `PW02_polar_interface/original/p07_18_popup_layering.png` | PW02 | The arrangement position menu (POSITION 029: BLOCK 038) open over the SEQUENCE panel; the panel's red edit / focus outline is drawn on top of the menu's left edge. The menu has CLONE IN PLACE but no CLEAR BLOCK (item 20). The bottom bar shows FOLLOW at the far left (item 44). |
| 19 | 7 | - | - | Blank in the PDF. Kept blank; no requirement invented. |
| 25 | 7 | `PW02_polar_interface/original/p07_25_genome_logo.png` | PW02 | The current DNA / genome logo beside TWISTED TRACKER (static, cyan). |
| 32, 33 | 8, 9 | `PW09_modulation_automation/original/p08_32_33_modulation_note_trigger_menu.png` | PW09 | PHAT CRUSHER on instrument 06 with an ENV (MSEG) modulator and the "WHOSE NOTES TRIGGER IT?" menu: NOTES FROM ANY TRACK, NOTES FROM TRACK 1-16. No instrument-based AUTO choice (item 32). The same image is used on pages 8 and 9. |
| 41 | 11 | `PW03_instrument_workflow/original/p11_41_instrument_solo_location.png` | PW03 | INSTRUMENTS panel with LOAD / EDIT / PARAMS / EQ / FX / LOOP / MORE: SOLO goes next to LOOP. |
| 22, 54 | - | `PW03_instrument_workflow/concept/D_Instrument_Activity.svg` / `.png` | PW03 | Concept: instrument rows with a cyan LED (sounding), track-usage numbers (tracks using the instrument anywhere in the song) and a waveform; selected row outlined. Selection, current-block usage and playback activity are separate states. |
| 10-13 | - | `PW05_mixer_subgroups/concept/B_Group_Mixer.svg` / `.png` | PW05 | Concept GROUPS page: eight groups (DRUMS, BASS, PADS, SYNTHS, VOCALS, GROUP 6-8), RETURN 1-2 and MASTER; each with EQ, eight insert slots, PAN, SEND 1 / 2, meter + fader, M / S and one destination (MASTER / OUT). |
| 42, 43 | - | `PW07_arrangement_blocks/concept/C_Reused_Block_Indicators.svg` / `.png` | PW07 | Concept: sequence rows with block number and "Unique" or "LINK x4 / x2"; CLONE IN PLACE and SHOW ALL OCCURRENCES actions. |
| 34 | - | `PW10_drum_lab/concept/E_Drum_Lab.svg` / `.png` | PW10 | Concept TWISTED DRUM LAB: pattern banks 1-8, 2 / 4 / 8 bars, eight lanes shown (KICK 01, SNARE 01, GHOST SN, CLOSED HH, OPEN HH, PERC, RIM, BREAK HIT) x 16 steps, selected-lane dials (PITCH, VOL, PAN, CUTOFF, RES, ATTACK, DECAY, RELEASE); EXPORT TO TRACKER / RENDER AUDIO / SAVE DRUM KIT. Full spec: 16 lanes. |
| 45 | 12 | `PW12_illustrated_feedback/original/p12_45_feedback_image_concept.png` | PW12 | Proposal (labelled "Proposed interface layout, not an implemented feature"): SONG NOTES / FEEDBACK - ALL SONGS tabs, +BUG / +FEATURE / +GUI / ADD IMAGE / CAPTURE, numbered BUG 01 with an attached image, EXPORT FEEDBACK ZIP; feature table. |
| 45 | 13 | `PW12_illustrated_feedback/original/p13_45_feedback_export_concept.png` | PW12 | Proposal: ZIP layout (Feedback.txt, Images/BUG_001_Mixer.png ..., Report_Metadata.json). |
| 45 | 16 | `PW12_illustrated_feedback/original/p16_45_feedback_attachment_concept.png` | PW12 | Proposal: FEEDBACK / ATTACHMENT CONCEPT (IMAGE 01, VIEW / ANNOTATE / REMOVE). |
| 47 | 14 | `PW11_storage_cloud_notes/original/p14_47_project_folder_concept.png` | PW11 | Proposal: project folder "Dark Bristol Roller/" with .prv, Song Notes.md, Latest Preview.wav, Images/, References/, Exports/, Versions/, Project.json. |
| 47 | 14 | `PW11_storage_cloud_notes/original/p14_47_notes_sync_concept.png` | PW11 | Proposal: DESKTOP <-> CLOUD FOLDER (Song Notes.md) <-> PHONE / TABLET; read on open, detect external changes, preserve conflicts. |
| 47 | 15 | `PW11_storage_cloud_notes/original/p15_47_mobile_companion_concept.png` | PW11 | Proposal: Twisted Companion mobile concept (not implemented; later, per D14). |
| 51 | 17 | `PW02_polar_interface/original/p17_51_16_channel_track_names.png` | PW02 | 16 CH view: track headers 1-16 with M / S; names cut to a few characters (DRUMZ, MID BASS, MAIN PAD, GIRL VOX ...). Edit is on: red outline round the SEQUENCE panel and the pattern editor (relevant to items 18 and 37). |
| 55 | 18 | `PW01_audio_timing/original/p18_55_FasterMaster_latency_evidence.png` | PW01 | MIXER - MASTER INSERT 2: FASTERMASTER by Mastering The Mix (AU), "LATENCY 78.3 MS - COMPENSATED". A master insert's latency delays everything audible, so a display that follows the scheduling position would run ~78 ms (about 0.9 of a sixteenth at 170 BPM) ahead of the sound - a lead to test first, not a proven cause (PW01 s5.1). |

Items with no image in the PDF: 6-11, 13, 17, 20-24, 26-31, 35-40, 42-44, 46, 48-50, 52-54, 56, 57 (concepts B, C and D
cover 10-13, 42-43, 22 and 54). Page-context screenshots for 18 and 51 also show items 20, 37 and 44 in passing, as noted above.

## Proof-of-concept screenshots

Each work package's `poc/` folder holds Claude's POLAR screenshots of a major interface change before it is integrated, with a
`README.md` naming the build, commit, window size and what changed. A POC is not owner approval.
