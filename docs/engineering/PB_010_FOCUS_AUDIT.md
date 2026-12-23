# PB-010 — keyboard focus audit (issue #5, Test Build 4 WP2)

11 Dec 2026, `b3.1/checkpoint-7`. Every component read for what happens to Up / Down / Left / Right, Page Up / Down, Home /
End, Tab, Return, Esc, Delete / Backspace and typed characters when it has the keyboard (or was last clicked). Each
finding is from reading the source, then checked by a `ui2_test` route test. **Confirmed** means a test showed the leak
before the correction; nothing below is claimed for the native dispatch until the Test Build 4 build and the owner's Mac.

**How a key travels.** From the component with the keyboard, up through its parents, to `PaulaEditor::keyPressed`. There,
the window's own shortcuts come first. Then a side section that was last clicked (SEQUENCE / ARRANGER / BLOCK) takes
whatever reaches the window (`sec->keyPressed (k) || true`). Otherwise the active view takes it (on the pattern view:
`pattern.keyPressed`). Only clicks in the side sections, the instrument list, the pattern, the current page and (now) the
AUTOMATION strip and NOTES change the section; `setView` always gives the page the keyboard.

| Component | Consumes | Falls through | Leak | Corrected |
|---|---|---|---|---|
| AUTOMATION strip (`AutomationPanel.cpp`) | Delete (point), Backspace, Esc, search characters | arrows, Page, Home / End, Delete without a point, Left / Right, Tab | **Confirmed** (the owner's report): to the SEQUENCE list or the pattern | Yes (`e1d1b98`) |
| Plug-in editor windows (`PluginHost.cpp` key listener → `onWindowKey`) | every key except Esc / Tab goes to the window | — | **Confirmed** with a side section last clicked: Backspace took a song position out, Right changed the block, note keys were swallowed | Yes: a key from a plug-in's window never goes to a side section (it plays and edits the page, as the existing design says) |
| NOTES panel (`NotesPanel.cpp`) | Esc | everything else when the panel (not its text) has the keyboard; Tab from its text | **Confirmed**: Delete cleared the note under the pattern's cursor, Tab moved the track, arrows moved the cursor | Yes: NOTES keeps every key but the window's shortcuts (Cmd / Ctrl, F1–F12); a click in NOTES gives the page the keyboard |
| Name boxes (`InlineEdit.h`: song, instrument, sequence, marker names) | text, arrows, Page, Home / End, Delete / Backspace, Return / Esc, Cmd+A / C / X / V / Z | Tab / Shift+Tab, F keys, other Cmd keys | **Confirmed** (Tab): the pattern's next track or the next instrument page. *Possible, not tested:* Cmd+D / Cmd+Shift+V reaching a side section, depending on the platform's text editor | Tab: yes (stays in the box). The Cmd keys: recorded, not changed |
| Instrument list (`Panels.cpp`) | Cmd+R, Up / Down; Delete / Backspace go to the page on purpose | the rest (the window's keys) | No: by design (the list is a picker; PB-002's accepted decision) | — |
| Sample browser, MIXER (plug-in picker), modulation, EQ, TABLE, PARAMS, HELP | their own keys | the rest returns to the same page through the view switch | No | — |
| Command palette, command picker, chord picker, menus (ChoiceBox), alert windows, file choosers | everything (or their own modal window) | — | No | — |
| Every page, swept (PW-WP1, item 38, 23 Dec 2026; `ui2_test` focusSweep): SAMPLE EDIT, BROWSER, PARAMS, MIXER, SYNTH, MIDI OUT, HELP, CHORDS, SAMPLE, CV OUT, CV SOURCES, RADIO, BREAK, LIVE, VISUALS, TABLE - clicked, then arrows, Page, Home / End, Delete, Backspace, Insert, note letters, digits from the page up | their own | the rest to the window | **Confirmed on BREAK only**: its unused keys fell to the hidden pattern - arrows / Page / Home / End moved its cursor, Backspace / Insert edited its notes (11 of 14 keys) | **Yes** (`PaulaEditor::keyPressed`: BREAK keeps those keys; notes still play). LIVE's pad keys launching blocks is the page's purpose. ARRANGE and ENGINE not reachable in the headless rig: NOT RUN |
| The side sections, swept: SEQUENCE, BLOCK, INSTRUMENTS with the keyboard (ARRANGER not shown in the rig: NOT RUN) | their own | — | No: none reached the pattern's cursor or notes (33 presses) | — |

**Kept as they are (intentional global shortcuts):** F2 / Shift+F2 (FILL), F4 (HOLD KEYS), F1 and Cmd+/ (help), Cmd+K,
Tab / Shift+Tab between an instrument's pages, [ ] octave (not on the pattern, browser or help), Space and Return
(transport) on the pages, Space on the pattern with a section active, Cmd+S / Shift+S / O / Z / Shift+Z / Y / F / R and
Cmd+1–9, Esc returning the keyboard to the page.

**Tests** (`ui2_test` K section; three skins for the strip, retro and POLAR for the rest): 21 checks on the AUTOMATION
strip (15 fail before), 6 on the three audited routes (6 fail before). Evidence: `evidence/tb4_2026-12-11/pb010_*.txt`.
Keys are sent the way the window's peer sends them (the component, then its parents), or through the plug-in host's own
key callback; the native route is for the Test Build 4 build and the owner.
