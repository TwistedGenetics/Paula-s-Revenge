# PAULA'S REVENGE — PRODUCTION WORKFLOW PROGRAMME
## Checkpoint 1 independent engineering review and continuation instruction

Independent reviewer: ChatGPT
Owner: Jamie Hanslip
Developer: Claude
Reviewed branch: pw/programme
Reviewed checkpoint: fd403fa

## 1. Review outcome

Checkpoint 1 is provisionally accepted as development progress, not final release approval.

The committed evidence records 1,718/1,718 passing Linux GUI tests. Native macOS and Windows validation remains outstanding.

Continue implementing the complete approved Production Workflow Programme.

## 2. Adaptive FX controls — Item 1

The approved decision D1 supersedes TB6 D4-B.

Retain the approved adaptive FX layout and complete its remaining components:

- Adaptive rotary control sizes.
- Adaptive envelope and modulation graphs.
- Appropriate use of available horizontal and vertical space.
- Larger controls for effects with fewer parameters.
- Consistent POLAR styling, alignment and typography.
- Readable labels and numerical values.
- No overlapping, clipped or inaccessible controls.
- Sensible minimum and maximum control sizes.
- Responsive resizing without changing parameter values.
- Preserve the native dimensions of third-party plugin editors.

Use concept A and the approved proof-of-concept screenshots as the visual references.

Extend automated layout validation to every built-in effect, including all modulation tabs and supported window sizes.

Do not mark item 1 complete solely because the adaptive dials are implemented.

## 3. Implementation priorities

Prioritise the following investigations and corrections while continuing independent approved work.

### Item 55 — PDC and visual synchronisation
- Measure the difference between the sequencer scheduling position and audible output.
- Verify master, instrument, track and return latency.
- Measure live MIDI and computer-keyboard audition latency.
- Investigate visual compensation for the playhead, pattern highlighting, instrument activity and relevant meters.
- Progress the approved STUDIO, PERFORMANCE and DIAGNOSTIC modes.
- Include manual visual calibration.
- Ensure performance mode genuinely reduces monitoring latency where technically possible, rather than merely adjusting the display.
- Avoid applying compensation twice.
- Submit measured evidence and the architecture for independent review before production audio-engine changes.

### Item 38 — Keyboard focus
- Reproduce the reported keyboard-focus bugs.
- Audit all menus, lists, editors, floating plugin windows and sequencer interactions.
- Ensure keyboard commands affect only the intended area.
- Add deterministic regression tests.
- Preserve existing shortcuts and native keyboard behaviour.

### Item 17 — Sample replacement
The implemented correction is provisionally accepted.

Verify:
- Instrument settings remain intact.
- MIDI and modulation assignments remain intact.
- Old sample-specific start, end, loop and slice settings are correctly cleared.
- New-file loop metadata is handled correctly.
- Stretch data is safely regenerated.
- Undo restores the complete previous instrument.
- Replacing mono with stereo, and stereo with mono, works correctly.
- Both sample-loading paths behave consistently.
- No active-voice lifetime, memory or audio-thread safety regressions.

Run the complete engine regression suite and relevant sanitiser checks following these changes.

## 4. Continue the complete programme

Continue all work packages PW01-PW12.

Retain every numbered requirement from the original owner feedback PDF.

- Items 1–57 must remain traceable.
- Item 19 remains blank.
- Combined requirements must retain their original numbers and cross-references.
- Preserve all approved D1–D16 owner decisions.
- Preserve the visual references and original owner screenshots.
- Update the engineering register and roadmap as development progresses.
- Register the proposed engineering identifiers after checking for conflicts.
- Distinguish implemented, tested, independently verified and owner-accepted work.

Do not silently defer, remove or reduce the scope of approved requirements.

## 5. Architecture requirements

Progress the architecture and isolated prototypes for:

- Mixer subgroups and routing.
- Expanded mixer and instrument FX slots.
- Modulation-to-modulation routing.
- Track reordering.
- Bouncing and resampling.
- Project archives and cloud notes.
- Twisted Drum Lab.
- Instrument activity indicators.
- Reused block indicators.

Keep existing automation and modulation slot identities stable.

Any necessary song-format changes must use a reviewed, backward-compatible, gated migration.

Preserve heritage DSP, CHOPPAGE, existing approved functionality and previous song playback.

## 6. Development and testing

Continue autonomously within the approved scope.

- Use deterministic automated tests.
- Retain existing regression coverage.
- Do not weaken tests to obtain passing results.
- Record failed tests and their corrections.
- Use planted failure controls where appropriate.
- Run the full Linux engine and GUI regression suites.
- Preserve the 152 heritage DSP reference renders.
- Keep the separate Windows development task intact.
- Preserve all previous engineering restrictions.

Do not stop for routine implementation decisions. Escalate only genuinely unresolved owner decisions, significant architecture changes, compatibility risks or expenditure.

## 7. Build restrictions

Do not trigger additional paid GitHub Actions builds without explicit owner approval.

Do not merge to main.

Prepare one consolidated candidate for independent engineering review before native packaging.

Keep the current working macOS release and fallback builds available.

## 8. Next checkpoint

Provide:

1. Latest branch and commit.
2. Completed PDF item numbers.
3. Outstanding PDF item numbers.
4. Progress by work package.
5. Before-and-after screenshots.
6. Full automated test results.
7. PDC and visual timing measurements.
8. Architecture proposals requiring independent review.
9. Remaining technical risks.
10. Proposed scope of the next consolidated testing build.

Update STATUS.md, the roadmap, governance records and relevant engineering registers.

Continue development now.