#!/usr/bin/env python3
"""Paula's Revenge - PR-AUD-001 stage 1: every `withLock` site in Source/ sorted by what it touches (checkpoint 9).

Reads the same bodies as tools/lock_audit.py and puts each site in the edit categories the architecture's versions are
built from (PR_AUD_001_ARCHITECTURE.md s7.2): pattern, instrument, sample, mixer, automation, structure, replacement,
plus player (drives the player: notes, stop, play, options), devices (MIDI / CV out, hosted plug-ins), read-only (a save,
an export or a copy taken under the lock) and other.

Mechanical: it matches names in the code, it does not prove a write. A site that names several kinds of data is listed
under every one it names ("touches") and counted once under the first of PRIORITY ("primary"). The list is for a person to
read; the per-site table is the audit's working sheet.

    python3 tools/lock_categories.py [--root DIR] [--md FILE]
"""
import argparse
import collections
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from lock_audit import WITHLOCK, body_from   # noqa: E402

CATEGORIES = [
    ("replacement", r"\breplaceSong\b|\bexchangeSong\b|std::swap\s*\(\s*(\w+\.)*song\s*,|\bsong\s*=\s*std::move|\bsetSong\s*\("),
    ("sample",      r"\.data\b(?!\s*\(\))|\bdataR\b|\bloopStart\b|\bloopLength\b|\bstretch\w*|\bslices?\b|\bsampleRate\b"),
    ("pattern",     r"\bblocks\s*\[|\bblock\s*\(|\.at\s*\(|\bCell\b|\bcells?\b|\blines\b"),
    ("instrument",  r"\binstruments\s*\[|\bInstrument\b|\bin\.\w+\s*=|\binst\.\w+\s*=|\binst\s*\(\)|\btable\b|\bbuiltin\w*|\bsetBuiltin\w*|\bromWithTone\b"),
    ("mixer",       r"\bmixer\b|\bChannelEq\b|\beq\s*\(\)|\.slot\s*\(|\binserts?\b|\bsends?\b|\btrackPan\b|\bcur\s*\(\)\.(p|route|steps)\b|\bvintage\b"),
    ("automation",  r"\bautomation\b|\blanes?\b|\bautoLane\w*|\benvelopes?\b|\bAutoPoint\b|\bl(\.|->)(points|shape)\b"),
    ("structure",   r"\bsequence\b|\bsections\b|\bnumTracks\b|\btempo\b|\bspeed\b|\bgroove\w*|\bsong\.name\b|\btrackNames?\b|\bchords?\b|\bphrases?\b|\bcvSources\b|\bnotes\b|\bcvFullScale\b|\bcvDelayMs\b|\bcombinePositions\b|\bswapBlockNumbers\b|\bblocks\.(push_back|erase|insert)"),
    ("player",      r"\bplayer\b|\bpl\.\w+\s*\(|\bjam\w*|\bradio\b|\brecorder\b"),
    ("devices",     r"\bmidiAt\b|\bcvAt\b|\bsendNow\b|\ballNotesOff\b|\bpluginHost\b|\binstance\s*\(|\bmidiOut\w*|\bcvOut\w*"),
    ("read-only",   r"\bsave\w*\s*\(|\bexport\w*\s*\(|\bwriteSong\b|\bcopy\w*\s*=\s*(\w+\.)*song\b|=\s*(\w+\.)*song\s*;|\bcopy\s*=\s*inst\s*\(\)"),
]
PRIORITY = [c for c, _ in CATEGORIES]


def classify(body):
    code = re.sub(r"//[^\n]*", "", body)
    code = re.sub(r'"(\\.|[^"\\])*"', '""', code)   # (string literals: undo labels name things too)
    touched = [c for c, pat in CATEGORIES if re.search(pat, code)]
    primary = next((c for c in PRIORITY if c in touched), "other")
    return primary, touched or ["other"], code.count('\n') + 1


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--root", default=os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "Source"))
    ap.add_argument("--md", default="")
    a = ap.parse_args()
    sites = []
    for dp, _, files in os.walk(a.root):
        for f in sorted(files):
            if not f.endswith((".cpp", ".h")):
                continue
            path = os.path.join(dp, f)
            text = open(path, encoding="utf-8", errors="replace").read()
            rel = os.path.relpath(path, os.path.join(a.root, ".."))
            for m in WITHLOCK.finditer(text):
                if "template <typename Fn> void withLock" in text[max(0, m.start() - 80):m.end()]:
                    continue
                body = body_from(text, m.end() - 1)
                line = text.count('\n', 0, m.start()) + 1
                p, t, n = classify(body)
                sites.append((rel, line, p, t, n))
    sites.sort()
    prim = collections.Counter(s[2] for s in sites)
    touch = collections.Counter(c for s in sites for c in s[3])
    files = collections.Counter(s[0] for s in sites)
    out = [f"{len(sites)} withLock sites in {len(files)} files", "",
           "| Category | Primary | Touches |", "|---|---|---|"]
    for c in PRIORITY + ["other"]:
        out.append(f"| {c} | {prim.get(c, 0)} | {touch.get(c, 0)} |")
    out += ["", "| Site | Lines | Primary | Touches |", "|---|---|---|---|"]
    for rel, line, p, t, n in sites:
        out.append(f"| {rel}:{line} | {n} | {p} | {', '.join(t)} |")
    text = "\n".join(out) + "\n"
    if a.md:
        open(a.md, "w").write(text)
    print("\n".join(out[:4 + len(PRIORITY) + 1]))
    return 0


if __name__ == "__main__":
    sys.exit(main())
