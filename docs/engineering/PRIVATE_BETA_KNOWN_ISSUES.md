# Paula's Revenge — Private Beta 1: known issues and limitations

Every open item from the engineering register ([ENGINEERING_ISSUE_REGISTER.md](ENGINEERING_ISSUE_REGISTER.md), column *Private beta*) that a
beta user could meet, plus the release's own limitations. IDs and severities are the register's; nothing has been downgraded for the beta.

Classification (beta instruction section 4): **P0** stops the beta; **P1** must be fixed or have a demonstrated, documented safe
operating restriction; **P2** acceptable in the beta, documented; **P3** not user-visible in normal use, or a future improvement.

## Open items by release impact

| ID | Sev | Beta | What a user notices | Workaround / restriction | Status |
|---|---|---|---|---|---|
| NEW-019 | H | P0 → corrected | (Before the fix) a failed Save / Save As could delete the existing song. | — fixed in `4a7ced2`; FileTest NEW-019. | Awaiting independent verification |
| NEW-020 | H | P0 → corrected | (Before the fix) a project file cut short — an interrupted copy, a sync still under way — opened silently as if whole, and SAVE wrote the part that could be read over it. Now it opens with a note, as an unsaved song. | — fixed in `71f1f50`; FileTest NEW-020 (412 cut files, 0 silent). | Awaiting independent verification |
| NEW-021 | H | P0 → corrected | (Before the fix) a sample longer than 2^24 frames — a 5-minute take or bounce at 88.2 kHz or more — reopened cut short and the rest of the song misread. | — fixed in `f80e4b4`; saves now also check what reads back. | Awaiting independent verification |
| PR-AUD-001 | H | **P2 (proposed; was P1)** | The audio thread can wait for an edit to finish. Measured over 60 minutes of real-time editing: longest wait 1.57 ms, 4 waits over 1 ms in the hour. At 64-sample buffers an occasional click while editing is possible on a busy computer. | **Use 128 samples or more for long editing sessions.** Playback, rendering and saving are not affected. See REALTIME_SAFETY_REPORT. | Open (design unchanged) |
| NEW-014 | M | P2 | Projects saved by much older builds are read by code with no frozen test files (v37 is frozen; one real v32 owner project was tested — see PRIVATE_BETA_TEST_MATRIX). | Keep the original of every older project; open it, then **Save As** a new name. | Open |
| PR-DSP-021 | M | P2 | The LOW-END CHECK meter falls back faster at small buffer sizes than at large ones. Display only; the sound is unaffected. | None needed. | Open |
| NEW-016 | L | P2 | MIDI keys below C-1 (notes 0–24) all play as the lowest tracker note; holding two of them and releasing one releases both. | Don't play below C-1 from a MIDI keyboard. Needs your decision on the intended behaviour. | Blocked (owner decision) |
| 64 items | — | P3 | None in normal use: sound-quality measurements for DSP-Lab (the reference DSP ships unchanged), the three held DSP improvements (off), CPU optimisations with no dropout evidence, a metering feature. | — | Deferred / Open |

The 63 corrected items (3 of them the P0s above), the 9 intentional DSP characteristics and the 2 not-applicable items are listed in the register; corrections remain
*Awaiting verification* until ChatGPT's independent review.

## Release limitations (not register findings)

1. **Repository and downloads are public.** `TwistedGenetics/Paula-s-Revenge` is a public GitHub repository and every green build of `main`
   is published as a public GitHub Release. The beta instruction requires that the repository and the application are not made public.
   This is already the case today and needs the owner's action (make the repository private, or move distribution elsewhere) — see the
   release plan, blocker B-1. Nothing in this beta work changed visibility.
2. **macOS: ad-hoc signed, not notarised** (no Developer ID secrets in the repository). First launch needs Privacy & Security >
   **Open Anyway** (per app; no system-wide setting is changed). **Windows: not code-signed** — SmartScreen asks once (More info > Run anyway).
3. **No physical audio-device testing by engineering.** All rate / buffer results are from the real audio processor driven in software
   (CI runners and a 2-core cloud VM). Hardware results are the owner's (OWNER_TESTING_GUIDE §2).
4. **No third-party AU / VST3 plug-in was loaded by any automated test** (none installed on CI or the test VM). Plug-in hosting is covered
   by unit tests of Paula's side (bus negotiation, latency reporting, oversized blocks, state save, missing plug-ins) and by the owner's
   matrix (OWNER_TESTING_GUIDE §5). No claim of general AU / VST3 compatibility is made.
5. **Sound differs from the current `main` build** in CRAFTY (0.21 → 0.25), CHOPPAGE (0.17.2 → 0.17.5) and the corrected timing items
   (e.g. NEW-018 arpeggiator timing). Intended, but needs the owner's audition (OWNER_AUDITION_REQUIREMENTS.md).
6. **Held DSP changes are off** (`PRV_DSP_BLEP_OSC`, `PRV_DSP_CRAFTY_SRC`, `PRV_DSP_DRIVE_OS4`): the beta uses the reference DSP.
7. **MIDI-out and CV instruments can't be rendered** to WAV (by design: they play external gear); their names are listed after a render.
8. **The deadline-miss figures measured on the cloud VM are host pre-emption**, not engine cost (each miss was within budget on the audio
   thread's own CPU time). A loaded real machine may differ; the soak gives no guarantee of unlimited stability.
9. **Not tested:** cross-platform project exchange on real machines (the format is byte-identical across macOS / Windows / Linux in CI —
   FileTest COMPAT-001 — but no project has been moved between the owner's machines yet); ASIO with a real driver; very long renders
   (> 10 minutes of audio).
