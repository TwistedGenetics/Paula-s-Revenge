# Paula's Revenge — Private Beta 1: readiness (one page)

**Verdict from engineering: ready for independent review (PB-6), not yet for distribution.** Two things stand between the candidate and
the owner's approval: the reviewer's check of this evidence, and the owner's own hardware run. Distribution beyond the owner is blocked
until the repository / download privacy question (B-1) is settled.

**Candidate:** `release/private-beta-1` — exact commit, CI run and package SHA-256 in [PRIVATE_BETA_RELEASE_NOTES.md](PRIVATE_BETA_RELEASE_NOTES.md).
Version 1.01.0, labelled **1.01.0-beta.1**. Reference DSP (held changes off). CRAFTY 0.25, CHOPPAGE 0.17.5, HELIX 0.5.5.

| Area | State | Evidence |
|---|---|---|
| P0 blockers | **3 found by this programme, 3 corrected**: NEW-019 failed save deleted the song; NEW-020 cut-short file opened silently and could be saved over; NEW-021 long takes at ≥ 88.2 kHz reopened wrong. Awaiting independent verification. | FileTest NEW-019/020/021; before/after logs |
| P1 | PR-AUD-001 (audio thread waits on the song lock) **measured**: longest wait 1.57 ms in an hour of real-time editing. Proposed P2 with an operating note (128+ sample buffers for long editing). | REALTIME_SAFETY_REPORT |
| Core journeys | 14 of 17 automated end to end on four genre projects (reopened playback bit-identical; renders byte-identical); 1–3 and the GUI itself: owner | TEST_MATRIX §1 |
| Project integrity | save / save-as / failed saves / autosave / recovery / cut files / missing plug-ins / invalid and newer files / long samples / one real v32 owner project: pass. Older formats other than v32 and v37: untested (P2) | TEST_MATRIX §4 |
| Stability | two 60-minute real-time soaks (the second on the release candidate): 0 crashes, 0 failed autosaves, 0 non-finite, memory flat; rare VM CPU-time spikes (20 in 1.35 M blocks) with cause not identified | LONG_DURATION_STABILITY_REPORT |
| Regression | ctest 13 / 13; CI macOS + Windows on every push (one CI break from the new soak harness found and fixed: `a9ab385`) | ctest_full.log, CI runs |
| Plug-ins | Paula's side tested; **no third-party plug-in tested** — owner matrix | PLUGIN_HOST_VALIDATION |
| Audio hardware | **none tested by engineering** — owner | OWNER_TESTING_GUIDE §2 |
| Packages | macOS Universal zip (ad-hoc signed, **not notarised**); Windows x64 zip (**unsigned**) — CI artifacts, not a public release | RELEASE_NOTES |
| Sound vs `main` | CRAFTY arp timing (NEW-018 / PR-AUD-026) and instrument updates: audition package ready | OWNER_AUDITION_REQUIREMENTS |
| Distribution | **Blocked (B-1)**: the repository is public and `main` publishes public releases | RELEASE_PLAN §2 |

**Remaining effort** (RELEASE_PLAN §8): expected 1–3 days of engineering and about a week elapsed, dominated by review turnaround and
the owner's test session; optimistic 2–3 days; conservative 2–4 weeks if real hardware or a plug-in shows a new defect. No dates promised.

**Owner actions, in order:** (1) decide B-1 (repository / download privacy); (2) run OWNER_TESTING_GUIDE §1–5 on a Mac and a PC
(2–3 hours); (3) listen to the audition package; (4) create the tag with the commands in the release notes if you want it; (5) approve
or reject (PB-7) after the reviewer's verdict.
