# Modulation V4 — owner direction (relayed 23 Dec 2026, 01:51)

Recorded as received (summary of the relayed message, requirements verbatim). Attachment: `Paula_POLAR_Modulation_POC_v4.html`
(kept at `docs/design/modulation-v4/`). The message names "both attached V4 files" (the HTML and a specification); only the HTML
arrived. Until the specification is supplied, the mandatory requirements below are treated as the specification.

The owner has approved the direction of the redesigned Paula modulation system, subject to the focused EDIT window correction shown in
the V4 proof of concept. The V4 HTML and specification supersede all previous modulation interface concepts.

## Mandatory requirements

- Preserve the existing POLAR appearance of all instruments, effects and mixers.
- Use Serum-inspired modulation interaction, not Serum's visual design.
- Provide five LFOs and four envelopes per instrument, shared between its EDIT and FX windows.
- Fix the modulation panel to the bottom of the dedicated editor window.
- Do not display the sequencer, block panel or instrument browser alongside the EDIT/FX modulation panel.
- Right-click any compatible parameter to assign a modulation source or sequencer automation lane.
- Drag the coloured modulation ring on the dial to change modulation depth. Dragging the centre must continue to adjust the base parameter.
- Restore floating VST3/AU editors and remove Attach/Detach controls.
- Support compatible hosted plugin parameters for modulation and sequencer automation.
- Preserve the current main mixer, including fader travel. Provide a separate mixer modulation page.
- Provide a project-wide modulation overview displaying every instrument using modulation, with individually editable sources,
  destinations and amounts.
- Preserve existing project compatibility, automation functionality and audio engine behaviour.
- Work exclusively on POLAR. Other skins remain deferred.

## Before implementation

1. Examine both attached V4 files. 2. Audit the current modulation and automation architecture. 3. Identify reusable functionality
and anything requiring replacement. 4. Reconcile the overhaul with the roadmap, the numbered owner requirements and CLAUDE.md.
5. Propose a migration strategy for existing projects and modulation assignments. 6. Divide implementation into logical,
independently testable stages. 7. Estimate development time and testing requirements. 8. Identify outstanding owner decisions.

## Gates

- Do not interrupt the current approved development stage (Checkpoint 21) or begin the overhaul until ChatGPT has independently
  reviewed the implementation plan and the owner has authorised commencement.
- Do not improvise alternative interface designs: the POC and specification are the visual and functional references.
- Ensure the last working downloadable build is preserved before commencing the overhaul.

Response: `docs/engineering/MODULATION_V4_PLAN.md` (plan only; no code changed for it).
