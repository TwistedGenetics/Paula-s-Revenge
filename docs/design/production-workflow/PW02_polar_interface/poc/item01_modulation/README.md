# Item 1 (PG-028) - the device modulation section: now and proposal B (Checkpoint 2, 20 Dec 2026)

POLAR, `gui_audit` on Linux (`GA_PW`, `GA_PW_MODS`, `GA_PW_EXPAND`), the instrument FX page opened with the instrument panel's FX
key, an LFO 1 added on the section (it moves the effect's first control).

- `item01_modulation_now_vs_proposalB.png` - contact sheet: FILTER at 1440 x 940 and COMPRESSOR at 2056 x 1224, the build now (left)
  and proposal B (right).
- `after_item01mod_<EFFECT>_LFO1_<size>.png` - the build now: the section adapts (one row + MORE... where it is short; a line and
  MORE... where even that does not fit; the header alone below a line's height). Nothing is drawn cut off.
- `after_item01expand_<EFFECT>_LFO1_<size>.png` - **proposal B, for the owner's decision**: while a modulator is shown the section
  takes the page (graph, every knob and key); the effect's knobs return when the section is folded. Drawn with a shots-only flag
  (`MixerPage::fxModsExpandPoc`) that the app never sets.

The reason (Checkpoint 2 s7): the instrument FX page leaves about 92 units of height for the effect; one row of the effect's knobs,
the section's header and one row of its knobs fill it.
