# Item 1 (PG-028) - the device modulation section: in place and EXPAND (option B)

POLAR, `gui_audit` on Linux (`GA_PW`, `GA_PW_MODS`, `GA_PW_EXPAND`), the instrument FX page opened with the instrument panel's FX
key, an LFO 1 added on the section (it moves the effect's first control).

- Checkpoint 2 (20 Dec 2026) proposed option B; the PW CP2 review approved it (docs/tasks/PW_CP2_INDEPENDENT_REVIEW.md s1).
- `item01_modulation_inplace_vs_expand.png` - contact sheet: FILTER at 1440 x 940 and COMPRESSOR at 2056 x 1224, the section in place
  (left) and after EXPAND (right).
- `after_item01mod_<EFFECT>_LFO1_<size>.png` - in place: everything together where it fits; otherwise one row + EXPAND, a line +
  EXPAND, or the header alone (a click on a tab expands). Nothing is drawn cut off.
- `after_item01expand_<EFFECT>_LFO1_<size>.png` - EXPAND: the section on the whole FX workspace (graph, every knob and key); the
  effect's knobs step aside with their values untouched; `< <EFFECT> CONTROLS` in the description row brings them back; the tab and
  the effect are kept. Folding the section is a way back too.
- Validation: ui2_test `fxLayoutValidation` - every built-in effect x every modulation tab x 5 sizes, in place and expanded.
