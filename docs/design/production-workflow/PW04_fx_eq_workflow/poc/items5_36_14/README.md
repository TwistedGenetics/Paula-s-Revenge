# Items 5 + 36 (one FX-slot menu; removing a plug-in) and 14 (EQ hover readout)

Status: implemented on `pw/programme` (Checkpoint 6), Linux-tested. Native: NOT RUN. Owner testing pending.

## Items 5 + 36 (PF-029, PF-047) - the FX-slot right-click menu
Before (the owner's picture: `../../original/p03_05_FX_context_menu.png`): the mixer strips' inserts had COPY EFFECT / PASTE EFFECT /
CLEAR SLOT / BYPASS / OPEN; an instrument's own FX row had OPEN / BYPASS / COPY / PASTE / CLEAR (another clipboard, and its COPY did
not take a plug-in's current settings); the channel page's inserts and the effect tabs had none.

After - one menu (`Source/ui/FxSlotMenu.h`) on the strips' inserts, the channel page's inserts, the effect tabs and an instrument's FX
row, with one clipboard:

    OPEN | REPLACE... | BYPASS ON / OFF | COPY EFFECT | CUT EFFECT | PASTE EFFECT (WHAT IS COPIED) | DUPLICATE TO THE NEXT FREE SLOT |
    RESET ITS SETTINGS (built-in) | PRESETS (SAVE / LOAD)... | MODULATION... (built-in) |
    CLEAR ITS AUTOMATION (n LANES, n AUTO KNOBS) - THE EFFECT STAYS | CLEAR ITS MODULATION (n ROUTES) - THE EFFECT STAYS |
    REMOVE THE EFFECT / REMOVE THE PLUG-IN (EMPTY SLOT)

- Every change is one undo step. REMOVE never touches the slot's automation or modulation: the status says how many stay and that
  this menu clears them. Clearing the automation or the modulation keeps the effect.
- PASTE with nothing copied changes nothing and says so; a copied plug-in that isn't on this computer is pasted with a warning (it
  shows "!", as a song that has one).
- A plug-in removed is released by the mixer's own rebuild (the path CLEAR SLOT always took); its latency goes with it.
- REPLACE... and PRESETS... open the effect's page and its own effect list / preset menu (for an instrument's slot too).
- Not done here: limiting which effects a slot may take (every slot takes every effect today, so no paste is refused for its
  destination); the routing prototype's 8 / 4 slots (after its review).

## Item 14 (PF-036) - EQ hover
- Before: only a point under the mouse showed a readout.
- After: `after_item14_eq_hover_1440x940.png` - anywhere over a POLAR EQ graph: a faint line at the mouse, a dot on the curve, and two
  lines: the frequency, the nearest note and its cents (A4 = 440 Hz, scientific octave numbers: 1 kHz = B5 +21), then the curve's gain
  there and - apart - the spectrum's level there (1/6 octave, without the display's +4.5 dB/octave tilt; left out when there is no
  signal). It keeps inside the graph at both edges and goes when the mouse leaves. Other skins: as before.
