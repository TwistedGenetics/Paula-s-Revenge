#!/usr/bin/env python3
"""Paula's Revenge - the DSP laboratory's independent analysis (docs/engineering/DSP_LAB.md).

Reads what Tests/DspLab.cpp (prv_dsp_lab) wrote and measures it with NumPy/SciPy - independently of the C++ code.

  python3 tools/dsplab/dsplab.py calibrate                 the analysis checks itself on signals with known answers
  python3 tools/dsplab/dsplab.py analyze <lab-dir> <out>   results.json + REPORT.md from a lab run
  python3 tools/dsplab/dsplab.py compare <before> <after>  what changed between two analyses (results.json)
  python3 tools/dsplab/dsplab.py gate <prv_dsp_lab> <dir>  the regression gate: fixed items stay fixed (ctest lab.gate)

Conventions: amplitudes are peak amplitudes of sinusoids (dBFS: 0 dB = a full-scale sine's peak 1.0); spectra are
one-sided, window-corrected for coherent gain (amplitude) or for equivalent noise bandwidth (power). Exit status 1 if
a calibration fails or a lab check fails its tolerance.
"""
import json, math, os, sys
import numpy as np
from scipy import signal

# ---------------------------------------------------------------- spectral primitives (calibrated below)
def window(n, kind="kaiser20"):
    if kind == "kaiser20": return signal.windows.kaiser(n, 20.0, sym=False)
    if kind == "flattop":  return signal.windows.flattop(n, sym=False)
    if kind == "hann":     return signal.windows.hann(n, sym=False)
    raise ValueError(kind)

def amp_spectrum(x, sr, kind="kaiser20"):
    """One-sided amplitude spectrum, scaled so a sine of peak A at a bin centre reads A."""
    w = window(len(x), kind)
    X = np.fft.rfft(x * w)
    a = np.abs(X) * 2.0 / np.sum(w)
    a[0] *= 0.5
    if len(x) % 2 == 0: a[-1] *= 0.5
    return np.fft.rfftfreq(len(x), 1.0 / sr), a

def power_spectrum(x, sr, kind="kaiser20"):
    """One-sided power spectrum whose sum over bins equals the mean square of x (Parseval, window ENBW-corrected)."""
    w = window(len(x), kind)
    X = np.fft.rfft(x * w)
    p = (np.abs(X) ** 2) / (np.sum(w ** 2) * len(x))
    p[1:-1 if len(x) % 2 == 0 else None] *= 2.0
    return np.fft.rfftfreq(len(x), 1.0 / sr), p

def enbw_bins(kind, n=65536):
    w = window(n, kind)
    return n * np.sum(w ** 2) / np.sum(w) ** 2

def db(x, floor=1e-30): return 10.0 * math.log10(max(x, floor))

def harmonic_split(f, p, f0, lo=20.0, hi=20000.0, halfwidth_hz=None):
    """Energy in [lo, hi] split into harmonics of f0 (within +/- halfwidth) and everything else."""
    df = f[1] - f[0]
    hw = halfwidth_hz if halfwidth_hz is not None else max(8 * df, 0.02 * f0)
    band = (f >= lo) & (f <= hi)
    k = np.round(f / f0)
    near = (k >= 1) & (np.abs(f - k * f0) <= hw)
    return float(np.sum(p[band & near])), float(np.sum(p[band & ~near])), float(np.sum(p[band]))

# ---------------------------------------------------------------- calibration: known answers
def calibrate(verbose=True):
    fails, rows = 0, []
    def check(name, got, want, tol):
        nonlocal fails
        ok = abs(got - want) <= tol
        fails += 0 if ok else 1
        rows.append(dict(check=name, got=got, want=want, tol=tol, ok=ok))
        if verbose: print(f"{'ok  ' if ok else 'FAIL'} {name}: {got:.6g} (want {want:.6g} +/- {tol:g})")
    sr, n = 48000, 48000
    t = np.arange(n) / sr
    # 1. amplitude: a -6.0206 dBFS sine (peak 0.5), on a bin and between bins (flat-top: scalloping < 0.01 dB)
    for f0 in (1000.0, 1000.5, 997.3):
        f, a = amp_spectrum(0.5 * np.sin(2 * np.pi * f0 * t), sr, "flattop")
        check(f"flattop amplitude at {f0} Hz (dB)", 20 * math.log10(a.max()), 20 * math.log10(0.5), 0.01)
    # 2. Parseval with the kaiser window: power sum == mean square (white noise and a sine)
    rng = np.random.default_rng(1)
    x = rng.standard_normal(n) * 0.1
    f, p = power_spectrum(x, sr)
    check("noise power sum / mean square", p.sum() / np.mean(x ** 2), 1.0, 0.02)
    x = 0.3 * np.sin(2 * np.pi * 440 * t)
    f, p = power_spectrum(x, sr)
    check("sine power sum / mean square", p.sum() / np.mean(x ** 2), 1.0, 0.001)
    # 3. equivalent noise bandwidth of the windows against the published values (Hann 1.5 bins, flat-top ~3.77)
    check("Hann ENBW (bins)", enbw_bins("hann"), 1.5, 0.001)
    check("flat-top ENBW (bins)", enbw_bins("flattop"), 3.77, 0.02)
    # 4. DC and Nyquist bins: a DC of 0.25 reads 0.25; an alternating +/-0.25 reads 0.25 at Nyquist
    f, a = amp_spectrum(np.full(n, 0.25), sr, "flattop"); check("DC amplitude", a[0], 0.25, 1e-4)
    f, a = amp_spectrum(0.25 * (-1.0) ** np.arange(n), sr, "flattop"); check("Nyquist amplitude", a[-1], 0.25, 1e-4)
    # 5. dynamic range of the analysis window: a -120 dB tone 2 kHz from a 0 dB tone is found within 1 dB
    x = np.sin(2 * np.pi * 1000 * t) + 1e-6 * np.sin(2 * np.pi * 3000.5 * t)
    f, a = amp_spectrum(x, sr, "kaiser20")
    i = np.argmin(np.abs(f - 3000.5)); check("-120 dB tone beside a 0 dB tone (dB)", 20 * math.log10(a[i - 3:i + 4].max()), -120, 1.0)
    # 6. the alias method: a naive saw (aliases) vs a band-limited saw (none) at 48 kHz, each against 384 kHz
    def saw(sr_, f0, naive):
        tt = np.arange(int(sr_ * 0.5)) / sr_
        if naive: return 2 * ((f0 * tt) % 1.0) - 1
        k = np.arange(1, int((sr_ / 2) / f0) + 1)
        return -(2 / np.pi) * np.sum(np.sin(2 * np.pi * np.outer(k, f0 * tt)) / k[:, None] * ((-1.0) ** k)[:, None], axis=0)
    f0 = 1244.5
    res = {}
    for naive in (True, False):
        nh = {}
        for r in (48000, 384000):
            x = saw(r, f0, naive)
            f, p = power_spectrum(x, r)
            h, o, tot = harmonic_split(f, p, f0)
            nh[r] = o / tot
        res[naive] = db(nh[48000]) , db(nh[384000])
    if verbose: print(f"     naive saw non-harmonic share 48k {res[True][0]:.1f} dB, 384k {res[True][1]:.1f} dB; band-limited 48k {res[False][0]:.1f} dB")
    check("naive saw shows aliasing at 48 kHz (dB above -40)", 1.0 if res[True][0] > -40 else 0.0, 1.0, 0)
    check("band-limited saw shows none (below -120 dB)", 1.0 if res[False][0] < -120 else 0.0, 1.0, 0)
    # a naive (discontinuous) saw's folded power falls ~6 dB per doubling of the rate (its harmonics fall 6 dB/octave):
    # 48 -> 384 kHz is three doublings, ~18 dB. So a higher rate is NOT an alias-free reference for discontinuous
    # signals (PR-QA-001); the lab reports the convergence between the top two rates with every result.
    check("naive saw: 48 -> 384 kHz improvement (dB, theory ~18)", res[True][0] - res[True][1], 18.0, 3.0)
    return fails, rows

# ---------------------------------------------------------------- analysis of a lab run
def load_json(d, name):
    p = os.path.join(d, name)
    return json.load(open(p)) if os.path.exists(p) else None

def analyze_oversample(d):
    o = load_json(d, "oversample.json")
    if o is None: return None
    h = np.fromfile(os.path.join(d, "os4_taps.f32"), dtype=np.float32).astype(np.float64)
    hi_sr = 4 * 48000.0
    w, H = signal.freqz(h, worN=1 << 16, fs=hi_sr)
    mag = 20 * np.log10(np.maximum(np.abs(H), 1e-20))
    pb = mag[w <= 20000]
    res = dict(taps=len(h), dc_gain_db=float(mag[0]), passband_ripple_db_0_20k=float(pb.max() - pb.min()),
               gain_at_20k_db=float(np.interp(20000, w, mag)), gain_at_22k_db=float(np.interp(22000, w, mag)),
               gain_at_24k_nyquist_db=float(np.interp(24000, w, mag)),
               worst_alias_into_0_20k_db=float(mag[(w >= 28000)].max()),   # what lands back in 0-20k after decimating to 48k
               stopband_min_atten_above_28k_db=float(-mag[w >= 28000].max()),
               **{f"atten_at_{k}k_db": float(-np.interp(k * 1000, w, mag)) for k in (26, 28, 30, 32, 36, 40)},
               group_delay_high_rate=float(np.sum(h * np.arange(len(h))) / np.sum(h)))
    res["group_delay_out_samples_48k"] = res["group_delay_high_rate"] / 4
    for name in ("os4_roundtrip_impulse", "os2_roundtrip_impulse"):
        y = np.fromfile(os.path.join(d, name + ".f32"), dtype=np.float32).astype(np.float64)
        # delay: the peak of the impulse response, refined by the group delay at 1 kHz
        ww, Y = signal.freqz(y, worN=4096, fs=48000)
        gd = -np.gradient(np.unwrap(np.angle(Y)), 2 * np.pi * ww / 48000)
        res[name + "_peak_at"] = int(np.argmax(np.abs(y)))
        res[name + "_group_delay_1k"] = float(np.interp(1000, ww, gd))
        res[name + "_gain_1k_db"] = float(20 * np.log10(np.interp(1000, ww, np.abs(Y))))
    res["os2_declared_kLatency"] = o.get("os2_declared_kLatency")
    return res

def spectra_analysis(d):
    path = os.path.join(d, "spectra.jsonl")
    if not os.path.exists(path): return None
    runs = [json.loads(l) for l in open(path) if l.strip()]
    out = {}
    for r in runs:
        x = np.fromfile(os.path.join(d, r["file"]), dtype=np.float32).astype(np.float64)
        n = int(r["frames"]); L, R = x[:n], x[n:]
        out.setdefault((r["synth"], int(r["note"])), {})[int(r["rate"])] = (L, R)
    rows = []
    for (synth, note), byrate in sorted(out.items()):
        nominal = 440.0 * 2 ** ((note - 69) / 12)
        ref_rate = max(byrate)
        # the fundamental: the octave of the note that puts most energy on harmonics in the reference render
        fr, pr = power_spectrum(byrate[ref_rate][0], ref_rate)
        # (a lower octave always "captures" at least as much - every harmonic of f0 is one of f0/2 - so take the
        # HIGHEST octave whose harmonic share is within 0.5 % of the best)
        cands = [nominal * 2.0 ** m for m in range(-3, 4)]
        share = {c: harmonic_split(fr, pr, c)[0] / max(harmonic_split(fr, pr, c)[2], 1e-30) for c in cands}
        top = max(share.values())
        f0 = max(c for c in cands if share[c] >= top - 0.005)
        per = {}
        for rate, (L, R) in sorted(byrate.items()):
            ch = {}
            for name, x in (("L", L), ("R", R)):
                f, p = power_spectrum(x, rate)
                h, o, tot = harmonic_split(f, p, f0)
                ch[name] = dict(total_db=db(tot), harmonic_db=db(h), nonharmonic_db=db(o), nonharmonic_share_db=db(o / tot) if tot > 0 else None,
                                dc=float(np.mean(x)), peak=float(np.max(np.abs(x))))
            per[rate] = ch
        ref = per[ref_rate]
        for rate in per:
            for c in ("L", "R"):
                e = per[rate][c]; r0 = ref[c]
                # excess non-harmonic in-band energy over the reference rate (power difference, relative to the total)
                tot = 10 ** (e["total_db"] / 10)
                excess = max(0.0, 10 ** (e["nonharmonic_db"] / 10) - 10 ** (r0["nonharmonic_db"] / 10))
                e["alias_estimate_dbc"] = db(excess / tot) if tot > 0 and excess > 0 else -200.0
        conv = None
        rates = sorted(per)
        if len(rates) >= 2:
            a, b = rates[-2], rates[-1]
            conv = abs(per[a]["L"]["nonharmonic_db"] - per[b]["L"]["nonharmonic_db"])
        rows.append(dict(synth=synth, note=note, f0=f0, reference_rate=ref_rate, convergence_db_last_two_rates=conv,
                         rates={str(k): v for k, v in per.items()}))
    return rows

def analyze(d, outdir):
    os.makedirs(outdir, exist_ok=True)
    res = dict(build=load_json(d, "build.json"))
    cal_fails, cal_rows = calibrate(verbose=False)
    res["calibration"] = dict(failures=cal_fails, checks=cal_rows)
    res["oversample"] = analyze_oversample(d)
    res["latency"] = load_json(d, "latency.json")
    res["rt"] = load_json(d, "rt.json")
    res["numeric"] = load_json(d, "numeric.json")
    res["blocks"] = load_json(d, "blocks.json")
    res["events"] = load_json(d, "events.json")
    res["spectra"] = spectra_analysis(d)
    json.dump(res, open(os.path.join(outdir, "results.json"), "w"), indent=1, default=float)
    write_report(res, os.path.join(outdir, "REPORT.md"))
    return res

def write_report(res, path):
    L = ["# DSP lab report", ""]
    b = res.get("build") or {}
    L.append("Build: " + ", ".join(f"{k} {v}" for k, v in b.items()) + "  ")
    c = res["calibration"]; L += [f"Analysis self-calibration: **{len(c['checks']) - c['failures']} / {len(c['checks'])} checks pass**.", ""]
    o = res.get("oversample")
    if o:
        L += ["## Oversampling filters", "", "| measure | value |", "|---|---|"] + [f"| {k} | {v:.4g} |" if isinstance(v, float) else f"| {k} | {v} |" for k, v in o.items()] + [""]
    lat = res.get("latency")
    if lat:
        L += ["## Effect latency (impulse at defaults; dry = MIX 0)", "", "| effect | reported | dry path delay | default peak at | mismatch |", "|---|---|---|---|---|"]
        for r in lat:
            mis = r["has_mix"] and r["dry_peak_offset"] != r["reported_latency"]
            L.append(f"| {r['effect']} | {r['reported_latency']} | {r['dry_peak_offset'] if r['has_mix'] else 'n/a'} | {r['default_peak_offset']} | {'**YES**' if mis else ''} |")
        L.append("")
    rt = res.get("rt")
    if rt:
        L += ["## Real-time: allocations and block times (128 samples at 48 kHz, deadline 2667 us)", "",
              "| kind | name | allocs first 50 blocks | allocs in 1500 steady blocks | allocs on a settings change | p50 us | p99 us | p99.9 us | max us |", "|---|---|---|---|---|---|---|---|---|"]
        for r in rt:
            L.append(f"| {r['kind']} | {r['name']} | {r['alloc_first_blocks']} | {r['alloc_steady']} | {r['alloc_param_edit']} | {r['p50_us']:.1f} | {r['p99_us']:.1f} | {r['p999_us']:.1f} | {r['max_us']:.1f} |")
        L.append("")
    nu = res.get("numeric")
    if nu:
        L += ["## Numerical safety (one bad input sample into each effect)", "", "| effect | NaN | Inf | 1e30 | denormals |", "|---|---|---|---|---|"]
        by = {}
        for r in nu: by.setdefault(r["effect"], {})[r["input"]] = r
        cell = lambda r: "ok" if r["nonfinite_samples"] == 0 else (f"{r['nonfinite_samples']} bad, recovers" if r["recovered"] else f"**{r['nonfinite_samples']} bad, never recovers**")
        for e, k in by.items(): L.append(f"| {e} | {cell(k['nan'])} | {cell(k['inf'])} | {cell(k['huge'])} | {cell(k['denormal'])} |")
        L.append("")
    bl = res.get("blocks")
    if bl is not None:
        diff = [r for r in bl if r["max_abs_diff_vs_512"] > 0]
        L += ["## Block-size consistency (1, 7, 64, 480 vs 512)", "", f"{len(bl)} comparisons; {len(diff)} differ." , ""]
        for r in diff: L.append(f"- {r['synth']} block {r['block']}: max |diff| {r['max_abs_diff_vs_512']:.3g} from sample {r['first_diff_sample']}")
        L.append("")
    ev = res.get("events")
    if ev:
        L += ["## Dense MIDI (N note-ons and N note-offs in one block, then 4 s)", "", "| synth | N | allocations | level after 4 s | stuck |", "|---|---|---|---|---|"]
        # stuck: still sounding after 4 s at more than 10x the level the same synth has after the small (N = 64) control
        ctrl = {r["synth"]: r["peak_after_4s"] for r in ev if r["events_each_way"] == 64}
        for r in ev:
            r["stuck"] = bool(r["peak_after_4s"] > max(1e-4, 10 * ctrl.get(r["synth"], 0.0)))
            L.append(f"| {r['synth']} | {r['events_each_way']} | {r['allocations_in_dense_block']} | {r['peak_after_4s']:.3g} | {'**YES**' if r['stuck'] else ''} |")
        L.append("")
    sp = res.get("spectra")
    if sp:
        L += ["## Held notes: non-harmonic energy in 20 Hz-20 kHz, and the excess over the highest rate (alias estimate)", "",
              "Alias estimate = in-band non-harmonic power above the 384 kHz render's, relative to the total (dBc; left channel). "
              "Convergence = change in non-harmonic level between the two highest rates (small = the reference is converged). "
              "Non-harmonic energy also includes legitimate content (detune, chorus, noise, modulation): only the excess over the reference is attributed to aliasing.", "",
              "**Reading:** a row is *classifiable* when the estimate falls (or stays) as the rate rises and the top two rates agree within 3 dB; "
              "otherwise the default patch's modulation/detune/noise dominates and the row needs a static patch (G4) before any conclusion. "
              "This table is a first baseline of default patches, not a verdict.", "",
              "| synth | note | f0 Hz | 44.1k | 48k | 96k | 192k | convergence dB | classifiable |", "|---|---|---|---|---|---|---|---|---|"]
        for r in sp:
            g = lambda rate: r["rates"].get(str(rate), {}).get("L", {}).get("alias_estimate_dbc")
            fmt = lambda v: "—" if v is None else ("< -120" if v < -120 else f"{v:.1f}")
            seq = [g(x) for x in (48000, 96000, 192000) if g(x) is not None]
            mono = all(b <= a + 3.0 for a, b in zip(seq, seq[1:]))
            r["classifiable"] = bool(mono and (r["convergence_db_last_two_rates"] or 0) < 3.0)
            L.append(f"| {r['synth']} | {r['note']} | {r['f0']:.1f} | {fmt(g(44100))} | {fmt(g(48000))} | {fmt(g(96000))} | {fmt(g(192000))} | {r['convergence_db_last_two_rates']:.2f} | {'yes' if r['classifiable'] else 'no'} |")
        L.append("")
    open(path, "w").write("\n".join(L))

def compare(a, b):
    A, B = json.load(open(a)), json.load(open(b))
    print("calibration:", A["calibration"]["failures"], "->", B["calibration"]["failures"], "failures")
    for key in ("rt", "events", "numeric", "latency"):
        if A.get(key) is None or B.get(key) is None: continue
        ka = {json.dumps({k: v for k, v in r.items() if isinstance(v, str)}): r for r in A[key]}
        for r in B[key]:
            k = json.dumps({x: v for x, v in r.items() if isinstance(v, str)})
            if k in ka:
                diffs = {f: (ka[k][f], r[f]) for f in r if not isinstance(r[f], str) and ka[k].get(f) != r[f] and not f.endswith("_us") and f != "render_ms"}
                if diffs: print(key, k, diffs)

# ---------------------------------------------------------------- the regression gate (ctest lab.gate)
# What has been fixed stays fixed: runs the harness's fast modes and checks them. Each check names the register item.
GATE_MODES = ("rt", "events", "blocks", "latency")
def gate(lab_bin, d):
    import subprocess
    for m in GATE_MODES:
        r = subprocess.run([lab_bin, m, d], capture_output=True, text=True)
        if r.returncode != 0: print(r.stdout, r.stderr); print(f"FAIL harness mode {m} exit {r.returncode}"); return 1
    fails = []
    for r in load_json(d, "rt.json"):
        if r["alloc_steady"] != 0: fails.append(f"PR-AUD-010: {r['kind']} {r['name']} allocates in steady state ({r['alloc_steady']})")
        # (PR-AUD-007 lazy FIR taps, PR-AUD-029 granular / chord tables, NEW-008: nothing built on first use on the audio thread)
        if r["alloc_first_blocks"] != 0: fails.append(f"PR-AUD-007 / PR-AUD-029: {r['kind']} {r['name']} allocates in its first blocks ({r['alloc_first_blocks']})")
        if r["alloc_param_edit"] != 0: fails.append(f"NEW-001: {r['kind']} {r['name']} allocates on a settings change ({r['alloc_param_edit']})")
        if r.get("free_automation", 0) != 0: fails.append(f"PR-AUD-027: {r['kind']} {r['name']} frees memory when automated ({r['free_automation']})")
        # (NEW-004: no retired Helix table freed on the audio thread - collectGarbage no longer called from HelixSynth)
        if r.get("alloc_automation", 0) != 0: fails.append(f"PR-AUD-027: {r['kind']} {r['name']} allocates when automated ({r['alloc_automation']})")
    ev = load_json(d, "events.json")
    ctrl = {r["synth"]: r["peak_after_4s"] for r in ev if r["events_each_way"] == 64}
    for r in ev:
        if r["allocations_in_dense_block"] != 0: fails.append(f"PR-AUD-010 / PR-AUD-006 (allocation-free stable sort): {r['synth']} allocates in a dense block ({r['allocations_in_dense_block']})")
        if r["peak_after_4s"] > max(1e-4, 10 * ctrl.get(r["synth"], 0.0)): fails.append(f"PR-AUD-010: {r['synth']} stuck notes after {r['events_each_way']} events")
    for r in load_json(d, "blocks.json"):
        if r["max_abs_diff_vs_512"] != 0: fails.append(f"block consistency: {r['synth']} block {r['block']} differs by {r['max_abs_diff_vs_512']}")
    known = set(KNOWN_LATENCY_GAPS)
    for r in load_json(d, "latency.json"):
        if r["has_mix"] and r["dry_peak_offset"] != r["reported_latency"] and r["effect"] not in known:
            fails.append(f"latency: {r['effect']} dry path at {r['dry_peak_offset']}, reports {r['reported_latency']}")
    for f in fails: print("FAIL", f)
    print(f"lab gate: {len(fails)} failures ({', '.join(GATE_MODES)})")
    return 1 if fails else 0

# effects whose latency report is still open in the register (remove an entry when its fix lands: the gate then holds it)
KNOWN_LATENCY_GAPS = []   # (PHAT_CRUSHER: fixed, PR-AUD-012 - the gate now holds it)

if __name__ == "__main__":
    if len(sys.argv) >= 2 and sys.argv[1] == "calibrate":
        f, _ = calibrate(); print("calibration failures:", f); sys.exit(1 if f else 0)
    if len(sys.argv) >= 4 and sys.argv[1] == "analyze":
        r = analyze(sys.argv[2], sys.argv[3]); sys.exit(1 if r["calibration"]["failures"] else 0)
    if len(sys.argv) >= 4 and sys.argv[1] == "gate":
        sys.exit(gate(sys.argv[2], sys.argv[3]))
    if len(sys.argv) >= 4 and sys.argv[1] == "compare":
        compare(sys.argv[2], sys.argv[3]); sys.exit(0)
    print(__doc__); sys.exit(2)
