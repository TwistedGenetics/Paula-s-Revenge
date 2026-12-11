# Paula's Revenge — deferred interface alignment register

App branding: Twisted Tracker. Required by the owner's **POLAR-first** decision (ChatGPT's Checkpoint 8 review §4,
10 Dec 2026; GOVERNANCE.md): every POLAR-specific interface change that must eventually reach the other skins is listed here,
so the consolidated pre-release alignment (ROADMAP.md) can bring MUTATOR, the heritage variants and the 21 retro skins into
functional alignment with POLAR **while keeping each skin's own visual identity**. CHOPPAGE stays unchanged unless authorised.

Hand-maintained (not generated). Add a row whenever a POLAR-only GUI change is made; never delete a row (mark it Done with the
commit when the alignment programme carries it out). Shared functionality, DSP, reliability and compatibility changes do not
belong here: they reach every skin directly.

Skins (SKIN_PROGRAMME_CP8.md §1): **MUT** = MUTATOR · **HER** = MUTATOR HERITAGE and POLAR HERITAGE (follow their host's window)
· **RET** = the 21 retro skins (Presentation::Vintage; drawn by the shared code from tokens in `Source/ui/Widgets.cpp`).

| ID | POLAR change | Source | In POLAR | Still to align | Notes / open decisions | State |
|---|---|---|---|---|---|---|
| IA-001 | POLAR revision 2 window: rotary master level and compact L / R meter in the title rows, Stereo Separation in AUDIO & MIDI, rectangular bottom keys, categorised menu, AUDIO model dropdown first in the toolbar, recovered pattern height | PG-015 (checkpoint 4) | `EditorPolarR2.cpp` | MUT: SKIN_PROGRAMME_CP8.md §3 M1 (option A or B) and M6 · RET: none proposed | M1 deferred to the alignment programme (review §23); POLAR r2 final acceptance after native testing | Deferred |
| IA-002 | RADIO a permanent bottom-row key (never in MORE); GROOVE and LIVE in MORE | PG-016 (Test Build 2; owner PASS on POLAR) | `EditorPolarR2.cpp` bottom row | MUT: §3 M2 (RADIO before MORE) · RET: keep their existing RADIO access | M2 deferred (review §23) | Deferred |
| IA-003 | PAN off the sequencer track headers; panning stays complete in the mixer | PG-018 (Test Build 2; owner PASS on POLAR) | POLAR (and MUTATOR, already built) | MUT: built, **owner test deferred** (not accepted) · RET: headers keep PAN | Retro PAN decision deferred (review §23) | MUT built, untested; RET deferred |
| IA-004 | Track names in the freed header space, normal 8-track view | PG-019 (Test Build 2; owner PASS on POLAR) | POLAR (and MUTATOR, already built) | MUT: built, **owner test deferred** (not accepted) · RET: follows IA-003 | Depends on the retro PAN decision | MUT built, untested; RET deferred |
| IA-005 | STEPPED, 8-BIT, 8CH GRIT, LED inside the AUDIO dropdown, grouped (PLAYBACK MODEL / PLAYBACK OPTIONS) | PG-020 (checkpoint 7; Test Build 3 candidate) | `EditorPolarR2.cpp`, shared `buildAudioModelMenu` | MUT: built (output row = AUDIO + meter); further MUTATOR redesign deferred (review §6) · RET: keep their keys | No options indicator without owner approval | MUT built; RET deferred |
| IA-006 | An instrument's EQ / FX page and its inserts' pages beside the panels in PARAMS' place (no full-width page, no CLOSE / BACK; MIXER opens the MIXER itself) | PG-021 (checkpoint 9, a67d409) | POLAR, and POLAR HERITAGE (POLAR's window) | MUT · MUTATOR HERITAGE · RET | The mechanism is shared (`MixerPage::setIntegratedInstrumentPages`); aligning a skin is switching it on there and checking its layout | Deferred |
| IA-007 | OctaMED Standard / HQ entries in the AUDIO dropdown | PF-023 (blocked: DSP-Lab validation and owner approval) | Not built | MUT (if it keeps AUDIO) · RET | Only after PF-023 is approved | Not started |
| IA-008 | Owner testing of MUTATOR-specific functionality deferred from Test Build 2 (MUTATOR track headers) | Checkpoint 8 review §3 | — | MUT | Part of the justified skin-specific owner acceptance before release | Deferred |
| IA-009 | TABLE a permanent bottom-row key (never in MORE), lit while the TABLE page is open; one click opens it, again goes back (as Cmd+9) | PG-023 (Test Build 4, issue #7) | `EditorPolarR2.cpp` bottom row; `tableNavBtn` (hidden outside POLAR by `leavePolarR2`) | MUT: its bottom row · RET: keep Cmd+9 and the instrument's right-click | Mechanism shared (`openTable`); aligning a skin is placing the key in its row and checking the row's fit | Deferred |
| IA-010 | The TABLE page's two views (INSTRUMENT TABLE, TABLE BANK: list, search, categories, bank keys) and its ? help panel, designed and screenshot-checked against POLAR | PG-023 / PF-027 (Test Build 4, issue #7; `841e490`) | The shared `TablePage` (every skin draws it with its own palette; no skin-specific layout) | MUT · RET: work as drawn now (ui2_test TB checks skins 0 and 21); no MUTATOR or retro styling of the new parts | Aligning a skin is styling the bank list, view keys and help panel in its design | Deferred |
| IA-011 | AUTOMATION list stars drawn as shapes: cyan = an envelope that plays, grey = one BYPASSED; the bypassed envelope drawn grey with a note | PF-025 (Test Build 4, issue #3) | The shared `AutomationPanel` / `PixList::getRowStar` (all skins; the colours fixed, not the skin's) | MUT · RET: shown as drawn now | Whether the retro skins take their own star colours | Deferred |
