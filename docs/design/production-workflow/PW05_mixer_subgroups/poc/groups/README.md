# Items 10 / 13 - mixer groups (CP7 review decisions 2 and 4; mixer stages 3-5) - the GROUPS page

Status: implemented on `pw/programme` (Checkpoint 9), Linux-tested. Native: NOT RUN. Owner testing pending. POLAR.

- `before_mixer_without_key_*.png` / `after_mixer_with_key_*.png` (1440 x 940 and 2560 x 1440): the mixer's strips; the only change
  is the **GROUPS** key in the header (between LOW-END CHECK and MODULATION). The "before" shots are this build with the key's hook
  removed (the strips are otherwise unchanged code).
- `after_groups_page_*.png`: the GROUPS page while the song plays - tracks 1-2 (AMEN, KICK) into DRUMS (-3 dB, SEND A 30%), DRUMS into
  BUS (nested; BUS's SEND B 20% PRE), track 3 (REESE) into BASS (muted, balance left): DRUMS' and BUS's meters move, BASS's stays dark.

The page: 8 group strips - name (double-click renames), TO (the destination: MASTER or another group; a choice that would loop, or the
group itself, is marked in the menu and refused with the reason when picked), MUTE, fader (double-click 0 dB), balance (double-click
centre), SEND A / B with PRE, a meter after the fader, the dB and how many tracks reach it; TRACK DESTINATIONS underneath (each track's
key opens MASTER / GROUP 1-8). Every change is one undo step. Also in the command list ("GROUPS: ...").

Not yet (the review's sequence): group solo (stage 9, DAW-style, with its table), group inserts and 8 / 4 inserts (stage 6), a
destination key on the track strips themselves, group latency in PDC (groups have no inserts yet, so they add none) and in DIAGNOSTIC.
