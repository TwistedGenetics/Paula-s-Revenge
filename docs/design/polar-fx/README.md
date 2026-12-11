# POLAR EQ and FX — owner-approved design references

11 December 2026. Target: Test Build 4, subject to validation. [Issue #6](https://github.com/TwistedGenetics/Paula-s-Revenge/issues/6) is the controlling specification. Related issues: #3, #4, #5.

## Approved designs (use these)

- [EQ full page](approved/01-eq-full-page.png): EQ only, full available main workspace, existing EQ controls retained.
- [FX full page](approved/02-fx-full-page.png): three effect slots, embedded native editor, detach/attach, macros and compact collapsible signal path.
- [Rotary FX styling](approved/03-rotary-fx-style.webp): dark knobs, pink value arcs, clear labels/units, blue toggles, mode dropdowns.

**Precedence:** the written owner-approved requirements override incidental generated details. Keep SEQUENCE, BLOCK and INSTRUMENTS in their existing positions on both pages; replace EQ/FX beneath INSTRUMENTS with separate EQ and FX buttons on that same row. Do not move navigation to the top or remove panels. The illustrated third-party plugin is a layout placeholder; use the actual native editor with its original aspect ratio and supported resize behaviour. Preserve all host controls and macro target access. Signal path is informational and collapsed by default. Do not invent controls or alter DSP.

## Current UI reference screenshots

- [01-combined-eq-fx.webp](current/01-combined-eq-fx.webp)
- [02-routing-and-macros.webp](current/02-routing-and-macros.webp)
- [03-insert-slots.webp](current/03-insert-slots.webp)
- [04-empty-hosted-editor-area.webp](current/04-empty-hosted-editor-area.webp)
- [05-slider-controls.webp](current/05-slider-controls.webp)
- [06-automation-list.webp](current/06-automation-list.webp)
- [07-automation-focus.webp](current/07-automation-focus.webp)
- [08-feedback-dial.webp](current/08-feedback-dial.webp)

## Superseded concepts — DO NOT implement these layouts

- [Earlier combined plugin page](superseded/01-combined-plugin-concept.png)
- [Earlier combined built-in page](superseded/02-combined-built-in-concept.png)

These are archived for design history only. Separate EQ and FX pages supersede both. The approved rotary reference is authoritative for built-in FX styling.

Before implementation, Claude must open the approved images, reconcile against issue #6, and report any unsupported sizing or control behaviour rather than guessing. POLAR-first; retain existing other skins, project compatibility and DSP. No additional build solely for this documentation.
