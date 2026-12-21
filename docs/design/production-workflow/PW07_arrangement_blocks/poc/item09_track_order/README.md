# Item 9 - moving tracks (CP12 independent review, priority 1)

Status: implemented on `pw/programme` (Checkpoint 13), Linux-tested in POLAR at 1440 x 940 (ui2_test 'POLAR: item 9'). Native: NOT RUN.
Owner confirmation pending.

- `pw_item09_before.png` - eight tracks, track 2 named BASS (notes, a FILTER on its first insert, its fader at -6 dB), track 5 PADS.
- `pw_item09_dragging.png` - track 2 dragged by its name towards place 5: its header lit and outlined, a bar the height of the pattern
  where it will go; the status line says what letting go will do (Esc cancels). New: nothing like it was drawn before.
- `pw_item09_after.png` - let go: BASS is track 5 with its notes; tracks 3 - 5 moved up one (TRACK 2, TRACK 3, PADS - unnamed tracks
  renumber); the cursor went with it; one undo step, MOVE TRACK 2 TO 5.
- `pw_item09_after_mixer.png` - the mixer: BASS at place 5 with its FILTER and -6.0 fader; every moved track's pan shows the side its
  kept Paula channel plays on (AUTO L / AUTO R - before a move every track says AUTO, as before).

The same by the menu: right-click a note - MOVE THIS TRACK LEFT / RIGHT (EVERYTHING WITH IT). Refused while the song plays (STOP
PLAYBACK FIRST). Made with ui2_test (UI2_ONLY=productionWorkflow), Xvfb + openbox.
