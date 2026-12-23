
# PAULA'S REVENGE — CHECKPOINT 21
## Production Workflow Programme continuation

### 1. Current baseline

Checkpoint 20A and Mac validation build `1.01.0-beta.3.1-pw.3` are approved to proceed to owner testing.

- Native GUI: 1,876/1,876 passed.
- Native engine: 19/19 passed.
- Native profile: 13/13 passed.
- Current roadmap implementation: 33/52 requirements (63.5%).
- Validated Mac build: run `51194705217`.

Jamie will test pw.3 in his studio while development continues.

Preserve this build as the stable testing baseline. Do not overwrite its artifacts.

### 2. Next development package — instrument workflow

Implement the following five outstanding requirements from the original numbered owner PDF and Production Workflow Register.

#### Item 28 — Instrument MONO/POLY

- Selectable MONO and POLY operation per instrument.
- Apply consistently to sequenced playback and live auditioning.
- Preserve legacy instrument behaviour.
- Verify note retriggering, releases, overlapping notes and voice allocation.
- Save the selected mode with the instrument.

#### Item 41 — Instrument SOLO

- Solo by instrument identity, not track identity.
- The instrument must be audible wherever it is used in the song.
- Other instruments must be correctly suppressed.
- Verify group routing, sends, effects and shared tracks.
- Provide a clear POLAR visual indication.

#### Item 29 — Instrument output volume after EQ and FX

- Implement the requested final instrument output gain after its EQ and FX processing.
- Review the existing gain architecture before making changes.
- Preserve intentional distortion, saturation and compression behaviour.
- Do not silently alter the playback of older projects.
- Provide an explicit compatibility approach if migration is required.

#### Item 57 — REPLACE INSTRUMENT — KEEP SETTINGS

- Allow an instrument's sound source to be replaced while retaining applicable instrument settings.
- Preserve envelopes, EQ, FX, modulation and automation assignments where compatible.
- Preserve pattern references.
- Provide clear behaviour for incompatible instrument types.
- Support Undo and Redo.
- Verify save and reopen behaviour.

#### Item 32 — Note-triggered FX envelopes

- Support triggering from sequenced notes and live MIDI or laptop keyboard auditioning.
- Implement the original instrument-aware triggering requirement.
- Preserve existing ANY TRACK and specific-track triggering behaviour.
- Verify retriggering, held notes, note-off events and overlapping voices.
- Maintain consistent timing across different buffer sizes.

### 3. Engineering approach

Read the original owner requirements and current roadmap register before implementation.

Use the dependency order that produces the safest implementation. The order above is not intended to override genuine technical dependencies.

- Continue in a single development stream.
- Work exclusively on POLAR.
- Reuse existing shared controls and engine systems.
- Maintain backward compatibility.
- Preserve all previous owner decisions.
- Add deterministic regression tests.
- Commit completed requirements separately.
- Update the roadmap and registers as each requirement progresses.

Only escalate genuine owner decisions concerning destructive behaviour, compatibility, significant architecture changes or unresolved product design.

Continue independent work if one requirement requires clarification.

### 4. Revised development and build policy

The owner is concerned about repeated delays in receiving usable testing builds.

Adopt a practical distinction between studio testing candidates and production releases.

**Critical blockers:**

- Song corruption or data loss.
- Crashes.
- Serious audio defects.
- Unsafe rendering or thread lifecycle behaviour.
- Broken project compatibility.

**Non-critical findings:**

- Minor visual inconsistencies.
- Minor usability improvements.
- Non-essential refinements.
- Environmental test timing issues supported by evidence.

Record non-critical findings in the backlog and consolidate them into subsequent development packages. Do not repeatedly interrupt the programme for isolated minor corrections.

Mandatory automated gates remain enforced. Do not suppress failures or misrepresent an unvalidated build as validated.

### 5. Concurrent owner testing

Jamie will submit observations from pw.3 while this package is being developed.

Classify findings by severity:

- Critical: investigate immediately.
- Significant functional defect: include in the next appropriate correction package.
- Minor: record and continue.

Do not discard completed development or restart the entire checkpoint because of an unrelated minor owner observation.

### 6. Scope restrictions

- No new appearance work.
- No Graphite or Silver implementation yet.
- No Heritage plugin redesign.
- No additional roadmap requirements beyond this package unless specifically authorised.
- No production merge.
- No GitHub Actions packaging without owner approval.
- No automatic build retries.

### 7. Completion criteria

The target after completing these five requirements is **38 of 52 implemented (73.1%)**, subject to the actual evidence and register status.

Provide:

- Implementation summary by original PDF item number.
- Exact GitHub commit references.
- Before-and-after screenshots for relevant GUI changes.
- Regression results.
- Compatibility findings.
- Updated roadmap and engineering registers.
- Owner walkthrough and testing checklist.
- Consolidated proposal for the next Mac build.
- Any genuine outstanding owner decisions.

Return the completed package to ChatGPT for independent review.

Begin development now.
