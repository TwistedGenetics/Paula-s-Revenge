# PW-WP1 items 23 + 49: the instrument lane (POLAR, 1440 x 940, Linux, ui2_test patternLanes)

These pictures were made by `tools/gui_audit/ui2_test` (`UI2_ONLY=patternLanes`) at dc8d586 on Linux. Native screenshots come with the next Mac candidate.

| Picture | What it shows |
|---|---|
| `pw_wp1_item23_BEFORE_drag_in_the_numbers_1440.png` | **Before:** a drag over track 2's instrument numbers (lines 00-09) highlighted the notes and the numbers together. The picture uses the note highlight, whose drawing this change didn't touch. |
| `pw_wp1_item23_AFTER_drag_in_the_numbers_1440.png` | **After:** the same lines and the same cursor; only the two instrument digits are highlighted, with an outline. |
| `pw_wp1_item23_instrument_lane_selected_1440.png` | The lane marked with `Shift+Down` from line 00 in the instrument numbers. |
| `pw_wp1_item23_instrument_lane_menu_1440.png` | The lane's right-click: THE HIGHLIGHTED INSTRUMENT NUMBERS, with CHANGE INSTRUMENT... first. |
| `pw_wp1_item49_change_instrument_list_1440.png` | CHANGE INSTRUMENT...: the instruments that have something in them. |
| `pw_wp1_item49_transpose_1440.png` | TRANSPOSE... from the highlighted notes' menu. |

## Item 48: FILL an effect column (ui2_test fillCommands, b37f6ca)

| Picture | What it shows |
|---|---|
| `pw_wp1_item48_BEFORE_fade_1440.png` | Track 2 with hits on the even lines, `C10` at line 00 and `C40` at line 14, highlighted. |
| `pw_wp1_item48_AFTER_fade_on_the_notes_1440.png` | After FX1: FADE ITS FIRST VALUE TO ITS LAST - ON THE NOTES. The six hits in between go from `C17` to `C39`, and the empty lines stay empty. |
| `pw_wp1_item48_BEFORE_alternate_1440.png` | Tracks 2 and 3 with `C40` on the first hit and `C20` on the next, highlighted. |
| `pw_wp1_item48_AFTER_alternate_on_the_notes_1440.png` | After FX1: ALTERNATE ITS FIRST TWO VALUES - ON THE NOTES. Every other hit is `C40` / `C20` on each track. |
