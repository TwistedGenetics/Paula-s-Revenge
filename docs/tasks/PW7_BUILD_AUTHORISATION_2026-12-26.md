# PW.7 owner build authorisation (Jamie, 26 Dec 2026, 09:59)

ChatGPT has completed the independent engineering review and approved candidate 8880643 on pw/pw7-polar for Mac studio testing. **Jamie authorises ONE consolidated Mac build of 1.01.0-beta.3.1-pw.7.**

**Build scope:** the complete approved POLAR interface redesign; the adaptive modulation dock and unified modulation system; PW-WP3 project storage, archives and project history; WP3-IR1, IR2 and IR3; all implemented PW.6 studio feedback corrections; NEW-075 native verification; NEW-085; NEW-086; native floating plug-in window and LEARN verification.

**Instructions**
1. Freeze the reviewed candidate.
2. Create the integration/pw7-mac branch.
3. Start the established Mac-only build and validation workflow immediately.
4. Do not introduce further features, interface changes or unrelated corrections.
5. Defer NEW-087, the modulation FOCUS layout issue at 1024 x 700, until after studio testing.
6. Leave NEW-079 CHOPPAGE replacement behaviour unchanged.
7. Preserve the previous PW.6 downloadable build as a fallback.
8. Do not weaken or bypass any existing validation gate.

**Delivery, following successful validation:** direct GitHub DMG download link; version and commit; SHA-256; Actions run link; Mac validation results; updated STATUS.md; a focused owner studio checklist covering new functionality and outstanding corrections only.

"Do not merge into the main branch or publish a final release before owner acceptance."
"If a build gate fails, investigate and report the exact cause. Do not automatically initiate another paid Mac build."

## How it was started (record)
- `635e4dd`, an empty commit on `8880643`, started nothing: GitHub skips a push that changes no files. No run, no cost.
- `31e0ec4` on `integration/pw7-mac` = `8880643` plus one comment line in CMakeLists.txt. **Run 51931947410**, 10:02:58 UTC, the only one.
- **Outcome: FAILED** after 51 minutes, no DMG (docs/engineering/PW7_REPORT.md s10). No second run started.
