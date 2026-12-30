# PF-020 — MP3 export: implementation specification (separate LAME executable)

9 December 2026 (Beta 3.1, checkpoint 3). Written by engineering (Claude). **Approved by the owner on 30 December 2026 and implemented in PW.13: section 9 says what was built, and wins where it
differs from the plan below** (PF_020_MP3_LICENSING_REVIEW.md, option A).
The licensing notes are an engineer's reading, not legal advice.

## 1. What the user gets

- RENDER WAV becomes **RENDER…** with a format choice: **WAV** (as now), **MP3 320 KBPS** (constant bit rate), **MP3 HIGH
  QUALITY VBR** (LAME `-V 0`, about 245 kbit/s on average).
- MP3 is for the **full song only**. Stems, CV files, EXPORT SAMPLES and SAVE MOD stay WAV / as they are, unchanged.
- Nothing to install or configure. If the encoder is missing or will not run, the MP3 choices are shown disabled with the
  reason, and WAV works as always.
- Text and controls follow the existing dialog in every skin; no layout change elsewhere.

## 2. How it works

1. The song is rendered exactly as RENDER WAV does today (same code, same sample rate choice) into a temporary WAV in the
   system's temporary folder — 24-bit, so the encoder is not fed a 16-bit rounding.
2. The app runs the bundled `lame` program on that file, as a child process, writing to a hidden temporary file beside the
   destination: `.<name>.rendering.mp3`.
3. When `lame` exits with success and the result has been checked (it exists, is not empty, opens as MP3, and its length
   matches the render to within one MP3 frame), it is renamed over the destination in one step.
4. The temporary WAV is removed.

Encoder command lines (fixed; the user cannot inject options):

| Choice | Arguments |
|---|---|
| 320 kbps CBR | `--cbr -b 320 -q 0 --noreplaygain --id3v2-only --tt <title> --ta <artist> --tc <comment> in.wav out.mp3` |
| High-quality VBR | `-V 0 -q 0 --noreplaygain --id3v2-only --tt … in.wav out.mp3` |

Arguments are passed as a list, never through a shell, so a song name cannot be read as a command. Sample rates MP3 cannot
carry (88.2 / 96 kHz and above) are rendered at 44.1 or 48 kHz for the MP3 (the nearest family), and the dialog says so.

**Metadata** (ID3v2): title = the song's name; artist = empty unless the owner wants a field for it (question 1); comment =
"Made with Twisted Tracker <version>"; BPM = the song's starting tempo. No cover art in the first version.

**Progress and cancel:** the existing render progress covers the render (first part) and the encode (second part; LAME
reports progress on its error stream). CANCEL stops the render or kills the child process.

## 3. Failure and cancellation — existing files are never damaged

The same rule as every WAV the app writes today (NEW-025): the destination is replaced only by a finished, checked file,
in one rename.

| What goes wrong | Result |
|---|---|
| Cancelled during the render or the encode | Child process ended, both temporaries removed, destination as it was |
| `lame` missing, blocked, or will not start | Message with the reason; nothing written; WAV still available |
| `lame` exits with an error, or is killed | Temporaries removed; destination as it was; LAME's last message shown |
| Disk full / cannot write | As above |
| Result fails its check | As above; reported as a failed export, not delivered |
| The app is closed or crashes mid-export | A hidden `.….rendering.mp3` may remain; it is removed at the next export to that folder, as the WAV temporaries are |

The fault-injection hook that tests the WAV writer gains the encode steps (start, run, verify, replace).

## 4. The encoder

- **LAME 4.1** (9 December 2026; checked 29 December 2026), built from source as the stand-alone `lame` program. *Until PW.13 this said 3.100, "the current release": 4.0 came
  in July 2026 with two security fixes, 4.1 in December with encoder corrections.* No decoder front-ends, no mpg123, no libsndfile: WAV in, MP3 out. Built with the same compilers as
  the app.
- **Pinned and verified source:** the release archive `lame-4.1.tar.gz`, vendored under `third_party/lame/` with its SHA-256 in `third_party/lame/SOURCE.md`; CI checks the hash
  before it builds. SHA-256, from Homebrew's formula: `9e429838b6f7d222c1c8b13aba22adf51a3dbb5e85ef835a1a9dc3d17967bb11`. The archive itself has not been fetched from here
  (SourceForge can't be reached): it has to be attached by the owner or taken from a mirror he approves, then checked. (3.100's recalled checksum is confirmed by Conan's listing.)
- Why vendored: the build can only fetch from GitHub and the package registries; a copy in the repository also *is* the
  source offer.
- Which files are compiled is listed in `SOURCE.md`, and checked against the per-file licence list (a few files in the
  LAME tree have older wording; only the encoder library and the command-line front-end are built).

| Platform | Binary | Where it lives | Signing |
|---|---|---|---|
| macOS Apple Silicon + Intel | one universal `lame` (arm64 + x86_64) | `Twisted Tracker.app/Contents/Resources/lame/lame` | Signed in the same step and the same way as the app: ad-hoc today; with the app's identity, hardened runtime and notarisation when those are configured (docs/SIGNING.md) |
| Windows x64 | `lame.exe` | `lame\lame.exe` beside the application | Unsigned, as the application is today |

Both builds happen in the existing macOS and Windows CI jobs: no new runner, no change to the owner's machines.

## 5. LGPL arrangements

- `LICENSES/LAME-LGPL-2.txt` (the licence text LAME ships as `COPYING`) and `LICENSES/LAME-README.txt` in the package and
  in the app's resources.
- A notice in ABOUT, the install notes and the manual: "MP3 export uses LAME (lame.sourceforge.io), a separate program
  under the GNU LGPL. Its source is included with Twisted Tracker's source and available on request."
- The exact source: `third_party/lame/` at the tagged commit of each release; for a build given to anyone without
  repository access, the same archive on request, for three years.
- The user may replace the program: it is a separate executable in a documented place, started by name. That is the
  LGPL's "use a modified version" requirement met in the simplest way.
- The app's own code does not link to LAME.

## 6. Tests

1. Round trip: render a test song to both MP3 choices; decode; length within one frame; level within 0.1 dB; correlation
   with the WAV render above 0.99 below 16 kHz.
2. CBR file is 320 kbit/s throughout; VBR file reports V0.
3. Metadata reads back; a title with quotes, slashes, non-Latin characters.
4. Every row of the failure table, with the fault hook; an existing destination file survives each.
5. Cancel at 10 %, 50 %, 90 %.
6. WAV render and stems byte-identical to before the change.
7. Encoder missing: choices disabled, reason shown.
8. **Native, by the owner:** the bundled program runs on the Mac (signing, quarantine after download) and on the PC
   (antivirus). Engineering cannot test either.

## 7. Decisions needed before implementation

1. **Final approval to ship LAME** with these notices. (Blocking.)
2. An artist field: none, or a setting / song field?
3. VBR level: V0 as specified, or V2 (smaller, about 190 kbit/s)?
4. Vendoring 1.5 MB of LAME source into the repository: accepted?

## 8. PW.13: tried on a real render, and what is left to decide (29 Dec 2026)

Ubuntu's LAME 3.100, outside the repository, on a 180-second song: 4.1 has to be measured again when it is added.

| Setting | Time | Decoded against the WAV |
|---|---|---|
| 320 kbit/s, `-q 0` | 12.1 s | same length to the sample, level within 0.05 dB |
| **320 kbit/s, `-q 2` (proposed)** | **4.4 s** | the same |
| V0 | 1.8 s | the same length; correlation 0.995 |

A title with quotes, `$(x)` and accents went in as plain text: arguments are passed as a list, never through a shell.

**One decision is the owner's:** may Twisted Tracker ship LAME as a separate program inside the app, under the LGPL, with its licence text, a credit and its source in the repository? Everything
else in section 7 has a proposed default (V0 / 320 choice, artist left empty, source vendored) and needs no answer to start. Work after a yes: about 6 hours, and the next Mac build tests its signing.

## 9. As built (PW.13, 30 Dec 2026)

- **Qualities:** 320 (first), 256, 192, 128 CBR (`-q 2`), VBR `-V 0`. From the menu's Export MP3..., or RENDER WAV's last choice. The window starts in the EXPORTS folder.
- **Source:** `lame-4.1.tar.gz`, 3,113,779 bytes, from github.com/enzo1982/lame (a LAME developer's mirror), release `RELEASE__4_1`. Its SHA-256 is the one Homebrew's formula has for the release (section 4), so it is the released file. `third_party/lame/CMakeLists.txt` checks it before every build. No LAME file is changed; `config.h` and the build file are ours, and are shipped.
- **Where:** the program is `Contents/Helpers/lame`, where macOS signs nested programs with the app; its papers are in `Contents/Resources/LAME`: the licence, `SOURCE.md`, the whole source, the build file, `config.h`.
- **The app writes the title itself** (ID3v2.3, UTF-16), so any alphabet works; the tempo only when SPEED is 6. No artist field.
- **Plain C, no processor-specific routines:** about 140 times faster than playing here, and the same code on every Mac.
- **Level:** at 192 and 128 LAME lowers the song by 0.3 and 0.4 dB, its own room against clipping. Left as LAME has it, and said in the manual.
- **macOS and downloaded apps:** the app isn't notarised. Whether macOS lets a helper in an app the owner allowed by hand run can only be seen on his Mac; if it doesn't, the app says so and INSTALL.txt has the line that allows it.
- **Windows:** not built yet; the app says so there and WAV works. To do before a Windows release.
