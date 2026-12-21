# D16 DIAGNOSTIC - the timing and latency page (POLAR)

Status: implemented on `pw/programme` (Checkpoint 7), Linux-tested. Native: NOT RUN (CoreAudio / ASIO figures and the double-count
check need the next authorised native build). PERFORMANCE mode: not implemented yet (see the checkpoint).

- Before: none - the play line's timing was only a one-line summary in SONG's right-click menu (DISPLAY TIMING).
- After: `after_d16_timing_1440x940.png` - over the current page (SONG's right-click: DIAGNOSTIC: TIMING AND LATENCY..., or the command
  list): POSITIONS (scheduling, audible, how far apart and why), DEVICE (sample rate, buffer, the output latency the device reports,
  the sum used for the play line - the two parts shown apart so a double count can be seen natively - and the calibration),
  PROCESSING (load, audio blocks, missed deadlines, xruns), DELAY COMPENSATION (in total, each track, each instrument's own effects,
  the returns, the master, each effect that reports a delay, and any over the compensation limit). Refreshed four times a second; the
  wheel or the arrow keys scroll it; CLOSE or Esc. Read only: it changes nothing and never touches the sound.
