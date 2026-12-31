#!/usr/bin/env python3
"""PW.18 (owner's brief, 31 Dec 2026, 19:26): measures what Tests/AntiClickEdgeStudy.cpp wrote.   python3 tools/dsplab/anticlick_edges.py <dir>
CLICK: the peak above 2 kHz (4th-order Butterworth, causal), dBFS, at the edge; 'own': the same sound's own, away from the edge. THUMP: 300 Hz to 2 kHz."""
import sys, os
import numpy as np
from scipy import signal
D = sys.argv[1]; R = 44100; db = lambda x: 20 * np.log10(np.maximum(np.abs(x), 1e-7)); L = [l.rstrip("\n") for l in open(os.path.join(D, "edges.txt"))]
load = lambda n: np.fromfile(os.path.join(D, n + ".f32"), np.float32).astype(float)
H = signal.butter(4, 2000, "hp", fs=R, output="sos"); B = signal.butter(4, [300, 2000], "bp", fs=R, output="sos"); hp = lambda x: signal.sosfilt(H, x, -1); bp = lambda x: signal.sosfilt(B, x, -1); pk = lambda x: np.max(np.abs(x), -1); en = lambda x: 10 * np.log10(np.sum(x ** 2, -1) + 1e-12)
short = lambda f: f.replace("straight", "str").replace("cosine", "cos")
def row(n, v, w=9): print(f"{n:42s}" + "".join(f"{q:>{w}}" for q in v))
names = [l[6:] for l in L if l.startswith("start ")]; F = [l for l in L if l.startswith("startfades|")][0].split("|")[1:]; P = 441; X = load("starts").reshape(len(names), 16, 10, 3087)
h = hp(X); b = bp(X); a = P - 2
print("A. STARTS, nothing before the note. 1. Click, dBFS above 2 kHz in the first 2 ms: worst of 16 places. 'own': the same sound 10 to 40 ms in"); row("", ["own"] + [short(f) for f in F], 10)
for i, n in enumerate(names): row(n, [f"{db(pk(h[i,:,0,P+441:P+1764]).max()):.0f}"] + [f"{db(pk(h[i,:,f,a:a+90]).max()):.0f}" for f in range(10)], 10)
print("\n2. The attack: energy above 2 kHz in the first 3 ms against OFF, dB (middle of 16)"); row("", [short(f) for f in F], 10)
for i, n in enumerate(names): row(n, [f"{np.median(en(h[i,:,f,a:a+132])-en(h[i,:,0,a:a+132])):+.1f}" for f in range(10)], 10)
print("\n3. The first 1 ms, all of the sound, energy against OFF, dB (middle) and the loudest peak of the first 10 ms (middle)"); row("", [short(f) for f in F], 12)
for i, n in enumerate(names): row(n, [f"{np.median(en(X[i,:,f,a:a+46])-en(X[i,:,0,a:a+46])):+.1f}/{np.median(db(pk(X[i,:,f,a:a+441]))-db(pk(X[i,:,0,a:a+441]))):+.1f}" for f in range(10)], 12)
print("\n4. A joint nobody should hear (the next slice carries on where the last one stopped): largest departure from the sound uncut, dBFS, and its click above 2 kHz; worst of 8"); J = load("joints").reshape(3, 8, 6, 1764); row("", ["cut, OFF", "1 ms", "1 ms+start .2", "1 ms+start .5", "start .2 only"], 15)
for i, n in enumerate(l.split(" ", 2)[2] for l in L if l.startswith("joint ")): d = J[i, :, 1:] - J[i, :, :1]; row(n, [f"{db(pk(d[:,f]).max()):.0f}/{db(pk(hp(d[:,f])).max()):.0f}" for f in range(5)], 15)
print("\nB. A BASS OVER A RINGING BASS, the two fades together: click above 2 kHz / thump 300 Hz-2 kHz, worst of 16"); Y = load("both").reshape(16, 2, 8, 2205); row("", ["OFF", "1 ms", "1+start .2", "1+start .5", "2 ms", "2+start .2", "2+start .5", "5 ms"], 12)
for q, n in enumerate(("the new one starts away from zero", "the new one starts softly")): row(n, [f"{db(pk(hp(Y[:,q,f])[:,435:675]).max()):.0f}/{db(pk(bp(Y[:,q,f])[:,435:675]).max()):.0f}" for f in range(8)], 12)
names = [l.split(" ", 2) for l in L if l.startswith("end ")]; F = [l for l in L if l.startswith("endfades|")][0].split("|")[1:]; F[-1] = "2, always"; Z = load("ends").reshape(len(names), 16, 10, 1764 + 2646); h = hp(Z); b = bp(Z); w = slice(1764 - 100, 1764 + 260)
print("\nC. ENDS, the sample runs out. 1. Click, dBFS above 2 kHz: worst of 16. 'own': 40 to 10 ms before the end. 'faded': how many of 16 the app's own rule touches"); row("", ["faded", "own"] + [short(f) for f in F], 10)
for i, n in enumerate(names): row(n[2], [n[1], f"{db(pk(h[i,:,0,100:1323]).max()):.0f}"] + [f"{db(pk(h[i,:,f,w]).max()):.0f}" for f in range(10)], 10)
print("\n2. Thump, 300 Hz to 2 kHz, worst"); row("", ["own"] + [short(f) for f in F], 10)
for i, n in enumerate(names): row(n[2], [f"{db(pk(b[i,:,0,100:1323]).max()):.0f}"] + [f"{db(pk(b[i,:,f,w]).max()):.0f}" for f in range(10)], 10)
print("\n3. What it costs: energy of the last 10 ms against OFF, dB (middle); '=': the same bits"); row("", [short(f) for f in F], 10)
for i, n in enumerate(names): row(n[2], ["=" if np.array_equal(Z[i,:,f], Z[i,:,0]) else f"{np.median(en(Z[i,:,f,1764-441:1764+60])-en(Z[i,:,0,1764-441:1764+60])):+.2f}" for f in range(10)], 10)
names = [l.split(" ", 2) for l in L if l.startswith("repeat ")]; Q = load("repeats").reshape(len(names), 4, 88200); tick = R * 2.5 / 170
print("\nD. E9x AND R. 1. What the cut leaves (on - the repeat alone) can't be seen in one figure, so: click above 2 kHz round every repeat, middle / worst, dBFS, and the loudest moment of the roll"); row("", ["OFF", "1 ms, PW.15", "1 ms, corrected", "2 ms, corrected"], 17)
for i, n in enumerate(names):
    at = [int(round(tick * (l * 6 + k))) for l in range(0, 60, 2) for k in range(int(n[1]), 12, int(n[1])) if k < 6 or n[2].find(" R ") >= 0]; hh = hp(Q[i]); v = []
    for f in range(4): c = db(np.array([pk(hh[f, t - 4:t + 220]) for t in at if t + 220 < 88200])); v.append(f"{np.median(c):.0f}/{c.max():.0f} {db(pk(Q[i,f])):+.1f}")
    row(n[2], v, 17)
A = load("attack").reshape(3, 16, 5, 3087); h = hp(A); a = P - 2
print("\nD2. A START BY MEANS THE APP HAS: VOL ENVELOPE on, ATTACK at its shortest. Click above 2 kHz, worst of 16 / the attack's energy above 2 kHz in 3 ms against OFF, middle"); row("", ["OFF", "ATK shortest", "ATK 1 ms", "ATK 2 ms", "START 0.5 str"], 15)
for i, n in enumerate(("bass, cut anywhere", "kick, trimmed tight", "break slice, cut on the hit")): row(n, [f"{db(pk(h[i,:,f,a:a+110]).max()):.0f}/{np.median(en(h[i,:,f,a:a+132])-en(h[i,:,0,a:a+132])):+.1f}" for f in range(5)], 15)
O = load("order"); n = len(O) // 15; O = O.reshape(3, 5, n); ln = tick * 6
print("\nD3. A SAMPLE'S OWN SLICES IN ORDER, each as long as its line: largest departure from the sample played whole, dBFS / its click above 2 kHz, at the seven joints"); row("", ["OFF", "1 ms", "ends 2 ms", "1 ms + ends"], 15)
for i, m in enumerate(("break", "bass", "pad")):
    v = []
    for f in range(1, 5): d = O[i, f] - O[i, 0]; e = hp(d); w2 = [slice(int(ln * k) - 120, int(ln * k) + 300) for k in range(1, 7)]; v.append(f"{db(max(pk(d[q]) for q in w2)):.0f}/{db(max(pk(e[q]) for q in w2)):.0f}")
    row(m, v, 15)
