#!/usr/bin/env python3
"""CHOPPAGE evidence: compare chop_shots panel images across skins and between two builds.

    compare_chop.py BEFORE_DIR AFTER_DIR

Every chop_<skin>.png in AFTER_DIR must be pixel-identical to BEFORE_DIR's chop_0.png (CHOPPAGE is not reskinned, so all
skins look the same) and to BEFORE_DIR's own chop_<skin>.png where that skin exists there. Exit 1 on any difference.
"""
import hashlib
import sys
from pathlib import Path

from PIL import Image


def digest(p: Path) -> str:
    im = Image.open(p).convert("RGB")
    return f"{im.size[0]}x{im.size[1]}:" + hashlib.sha256(im.tobytes()).hexdigest()


def main() -> int:
    before, after = Path(sys.argv[1]), Path(sys.argv[2])
    ref = digest(before / "chop_0.png")
    bad = 0
    shots = sorted(after.glob("chop_*.png"), key=lambda p: int(p.stem.split("_")[1]))
    for p in shots:
        d = digest(p)
        same_ref = d == ref
        b = before / p.name
        same_b = (not b.exists()) or digest(b) == d
        ok = same_ref and same_b
        bad += 0 if ok else 1
        print(f"{p.stem}: {'identical' if ok else 'DIFFERENT'}" + ("" if b.exists() else " (skin not in BEFORE: compared with its skin 0)"))
    print(f"{len(shots) - bad} of {len(shots)} identical; reference {ref[:24]}")
    return 1 if bad or not shots else 0


if __name__ == "__main__":
    sys.exit(main())
