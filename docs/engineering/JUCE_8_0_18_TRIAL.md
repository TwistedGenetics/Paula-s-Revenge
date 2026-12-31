# JUCE 8.0.4 to 8.0.18: a trial (`pw/juce-8.0.18`)
31 December 2026. JUCE is the library the app's window, sound card and plug-in hosting are built on. For ChatGPT's review. **Not in the release.** Linux only.

**Advice: after 1.0.** It works, but it touches everything on a Mac at once, and the proof the current JUCE has from Jamie's use would start again.

## What it brings
- Protection against damaged samples (WAV, AIFF, MP3, FLAC, CAF), images, zip files and misbehaving VST3 plug-ins.
- Windows: Steinberg's ASIO headers come with it, so our build needn't download them (NEW-053).

## What had to change
| | Why |
|---|---|
| `PixelFont.cpp`: how letters are measured | Two JUCE functions are gone |
| `NotesPanel.cpp`: line ends taken out when notes are loaded | The new JUCE keeps them. A test found it: the feedback notes no longer matched their file |
| `CMakeLists.txt`, `build_identity.sh` | The version; ASIO from JUCE |

## Results
| | |
|---|---|
| Whole interface test | 110 of 110 sections |
| Engine and file suites | 53 of 53, the 152 heritage renders among them |
| Looks, 170 pages at 1440 x 940 | Nothing found out of place by the interface test; every page's lettering is drawn slightly differently, by up to about a pixel where looked at closely (the top bars). So "pixel for pixel the same" can't be said |
| Mac, Windows, real plug-ins | **NOT RUN** |

## Before it could go in
1. The workflow change, **proposed, not applied:** evidence/juce-8.0.18/workflows-proposed.diff (cache names; the ASIO download goes).
2. One whole native test, with his word, and Jamie's own plug-ins, Serum first.
3. Its licence terms read again for this version (the licence question itself is his).
