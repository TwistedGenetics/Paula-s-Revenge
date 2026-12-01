#!/usr/bin/env python3
"""A/B of two builds' `prv_instrument_test renders DIR` outputs (previous instrument versions against current).
    python3 tools/ab_instruments.py OLD_DIR NEW_DIR"""
import sys, glob, os
import numpy as np
a, b = sys.argv[1], sys.argv[2]
for kind in ("crafty", "helix"):
    files = sorted(glob.glob(os.path.join(a, kind + "_*.f32")))
    if not files: continue
    same, diffs = 0, []
    for f in files:
        x = np.fromfile(f, np.float32); g = os.path.join(b, os.path.basename(f))
        if not os.path.exists(g): diffs.append((os.path.basename(f), "missing")); continue
        y = np.fromfile(g, np.float32)
        d = float(np.max(np.abs(x - y))) if len(x) == len(y) else float("inf")
        if d == 0: same += 1
        else: diffs.append((os.path.basename(f), f"max diff {d:.4g}, peak {float(np.max(np.abs(y))):.4g}"))
    print(f"{kind.upper()}: {len(files)} factory presets (3-note chord, 48 kHz): {same} bit-identical" + ("" if not diffs else "; differ: " + "; ".join(f"{n} {t}" for n, t in diffs)))
fa, fb = os.path.join(a, "choppage_slices.f32"), os.path.join(b, "choppage_slices.f32")
if os.path.exists(fa) and os.path.exists(fb):
    x, y = np.fromfile(fa, np.float32), np.fromfile(fb, np.float32); n = min(len(x), len(y)); d = np.abs(x[:n] - y[:n])
    print(f"CHOPPAGE: the demo break (HOLD) then 16 slice notes, {n} samples at 48 kHz: max difference {d.max():.4g} "
          f"({20*np.log10(max(d.max(),1e-30)):.1f} dBFS), {int((d > 0).sum())} samples differ ({100*(d > 0).mean():.3f} %), "
          f"rms of the difference {np.sqrt((d**2).mean()):.3g} against the signal's {np.sqrt((y[:n]**2).mean()):.3g}")
sa, sb = os.path.join(a, "choppage_state.bin"), os.path.join(b, "choppage_state.bin")
if os.path.exists(sa) and os.path.exists(sb):
    x, y = open(sa, "rb").read(), open(sb, "rb").read()
    diff = [i for i in range(min(len(x), len(y))) if x[i] != y[i]]
    print(f"CHOPPAGE state: {len(x)} / {len(y)} bytes; {len(diff)} byte(s) differ" + (f" at {diff[:8]}: {x[max(0,diff[0]-12):diff[0]+3]!r} / {y[max(0,diff[0]-12):diff[0]+3]!r}" if diff else ""))
