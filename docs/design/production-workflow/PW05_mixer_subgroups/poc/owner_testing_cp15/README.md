# Item 13 - owner testing corrections (PW Checkpoint 15): G1-G8 under PAN and the GROUPS view

Application-generated: `gui_audit <out> 22` with `GA_PW15=before|after GA_STILL=1 GA_SIZE=<w>x<h>` - the same run on the code before the
corrections (`before_*`, pw/programme 60ba032's mixer) and after (`after_*`), at 1440 x 940 (the reference size), 1280 x 800 (the
smallest supported) and 2560 x 1440. A 16-track song, track 1 into group 1 (DRUMS), track 2 into group 3 (PADS).

| Files | Shows |
|---|---|
| `*_mixer_1-8_*`, `*_mixer_9-16_*`, `*_mixer_all16_*` | the main mixer: after - G1-G8 in two rows under PAN on every track (the lit key: its group), GROUPS beside DUCK; the returns say TO MASTER; every fader starts level |
| `*_groups_*` | before: the old GROUPS page (its own layout, a track-destination panel); after: the GROUPS view - the 8 groups as the main mixer's own strips, then SEND A, SEND B and the master (a group's own G key greyed) |

Provisional pending review (the instruction's s7: significant layout changes wait for review before they are finalised).
