# LAME 4.1 in Twisted Tracker

Twisted Tracker writes MP3 files with **LAME 4.1** (https://lame.sourceforge.io), an MP3 encoder by the LAME developers.

* LAME is a **separate program**, `lame`, inside the app (`Contents/Helpers/lame`). The app starts it with a WAV file and is given an MP3 file back. LAME is not linked into Twisted Tracker.
* **Licence:** GNU Library General Public License, version 2 (LAME's `COPYING`; beside this file as `LAME LICENCE (COPYING).txt`). LAME comes with **no warranty**. You may copy, change and pass on LAME under that licence.
* **Source:** `lame-4.1.tar.gz` beside this file is the whole source, exactly as released. Nothing in it was changed.
  From https://github.com/enzo1982/lame/releases/tag/RELEASE__4_1 (a LAME developer's mirror), 3,113,779 bytes,
  SHA-256 `9e429838b6f7d222c1c8b13aba22adf51a3dbb5e85ef835a1a9dc3d17967bb11`.
* **How it is built:** `CMakeLists.txt` and `config.h` beside this file. With CMake and a C compiler, in this folder:

      cmake -B build -DCMAKE_BUILD_TYPE=Release
      cmake --build build

  makes `build/bin/lame`.
* **Your own version:** you may replace `Contents/Helpers/lame` with one you built, a changed one included; the app starts whatever is there. macOS then asks for the app to be signed again:
  `codesign --force --deep --sign - "Twisted Tracker.app"`.
