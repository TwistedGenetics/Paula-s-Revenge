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

**Production Workflow Programme** (owner, 17 Dec 2026; [brief](../tasks/PRODUCTION_WORKFLOW_PROGRAMME_2026-12-17.md),
[register](PRODUCTION_WORKFLOW_REGISTER.md)): PW01-PW12 for the owner PDF's items 1-57, decisions D1-D16, added to the stages
below (marked PW) without replacing anything. **Interface rule change (owner, 20 Dec 2026):** built-in FX controls adapt to the
space (D1), superseding TB6 D4 option B's single 12-unit dial (kept as history in GOVERNANCE.md). **Checkpoint 2 (20 Dec 2026)**:
item 1's modulation section (owner decision pending: proposal B), item 55 measured with a VDC proposal, architecture proposals for
review (PW_ITEM55_TIMING_ARCHITECTURE.md, PW_ARCHITECTURE_PROPOSALS_CP2.md); next: the review, the owner's choices, the remaining items
in the register's order, then one consolidated candidate for independent review before any packaging run.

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
- PW: reproduce and correct owner-reported regressions (NEW-055 item 2, PB-011 item 17, PB-010 item 38); the PDC / display timing audit (NEW-056, item 55); keyboard focus; sample-replacement preservation; POLAR corrections (items 3, 4, 18, 26, 37, 44, 51, 53); plug-in browser and slot management (items 35, 36, 5); AUTO INST (items 31 / 52); continue Windows validation

## Beta 4 — functional development

- Approved anti-click protection (PB-008)
- Creative fade commands (PF-007)
- OctaMED playback models (PF-023)
- Creative delay and reverb throws (PF-013)
- MP3 export, subject to licensing (PF-020)
- Outstanding approved functionality
- POLAR-only interface development
- Incremental feature documentation
- PW: sequencer editing tools (items 20, 21, 23 / 49, 24, 27, 48); instrument workflows (28, 41, 57); EQ and FX extensions (14, 15, 40); modulation (32, 33); bounce modes A / B / C (8); arrangement operations (9, 16 / 50, 42); playback clock (56)

## Beta 5 — POLAR interface completion

- Complete POLAR layouts (including the pages still in the UI-2 style: SKIN_PROGRAMME_CP8.md §1.1)
- Improve workflow consistency; consolidate navigation
- Resolve outstanding POLAR interface issues
- Capture substantially finalised screenshots
- Prepare the consolidated interface alignment specification
- PW: adaptive FX interfaces (item 1, D1); mixer interface; instrument activity (22 / 54); reused-block indicators (43); navigation consistency (HOME, FOLLOW, NOTES); Twisted Drum Lab interface once its POC is approved (34)

## Beta 6 — architecture and documentation

- Approved audio reliability architecture migration (PR-AUD-001)
- Shared DSP integration (PF-009, TG-Development shared architecture)
- Performance optimisation
- Extended compatibility testing
- Complete the illustrated manual; integrated searchable HELP; PDF manual (PF-024)
- PW: reviewed subgroup routing architecture (items 10-13, 39); complete PDC / VDC and the STUDIO / PERFORMANCE / DIAGNOSTIC modes (55, D16); instrument output gain stage (29); reviewed project storage architecture (6, 7, 46, 47); expanded compatibility and performance testing. Cloud notes, illustrated feedback (45) and Drum Lab prototyping may start earlier in parallel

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
| PW01-PW12 | Production Workflow Programme (owner PDF items 1-57): every item in PRODUCTION_WORKFLOW_REGISTER.md | Beta 3.1 to Beta 6, as above |
