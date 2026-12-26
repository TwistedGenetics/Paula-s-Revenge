# PW.7 comparison images and coverage (26 Dec 2026)

- `compare/<state>_<size>.webp`: the approved HTML reference beside Paula, whole windows, one pixel for one pixel. At 1440 x 940 most also start with Paula **before** PW.7.
- `pages/<state>_<size>.webp`: Paula's pages that the references don't draw. They keep their own layout and use the approved controls.
- `manifest.json`: every image, its window size, its panels and the SHA-256 of the app's own PNG. Scale 1.0 throughout; no image was resized or retouched. Menus, which are windows of their own, are drawn where they stood.
- The app's images come from the real interface running on Linux (`ui2_test`, `UI2_ONLY=pw7Shots`), not from a mock-up. The references were rendered in Chromium by tools/polar_reference/render_reference.py. **None of this is Mac evidence.**
- `skins_unchanged.txt`: 40 pages in each of the 23 other skins, before and after PW.7, compared pixel for pixel.

## Coverage
Each state is at 1280 x 800, 1440 x 940, 1920 x 1080 and 2056 x 1224.

| Area | States | Native source | Automated checks (ui2_test unless said) |
|---|---|---|---|
| Home | home, home_playing, home_edit, home_recording, showall, pattern_focus, bigview, spectrum | EditorPolarR2, EditorModern, PatternEditor, Panels, SongLane | productionWorkflow, focusSweep, patternLanes, pw7Look (NEW-078) |
| Focus | focus_sequence, focus_arranger, focus_block, focus_instruments | PluginEditor paintOverChildren | c11Focus, focusSweep, productionWorkflow item 18, pw7Faults (A2) |
| Automation, notes | automation, notes, x_notes_bugs | AutomationLanes, NotesPanel | main run; wp3Pages, wp3Journeys, item45 |
| Menus and pop-ups | menu, inst_more, rec_options, load_kinds, load_ask, synth_popup | PolarMenu, ChoiceBox | main run; c06LoadAsk |
| Synths | synth, synth_focus, synth_dock_closed, eng_* (12 synths) | EnginePage, PolarGrid | main run, pw7Look (dials), modv4Map |
| Sample, PARAMS | sample, params, params_sample | SampleEditor, ParamsPage | main run, macFeedback (PARAMS) |
| Hosted plug-ins | host, fx_host | SynthPage, PluginParamList | modv4Floating, pw6Interface, pw6Corrections, pw7Faults (A8, D3) |
| Effects | fx, fx2, direct_trackfx, fxpicker, fxplugins, x_fxpresets | MixerPage | fxLayoutValidation, fxDeviceStandard, eqFxPages, expandedEditorView, pw7Look |
| Mixer | mixer, mixer_8, mixer_16, mixer_full, mixer_faders, mixer_mod, groups, eq, x_duck, x_lowend | MixerPage, EqGraph | productionWorkflow, macFeedback, pw7Look |
| Modulation | matrix, the dock on every page above, x_songmods | BankDock, ModMatrix, ModPage | modv4Map, modv4D, pw6Interface, pw6Threads |
| Load | browser, browser_search, browser_synths, browser_plugins, browser_midi, browser_saved | SampleBrowser, TilePage, PluginSearch | pw7Look, c06LoadAsk |
| Recording a sample | sampling, sampling_armed, sampling_recording, sampling_vintage, sampling_done | SamplePage | main run, pw7Look |
| Table | table, table_bank, x_tablehelp, x_presets | TablePage | main run |
| Radio | radio, radio_playing, direct_radio | RadioPage | main run (offline: the station names are test data) |
| Pickers | direct_commands, direct_chords | CommandPicker, ChordPicker | main run, pw7Look |
| Storage | storage, x_storage_project, x_storage_archive | StoragePage | wp3Pages, wp3Journeys |
| Others | x_help, x_chords, x_live, x_break, x_cv, x_bounce, x_palette, x_visuals | their own files | main run |

Not photographed: the radio's error text and a real station playing (no network here); LEARN armed, CV OUT's page and the MIDI hardware editors; anything on a Mac or a real display. The V2 home (superseded by V3's) has no panel of its own.
