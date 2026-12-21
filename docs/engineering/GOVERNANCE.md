# Paula's Revenge — engineering governance and decisions

The canonical record of how the programme is run and of the owner's standing decisions. Other documents link here rather than
restating these rules.

## Roles

| Role | Who | Does |
|---|---|---|
| Product owner | Jamie | Final approval of every beta, release, merge to `main` and repository setting. Tests the product by making music with it. |
| Independent engineering authority | ChatGPT | Writes the engineering instructions, classifies and prioritises owner feedback, verifies corrections independently, accepts or rejects gates. |
| Implementation | Claude | Writes the code, tests and evidence; never accepts its own work. |

## Decisions log

| Date | Decision | By | Effect |
|---|---|---|---|
| 1 Dec 2026 | **The repository stays public** for the present development stage. Supersedes the Private Beta 1 requirement that repository privacy be resolved first. | Owner (via the *Controlled Beta Programme* instruction) | B-1 is **no longer a blocker** to the owner's controlled beta evaluation. It stays a documented commercial consideration (below). |
| 1 Dec 2026 | Private Beta 1 is the owner's **reference testing baseline** and is frozen (below). | Owner | Corrections reach the owner only as separately identified builds. |
| 1 Dec 2026 | Owner feedback arrives through ChatGPT as *Paula Bug / Feature / GUI / Performance*; it is recorded in [PAULA_BETA_FEEDBACK_REGISTER.md](PAULA_BETA_FEEDBACK_REGISTER.md). | Owner | Feedback IDs PB- / PF- / PG- / PP-; audit IDs unchanged. |
| 1 Dec 2026 | **Heritage DSP protection policy** (mandatory): the 8-bit and Akai-style playback engines, and vintage emulations / character processors, are protected; profile-specific validation; no intentional characteristic removed without owner approval. | Owner | [HERITAGE_DSP_POLICY.md](HERITAGE_DSP_POLICY.md); ctest `heritage.baseline` |
| 1 Dec 2026 | Next major beta: **Private Beta 2 — GUI Edition** (provisionally 1.01.0-beta.2), after the GUI programme. Proposed sequence: Beta 2 GUI → Beta 3 Feedback → Beta 4 DSP → Release Candidate → release; names and scopes may change. | Owner | [PRIVATE_BETA_2_RELEASE_PLAN.md](PRIVATE_BETA_2_RELEASE_PLAN.md) |
| 10 Dec 2026 | **Three standing rules moved into CLAUDE.md** (study code off unless a study tool activates it, the 152 heritage renders preserved, no production DSP activation or default change without ChatGPT's review and the owner's approval; owner-reported issues never resolved on automated tests alone; new diagnostics ride the next scheduled native build). | Owner (checkpoint 6 wrap) | CLAUDE.md "Standing rules". |
| 10 Dec 2026 | Beta 3.1 owner feedback: **PG-016** RADIO back as a permanent bottom-row button, **PG-017** slower ARRANGER scrolling (both directions), **PG-018** PAN off the sequencer track headers (full panning stays in the mixer), **PG-019** track names in the freed space in the normal 8-track view; **in the next scheduled Beta 3.1 update**, preserving existing functionality, sequencer space and heritage compatibility. No build for the registration. | Owner | Approved for implementation; changes the POLAR revision 2 freeze for these items (for ChatGPT's review). |
| 10 Dec 2026 | **PF-023**: OctaMED Standard and HQ playback models in the AUDIO dropdown, **after DSP-Lab validation and approval**. | Owner | Answers checkpoint 6 decision 5: pursued as two separate models; A500 and 8CH GRIT unchanged; blocked until validated. |
| 10 Dec 2026 | **The product name stays Twisted Tracker** (PF-010 stands). The Checkpoint 7 review's last instruction in §15 (headings saying Twisted Tracker to become Paula's Revenge) is **not carried out**. | Owner (asked at the start of checkpoint 8) | The rename of PF-010 is unchanged. Repository, compatibility identifiers and historical references stay as they are. To be noted in the checkpoint 8 report. |
| 10 Dec 2026 | **Naming convention.** Engineering project name: **Paula's Revenge** (engineering discussions, docs, task instructions, status reports, roadmaps, DSP-Lab coordination). Application branding: **Twisted Tracker**, unchanged. Repository: `TwistedGenetics/Paula-s-Revenge`. Twisted-PolyEnd-Tracker is a separate hardware firmware project. Not a rebranding: branding, logo, title graphics, executable name, installation identity, bundle identifiers and project file compatibility unchanged. | Owner (via ChatGPT's Checkpoint 8 review §1) | Clarifies the 10 Dec product-name decision above (Twisted Tracker stays the app's name). Misleading engineering headings corrected incrementally when a document is updated anyway; history not rewritten for naming alone. |
| 10 Dec 2026 | **POLAR-first.** POLAR is the reference interface for all further GUI and feature development: new GUI features, layouts and corrections in POLAR only; POLAR for owner GUI testing, screenshots and documentation. Supersedes the instructions requiring simultaneous development across several skins. | Owner (via Checkpoint 8 review §4) | Applies to interface work only, not to shared functionality, DSP, security, reliability or compatibility, which stay reusable across skins. Other skins stay operational; no regressions; existing MUTATOR work kept. Every POLAR-only change goes into [INTERFACE_ALIGNMENT_REGISTER.md](INTERFACE_ALIGNMENT_REGISTER.md) for a consolidated pre-release alignment that keeps each skin's look. CHOPPAGE unchanged unless authorised. MUTATOR M1 / M2 and retro PAN decisions deferred to that programme. |
| 10 Dec 2026 | **Incremental owner testing.** Each owner-testing build carries a concise checklist of new and changed features, corrected owner-reported bugs, directly affected workflows and specific outstanding manual tests, with build-specific What's New and expected results. Accepted functionality keeps its acceptance unless affected later. | Owner (via Checkpoint 8 review §7) | Full manual acceptance only at justified major milestones and release candidates. Claude keeps comprehensive automated regression (never reduced); DSP-Lab validates DSP; ChatGPT reviews independently. |
| 10 Dec 2026 | **Test Build 2 accepted within its tested scope** (`1.01.0-beta.3.1-test.2`, run 48530277931): PG-016, PG-017, PG-018 / PG-019 (POLAR), track banks and BIG VIEW, mixer panning, keyboard sample triggering, general playback: PASS (7 passed, 0 failed). MUTATOR track headers not tested. | Owner (testing), accepted by ChatGPT's Checkpoint 8 review §3 | Untested MUTATOR functionality is not accepted; its testing is deferred to the interface alignment programme. The owner-testing dependency for Test Build 3 is met within the tested scope. **PB-002 stays open:** the review lists "PB-002 Keyboard sample triggering: PASS", but the owner confirmed (10 Dec, asked at checkpoint 9) that he tested playing samples from the keyboard, not PB-002's Delete-key targeting; its native macOS test goes on Test Build 3's checklist. |
| 10 Dec 2026 | **Seven permanent owner policies** confirmed (naming, POLAR-first, incremental owner testing, the interface alignment register, the manual programme on the roadmap, heritage protection, unfinished work preserved). | Owner (checkpoint 9 wrap) | "Permanent owner policies" below; the same list in CLAUDE.md. |
| 10 Dec 2026 | **No in-app Experimental DSP diagnostics block** (checkpoint 8's recommendation agreed). Measurement tools, evidence and saturation / deadline counters stay for engineering; no unused diagnostic controls in POLAR; experimental DSP is never activated to make diagnostics visible. | Checkpoint 8 review §21 | A separate listening mechanism for owner evaluation only if needed and separately approved. |
| 11 Dec 2026 | **Song format v40 approved as proposed** (BETA_3_1_TB4_PLAN.md s3.1): written only by a song that uses the TABLE BANK, the bank command or a bypassed automation lane; every other song is saved as before and still opens in Test Build 3, which refuses a v40 song with its existing message. PF-007's format gate stays separate (it takes the next number if approved). | Owner, in chat (Test Build 4 session) |
| 11 Dec 2026 | **The TABLE BANK command is `&xx`** (internal code 44, clear of PF-007's reserved 42 and PF-013's proposed 43 - see BETA_3_1_TB4_PLAN.md s3.2; PF-013's design proposed `&` for REVERB THROW and needs another symbol at its review; `&01`-`&FF` that bank table for that note only; `$xx` and `$00` unchanged; BETA_3_1_TB4_PLAN.md s3.2). | Owner, in chat (Test Build 4 session) |
| 11 Dec 2026 | **Workflow change approved, option B** (NEW_031_WORKFLOW_PROPOSAL.diff applied, and `continue-on-error` removed from both Native GUI checks steps): a FAILED or INCOMPLETE ui2_test run turns the job and the run red; the packages are already uploaded and the results kept. | Owner, in chat (Test Build 4 session) |
| 11 Dec 2026 | **Temporary Test Build 4 exception to the no-subagents rule**: at most two concurrent subagents, independent work packages only, with a clear efficiency benefit; coupled work in the primary session; no duplicated analysis, overlapping changes, redundant compilation or excess tokens; recorded in CLAUDE.md, ends at the Test Build 4 wrap. | Owner, in chat (Test Build 4 session) |
| 11 Dec 2026 | **Continuous Test Build 4 development** (docs/tasks/BETA_3_1_TB4_OWNER_INSTRUCTION_CONTINUOUS.md, word for word): no stopping after work packages or checkpoints, no asking to proceed, no incremental owner testing, no intermediate builds; progress recorded in the repository; routine technical decisions resolved by engineering; the owner is interrupted only for a genuine blocking decision on compatibility, security, data loss, significant architecture or spending beyond the approved budget. The next owner-facing delivery is the integrated Test Build 4 engineering acceptance candidate with regression evidence and one comprehensive checklist. A forced new session gets a complete handover and resumes without renewed approval. | Owner, in chat (Test Build 4 session) |
| 11 Dec 2026 | **Checkpoints 11 and 12 independent review** (docs/tasks/BETA_3_1_CP12_INDEPENDENT_REVIEW.md, word for word): provisional engineering acceptance towards the consolidated native Test Build 4; Feature Update 5 kept (final visual acceptance after native screenshots and owner testing); issue #6 updated by ChatGPT; PF-013: `&xx` stays the TABLE BANK's, REVERB THROW's symbol deferred to PF-013's review (no owner question during TB4); NEW-034 correction approved in principle (compatibility-preserving, heritage untouched); NEW-032 minimal atomic publication approved subject to TSan and a planted control; **one TB4 packaging run authorised** on successful final internal validation (ASan / UBSan, deterministic and GUI regression, heritage 152, song and v40 compatibility, experimental DSP off, other skins and CHOPPAGE unchanged, workflow failure reporting), version 1.01.0-beta.3.1-test.4, new integration branch, no build running first, Test Builds 1-3 kept, no merge to main; native validation in the build; Windows distribution prohibited if NEW-031 or another Windows gate fails. | ChatGPT (independent review), owner's conditional packaging authorisation |
| 14 Dec 2026 | **Windows candidate: final approval** (docs/tasks/WINDOWS_CANDIDATE_FINAL_APPROVAL.md, word for word; after the independent review docs/tasks/WINDOWS_CANDIDATE_INDEPENDENT_REVIEW.md): the owner approves the Windows-only workflow (proposals/WINDOWS_CANDIDATE_build_yml.patch, `[windows only]`), **one consolidated Windows-only native validation and packaging run** (`integration/windows-candidate-1`, 1.01.0-beta.3.1-win.1, from `a62ecdf`), the associated build configuration within scope and continued independent development - subject to budget, licensing, engineering and distribution safeguards. JUCE 8.0.4 and ASIO SDK 2.3.4 retained; the owner has **not** accepted or signed the ASIO licence; no SDK file committed unless the licence permits; an ASIO-less package is never distributed; no further paid packaging run without authorisation; no macOS build, no public release, no merge to main. | Owner | Workflow applied at `ba72362` (the marker honoured only on integration branches, so a skipped macOS job can never stand in for a release's gates; actionlint 0 findings); the run and its results in WINDOWS_CANDIDATE.md |
| 14 Dec 2026 | **Windows candidate 2 and the standing delegated engineering authority** (docs/tasks/WINDOWS_CANDIDATE_2_APPROVAL.md, word for word): the owner approves the 7-Zip ASIO extraction correction and the associated Windows workflow changes, and authorises **one additional consolidated Windows-only validation and packaging run** (Windows Candidate 2) under the existing budget, licensing and distribution safeguards: the NEW-043 focus, NEW-054 test synchronisation and NEW-053 ASIO extraction corrections, ASIO SDK checksum verification, native validation, every regression and DSP-protection requirement. **Standing delegation:** routine engineering corrections within an approved scope need no further individual approval; owner approval is asked only for additional expenditure, legal commitments, significant product changes or public distribution. | Owner | Workflow `d1f90e3`; recorded in CLAUDE.md, TASK.md and "Standing delegated engineering authority" below |
| 17 Dec 2026 | **Production Workflow Programme** (docs/tasks/PRODUCTION_WORKFLOW_PROGRAMME_2026-12-17.md, word for word): twelve work packages PW01-PW12 for the owner PDF's items 1-57 (19 blank), decisions **D1-D16 approved**, continuous parallel development; extends the roadmap (Beta 3.1 to Beta 6, pre-release, RC) without replacing it; the Windows task and its approvals stay in force. Register: PRODUCTION_WORKFLOW_REGISTER.md; references: docs/design/production-workflow/ | Owner (via ChatGPT) | Programme on branch `pw/programme`; TASK.md (Windows) kept |
| 20 Dec 2026 | **D1 supersedes TB6 D4 option B for built-in FX interfaces** (owner, option 1, 20:26): dials, graphs, envelopes and spacing adapt to the available space; fewer parameters - larger, more accessible controls; complex effects smaller where necessary; consistent POLAR styling, alignment and readability; sensible minimum and maximum sizes; concept A as the visual reference; CLAUDE.md and the roadmap updated, D4-B kept as history | Owner | PG-028 (PDF item 1) unblocked; POC screenshots before integration |
| 20 Dec 2026 | **Item 1's adaptive FX layout (PG-028 POC) approved** as shown (2056 x 1224 contact sheet: few-control effects large and beside the modulation section; complex effects at the minimum on a short window, the modulation header kept on the page); **item 26: the song name stays on the main bar** - the window's title bar loses the song and block | Owner (20:59) | PG-028 may be integrated after independent review; PG-035 done on `pw/programme` |
| 20 Dec 2026 | **PW Checkpoint 1 independent review (ChatGPT): provisionally accepted**; continue the whole programme (docs/tasks/PW_CP1_INDEPENDENT_REVIEW.md, word for word): complete item 1 (modulation graphs, validation of every effect / tab / size), item 55 measured with a VDC architecture for review before any engine change, item 38 reproduced and tested, item 17's verification list with the engine suite and sanitisers, the proposed IDs registered, architecture for subgroups / slots / mod-to-mod / reorder / bounce / archives / Drum Lab / activity / reused blocks; no paid build without the owner's approval; no merge to main; one consolidated candidate for review before packaging | ChatGPT (engineering authority), relayed by the owner | Checkpoint 2: docs/engineering/PRODUCTION_WORKFLOW_CHECKPOINT_2.md |
| 20 Dec 2026 | **Deferred appearance programme**: owner approves POLAR (unchanged), DARK III SILVER and DARK III GRAPHITE, each with Modern and Heritage built-in instrument/plugin presentation; colour customisation for all app themes, with Heritage panels fixed. Only work on POLAR now; carry out appearance work after the main stages (Beta 3.1–6), before RC. Supersedes the previous all-skins modernisation direction; retain old skins until replacements have been validated and migration/retirement approved. | Owner | ROADMAP.md; docs/design/deferred-appearance/README.md; docs/tasks/PW_CONTINUATION_AND_DEFERRED_APPEARANCE_2026-12-20.md |
| 20 Dec 2026 | **PW Checkpoint 2 independent review (ChatGPT): provisionally accepted**, relayed by the owner (docs/tasks/PW_CP2_INDEPENDENT_REVIEW.md, word for word): item 1 **option B approved** (the modulation section expands over the FX workspace; an obvious way back; tab, effect and values kept; the LFO graph at the smaller size; both together where they fit; validation repeated); **VDC approved direction** (sample-clock timestamps; scheduling and heard positions apart; the plug-in and one-tick leads corrected; no audio change; no double compensation; stop / seek / loop / tempo / latency changes; history sized for the largest latency; native device latency; manual calibration); **live audition**: sample and plug-in instruments alike through the selected track's effects (and group) by default, a DIRECT AUDITION option, the browser preview direct, one path, songs unchanged; **PERFORMANCE / STUDIO / DIAGNOSTIC** design as the review lists (no sound change without consent, plug-in states restored, buffer suggestions not forced); **stable identifier architecture approved** (8 mixer inserts, 4 instrument inserts, 8 subgroups, one destination, pre / post sends, no loops, PDC across groups / returns / master, safe graph lifetime; isolated prototype first); **mod-to-mod: ordered evaluation with cycle refusal** (not a one-block delay; D8, not D11; 32 modulators; buffer-size consistent); **track reorder: option A** (display order, stable identities; every view; undoable, saved); **bounce: D4 kept** (a bounced instrument never mutes or replaces notes by itself; in-place replacement a separate explicit operation with undo); **activity indicators: five distinct states** (selected, used in the song, used in this block, triggered, sounding); continue PW01-PW12; significant audio-architecture and song-format changes reviewed before production integration; no paid build; no merge | ChatGPT (engineering authority), relayed by the owner | Checkpoint 3: docs/engineering/PRODUCTION_WORKFLOW_CHECKPOINT_3.md |
| 21 Dec 2026 | **PW Checkpoint 3 independent review (ChatGPT): provisionally accepted**, relayed by the owner (docs/tasks/PW_CP3_INDEPENDENT_REVIEW.md, word for word): option B kept for continued development; VDC architecture provisionally accepted with native checks before final integration (CoreAudio / ASIO latency, buffering, double compensation, dynamic latency, transport, device / rate changes, calibration, indicators); live audition consistent across sample / built-in / hosted instruments, keys and MIDI, with DIRECT AUDITION alike and the hosted-plug-in limitation documented (no duplicate processors); routing prototype accepted as progress - production validation and graph-lifecycle checks before integration and review; STUDIO / PERFORMANCE / DIAGNOSTIC under D16 (no silent sound change or bypass); continue D8 mod-to-mod, track reorder, D4 bounce, five activity states, all PW items; appearance programme strictly deferred; STATUS's GUI count corrected | ChatGPT (engineering authority), relayed by the owner | Checkpoint 4: docs/engineering/PRODUCTION_WORKFLOW_CHECKPOINT_4.md |
| 21 Dec 2026 | **Checkpoint 4 provisionally accepted by the owner** (02:55): "Proceed continuously with Checkpoint 5 and the remaining approved roadmap requirements. Focus on delivering new functionality. Preserve all existing safeguards, work exclusively on POLAR, and do not initiate paid builds." | Owner | Checkpoint 5: docs/engineering/PRODUCTION_WORKFLOW_CHECKPOINT_5.md |
| 21 Dec 2026 | **PW Checkpoints 5 and 6 (and item 51) independent review and owner decisions** (docs/tasks/PW_CP5_CP6_INDEPENDENT_REVIEW.md): provisionally accepted as development progress; **item 30 persistent sample source paths APPROVED** (gated song-format extension where required; project-relative paths; fallbacks; embedded audio kept; songs never depend on external files); **item 11 APPROVED** (click selects, double-click renames, names synchronised in sequencer / mixer / arranger, EQ opens the channel, undoable; future reorder keeps stable identities and names); **items 22 + 54 APPROVED** (the five states, track and bank indicators; sounding from rendered audio at audible timing; CPU overhead measured at the next authorised native build); **item 43 APPROVED** (chain link, count, sequence and arranger marks, SHOW ALL / NEXT OCCURRENCE, correct after clone / delete / reorder / undo); the CP5 FOLLOW test move accepted. Next: routing (8 groups, 8 + master inserts, 4 instrument inserts, GROUPS page; significant audio-architecture and song-format changes to independent review before production integration), D16 modes, D8 mod-to-mod, track reorder A, bounce D4, all remaining PW items; POLAR only; no paid builds, no merge to main | Owner / ChatGPT | Checkpoint 7 |
| 21 Dec 2026 | **PW Checkpoint 7 independent review** (docs/tasks/PW_CP7_INDEPENDENT_REVIEW.md): provisionally accepted; continue the whole programme without unnecessary interruptions. **v43 tagged chunks approved in principle** with safeguards (compatibility kept; newer format only when required; unknown optional skipped, unknown required refused; no silent loss); corrections **A** (harden the chunk reader: truncation, wrong lengths / counts, duplicate required chunks, invalid identifiers, unknown flags, missing required data, excessive allocation, partly synced files; essential data never dropped quietly; incomplete routing never shown as valid) and **B** (a failed backup of an older project never lets the newer format overwrite it: a checked backup or SAVE AS; failed copies, permissions, unavailable storage, interrupted saves tested; the Mac R3-compatible file kept). **Mixer architecture approved** (PW_ROUTING_INTEGRATION_PROPOSAL.md) with decisions: (1) persistent FX instance ids in the project, legacy slot mapping on load, automation / modulation / AUTO / MIDI stay with a moved effect, moving / copying / duplicating / replacing / removing / empty slots with retained automation / undo-redo / save-reopen defined and tested, never redirected to an unrelated effect; (2) DAW-style group solo, explicit mute / solo table; (3) 8 inserts per mixer channel and master, 4 per instrument, all 8 shown when space allows, compact / expandable otherwise, screenshots at several sizes; (4) nested groups, 8 subgroups, one primary destination, cycles prohibited, no duplicated path, pre / post sends, PDC throughout, GROUPS page, invalid routing refused with an explanation, damaged routing never changed silently. Implementation sequence 1-13 (FX ids, hardened chunks, routing graph with legacy default, bit-identical legacy playback, groups + GROUPS page, expanded slots, nested routing, pre / post sends, mute / solo, shared metering, PDC / VDC through the graph, automation / modulation compatibility, save / reopen / undo / performance); no allocation, blocking locks or destruction on the audio thread. D16: DIAGNOSTIC provisionally accepted; STUDIO / PERFORMANCE and DIAGNOSTIC additions next (no automatic sound or plug-in change without consent); native CoreAudio / ASIO buffer check outstanding. Then D8, track reorder, D4 bounce, EQ A/B + presets, MONO/POLY, Drum Lab, storage + COLLECT ALL & SAVE, every remaining PW item; POLAR only; no paid builds; no merge to main | Owner / ChatGPT | Checkpoint 8 |
| 21 Dec 2026 | **PW Checkpoint 8 independent review** (docs/tasks/PW_CP8_INDEPENDENT_REVIEW.md): CP8 provisionally accepted (hardened v43 reader, checked backup, persistent FX ids, automation following moves, orphans kept, legacy compatibility); single development stream, no subagents; corrections **A** FX clipboard isolated between songs, **B** FXID records validated strictly and targets bound to the chosen effect, **C** backup verified byte for byte, without blocking the audio thread; measure lock holds; continue mixer stages 3-13 (stages 3-5 were already in Checkpoint 9) and every remaining PW item; POLAR only; no paid builds, no merge to main | Owner / ChatGPT | Checkpoint 10 (A, B, C) |
| 21 Dec 2026 | **PW Checkpoint 10 independent review** (docs/tasks/PW_CP10_INDEPENDENT_REVIEW.md): Checkpoints 9 and 10 provisionally accepted (8 nested groups, single destinations, cycles refused, GROUPS page, pre / post sends, bit-identical legacy playback on Linux, clipboard isolation, strict FXID, target binding, byte-for-byte backups, lock holds < 0.5 ms); baseline GUI 1,794 / PW 103 / engine 41 / heritage 152; native validation outstanding. Continue mixer stages 6-13 (expanded inserts incl. groups, nested groups, sends, DAW mute / solo with a full matrix, shared metering, full PDC / VDC, automation / modulation compatibility, persistence / undo / performance), D16 STUDIO / PERFORMANCE / DIAGNOSTIC, then D8, reorder, bounce and the rest; appearance programme deferred; single stream, no paid builds, no merge; correct STATUS's UI2_TOTAL placeholder; Checkpoint 11 with commits, screenshots, regression, timing, compatibility, performance, risks, remaining requirements | Owner / ChatGPT | Checkpoint 11 |
| 21 Dec 2026 | **PW Checkpoint 11 independent review** (docs/tasks/PW_CP11_INDEPENDENT_REVIEW.md): Checkpoint 11 provisionally accepted (baseline GUI 1,797 / PW 106 / engine 41 / heritage 152; native outstanding). Mandatory corrections before progressing: A - routing and latency transitions during continuous playback (complete capture, impulses, tones, planted controls; no duplication, stale audio, missing audio or avoidable clicks; tails preserved; unavoidable behaviour defined; no audio-thread allocation / blocking / destruction; no added latency, legacy unchanged); B - meter history during latency changes (Player::meterSpan scan end; deterministic comparison with the rendered audio; tracker and mixer consistent). Then one stream: D8 (priority 1), track reordering (2), bounce / resampling (3), remaining features (4); prepare (not start) a consolidated macOS validation build with an owner checklist, Mac R3 fallback kept; appearance programme deferred; no merge, no paid builds; Checkpoint 12 report | Owner / ChatGPT | Checkpoint 12 |

## Standing delegated engineering authority (owner, 14 Dec 2026)
Recorded at the owner's request (docs/tasks/WINDOWS_CANDIDATE_2_APPROVAL.md) so that later sessions do not ask again for permissions
already given. It applies to every session on this project until the owner changes it.
- **Delegated - no individual approval needed:** routine engineering corrections inside a scope the owner has already approved. That
  includes the associated build-configuration and workflow corrections inside that scope, such as fixing an approved workflow step that
  does not work as intended. Each one is still recorded (commit, register entry, and the diff in the report) and still goes to the
  independent reviewer, who checks it as before.
- **Still the owner's decision - ask:**
  - additional expenditure: any native or packaging run beyond those authorised, or anything raising Actions or other spending;
  - legal commitments: licences and agreements, such as Steinberg's ASIO agreement; nothing is accepted or signed on the owner's behalf;
  - significant product changes: new features, changed DSP or defaults, song-format changes, removal of functionality;
  - public distribution, or distribution of any package that fails a mandatory gate.
- **Unchanged:** every other standing rule and safeguard - no macOS rebuild without need, no duplicate builds, no weakened tests or
  thresholds, the budget, the licensing requirements, heritage DSP protection, no merge to main, and Claude never accepting its own work.
  A workflow change *outside* an approved scope is still shown as a diff for approval.

## Permanent owner policies (owner, 10 December 2026; confirmed at the checkpoint 9 wrap)

These stand for every later task, review and chat until the owner changes them. CLAUDE.md carries the same list.

1. **Naming.** Paula's Revenge is the engineering project name. Twisted Tracker remains the commercial application branding.
   This project is kept distinct from the Twisted-PolyEnd-Tracker firmware development.
2. **POLAR-first (updated 20 Dec 2026).** POLAR is the sole active interface through Beta 3.1, 4, 5 and 6.
   Other skins keep working now; nothing is removed while the main stages are underway. The deferred appearance programme
   replaces wider skin modernisation: POLAR, DARK III SILVER and DARK III GRAPHITE, each with independent Modern/Heritage
   instrument/plugin presentation; configurable app colours, fixed Heritage plugin-panel colours. Any other skin retirement
   occurs only in that later programme, subject to compatibility/validation and the normal approval gates.
3. **Incremental owner testing.** Previously accepted functionality is not manually tested again unless a later change
   directly affects it or a regression is suspected. Each owner build carries a checklist of only what is new, changed,
   corrected or directly affected. Automated regression coverage is not reduced.
4. **The deferred interface alignment register** ([INTERFACE_ALIGNMENT_REGISTER.md](INTERFACE_ALIGNMENT_REGISTER.md)) is
   preserved. Every POLAR-only change is logged there and no entry is deleted; an entry is marked done only when the alignment
   programme carries it out. Historical appearance targets may later be explicitly superseded with reasons and retained-theme
   coverage, never deleted or incorrectly marked Done.
5. **The integrated illustrated manual and documentation automation programme** (PF-024; DOCUMENTATION_AUTOMATION_SPEC.md)
   stays on the roadmap ([ROADMAP.md](ROADMAP.md)).
6. **Heritage DSP protection.** All existing heritage DSP behaviour and the reference renders (152 today) are protected
   ([HERITAGE_DSP_POLICY.md](HERITAGE_DSP_POLICY.md)). No change without the owner's approval.
7. **Unfinished work is preserved.** All unfinished engineering work stays in the registers, the roadmap and STATUS.md, even
   when it is outside the immediate development scope. Nothing is dropped, closed or deferred silently.

## Public repository: conditions (owner decision of 1 December 2026)

- Keep `TwistedGenetics/Paula-s-Revenge` public until the owner says otherwise. **Engineering does not change repository visibility.**
- Keep using GitHub-hosted Actions runners. **Do not connect a persistent personal self-hosted runner** to this public repository's
  workflows (anyone can open a pull request that runs code on it).
- Do not promote a public beta or a commercial release without owner approval. The beta branches produce CI artifacts only; the public
  GitHub Release job remains restricted to `main` (as before this decision).
- **Acknowledged exposure:** the source, every commit, every CI log and every CI artifact of a public repository can be seen and
  downloaded by third parties (artifacts by anyone signed in to GitHub). That includes the Private Beta packages and these documents.
  This is a commercial consideration the owner has accepted for now, not a security control.

## Private Beta 1: the frozen reference baseline

| Item | Frozen value |
|---|---|
| Version | 1.01.0-beta.1 |
| Branch / build commit | `release/private-beta-1` at **`a9ab385`** |
| CI run / packages | 46693060009 — `PaulasRevenge-macOS` (sha256 `322f89c9…66ad8c`), `PaulasRevenge-Windows` (sha256 `ae8fa71e…522587`) |
| Instruments | CRAFTY 0.25, CHOPPAGE 0.17.5, HELIX 0.5.5 |
| DSP | reference; held changes off |
| Documents | PRIVATE_BETA_RELEASE_NOTES, PRIVATE_BETA_KNOWN_ISSUES, the test evidence in `evidence/beta_2026-12-01/` |

Rules:
- No commit is added to `release/private-beta-1`, and its history is never rewritten or force-pushed.
- An emergency correction for Beta 1 (feedback P0) is built as a **separately identified maintenance build**: branch
  `release/private-beta-1-fix` from `a9ab385`, label `beta.1-fix.1` (then `.2`, …), only the correction and its test, its own CI run,
  hashes and notes. (Renamed 1 Dec 2026: the name `beta.1.1` now belongs to the Beta 1.1 GUI Preview, below; no maintenance build had
  been made under the old name.)
  It never replaces the Beta 1 packages, and needs the reviewer's and the owner's approval before it is given to the owner.
- Features and experimental DSP never enter a maintenance build.
- Check: `git rev-parse origin/release/private-beta-1` must print `a9ab385…`.

## Beta 1.1 GUI Preview

| Item | Value |
|---|---|
| Version / label | 1.01.0-beta.1.1 (label `beta.1.1`; autosaves in `Autosave/beta.1.1`, apart from Beta 1's) |
| Integration branch | `integration/beta-1.1-gui-preview`: `engineering-audit` + `gui/mutator-polar` + the Beta 1.1 corrections |
| Release branch | `release/beta-1.1-gui-preview`: the integration commit + one commit setting the label (as Beta 1) |
| Contents | Beta 1's reliability corrections and the later reviewed ones; the MUTATOR / POLAR main windows and modern synth pages; heritage DSP protection and its baseline test; version-specific autosave |
| Not in it | Heritage skins (MUTATOR HERITAGE / POLAR HERITAGE), held DSP changes, unapproved features |
| Acceptance | ChatGPT's independent review, then the owner's approval. It does not replace Beta 1, which stays the reference baseline. |

Release notes, evidence and known issues: [BETA_1_1_GUI_PREVIEW.md](BETA_1_1_GUI_PREVIEW.md).

## Private Beta 2 — Completed GUI Edition (candidate)

`release/private-beta-2` at `17dfb6e` (integration `40489f9` + the label `beta.2`; `1.01.0-beta.2`; autosaves in `Autosave/beta.2`).
Frozen like the earlier betas once submitted: corrections go to `integration/beta-2` and a new candidate, never onto this commit.
MUTATOR HERITAGE and POLAR HERITAGE are included as **provisional** skins by the owner's direction of 2 Dec 2026 (for evaluation; not
final visual acceptance; alignment with the approved mockups deferred to the next GUI refinement update).
Release notes, evidence, known issues: [PRIVATE_BETA_2.md](PRIVATE_BETA_2.md). Acceptance: ChatGPT's review, then the owner.

## Workstreams

| | Workstream | Where |
|---|---|---|
| A | Owner beta testing (Beta 1) | owner; feedback via ChatGPT |
| B | Reliability engineering | `engineering-audit` |
| C | GUI completion (MUTATOR / POLAR) | `gui/mutator-polar` |
| D | DSP research | DSP-Lab repository, separate authorisations — not modified from Paula sessions |

Integration of B and C happens on a separate candidate branch for review, never directly on `main` and never on a beta branch that has
been given to the owner.

## Beta 3.1 — standing instructions (Checkpoint 3 and 4 reviews)

Recorded at the checkpoint 5 wrap (10 Dec 2026) so they carry over between chats. Summarised from the review documents,
which are not in the repository; quoted where the wording is the review's. They stand until the reviewer or the owner
lifts them.

| Area | Instruction | From |
|---|---|---|
| Sound | "Do not change production DSP in the upcoming owner-testing build." Held DSP off; the 152 heritage renders unchanged; drum correction 3 ms; experimental protection test-only | Checkpoint 4 review |
| PB-008 | No universal release length; incoming transients and timing preserved; "Do not conceal these increases through limiting or incoming fade-in"; any heritage anti-click optional and off by default; coordinated with DSP-Lab | Checkpoint 4 review |
| Heritage | "Do not alter heritage algorithms based solely on secondary historical descriptions." PB-009 (8-BIT / 8CH GRIT) investigated with DSP-Lab | Checkpoint 4 review |
| POLAR | Revision 2 provisionally accepted and retained as built; "Do not make further substantial POLAR layout changes before owner testing"; not applied to MUTATOR or other skins yet; mixer and CHOPPAGE unchanged | Checkpoint 3 and 4 reviews |
| PF-007 | Specification for independent review before implementation; imported commands must never activate; no destructive export; nothing discarded silently | Checkpoint 4 review |
| PF-020 | The disabled MP3 entry stays; no unapproved dependencies | Checkpoint 4 review |
| PR-AUD-001 | Try-lock rejected; the edit queue developed separately, with no production integration without review | Checkpoint 3 and 4 reviews |
| Findings | "Do not mark owner-reported issues resolved solely because automated tests pass." "Do not represent a registered request as implemented or an implemented correction as independently verified." | Reviews |

### Added by the Checkpoint 5 review (recorded at checkpoint 6, 10 December 2026; the review is `docs/tasks/BETA_3_1_CP5_REVIEW.md`)

| Area | Instruction |
|---|---|
| Owner testing | Keep build 1 (`1.01.0-beta.3.1-test.1`, run 48410084649, `151d434`) available; no further application build unless necessary; owner feedback goes into the existing feedback register; PB-002 native keyboard testing stays mandatory |
| POLAR | Frozen while the owner evaluates it: rotary master volume, compact stereo meters, integrated track banking, rectangular bottom buttons, categorised hamburger menu, audio model dropdown, all track controls, the recovered sequencer space, Recent Projects, existing shortcuts. The delayed TRK display is investigated only if it occurs in owner testing, with no assumption about its cause. No roll-out to MUTATOR or other skins before approval; mixer and CHOPPAGE unchanged |
| PB-008 | A fixed raised-cosine outgoing release stays the preferred experimental approach; 0.5, 2 and 3 ms kept for comparison, 2 ms the primary candidate, 3 ms the alternative; **no production default yet**; incoming attack and exact timing preserved |
| Active tails | Test-only integration; no allocation or blocking locks on the audio path; not declared solved until saturation is validated; **no production activation** |
| Natural termination | Original sample data preserved; clean endings and valid loops untouched; drum transients preserved; heritage protection off by default; the quarter-length cap reviewed against short-sample energy |
| Audition | Test-only protection, separate from intentional heritage sequencer behaviour; safe buffer lifetime |
| Pre-roll | Investigated separately; no added latency; incoming timing untouched; never a replacement for live MIDI and key protection; the fixed outgoing release stays primary |
| OctaMED | A500 and 8CH GRIT unchanged; a separate authentic option only after historical verification, listening and owner approval; existing projects and heritage renders untouched |
| PF-007 | v40 provisionally supported by the reviewer, owner approval outstanding; EFx table from 1 ms proposed; E3x kept; EF0 and E30 defined; the compatibility list of review section 10; creative fades separate from automatic anti-click |
| NEW-026 | Keep the diagnostic; include it in the next scheduled native build; no separate expensive build without a compelling reason; not dismissed as a CI artefact without evidence |
| PR-AUD-001 | Architecture for the real song structure prepared for review; no blocking locks or allocation on the audio thread; no skipped sequencer processing; kept separate from the owner-testing build |
| 808 / 909 | The 3 ms correction stays; completed investigations are not repeated without a new engineering reason |
| Roadmap | The approved packages (MUTATOR modernisation, 21 skins and Heritage variants, PF-007, PF-020, reverb throw and delay, MUTATOR shared core, audio reliability, documentation and release) are prepared for after Beta 3.1 acceptance; **not** blanket approval; no wider skin modernisation before POLAR acceptance |
| Efficiency | Reuse the existing workflow and infrastructure; batch changes; avoid redundant builds; coordinate DSP-Lab's native verification with the next required build; Music Production Protection; nothing that interferes with the owner's workstation |

### Added by the Checkpoint 8 review (10 December 2026; the review is `docs/tasks/BETA_3_1_CP8_REVIEW.md` after the wrap, TASK.md until then)

All earlier instructions stand unless this list supersedes them.

| Area | Instruction |
|---|---|
| Naming | Paula's Revenge in engineering records; Twisted Tracker as the app's branding (decisions log) |
| Interface | POLAR-first (decisions log); the deferred interface alignment register; a consolidated pre-release alignment of the other skins that keeps their visual identities; no further MUTATOR-specific redesign now |
| Owner testing | Incremental checklists (decisions log) |
| EQ / FX | PG-021: the EQ and FX pages integrated in the window like PARAMS and EDIT, in POLAR only; no change to the EQ or effect algorithms; in Test Build 3 if complete and validated |
| PG-020 | STEPPED, 8-BIT, 8CH GRIT, LED stay in the AUDIO dropdown; RADIO a permanent key; GROOVE and LIVE in MORE; no new toolbar row; no options indicator without owner approval |
| DSP (experimental) | PB-008, STOP (NEW-028), audition, natural termination, slicing: validation continues, experimental only; no production duration, rule or activation; the 192 kHz configuration is not accepted (deadline misses) |
| Slicing | refineSliceOnsets not accepted for production; late-point improvement and early-point degradation reported separately; saved points never moved; manual slicing and CHOPPAGE preserved; pre-roll deferred |
| NEW-029 | Open; retained vs reset limiter state compared; preferred direction: unrelated songs do not inherit gain reduction, if a reset adds no audible or reliability problem; no production change before review and approval |
| PR-AUD-001 | Stage 0 not fully accepted; stage 1's per-category audit of the withLock sites; the `Player::previewTable` const_cast before stage 2; no migration without review and owner approval; try-lock rejected |
| NEW-026 | Open; deterministic functional tests kept separate from environment-sensitive measurements; thresholds not weakened; failing evidence kept; no separate build |
| PF-007 / PF-023 | Specifications and fixtures retained; the unknown-command arpeggio risk addressed in the specification; no production format increment, commands or OctaMED models before approval; OctaMED models go in POLAR's AUDIO dropdown when integrated |
| ASIO | Provenance, licence, exact version and a trusted SHA-256 before the patch is applied; trusted acquisition separate from later verification; no ASIO-less Windows package; no JUCE upgrade for it; no new workflows |
| Manual | PF-024: integrated illustrated user manual (registered); a lightweight documentation-automation specification now; the full rewrite after POLAR is substantially final |
| Roadmap | [ROADMAP.md](ROADMAP.md) (Beta 3.1 → Beta 4 → Beta 5 → Beta 6 → pre-release alignment → release candidate); provisional; independent approved work is not delayed by its stage |

### Test Build 6 decisions (TB6 Phase 1 and Checkpoint 1 review, 13 December 2026; the review is `docs/tasks/BETA_3_1_TB6_CP1_INDEPENDENT_REVIEW.md`)

| Decision | Recorded |
|---|---|
| D1 TABLE commands | Approved: class B / C commands through the shared registry and command window; opt-in where compatibility could be affected (the song's NEW TABLE COMMANDS); E9 / EC, `$xx` / `&xx` unchanged; songs holding previously inert commands play as before unless the owner enables it |
| D2 song format | Approved: gated v41, written only by a song that uses it; earlier builds refuse it; no silent migration |
| D3 FX smoothing | Approved with restrictions: parameter-specific smoothing (no universal 5 ms), legacy playback and modulation-off behaviour preserved, vintage degradation and tape pitch movement preserved, validated through DSP-Lab |
| D4 FX knob size | Owner, option B: 12 POLAR units (~36 px at 1440 x 940), identical on every built-in effect; Option A (57 px) not used. **Superseded 20 Dec 2026 by Production Workflow D1** (decisions log); kept here for traceability |
| D5 module borders | Approved: restrained category accents (filters cyan, distortion amber, delay blue, reverb violet, modulation turquoise, dynamics muted gold, EQ blue-green, vintage degradation muted orange) |
| D6 PF-013 | Deferred out of this cycle; delay throws and command mappings unchanged; reserved codes not reused |
| D7 rhythmic gate | Approved as a TREMOLO mode (steps 8 / 16 / 32, sync, swing, smoothing, depth, retrigger, loop, one-shot); TREMOLO / AUTO-PAN kept |
| Modulation | Extend ModEngine (no second framework); device panels are views of it; 16 / 32 / 64-modulator comparison documented; no silent capacity increase or slot stealing |
| Presets | 512 TABLE + 512 FX factory presets (1,024), usefulness over count; factory and user presets kept |
| Modulation design (owner, 13 Dec 2026 10:39) | "The modulation section should follow the same design as the rest of the effects section, no sliders anymore": under POLAR the MODULATION page's controls and its targets' AMOUNTs, and every device modulation section, use the FX device's 12-unit knobs and keys in modules (recessed, bordered); other skins unchanged (POLAR-first; IA-021, IA-022) |
| D8 modulator capacity | Owner, 13 Dec 2026 (TB6 Checkpoint 3 review s2, `docs/tasks/BETA_3_1_TB6_CP3_INDEPENDENT_REVIEW.md`): **32 modulators** per song, 8 routes each (256 routes); supersedes the 16; 64 not implemented this cycle. Inside the unreleased gated v41 (no v42): a song using only modulators 1-16 keeps its earlier format; one using 17-32 (or a MACRO of one) is v41, which earlier builds refuse; a reader never silently cuts modulation short (a damaged count or number is refused); no modulator overwritten or taken over - when all 32 are in use the user is told and existing routes are kept; no audio-thread allocation; capacity measured again natively at the consolidated validation |
