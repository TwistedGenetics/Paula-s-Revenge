#!/usr/bin/env python3
"""PB-008, the fade under a replaced note (owner's brief, 31 Dec 2026, 11:46): measures what Tests/AntiClickLengthStudy.cpp wrote.

  python3 tools/dsplab/anticlick.py <dir>

Kept apart, as asked: the ENDING is the two sounds together minus the new note alone (what is left of the old sound), the INCOMING is
the new note alone. CLICK = the ending's peak above 2 kHz within 5 ms of the cut (4th-order Butterworth, causal), dB full scale, next to
what the old sound itself has there when nothing cuts it. Every figure is over 16 cut places in the wave: the worst, or the middle one."""
import sys, os
import numpy as np
from scipy import signal
D = sys.argv[1]; db = lambda x: 20 * np.log10(np.maximum(np.abs(x), 1e-7))
idx = [l.rstrip("\n") for l in open(os.path.join(D, "index.txt"))]
old, new, fades = ([l for l in idx if l.startswith(k + "|")][0].split("|")[1:] for k in ("old", "new", "fades"))
load = lambda n: np.fromfile(os.path.join(D, n + ".f32"), np.float32).astype(np.float64)
hp = lambda x, r: signal.sosfilt(signal.butter(4, 2000, "hp", fs=r, output="sos"), x)
ms = [0 if f == "OFF" else float(f.split()[0]) for f in fades]; cos = [f.endswith("cosine") for f in fades]
def pairs(name, r, no, nn, np_, ch, pre, win):
    x = load(name).reshape(no, np_, nn, 2 + len(fades), ch, win)
    if ch == 2: x = np.concatenate([x[:, :, :, :2].transpose(0, 1, 2, 4, 3, 5), x[:, :, :, 2:]], 3)   # (written new L, old L, new R, old R)
    res = {k: np.zeros((no, np_, nn, len(fades), ch)) for k in ("click", "own", "rise", "resid", "step", "slope", "masked", "energy", "rms3")}
    for a in range(no):
        for k in range(np_):
            for b in range(nn):
                for c in range(ch):
                    N, O, off = x[a, k, b, 0, c], x[a, k, b, 1, c], x[a, k, b, 2, c]
                    cut = pre + 1   # (where the old sound stops; CLEAN's own output filter rings for about 1 ms after it)
                    w = slice(max(0, cut - 4), min(win, cut + int(r * 0.005)))
                    own = np.max(np.abs(hp(O, r)[w])); nh = np.max(np.abs(hp(N, r)[w])); base = np.max(np.abs(off[cut: cut + int(r * 0.010)]))
                    for f in range(len(fades)):
                        C = x[a, k, b, 2 + f, c]; E = C - N
                        for key, v in (("click", np.max(np.abs(hp(E, r)[w]))), ("own", own), ("masked", nh), ("rise", np.max(np.abs(C[cut: cut + int(r * 0.010)])) / max(base, 1e-6)), ("step", abs(O[min(cut, win - 1)])), ("slope", abs(O[cut] - O[cut - 1]) if cut < win else 0)): res[key][a, k, b, f, c] = v
                        n3 = int(r * 0.003); res["rms3"][a, k, b, f, c] = np.sqrt(np.mean(C[cut:cut + n3] ** 2) + 1e-14) / np.sqrt(np.mean(off[cut:cut + n3] ** 2) + 1e-14)
                        E0 = x[a, k, 0, 2 + f, c] - x[a, k, 0, 0, c]; res["resid"][a, k, b, f, c] = np.max(np.abs(E - E0))
                        late = np.nonzero(np.abs(E) > 1e-3)[0]; res["energy"][a, k, b, f, c] = (late[-1] - cut + 1) / r * 1000 if len(late) else 0
    return res
P = {}
for l in idx:
    if l.startswith("pairs "): t = l.split(); P[t[1]] = pairs(t[1], *map(int, t[2:3]), *map(int, t[3:]))
row = lambda n, v, w=9: print(f"{n:34s}" + "".join(f"{q:>{w}}" for q in v))
R = P["pairs44"]; hd = [f.replace("straight", "str").replace("cosine", "cos") for f in fades]
print("44.1 kHz. 1. CLICK of the old sound's ending, dBFS above 2 kHz: the worst of 16 cut places. 'own': the old sound uncut"); row("old sound", ["own"] + hd)
for a, n in enumerate(old): row(n, [f"{db(R['own'][a].max()):.0f}"] + [f"{db(R['click'][a,:,:,f].max()):.0f}" for f in range(9)])
print("\n2. How often the ending is more than 6 dB above both the old sound's own and -60 dBFS (a click that can stand out), % of cut places"); row("old sound", hd)
for a, n in enumerate(old): row(n, [f"{100*np.mean((db(R['click'][a,:,0,f]) > db(R['own'][a,:,0,f]) + 6) & (db(R['click'][a,:,0,f]) > -60)):.0f}" for f in range(9)])
def low(a, k, b, f):   # 300 Hz to 2 kHz, the part a listener hears as a thump: the ending, the old sound's own and the new note's
    x = X44[a, k, b]; q = lambda y: np.max(np.abs(signal.sosfilt(BP, y)[430: 437 + 220])); return q(x[2 + f] - x[0]), q(x[1]), q(x[0])
X44 = load("pairs44").reshape(10, 16, 9, 11, 1764); BP = signal.butter(4, [300, 2000], "bp", fs=44100, output="sos")
print("\n2b. The same between 300 Hz and 2 kHz (a soft thump): the worst, dBFS; and under a kick, how often it stands out over both, %"); row("old sound", ["own"] + hd)
for a, n in enumerate(old[:6]):
    q = np.array([[low(a, k, 0, f) for f in range(9)] for k in range(16)]); row(n, [f"{db(q[:,0,1].max()):.0f}"] + [f"{db(q[:,f,0].max()):.0f}" for f in range(9)]); row("   stands out", [""] + [f"{100*np.mean((db(q[:,f,0]) > db(q[:,f,1]) + 6) & (q[:,f,0] > q[:,f,2])):.0f}" for f in range(9)])
print("\n3. ... and above the NEW note's own sound there as well (not covered by its attack), %, all bass and pad endings"); row("new note", hd)
for b, n in enumerate(new): row(n, [f"{100*np.mean((db(R['click'][:5,:,b,f]) > db(R['own'][:5,:,b,f]) + 6) & (db(R['click'][:5,:,b,f]) > db(R['masked'][:5,:,b,f]))):.0f}" for f in range(9)])
print("\n4. Loudest moment in the first 10 ms against OFF, dB: worst (middle)"); row("new note", hd, 13)
for b, n in enumerate(new): row(n, [f"{db(R['rise'][:,:,b,f]).max():+.1f} ({np.median(db(R['rise'][:,:,b,f])):+.2f})" for f in range(9)], 13)
print("\n5. ... by old sound"); row("old sound", hd, 13)
for a, n in enumerate(old): row(n, [f"{db(R['rise'][a,:,:,f]).max():+.1f} ({np.median(db(R['rise'][a,:,:,f])):+.2f})" for f in range(9)], 13)
print("\n5b. How often the loudest moment rises by more than 1 dB, % of cuts: drums as the new note / bass as the new note"); row("", hd); row("drums", [f"{100*np.mean(db(R['rise'][:,:,:7,f])>1):.0f}" for f in range(9)]); row("bass", [f"{100*np.mean(db(R['rise'][:,:,7:,f])>1):.0f}" for f in range(9)])
print("\n6. The new note's first 3 ms, level of the mix against OFF, dB: smallest / largest (a loss is the old sound working against it)"); row("new note", hd, 13)
for b, n in enumerate(new): row(n, [f"{db(R['rms3'][:,:,b,f]).min():+.1f}/{db(R['rms3'][:,:,b,f]).max():+.1f}" for f in range(9)], 13)
print("\n7. INCOMING. What the fade adds is the same whichever of the nine new notes is under it (largest difference), so the new note is untouched; and how long the old sound lasts after the cut, ms (above -60 dBFS)"); row("", hd); row("difference", [f"{R['resid'][...,f,:].max():.7f}" for f in range(9)], 11); row("longest", [f"{R['energy'][...,f,:].max():.2f}" for f in range(9)])
print("\n8. OFF: does a cut near zero click? bass and pad, by how far from zero the old sound was at the cut"); st, sl, ck = (R[k][:5,:,0,0,0].ravel() for k in ("step", "slope", "click"))
for lo, hi in ((0, .01), (.01, .03), (.03, .1), (.1, .3), (.3, 1)): m = (st >= lo) & (st < hi); print(f"   {lo:.2f} to {hi:.2f} of full scale: {m.sum():3d} cuts, click {db(ck[m]).min():.0f} to {db(ck[m]).max():.0f} dBFS" if m.any() else f"   {lo:.2f} to {hi:.2f}: none")
for a, n in enumerate(old[:5]): m = R['step'][a,:,0,0,0] < .03; print(f"   {n}: cut within 0.03 of zero {m.sum()} times" + (f", loudest click {db(R['click'][a,m,0,0,0]).max():.0f} dBFS" if m.any() else ""))
S = P["stereo44"]; z = S['step'][:,:,0,0,:]; one = (z.min(-1) < .05) & (z.max(-1) > .15); print(f"\n9. STEREO, the right a quarter cycle late: in {one.sum()} of {one.size} cuts one side was within 0.05 of zero while the other wasn't. The other side's click there: OFF {db(S['click'][:,:,0,0,:].max(-1)[one]).max():.0f}, 0.5 cos {db(S['click'][:,:,0,4,:].max(-1)[one]).max():.0f}, 1 cos {db(S['click'][:,:,0,6,:].max(-1)[one]).max():.0f} dBFS")
print("\n10. Other rates: worst click of the three basses, dBFS"); row("", hd)
for n in ("pairs44", "pairs48", "pairs96"): row(n[5:] + " kHz", [f"{db(P[n]['click'][:3,:,:3,f]).max():.0f}" for f in range(9)])
print("\n11. The incoming note's own start, dBFS above 2 kHz within 1 ms (nothing under it): no fade of the OLD note can change it")
x = load("pairs44").reshape(10, 16, 9, 11, 1764)
for b, n in enumerate(new): print(f"   {n:32s} {db(np.max(np.abs(hp(x[0,0,b,0],44100)[437:490]))):.0f}")
def runs(kind, f):
    x = load(f); at = 0; out = []
    for l in idx:
        if l.startswith(kind + " "):
            t = l.split(" ", 4); n = int(t[2]); cnt = {"ears": 5, "lab": 3}.get(kind, 9); out.append((t[4], int(t[3]), x[at:at + cnt * n].reshape(cnt, n))); at += cnt * n
    return out
print("\n12. Ways a note is interrupted (sub 55 Hz with a soft start). Loudest above 2 kHz anywhere, dBFS: the click"); row("", hd)
for n, k, y in runs("case", "cases"): print(f"{n}"); row("", [f"{db(np.max(np.abs(hp(y[f],44100)[2000:]))):.0f}" for f in range(9)])
print("\n12b. Repeats inside a line (E9x, R) with the study's switch that fades them too: loudest above 2 kHz, dBFS / loudest moment against OFF, dB"); row("", hd, 11)
for n, k, y in runs("again", "again"): row(n, [f"{db(np.max(np.abs(hp(y[f],44100)[2000:]))):.0f}/{db(np.max(np.abs(y[f]))/np.max(np.abs(y[0]))):+.1f}" for f in range(9)], 11)
print("\n12c. The Drum Lab's rolls by the song's own setting: OFF, 1 MS, 2 MS")
for n, k, y in runs("lab", "lab"): row(n, [f"{db(np.max(np.abs(hp(q,44100)[2000:]))):.0f}/{db(np.max(np.abs(q))/np.max(np.abs(y[0]))):+.1f}" for q in y], 11)
print("\n13. Rolls. Loudest moment against OFF, dB, and fades at once"); row("", hd)
for n, k, y in runs("roll", "rolls"): row(n[:33], [f"{db(np.max(np.abs(y[f]))/np.max(np.abs(y[0]))):+.1f}" for f in range(9)]); 
print("\n14. The listening files: loudest moment, dBFS / loudness against OFF, dB")
for n, k, y in runs("ears", "ears"): row(n, [f"{db(np.max(np.abs(q))):.1f}/{db(np.sqrt(np.mean(q**2)/np.mean(y[0]**2))):+.2f}" for q in y], 13)
print("\n15. Buffers of 64, 128 and 1024 against 256, largest difference: " + "; ".join(l[8:].replace("|", " ") for l in idx if l.startswith("buffers")))
print("\n16. WHERE EACH LENGTH FAILS. Per old and new sound: thump or click left that stands out over the new note and the old one's own, % of cuts / loudest moment against OFF, worst dB")
fi = [f for f, n in enumerate(hd) if n in ("OFF", "0.5 cos", "1 cos", "2 cos")]; print(f"{'old -> new':46s}" + "".join(f"{hd[f]:>13s}" for f in fi))
for a, b in ((1, 7), (0, 7), (2, 7), (3, 8), (4, 7), (1, 4), (1, 3), (5, 0), (6, 2), (9, 6), (1, 0), (1, 1), (4, 1), (3, 6)):
    cells = []
    for f in fi:
        bad = 0
        for k in range(16):
            e, o, n = low(a, k, b, f); c, w, m = (R[q][a, k, b, f, 0] for q in ("click", "own", "masked")); bad += (db(e) > max(db(o) + 6, db(n), -50)) or (db(c) > max(db(w) + 6, db(m), -60))
        cells.append(f"{100 * bad / 16:.0f} / {db(R['rise'][a, :, b, f]).max():+.1f}")
    print(f"{old[a] + ' -> ' + new[b]:46s}" + "".join(f"{c:>13s}" for c in cells))
