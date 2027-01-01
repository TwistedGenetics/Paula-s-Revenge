#!/usr/bin/env python3
"""Resources/THIRD_PARTY_NOTICES.txt: whose work is in the app, with each licence as its owner wrote it. Run it when a library or a typeface changes; CMake puts the file into the app."""
import pathlib
R = pathlib.Path(__file__).resolve().parent.parent
read = lambda p: (R / p).read_text(encoding="utf-8", errors="replace").strip()
fonts = sorted((R / "Resources/fonts").glob("*OFL.txt")); body = fonts[0].read_text(encoding="utf-8")
out = ["TWISTED TRACKER: OTHER PEOPLE'S WORK IN IT", "",
       "JUCE (Raw Material Software), under the JUCE 8 licence: https://juce.com/legal/juce-8-licence. It includes the VST 3 SDK (Steinberg Media Technologies GmbH) and the parts named 'in JUCE' below. VST is a trademark of Steinberg.",
       "ONNX Runtime (Microsoft, MIT licence), for STEMS: its licence is beside the app in the disk image.",
       "LAME 4.1 (GNU Library GPL version 2), a program of its own for EXPORT MP3: licence and source are in the app's Resources/LAME.", ""]
def part(title, text): out.extend(["=" * 100, title, "=" * 100, text, ""])
for n, p in (("miniz", "third_party/miniz/LICENSE"), ("tonal (the chord names)", "third_party/tonal/LICENSE"), ("minimp3", "third_party/minimp3/LICENSE"), ("velociloops (in CHOPPAGE)", "third_party/choppage/third_party/velociloops/LICENSE")): part(n, read(p))
J = R / "third_party/juce-notices"   # (copied from JUCE's own folders: what its licence file lists for the parts this app holds)
for f in sorted(J.glob("*.txt")): part(f.stem + " (in JUCE)", f.read_text(encoding="utf-8", errors="replace").strip())
part("Felucca-Engines (the saw, filter and soft clip in HELIX's effects)", read("third_party/helix-core/third_party/dnfx/LICENSE-Felucca-Engines.txt"))
names = []
for f in fonts:
    t = f.read_text(encoding="utf-8").strip(); names.append(f.name.replace("-OFL.txt", "") + ": " + t.split("\n")[0].strip())
part("Typefaces, each under its own licence", "\n".join(names))
for f in fonts: part(f.name.replace("-OFL.txt", ""), f.read_text(encoding="utf-8").strip())
(R / "Resources/THIRD_PARTY_NOTICES.txt").write_text("\n".join(out), encoding="utf-8", newline="\n")
