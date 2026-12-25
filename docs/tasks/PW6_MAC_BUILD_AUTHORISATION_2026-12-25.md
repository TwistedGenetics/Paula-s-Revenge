# PAULA PW.6 — Final Approval and Mac Build Authorisation (owner, 25 Dec 2026, 12:34)

Branch `pw/mod-v4`, reviewed checkpoint `a1e33c34d0cc8a3c1a7c2af62ca611bdecc053c8`. A faithful summary of the owner's message.

1. **Review decision.** PW.6 provisionally accepted for native macOS validation (R01-R05, the POLAR layout, the Linux evidence). One consolidated Mac-only build authorised after the correction below and a successful preflight.
2. **Final correction - LEARN** (`PluginParamList.cpp::handMoved()`): prefer native gestures; without them assign only when one eligible parameter is identified unambiguously; several moved - never guess, stay in LEARN and explain; keep manual selection; a regression test with two competing changes of very different sizes. Keep it small.
3. **Scope.** Preserve everything completed; no further legacy migration; no new features.
4. **Before the build.** GUI and engine tests, heritage and compatibility, Clang / FMA; the right source revision; the Mac floating window changes included; the PW.5 DMG untouched.
5. **Build.** One Mac-only build of `1.01.0-beta.3.1-pw.6`, without another checkpoint. The existing native engine, GUI, hosted plug-in and performance gates; attention to plug-in window minimise / restore, NEW-070, AU and VST3 LEARN, BLOCK navigation and Cmd+I, native modulation performance, master metering, compatibility and persistence. Signing, notarisation and DMG requirements as they are. **A failed gate: keep the logs, report the precise failure; never weaken tests or start another paid build.**
6. **Delivery.** DMG link, run link, version and commit, SHA-256, native results, updated owner walkthrough and checklist, limitations. Update STATUS.md, the roadmap and PW6_REPORT.md. **No merge to main, no production release.**

## Second build (owner, 25 Dec 2026, 14:20)
"2. Run a second build" - in answer to the report on run 51788505661, with its two proposed corrections (PW6_REPORT.md s8). Owner-authorised **before** ChatGPT's review of those two corrections: an owner-testing build, never to be described as reviewed. One run; the same rules (a failed gate: logs kept, precise report, no further build).
