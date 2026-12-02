# Paula's Revenge — beta feedback register

Generated from [`paula_beta_feedback.json`](paula_beta_feedback.json) by `make_feedback_register.py` — edit the JSON, not this file.
Owner feedback arrives through ChatGPT (*Paula Bug / Feature / GUI / Performance*), which classifies and consolidates it; Claude
records, reproduces and implements what is approved; ChatGPT verifies; the owner confirms. Governance: [GOVERNANCE.md](GOVERNANCE.md).

**Identifiers.** PB-nnn functional bugs · PF-nnn feature requests · PG-nnn GUI and usability · PP-nnn performance and resource use.
Engineering audit IDs (PR-…, NEW-…) are unchanged; feedback that matches an audit finding names it in *Related finding* instead of
duplicating the investigation. Missing information is written *unknown*. The owner's wording is kept beside the technical reading.

**Lifecycle.** Reported → Triaged → Reproduction pending → Reproduced → Approved for implementation → In development → Correction implemented → Automated validation complete → Awaiting independent verification → Awaiting owner confirmation → Closed. Also: Duplicate, Deferred, Not reproducible, Blocked, Rejected with justification.
A reported bug is not automatically a confirmed defect; a feature request is not authorised work until the owner approves it;
nothing is closed because a fix was committed.

**Release priority** (bugs): P0 critical (data loss, corruption, repeatable serious crash, memory corruption, unsafe audio, failure to
save or recover — escalate; may justify a maintenance build of Beta 1, see GOVERNANCE) · P1 major (broken essential workflow, repeated
dropouts, wrong sequencing, stuck notes, significant instrument / mixer / plug-in malfunction — next maintenance or major beta) ·
P2 normal (consolidated into planned updates) · P3 minor (cosmetic; suitable milestones). The reviewer may adjust priorities on evidence.

## Summary

| Kind | Status | Items |
|---|---|---|
| PB | Awaiting independent verification | 1 |
| **All** | | **1** |

## Bugs (PB)

| ID | Reported | Owner's words | Technical description | Version / OS | Component | Sev | Priority | Related finding | Target | Status | Commit | Test | Verified | Owner |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| PB-001 | 2026-12-02 | (As relayed by the independent reviewer in 'Independent review checkpoint 1 response', item 8 - the owner's own wording was not passed on to engineering:) "Investigate the newly reported offline WAV export issue, where failed writes could be incorrectly reported as successful. Preserve existing output files when exports fail." | RENDER WAV, its stems and CV files, and sample export ignored the WAV writer's results, never checked the header written on close, and deleted the target before writing. On a full disk the render returned success with no error and the earlier file of that name was replaced by a cut-short one. | unknown (reported after 1.01.0-beta.1.1; the code is the same in Beta 1 and Beta 1.1) / unknown | Offline render / WAV export (Source/SongFile.cpp) | Major | P1 | NEW-025 | Private Beta 2 | Awaiting independent verification | 8a6829e (reliability/beta-2; in integration/beta-2 from f8381a6) | ctest files.robustness - FileTest NEW-025 (every step forced to fail for render, stems and sample export; the real full disk with PRV_FULL_DIR) | Pending | Pending |

### PB-001

- **Reproduction:** FileTest NEW-025 with PRV_FULL_DIR set to a 1 MB filesystem holding an earlier MIX.wav: render a song longer than the disk holds.
- **Expected:** The render reports that it failed; the earlier file stays as it was.
- **Actual:** Before the correction: 'render returned TRUE', no error, MIX.wav changed (evidence/reliability_beta2_2026-12-02/new025_before.txt).
- **Notes:** Present in Private Beta 1 and Beta 1.1 (not corrected there: both are frozen). Workaround in those builds: check a render's length after exporting to a nearly full or removable disk, and render to a new file name.
- **History:** 2026-12-02 Reported (Through the independent review (checkpoint 1 response, item 8).); 2026-12-02 Reproduced (On a real full disk; registered as NEW-025.); 2026-12-02 Correction implemented (8a6829e.); 2026-12-02 Automated validation complete (ctest 15/15 at integration f8381a6; CI 46880450188 green on macOS and Windows.); 2026-12-02 Awaiting independent verification (Submitted with Beta 2 checkpoint 2.)

## Feature requests (PF)

None yet.

## GUI and usability (PG)

None yet.

## Performance (PP)

None yet.

## Entry template (JSON)

```json
{
  "id": "PB-001",
  "date_reported": "unknown",
  "owner_description": "(the owner's words, verbatim)",
  "technical_description": "unknown",
  "category": "Bug",
  "app_version": "unknown",
  "os": "unknown",
  "component": "unknown",
  "reproduction": "unknown",
  "expected": "unknown",
  "actual": "unknown",
  "severity": "unknown",
  "release_priority": "unknown",
  "related_finding": "unknown",
  "target_release": "unknown",
  "status": "Reported",
  "corrective_commit": "unknown",
  "regression_test": "unknown",
  "independent_verification": "unknown",
  "owner_confirmation": "unknown",
  "notes": "unknown",
  "history": [
    {
      "date": "YYYY-MM-DD",
      "status": "Reported",
      "note": "via ChatGPT"
    }
  ]
}
```
