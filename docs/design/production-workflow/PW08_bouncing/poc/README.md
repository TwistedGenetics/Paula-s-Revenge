# PW08 bounce modes - POLAR proof of concept (Checkpoint 14)

For review before the final GUI integration (CP13 review priority 1). Drawn by `gui_audit <out> pw08poc` (tools/gui_audit/BouncePoc.h)
with the app's POLAR painters at 1440 x 940 and 2560 x 1440, fed by the real engine on a demonstration song (LOW with an EQ boost and a
DRIVE insert on tracks 1 and 3, HIGH on track 2): the scope check, the one note's place and what moves the instrument's effects are the
engine's answers, not text written for the picture. Nothing of it is in the app yet.

| File | Shows |
|---|---|
| `pw08_bounce_poc_1_mode_c_safe_*` | C, the instrument used only here: what becomes one note, where, what stays live |
| `pw08_bounce_poc_2_mode_c_used_outside_*` | C, the instrument used in another block and later in this one, the block at 2 positions: CLONE AND REMAP offered (default) or REPLACE EVERYWHERE with the parts listed |
| `pw08_bounce_poc_3_mode_c_note_started_mod_*` | C, an envelope its notes start moves its DRIVE: reported (one note would start it once) |
| `pw08_bounce_poc_4_mode_b_not_copied_*` | B: what is copied, and the modulator that stays with the source |
| `pw08_bounce_poc_5_mode_a_*` | A: printed, nothing copied, the pattern unchanged |
| `pw08_bounce_poc_6_rendering_*` | rendering with progress; CANCEL stops at once and makes nothing |

Questions for the review: the order of the three modes and C's default when the instrument is used elsewhere (CLONE AND REMAP shown
as the default); where the dialog opens from (the existing BOUNCE THE HIGHLIGHTED NOTES menu is the proposal); whether multi-lane export
of a range to files belongs in this dialog or in RENDER WAV.
