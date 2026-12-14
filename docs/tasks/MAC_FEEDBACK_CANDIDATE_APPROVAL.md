# Mac feedback candidate - owner approval (Jamie, 14 Dec 2026 20:16, Europe/London)

Recorded word for word:

> I approve the Mac feedback candidate at commit 1bdc359.
> I approve the gated v42 MORPH compatibility implementation and option B, the [mac only] workflow.
> I authorise one consolidated Mac-only validation and packaging run immediately, subject to the existing budget and engineering safeguards.
> The independent engineering review accepts the reported 40/40 regression results, 1504/1504 GUI checks, targeted TSan validation and clean trial merge within their tested scope.
> Do not request further routine approvals.
> Apply the workflow, initiate the Mac-only build and provide the downloadable DMG once the mandatory native gates pass.
> Do not rebuild Windows or introduce additional features.
> Preserve the existing Test Build 6 as a fallback.
> Proceed directly to packaging.

## What was done under it

- Workflow (option B): `docs/tasks/MAC_FEEDBACK_MAC_ONLY_WORKFLOW_PROPOSAL.diff` applied to `.github/workflows/build.yml` as proposed
  (comment updated to record the approval) - `f674ff3`; actionlint 0; `tools/ci/check_platform_markers.py`: all checks hold.
- The one run: `integration/mac-feedback-1` at `f674ff3` (= `1bdc359` + the workflow commit; nothing else), its tip commit marked
  `[mac only]` - run 49382975310: macOS job only, the Windows job skipped. No other run; no Windows rebuild; no features added.
- `fix/macos-tb6-feedback` fast-forwarded to `f674ff3` (that branch starts no build).
- Test Build 6 kept: its packages are the artifacts of its own run (49193381669); this run writes only its own artifacts, and nothing
  outside `main` publishes a release.
- Not merged to `main`; not integrated with `b3.1/checkpoint-7` (the Windows branch) - that waits for the Windows session's wrap.
