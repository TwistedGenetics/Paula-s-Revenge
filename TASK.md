While I complete macOS Test Build 6 owner testing, prioritise the Windows version.

* Complete NEW-043 validation using the existing committed corrections.
* Resolve the missing ASIO SDK integration, including licensing, provenance and version pinning.
* Verify Windows audio device selection, native plugin hosting, editor focus and keyboard operation.
* Complete Windows-specific regression and compatibility testing.
* Investigate outstanding cross-platform DSP reference differences using justified numerical tolerances without weakening the Linux bit-exact tests.
* Preserve all approved macOS functionality and heritage DSP.
* Avoid unnecessary macOS rebuilds.
* Prepare one consolidated Windows testing candidate for independent engineering review.

Continue autonomously without stopping for routine approvals. Do not introduce unrelated features or merge to main.

Independent review of the Windows candidate (14 Dec 2026, 10:14): docs/tasks/WINDOWS_CANDIDATE_INDEPENDENT_REVIEW.md - provisional acceptance for native validation; its requirements 1-12 and restrictions apply to this task.

Windows Candidate 2 (owner, 14 Dec 2026, 15:14): docs/tasks/WINDOWS_CANDIDATE_2_APPROVAL.md - the 7-Zip ASIO correction and associated workflow changes approved; one additional consolidated Windows-only validation and packaging run authorised. Standing delegated engineering authority (GOVERNANCE.md, CLAUDE.md): routine corrections within an approved scope need no individual approval; ask the owner only for additional expenditure, legal commitments, significant product changes or public distribution.
