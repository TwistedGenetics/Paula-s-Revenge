# Windows: where it stands (31 Dec 2026)
It goes on by itself and never holds the Mac up (Jamie, 31 Dec). **Nothing here ran on Windows, and no run is asked for.**

| | State |
|---|---|
| Does today's engine compile for Windows? | Yes: all 57 engine files pass a Windows compiler here (MinGW, syntax and types only). The app itself needs Microsoft's compiler, so a run at GitHub |
| ASIO (NEW-053) | The build fetches Steinberg's files each time, and that failed for two test builds. JUCE 8.0.18 carries the ASIO headers itself, so the download can go: JUCE_8_0_18_TRIAL.md, on `pw/juce-8.0.18` |
| Plug-in window tests (NEW-043) | The four failures test the old view (editor inside the page, ATTACH, DETACH), which users no longer get since Modulation V4: an editor always has its own window. That window is what still has to be seen on Windows |
| The posted close (NEW-054) | The test waits properly since `ab71554`. To be confirmed by a run |

**Next, when the Mac's 1.0 is out or Jamie wants it sooner:** one Windows run (about 1 to 1.5 h of machine time), its failures read once, corrected together, then a second. Each needs his word. Sharing a Windows version also needs Steinberg's ASIO agreement, his to sign.
