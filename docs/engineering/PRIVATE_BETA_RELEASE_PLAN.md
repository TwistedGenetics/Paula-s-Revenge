# Paula's Revenge — Private Beta 1: release plan

Instruction: *Private Beta Release Programme* (ChatGPT, 1 December 2026). Prepared by Claude (implementation). Independent verification:
ChatGPT (gate PB-6). Approval: the owner (PB-7). This plan does not accept the beta; it says what is done, what is left, and how long
the rest is likely to take.

Source: branch `engineering-audit` (TwistedGenetics/Paula-s-Revenge), from `46b73ab` onward; candidate branch `release/private-beta-1`
(see [PRIVATE_BETA_RELEASE_NOTES.md](PRIVATE_BETA_RELEASE_NOTES.md) for its exact commit). Companion documents:
[PRIVATE_BETA_READINESS_REPORT.md](PRIVATE_BETA_READINESS_REPORT.md) (one page), [PRIVATE_BETA_TEST_MATRIX.md](PRIVATE_BETA_TEST_MATRIX.md),
[PRIVATE_BETA_KNOWN_ISSUES.md](PRIVATE_BETA_KNOWN_ISSUES.md), [OWNER_TESTING_GUIDE.md](OWNER_TESTING_GUIDE.md),
[OWNER_AUDITION_REQUIREMENTS.md](OWNER_AUDITION_REQUIREMENTS.md), [REALTIME_SAFETY_REPORT.md](REALTIME_SAFETY_REPORT.md),
[LONG_DURATION_STABILITY_REPORT.md](LONG_DURATION_STABILITY_REPORT.md).

## 1. Where the product stands

Paula's Revenge already builds, packages and runs on macOS (Universal) and Windows x64 from every push (CI). The engineering audit's
findings are reconciled in [ENGINEERING_ISSUE_REGISTER.md](ENGINEERING_ISSUE_REGISTER.md) — 142 now, after three found by this
programme (NEW-019, NEW-020, NEW-021): 63 corrected (61 awaiting independent verification, 2 correction implemented), 9 intended
characteristics, 2 not applicable, 68 open / deferred / blocked. The private-beta question is therefore not "is
the application finished" but "is anything left that loses work, crashes, or sounds wrong in normal use" — and that is what this
programme tested.

## 2. Blockers

| # | Blocker | Kind | Status | Who clears it |
|---|---|---|---|---|
| NEW-019 | A failed Save / Save As could delete the existing song (`moveFileTo` deletes the target first). | **P0**, found during this programme | **Corrected** (`4a7ced2`), FileTest NEW-019 (fault injection at each step); awaiting PB-6 | ChatGPT verifies |
| NEW-020 | A project file cut short (interrupted copy / sync) opened silently as if whole; SAVE then wrote the fragment over it. | **P0**, found by the integrity test | **Corrected** (`71f1f50`), FileTest NEW-020 (412 cut files: 0 silent); awaiting PB-6 | ChatGPT verifies |
| NEW-021 | A sample longer than 2^24 frames (5-minute take / bounce at ≥ 88.2 kHz) reopened cut and the rest of the song misread. | **P0**, found by the stress test | **Corrected** (`f80e4b4`), FileTest NEW-021 + journey stress; saves now verify what reads back; awaiting PB-6 | ChatGPT verifies |
| PR-AUD-001 | Audio thread can wait on the song lock during edits. | was **P1** (provisional) | **Measured** (REALTIME_SAFETY_REPORT): longest wait 1.57 ms in 60 min of real-time editing; proposed **P2** with an operating note (128+ sample buffers for long editing sessions). Finding stays Open. | ChatGPT accepts / rejects the reclassification |
| B-1 | **The repository is public** and `main`'s CI publishes every green build as a public GitHub Release. The instruction requires that neither the repository nor the application is public. | Distribution (PB-5) | **Open — owner action.** Not changed by engineering (repository settings are the owner's; changing them is outside this authorisation). | Owner |
| B-2 | Independent review of the evidence (PB-6). | Process | Pending — this submission | ChatGPT |
| B-3 | Hardware evidence: real audio interfaces, rates / buffers on real devices, AU / VST3 plug-ins, first-launch security prompts. Engineering has no physical device. | Evidence (PB-2, PB-5) | Pending — OWNER_TESTING_GUIDE §1–5 | Owner |
| B-4 | Owner audition of the sound changes relative to `main` (CRAFTY 0.25, CHOPPAGE 0.17.5, NEW-018 timing). | Acceptance | Pending — OWNER_AUDITION_REQUIREMENTS | Owner |

**About B-1.** Options, for the owner to choose (no recommendation is acted on without your decision):
(a) make `TwistedGenetics/Paula-s-Revenge` private in GitHub Settings — note that private repositories have a limited monthly GitHub
Actions allowance, macOS runner time is billed at about ten times Linux, and this project's CI uses about 17 macOS + 19 Windows runner
minutes per push and ~75 MB of artifacts, so check the account's plan before switching; (b) keep the code where it is but distribute the
beta packages privately (e.g. a private file share) — this does not satisfy "repository not public"; (c) a separate private repository
for releases. Until B-1 is settled, the packages are produced as **CI artifacts** of the release branch (not as a GitHub Release); on a
public repository those artifacts are downloadable by any signed-in GitHub user who finds the run, so they are not private either.

## 3. Non-blocking issues (beta goes ahead with them documented)

P2: NEW-014 (older project files: no frozen fixtures before v37; mitigated by one real owner v32 project tested end-to-end), PR-DSP-021
(meter decay speed, display only), NEW-016 (MIDI keys below C-1; owner decision). P3: 64 items (DSP-Lab measurements, held DSP,
CPU optimisations, a metering feature). Plus the limitations in PRIVATE_BETA_KNOWN_ISSUES (signing, no device testing by engineering,
no third-party plug-in in automated tests).

## 4. Dependencies

- **Build**: JUCE 8.0.4; GitHub-hosted macOS 15 and Windows runners; ONNX Runtime 1.20.1 (STEMS); Steinberg ASIO SDK downloaded at
  build time (if the download fails, the Windows build has no ASIO — the CI log says which).
- **Instruments** (pinned in `third_party/instruments.json`): CRAFTY 0.25 `ab4ef0b`, CHOPPAGE 0.17.5 `16ec3b0`, HELIX 0.5.5 `00fa808`;
  their files in Paula match upstream (`tools/verify_instruments.py`).
- **DSP-Lab** (read-only use): validate-lab 65/65; the beta ships the reference DSP (held changes off).
- **Owner**: a Mac and a Windows PC with an audio interface; owned AU / VST3 plug-ins; older `.prv` projects; time to listen.
- **Signing**: no Developer ID / Windows certificate exists in the repository — first launch uses each OS's per-app "open anyway".

## 5. Tests (summary — details in PRIVATE_BETA_TEST_MATRIX)

| Area | Evidence | Where it ran |
|---|---|---|
| Regression: engine, file, processor, DSP-Lab gate, instruments, journeys | ctest, all labels | CI (macOS, Windows) + Linux VM |
| 17 user journeys | 4–17 automated end to end at the processor level (project built in code, not through the GUI): create → import → patterns → instruments → CHOPPAGE → effects → automation → play → save → close → reopen → play-compare → render ×2 → autosave → recover. 1–3 (install, audio interface, rate / buffer on a device) and all 17 through the GUI: owner | VM / CI + owner |
| Genre projects | JUNGLE 170, SPEED GARAGE 134, DEEP HOUSE 122, TECH HOUSE 126 — synthetic material, archived with SHA-256 | VM / CI |
| Project integrity | save / save-as / repeated / autosave / interrupted (fault injection) / missing plug-ins / missing sample / 9 kinds of invalid file / newer format / large samples / one real older project | VM / CI |
| Stress | 4 rates × 5 block sizes, random blocks 1–2048, live rate changes, 200 transport operations, 20 project loads while playing, 2 × 10-minute samples | VM / CI |
| Real time (PR-AUD-001) and soak | 60 min real-time, 20 edits/s, autosave every 30 s; MIDI load run | VM |
| Plug-in hosting | Paula-side unit tests; third-party plug-ins: owner matrix | CI + owner |

## 6. Packaging

`release/private-beta-1` builds the same two packages as `main` (CI job `macos`, `windows`): `PaulasRevenge-macOS.zip` (Universal
arm64 + x86_64 `.app`, ad-hoc signed, not notarised) and `PaulasRevenge-Windows.zip` (x64, static C++ runtime, unsigned). The release
job is restricted to `main`, so the beta branch never publishes a public Release. Version: the app stays **1.01.0**; the beta is labelled
**1.01.0-beta.1** in its tag and notes (the tag must be created by the owner — tag pushes are refused from this environment; commands in
the release notes). SHA-256 of both packages: `SHA256SUMS.txt` in the release notes.

## 7. Owner testing

OWNER_TESTING_GUIDE: install and first launch on both systems, audio set-up at the four rates and five buffer sizes, one track made
from scratch with save / close / reopen / render, crash-and-recover, older projects, the plug-in matrix, the audition. Estimated
**2–3 hours** for the essentials. Bug-report template included.

## 8. Estimate to a downloadable private beta

Effort is **active work**; elapsed time depends on review turnaround and the owner's availability, which engineering does not control.
No dates are promised.

| Task | Implementation | Testing | Depends on | Hardware / OS | Owner involvement | Uncertainty |
|---|---|---|---|---|---|---|
| T1 Finish soak, integrity, large-sample, rate-change, owner-project tests; reports | done / in this submission | done | — | Linux VM | none | low |
| T2 Release branch, CI packages, checksums, notes | 1–2 h | CI run ~20 min | T1 | CI | none | low |
| T3 Independent review (PB-6) | — | ChatGPT review | T2 | — | relays documents | **medium**: may raise findings |
| T4 Owner hardware + plug-in testing | — | 2–3 h | T2 | Mac, Windows PC, interface, plug-ins | **yes** | **medium–high**: first real-device run |
| T5 Owner audition | — | 30–60 min | T2 | either | **yes** | medium (taste) |
| T6 Fix rounds for anything T3–T5 raise | 0 – several days | regression + re-package | T3–T5 | depends | re-test | **high** |
| T7 Distribution decision (B-1) | minutes (settings) | — | — | — | **yes** | low technically; cost implications |
| T8 Owner approval (PB-7) | — | — | T3–T7 | — | **yes** | — |

| Scenario | Active engineering remaining | Elapsed (rough) | Assumes |
|---|---|---|---|
| Optimistic | about half a day | 2–3 days | review raises only documentation points; owner testing finds nothing beyond known issues |
| Expected | 1–3 days | about 1 week | one review round with a few corrections; one or two real-device or plug-in issues fixed and re-packaged |
| Conservative | 1–2 weeks | 2–4 weeks | a hardware- or plug-in-specific defect (e.g. a driver or a particular plug-in's threading) needs investigation on the owner's machine, with several test round-trips |

**Critical path:** T2 packages → T3 review and T4 owner device testing (in parallel) → T6 fixes (if any) → re-package → PB-7 approval;
B-1 (distribution privacy) must be settled before the packages go to anyone but the owner.

## 9. Risks

| Risk | Likelihood | Impact | Mitigation |
|---|---|---|---|
| A real audio driver behaves differently from the software-driven tests (block sizes not seen, device changes) | medium | dropouts / crash | random 1–2048 block test, rate changes, live device switching in owner guide §2 |
| A third-party plug-in misbehaves (threading, state, latency) | medium | crash / lost plug-in settings | missing-plug-in safety tested; state survives save; plug-in matrix is the supported list; known-issues doc says no general compatibility |
| Older projects from much earlier builds read wrongly (NEW-014) | low–medium | wrong sound in an old project | owner keeps originals, Save As; one real v32 project verified; per-release frozen files from now on |
| Lock contention on a heavily loaded machine (PR-AUD-001) | low (measured) | a click during an edit | REALTIME_SAFETY_REPORT; DIAGNOSTICS report shows waits and holders in the field |
| Distribution leaks because the repository is public (B-1) | **high while public** | the proprietary app becomes public | owner decision before any distribution |
| Gatekeeper / SmartScreen confuse a tester | medium | can't launch | per-app instructions; no system-wide changes |
| Sound changes vs `main` not wanted | low–medium | re-work | audition package; pins can be moved back per instrument |

## 10. Acceptance criteria (gates)

| Gate | Criteria | Engineering evidence | State |
|---|---|---|---|
| PB-1 Build readiness | reproducible builds; CI green; exact source; packaged app | CI runs on the release branch; commit + SHA-256 in release notes | ready for review |
| PB-2 Core functionality | essential workflows; sequencing and playback; instruments; mixer; export | journey test (4 genres), instrument integration 25/25, render determinism | automated part ready; device part = owner |
| PB-3 Project integrity | save / reload; recovery; no unresolved critical corruption defect | NEW-019 corrected; integrity tests; autosave recovery | ready for review |
| PB-4 Stability | regression passes; stress passes; soak recorded; no critical stability blocker | ctest; stress; 60-min soak; REALTIME_SAFETY_REPORT | ready for review |
| PB-5 Distribution | installable packages; checksums; install docs; known issues | packages + SHA-256; INSTALL.txt / OWNER_TESTING_GUIDE; KNOWN_ISSUES | **blocked by B-1** for anyone beyond the owner |
| PB-6 Independent review | ChatGPT reviews | this submission | pending |
| PB-7 Owner approval | owner authorises use and distribution | — | pending |

The private beta is **not** accepted until PB-6 and PB-7 are complete. Engineering stops here, at the independent acceptance checkpoint.
