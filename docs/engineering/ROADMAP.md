# Paula's Revenge — development roadmap

App branding: Twisted Tracker. From ChatGPT's Checkpoint 8 review §26 (10 Dec 2026). The stages are provisional and
flexible: independent approved work is not delayed merely because it belongs to a later stage. Nothing here is approval to
integrate: production DSP, architecture migration, format changes and merges to `main` each need review and owner approval
(GOVERNANCE.md).

**Interface policy: POLAR-first** (owner decision, 10 Dec 2026). New GUI features, layouts and corrections go into POLAR
only until the pre-release interface alignment; every POLAR-only change is logged in
[INTERFACE_ALIGNMENT_REGISTER.md](INTERFACE_ALIGNMENT_REGISTER.md). Shared functionality, DSP, security, reliability and
compatibility stay reusable across skins.

**Owner testing: incremental** (owner decision, 10 Dec 2026). Each owner-testing build has a short checklist of what is
new, changed, corrected or directly affected; full manual acceptance only at major milestones and release candidates.

## Beta 3.1 — current

- POLAR-only GUI development
- AUDIO dropdown correction (PG-020)
- Integrated EQ and FX pages (PG-021)
- Outstanding GUI corrections
- Reliability investigations (PR-AUD-001, NEW-026, NEW-029)
- Experimental DSP validation (PB-008, NEW-028 STOP, audition, natural termination, slicing; all test-only)
- Incremental owner testing
- Manual feature registration (PF-024)
- Documentation architecture specification
- Deferred interface alignment register
- Consolidated Test Build 3 (scope approved first)

## Beta 4 — functional development

- Approved anti-click protection (PB-008)
- Creative fade commands (PF-007)
- OctaMED playback models (PF-023)
- Creative delay and reverb throws (PF-013)
- MP3 export, subject to licensing (PF-020)
- Outstanding approved functionality
- POLAR-only interface development
- Incremental feature documentation

## Beta 5 — POLAR interface completion

- Complete POLAR layouts (including the pages still in the UI-2 style: SKIN_PROGRAMME_CP8.md §1.1)
- Improve workflow consistency; consolidate navigation
- Resolve outstanding POLAR interface issues
- Capture substantially finalised screenshots
- Prepare the consolidated interface alignment specification

## Beta 6 — architecture and documentation

- Approved audio reliability architecture migration (PR-AUD-001)
- Shared DSP integration (PF-009, TG-Development shared architecture)
- Performance optimisation
- Extended compatibility testing
- Complete the illustrated manual; integrated searchable HELP; PDF manual (PF-024)

## Pre-release interface alignment (once POLAR is substantially complete)

- Align MUTATOR, retro skin and heritage skin functionality with POLAR, preserving each skin's visual identity
- Implement every applicable entry of INTERFACE_ALIGNMENT_REGISTER.md (including MUTATOR M1–M7 and the deferred
  M1 / M2 and retro PAN decisions)
- Verify every supported skin; justified skin-specific owner acceptance (including the MUTATOR tests deferred from Test Build 2)
- CHOPPAGE unchanged unless authorised

## Release candidate

- Feature freeze; full automated regression validation; installation testing; project compatibility
- Final interface acceptance; final documentation verification; final screenshot refresh
- Publish the illustrated manual
- Final owner approval; release packaging

## Independent work packages kept on the roadmap (review §22; not deferred or closed silently)

| Item | What | Stage it serves |
|---|---|---|
| PF-009 | MUTATOR shared DSP architecture (TG-Development) | Beta 6 (preparation now) |
| PF-013 | Creative delay and reverb throws | Beta 4 (design now) |
| PF-020 | MP3 export specification, subject to licensing | Beta 4 |
| NEW-024 | Exact-end loop behaviour (heritage: owner's decision) | Investigation now |
| NEW-027 | CLEAN reverse interpolation measurement | Investigation now |
| PB-009 | Amiga playback investigation (with DSP-Lab) | Investigation now |
| — | Plug-in hosting validation | Beta 4 / release candidate |
| — | Instrument workflow validation | Beta 4 / release candidate |
