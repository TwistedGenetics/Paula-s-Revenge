#!/usr/bin/env python3
"""Waveform comparisons for prv_slice_onset_study (checkpoint 8, review s5).

    python3 tools/slice_study_plot.py <outDir>

Reads <outDir>/slice_onsets.csv and <outDir>/break_<name>.wav (both written by `prv_slice_onset_study <outDir>`) and writes
<outDir>/slice_<name>.png: for each break, the three hits (sensitivity 0.5) where detectSlices alone and detect + refine
differ most, 25 ms either side of the true onset, with the true onset, detectSlices' point and refine's point marked.
"""
import csv
import sys
import wave

import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
import numpy as np


def load(path):
    with wave.open(path) as w:
        x = np.frombuffer(w.readframes(w.getnframes()), dtype=np.int16).astype(np.float64) / 32768.0
        rate = w.getframerate()
        if w.getnchannels() == 2:
            x = 0.5 * (x[0::2] + x[1::2])
    return x, rate


def main(out):
    rows = [r for r in csv.DictReader(open(f"{out}/slice_onsets.csv")) if r["sensitivity"] == "0.5"]
    plt.rcParams.update({"font.size": 14, "axes.titlesize": 15, "figure.facecolor": "white", "axes.facecolor": "white"})
    for name in sorted({r["break"] for r in rows}):
        x, rate = load(f"{out}/break_{name}.wav")
        hits = [r for r in rows if r["break"] == name and int(r["detect"]) >= 0 and int(r["refine"]) >= 0]
        hits.sort(key=lambda r: -abs(int(r["detect"]) - int(r["refine"])))
        hits = hits[:3]
        if not hits:
            continue
        fig, axes = plt.subplots(1, len(hits), figsize=(6 * len(hits), 4.6), squeeze=False)
        for ax, r in zip(axes[0], hits):
            t = int(r["truth"])
            a, b = max(0, t - int(0.025 * rate)), min(len(x), t + int(0.025 * rate))
            ms = (np.arange(a, b) - t) * 1000.0 / rate
            ax.plot(ms, x[a:b], color="#1A1A1A", linewidth=1.0)
            ax.axvline(0.0, color="#000000", linestyle="--", linewidth=2.0, label="true onset")
            ax.axvline(float(r["detect_err_ms"]), color="#D55E00", linewidth=2.5, label=f"detectSlices {float(r['detect_err_ms']):+.1f} ms")
            ax.axvline(float(r["refine_err_ms"]), color="#0072B2", linewidth=2.5, linestyle="-.", label=f"+ refine {float(r['refine_err_ms']):+.1f} ms")
            ax.set_xlabel("ms from the true onset")
            ax.set_title(f"{name}, hit {r['hit']}")
            ax.legend(loc="lower left", fontsize=12, framealpha=1.0)
            ax.grid(True, color="#DDDDDD")
        fig.suptitle(f"Slice points, break '{name}' (sensitivity 0.5): the three hits where the methods differ most", fontsize=15)
        fig.tight_layout()
        fig.savefig(f"{out}/slice_{name}.png", dpi=90)
        plt.close(fig)


if __name__ == "__main__":
    main(sys.argv[1])
