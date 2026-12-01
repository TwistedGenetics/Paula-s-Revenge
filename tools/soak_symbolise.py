#!/usr/bin/env python3
"""Summarise prv_soak_test's PRV_SOAK_PROFILE output: where the audio thread's time went in slow blocks vs ordinary ones.

    python3 tools/soak_symbolise.py BINARY DIR/soak_profile.txt [TOP]

Each STACK line is one 100 us sample taken on the audio thread inside processBlock. Frames are "module(+offset) [addr]";
frames in BINARY are named with addr2line. For slow blocks (over budget in CPU time) and for the baseline (1 in 2000
ordinary blocks) it prints: per-block page faults and context switches, and the functions by share of samples - "self"
(the frame that was running, below the signal frames) and "inclusive" (anywhere in the stack).
"""
import re, subprocess, sys
from collections import Counter

binary, path = sys.argv[1], sys.argv[2]
top = int (sys.argv[3]) if len (sys.argv) > 3 else 20
blocks = []
for line in open (path):
    if line.startswith ("# calibration"): print (line.strip())
    if line.startswith ("BLOCK"):
        f = line.split()
        blocks.append ({ "block": int (f[1]), "cpu": float (f[2]), "wall": float (f[3]), "minflt": int (f[4]), "majflt": int (f[5]),
                         "nivcsw": int (f[6]), "nvcsw": int (f[7]), "slow": f[8] == "1", "stacks": [],
                         "cal_before": float (f[10]) if len (f) > 10 else 0.0, "cal_after": float (f[11]) if len (f) > 11 else 0.0 })
    elif line.startswith ("STACK") and blocks:
        blocks[-1]["stacks"].append (re.findall (r"(\S+)\(\+(0x[0-9a-f]+)\)", line))

offsets = sorted ({ off for b in blocks for st in b["stacks"] for mod, off in st if mod.endswith (binary.split ("/")[-1]) })
names = {}
if offsets:
    out = subprocess.run (["addr2line", "-f", "-C", "-e", binary] + offsets, capture_output = True, text = True).stdout.splitlines()
    for i, off in enumerate (offsets):
        fn = out[2 * i] if 2 * i < len (out) else "?"
        names[off] = re.sub (r"\(.*", "", fn)[:90]

def frames (st):
    # drop the signal frames: [0] the handler, [1] libc's signal trampoline
    return [ names.get (off, mod.split ("/")[-1] + "+" + off) if mod.endswith (binary.split ("/")[-1]) else mod.split ("/")[-1] for mod, off in st[2:] ]

def report (title, sel):
    n = sum (len (b["stacks"]) for b in sel)
    print (f"\n== {title}: {len (sel)} blocks, {n} samples")
    if not sel: return
    import statistics as S
    for k in ("cpu", "wall", "minflt", "majflt", "nivcsw", "nvcsw", "cal_before", "cal_after"):
        v = [ b[k] for b in sel ]
        print (f"   {k:7s} median {S.median (v):9.1f}  max {max (v):9.1f}  blocks with >0: {sum (1 for x in v if x > 0)}")
    selfc, incl = Counter(), Counter()
    for b in sel:
        for st in b["stacks"]:
            fr = frames (st)
            if fr: selfc[fr[0]] += 1
            for f in set (fr): incl[f] += 1
    print ("   self:")
    for f, c in selfc.most_common (top): print (f"     {100 * c / max (1, n):5.1f} %  {f}")
    print ("   inclusive:")
    for f, c in incl.most_common (top): print (f"     {100 * c / max (1, n):5.1f} %  {f}")

report ("SLOW (over budget in CPU time)", [ b for b in blocks if b["slow"] ])
report ("BASELINE (1 in 2000 ordinary blocks)", [ b for b in blocks if not b["slow"] ])
print ("\n== each slow block: cpu / wall us, page faults minor / major, involuntary / voluntary switches, top self frames")
for b in [ b for b in blocks if b["slow"] ]:
    c = Counter (frames (st)[0] for st in b["stacks"] if frames (st))
    print (f"   block {b['block']}: {b['cpu']:.0f} / {b['wall']:.0f} us, {len (b['stacks'])} samples, flt {b['minflt']}/{b['majflt']}, csw {b['nivcsw']}/{b['nvcsw']}, cal {b['cal_before']:.1f}/{b['cal_after']:.1f} us, "
           + "; ".join (f"{f} x{k}" for f, k in c.most_common (3)))
