# PW-WP1 item 21 (PF-040): keyboard shortcut audit and proposal

Owner request (PDF item 21): "keyboard shortcuts for the missing actions in program".
Status: **audit done, proposal for review. No keys have been added yet.** Each new key is a choice the owner will use every day, so the table below waits for the owner's pick (or "all as proposed") before any key is wired in.

## Inventory (evidence)

* `tools/gui_audit/ui2_test`, `UI2_ONLY=shortcutInventory`, Linux, `pw/programme`. Output: `evidence/pw_2026-12-23/pw_wp1_item21_shortcut_inventory.txt`. It lists 224 distinct actions that Cmd+K reaches on PATTERN, MIXER, PARAMS, SAMPLE EDIT, ARRANGE, BREAK and TABLE: on-screen buttons, pages and palette-only commands.
* The existing key map is README's Keys table plus the EXTRAS in `tools/make_shortcuts.py`, the menu commands' default keys in `Source/StandaloneApp.cpp` (Cmd+, / Cmd+R / Cmd+4 / Cmd+O / Cmd+S / Cmd+Shift+S / Cmd+K / Ctrl+Cmd+F), and the keys handled in `PaulaEditor::keyPressed` and `PatternEditor::keyPressed`.
* **Cmd letters already taken:** A B C D F G (HELP search) K O Q R S V X Y Z, and 1-9 , / [ ]. Return, the arrows and Alt+arrows are taken with Cmd too.
* **Reserved by macOS:** Cmd+H, Cmd+M, Cmd+W, Cmd+Tab, Cmd+Space, Cmd+`.
* **Free for the app:** Cmd+E I J L N P T U 0, and most Cmd+Shift letters (Cmd+Shift+B C S V X Z are taken).
* Plain letters, digits and Shift+letters stay with note entry in the pattern, so a new pattern key always needs Cmd or Alt.

## Findings

1. **Cmd+K doesn't show the keys of on-screen buttons.** SAVE, LOAD, MIXER, HELP, EDIT, SONG / BLOCK / STOP and others are listed with no key, although they have one (Cmd+S, Cmd+O, Cmd+2, F1, Esc, Space / Return...). That's 9 of 112 actions with a key on PATTERN. The palette's own description promises that it "teaches the keys as you go". The menu entries do carry their keys, but they appear as separate lines. *Proposal F1:* give each button line the key of the command it runs, from one table (no new keys needed).
2. **Frequent actions with no key at all.** These are the ones the owner's PDF and recent work rely on: NEW, LOOP on/off, CLONE IN PLACE, CHANGE INSTRUMENT..., FILL..., CONDITION..., instrument SOLO, the cursor track's MUTE / SOLO, the ARRANGER page and the MODULATION page.
3. No conflicts were found among the existing keys. The Keys table and the code agree. Ctrl+F (FOLLOW) on a PC and F11 (full screen) are already kept apart.

## Proposal (for the owner's choice)

| # | Action | Proposed key | Where it works | Why this key / alternative |
|---|---|---|---|---|
| K1 | NEW song (it already asks first) | `Cmd+N` | anywhere | the usual key |
| K2 | LOOP on / off | `Cmd+L` | anywhere | L for loop; alternative `Cmd+Shift+L` |
| K3 | CLONE IN PLACE (the position, or each highlighted one - item 42) | `Cmd+Shift+D` | sequence, arranger, pattern | next to DUPLICATE (`Cmd+D`) |
| K4 | CHANGE INSTRUMENT... on the highlighted notes / the instrument lane (items 23 + 49) | `Cmd+I` | pattern | I for instrument |
| K5 | FILL... (the note fill, FADE / ALTERNATE - item 48) | `Cmd+Shift+F` | pattern | F for fill; `Cmd+F` stays FOLLOW |
| K6 | CONDITION... on the highlighted notes | `Cmd+J` | pattern | a free key; alternative `Cmd+Shift+/` (`Cmd+?`) |
| K7 | SOLO the selected instrument (item 41) | `Cmd+Shift+I` | anywhere | beside K4 |
| K8 | MUTE / SOLO the cursor's track | `Cmd+Shift+M` / `Cmd+Shift+O` | pattern, mixer | `Cmd+M` belongs to macOS; alternative `Alt+M` / `Alt+S` |
| K9 | ARRANGER page | `Cmd+0` | anywhere | after `Cmd+1-9` |
| K10 | MODULATION page | `Cmd+Shift+2` | anywhere | beside MIXER (`Cmd+2`); alternative `Cmd+E` |

Each key added would go into the Keys table (README, so HELP and the KEYS sheet follow), Cmd+K and the `focusSweep` / keyboard tests. Each would also be checked against the note keys and the plug-in windows' key forwarding.

## Estimate

* K1-K10 with F1: about 3 h. That covers the keys, Cmd+K, README / KEYS sheet, and ui2_test checks with a planted conflict control.
* No song data or DSP is involved. Owner testing only needs a checklist of the new keys.
