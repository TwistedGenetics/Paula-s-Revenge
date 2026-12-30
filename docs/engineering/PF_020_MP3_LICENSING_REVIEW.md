# PF-020 MP3 export — encoder dependency and licensing review

9 December 2026. Written by engineering (Claude). **This is an engineer's reading of licences, not legal advice.** The
handover asked for this review before any implementation; **nothing has been implemented.** It needs the owner's decision
(section 4) and, for anything beyond a private beta, a check by someone qualified.

## 1. What the app has today

- It reads MP3 (JUCE's decoder) and writes WAV. It has no MP3 encoder.
- JUCE ships a class, `LAMEEncoderAudioFormat`, that writes a temporary WAV and then **runs a separate `lame` program** to
  make the MP3. It does not contain an encoder; the `lame` program has to be supplied.
- macOS has no built-in MP3 encoder (its audio converter decodes MP3 only). Windows has one in Media Foundation.

## 2. Patents

The MP3 patents have expired; LAME is now bundled by projects that used to keep it separate (Audacity is the usual
example). No patent licence fee is expected for encoding MP3 today. This is the common understanding, taken from public
sources, not something engineering can certify for every country.

## 3. The options

| | Option | Licence position | Engineering cost and risk |
|---|---|---|---|
| A | **Bundle the `lame` program** inside the app and run it (JUCE's class) | LAME is LGPL. Shipping it as a **separate program** keeps the app's own code out of the LGPL's reach. Obligations: include the LGPL text and a notice that the app uses LAME, and offer LAME's source (a link to the exact version, or a copy). | Lowest code cost. Needs a `lame` binary for macOS (arm64 + x86_64, signed with the app) and Windows, built from a known source version in CI — one more build step on both platforms. Running a child process from a sandbox or a notarised app needs testing on the owner's machines. |
| B | **Link libmp3lame as a dynamic library** | LGPL allows a closed app to link dynamically, with the same notices and source offer, and the user must be able to swap the library. | More code than A, a library to build and sign for three architectures. No benefit over A for a full-song export. |
| C | **Link libmp3lame statically** | LGPL then requires giving users what they need to relink the app with a changed LAME (object files or source). Awkward for a closed application. | Not recommended. |
| D | **Use the system's encoder** | No third-party licence. | Windows only (Media Foundation). Nothing for macOS, so the owner's own platform would have no MP3 export. Two code paths. |
| E | **The user supplies `lame`** (a setting: where it is) | Nothing shipped, nothing owed. | Poor experience; a setting to maintain. Against the instruction not to add configuration to the owner's machines. |
| F | **Another encoder** (Shine: fast, LGPL, lower quality) | As A / B. | No advantage. |

Two further points about LAME itself:
- Its licence note asks that anyone distributing it does not enforce MPEG-audio patent claims. Not a concern here.
- A few source files in the LAME tree carry older or looser licence wording than the rest (Debian's copyright file lists
  them). They are not all part of the encoder library, but which are compiled into the binary should be checked when the
  exact version is chosen.

## 4. Recommendation, and the decision needed

**Option A**, if MP3 export is wanted in the next build: a `lame` program built in CI from a pinned LAME release, placed
inside the app bundle / beside the `.exe`, with `LICENSES/LAME-LGPL.txt` and a line in the install notes and the About
text. The export itself: render the song as now, encode at a fixed high quality (for example 320 kbit/s constant, or V0),
write title metadata, WAV and stems unchanged.

It is **not started** because it needs three things engineering cannot settle alone:
1. **The owner's agreement to ship an LGPL component** and its notices with the app.
2. **Where the LAME source comes from.** It is hosted on SourceForge; the build environment here reaches GitHub and the
   package registries only. A pinned copy would have to be vendored into the repository (about 1.5 MB of source) or
   fetched by CI from a mirror the owner approves.
3. **A native test** on the owner's Mac and PC that the bundled program runs (signing, quarantine, antivirus).

If the answer to 1 is no, the alternative is **D** (Windows only), which is probably not worth having.

## Sources

Search results consulted for this review: the LAME article on Wikipedia (licence history, patents, Audacity bundling);
the JUCE documentation for `LAMEEncoderAudioFormat`; Debian's copyright file for LAME 3.100; a debian-legal thread quoting
LAME's README licence note.

## PW.13 (29 Dec 2026)

LAME 4.1 is the current release; its licence, as packagers list it, is LGPL 2.0 or later, so the reasoning above stands. Point 2 has a proposal (vendored, hash-checked) and point 3 belongs to the
first build that contains it. **Point 1, agreeing to ship it, is the only thing holding this back.** Engineering's reading is not legal advice. Specification s4 and s8 are up to date.

## Compliance record: LAME 4.1 as shipped (30 Dec 2026, owner's approval of the same day)

An engineer's reading of the files, not legal advice.

| Licence asks | What the app does |
|---|---|
| `COPYING`: GNU Library General Public License, version 2. The compiled files say version 2 or later; `gain_analysis.c` says Lesser GPL | The licence text goes with every copy (`Contents/Resources/LAME`), unchanged |
| Older notices inside files (`fft.c`, `util.c`) | Kept: the whole source goes with every copy |
| Complete corresponding source, with the scripts that build it (s4) | The released archive, `CMakeLists.txt` and `config.h` are in the same app, so in the same disk image |
| Notices of changes (s2) | No LAME file is changed; `SOURCE.md` says so |
| No warranty; copyright notices | `SOURCE.md`, `COPYING` |
| `LICENSE` asks for a credit with LAME's address | ABOUT, the manual, README's credits, INSTALL.txt, `SOURCE.md` |
| The user may use a changed version | `SOURCE.md` says how to build and replace it |
| Works that use the library (s5, s6) | Not a case here: LAME is a separate program, started with files; nothing of it is linked into the app |

MP3's patents: section 2.
