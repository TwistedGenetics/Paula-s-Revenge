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

*No feedback has been received yet.* (Initialised 1 December 2026; no entries are invented.)

## Bugs (PB)

None yet.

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
