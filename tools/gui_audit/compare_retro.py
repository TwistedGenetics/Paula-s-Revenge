# UI-2: the 21 retro skins, before (UI-1, 044abe9) and after, pixel for pixel
#   for s in 0..20: gui_audit <before>/<s> <s> sizes still ; gui_audit <after>/<s> <s> sizes still
#   python3 compare_retro.py <before> <after>
import sys, os
from PIL import Image, ImageChops
a, b = sys.argv[1], sys.argv[2]
tot = diff = 0
for s in range(21):
    for f in sorted(os.listdir(os.path.join(a, str(s)))):
        x = Image.open(os.path.join(a, str(s), f)).convert("RGB"); y = Image.open(os.path.join(b, str(s), f)).convert("RGB")
        box = ImageChops.difference(x, y).getbbox(); tot += 1
        if box: diff += 1; print("DIFFERS", s, f, box)
print(f"{tot} screenshots compared, {diff} differ")
