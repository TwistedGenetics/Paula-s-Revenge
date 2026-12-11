Paula’s Revenge — Test Build 3 independent engineering review

Test Build 3 is provisionally accepted for macOS owner testing.

The independent reviewer acknowledges:

* macOS GUI validation: 821/821.
* Native engine tests: 14/14 on macOS and Windows.
* Heritage DSP protection retained.
* Experimental DSP remains disabled.
* NEW-030 native lock-duration improvements.
* NEW-030 lifetime and concurrency validation.
* TABLE preview regression and concurrency validation.
* ASan, UBSan and TSan results, including planted positive controls.
* Test Builds 1 and 2 retained.

NEW-030 and the TABLE preview correction are provisionally accepted pending owner confirmation.

Keep PG-020, PG-021, PB-002, NEW-030 and TABLE preview open until applicable owner testing is complete.

NEW-031 — Windows GUI validation

Retain NEW-031 as an open priority engineering issue.

Investigate:

* Premature ui2_test termination.
* Process exit status.
* Exceptions and access violations.
* ARRANGER and scrolling.
* PG-020 AUDIO dropdown.
* PG-021 integrated EQ/FX.
* Windows-specific GUI behaviour.
* Test harness reliability.

Do not assume a root cause from the final buffered output.

Review the workflow’s use of || true in GUI validation.

A GUI test that terminates prematurely must never be represented as a successful GUI validation.

Preserve diagnostic artifacts even when tests fail.

Prepare a minimal change that reports failed or incomplete required validation explicitly, without introducing additional workflows or unnecessary infrastructure.

Present any workflow modification for approval before applying it.

Do not distribute the Windows package as an accepted owner-testing or release build until the issue is understood and appropriately validated.

Do not initiate another complete native build solely for NEW-031 without approval. Progress source investigation and targeted diagnostics first.

Additional requirements

* Capture actual native EQ and FX screenshots in the next scheduled native build.
* Investigate and register the previously identified unlocked TablePage::playingRow display read if source inspection confirms a thread-safety issue.
* Reconcile Test Build 3 native profile results with DSP-Lab.
* Preserve all native timing evidence and deadline misses.
* Keep NEW-029 experimental.
* Preserve all 152 heritage reference renders.
* Continue POLAR-only GUI development.
* Retain incremental owner testing.
* Continue previously authorised independent feature and architecture development.
* Prioritise NEW-027 measurement and PF-013 design.
* Retain all other unresolved work packages.
* Respect GitHub Actions budgets and Music Production Protection.

Do not activate experimental DSP, migrate the production audio architecture or merge to main.

The macOS owner-testing phase may proceed independently of the Windows GUI investigation.

Prepare the next engineering checkpoint with findings, corrections, validation evidence and remaining risks.

Proceed.
