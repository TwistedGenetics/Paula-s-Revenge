#!/usr/bin/env python3
"""Paula's Revenge - static scan of what the message thread does while it holds the audio lock (PR-AUD-001).

Finds every `withLock ([...] { ... })` body and every `SpinLock::ScopedLockType sl (lock)` scope in Source/, and scores
each one by what it contains that costs time in proportion to the song rather than to the edit: loops, allocation
(containers growing, copies of instruments / blocks / songs, make_shared / make_unique), calls into a hosted plug-in,
file or string work, sorting. Prints them ranked, with the reasons, so a person can read the top of the list.

It reads code; it measures nothing. A high score means "read this one", not "this one is slow": a loop over 16 tracks
scores like a loop over 10 million samples. The measured side is DIAGNOSTICS (every hold over 0.5 ms with its source
line) and `prv_processor_test lockprofile`.

    python3 tools/lock_audit.py [--top N] [--root DIR]
"""
import argparse
import os
import re
import sys

# (pattern, weight, reason) - weights are a reading order, not a cost model
PATTERNS = [
    (r"\bfor\s*\(|\bwhile\s*\(", 2, "loop"),
    (r"\bstd::sort\b|\bstd::stable_sort\b", 4, "sort"),
    (r"\bmake_shared\b|\bmake_unique\b|\bnew\s+[A-Za-z_]", 3, "allocates"),
    (r"\.(resize|assign|reserve|push_back|emplace_back|insert|append)\s*\(", 2, "container grows"),
    (r"=\s*(proc\.|p\.|proc->)?song\b\s*;|prv::Song\s+\w+\s*\(|Song\s+\w+\s*=", 6, "copies the song"),
    (r"(Instrument|Block)\s+\w+\s*=\s*[a-z]|=\s*\w*(instruments|blocks)\s*\[", 3, "copies an instrument / block"),
    (r"\.data\s*=|dataR\s*=|\.data\.assign|stretchSrc\s*=", 4, "copies sample data"),
    (r"setStateInformation|getStateInformation|prepareToPlay|\.prepare\s*\(|createPluginInstance|releaseResources", 5, "calls a plug-in / prepares"),
    (r"\bjuce::File\b|loadFile|replaceWith|createOutputStream|readSong|writeSong", 6, "file work"),
    (r"juce::String\s*\(|\+\s*juce::String|toUpperCase|formatted", 1, "string work"),
    (r"\bstd::swap\s*\(", 0, "swap (cheap: what the lock is for)"),
    (r"updateMixerEffects|syncNow|syncEffectsNow|\.plan\s*\(", 5, "builds effects / synths"),
    (r"refreshStretches|stretch::|bake\s*\(|restore\s*\(", 4, "STRETCH work"),
    (r"\bvintage\.prepare\b|allocate\s*\(", 5, "allocates buffers"),
]
WITHLOCK = re.compile(r"withLock\s*\(\s*\[[^\]]*\]\s*(\([^)]*\))?\s*(mutable\s*)?\{")
SCOPED = re.compile(r"SpinLock::ScopedLockType\s+\w+\s*\(\s*(proc\.|proc->|p\.|this->)?lock\s*\)")


def body_from(text, start):
    """text[start] is '{': the text up to its matching '}' (strings and comments skipped well enough for C++ here)."""
    depth, i, n = 0, start, len(text)
    while i < n:
        c = text[i]
        if c == '/' and i + 1 < n and text[i + 1] == '/':
            i = text.find('\n', i)
            if i < 0:
                return text[start:]
            continue
        if c == '/' and i + 1 < n and text[i + 1] == '*':
            j = text.find('*/', i + 2)
            i = n if j < 0 else j + 2
            continue
        if c in '"\'':
            q, i = c, i + 1
            while i < n and text[i] != q:
                i += 2 if text[i] == '\\' else 1
            i += 1
            continue
        if c == '{':
            depth += 1
        elif c == '}':
            depth -= 1
            if depth == 0:
                return text[start:i + 1]
        i += 1
    return text[start:]


def scope_from(text, pos):
    """the rest of the enclosing block after a ScopedLockType declared at pos."""
    depth, i = 0, pos
    while i > 0:   # find the '{' that opens the enclosing scope
        i -= 1
        if text[i] == '}':
            depth += 1
        elif text[i] == '{':
            if depth == 0:
                break
            depth -= 1
    whole = body_from(text, i)
    return whole[pos - i:]


def score(body):
    code = re.sub(r"//[^\n]*", "", body)
    reasons, s = [], 0
    for pat, w, why in PATTERNS:
        k = len(re.findall(pat, code))
        if k:
            s += w * k
            reasons.append(f"{why} x{k}" if k > 1 else why)
    lines = code.count('\n') + 1
    s += max(0, lines - 3) // 3
    return s, lines, reasons


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--top", type=int, default=40)
    ap.add_argument("--root", default=os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "Source"))
    a = ap.parse_args()
    found = []
    for dp, _, files in os.walk(a.root):
        for f in files:
            if not f.endswith((".cpp", ".h")):
                continue
            path = os.path.join(dp, f)
            text = open(path, encoding="utf-8", errors="replace").read()
            rel = os.path.relpath(path, os.path.join(a.root, ".."))
            for m in WITHLOCK.finditer(text):
                if "template <typename Fn> void withLock" in text[max(0, m.start() - 80):m.end()]:
                    continue
                b = body_from(text, m.end() - 1)
                line = text.count('\n', 0, m.start()) + 1
                s, n, r = score(b)
                found.append((s, rel, line, n, r, "withLock"))
            for m in SCOPED.finditer(text):
                b = scope_from(text, m.start())
                line = text.count('\n', 0, m.start()) + 1
                s, n, r = score(b)
                found.append((s, rel, line, n, r, "ScopedLock"))
    found.sort(key=lambda x: (-x[0], x[1], x[2]))
    print(f"{len(found)} locked sections ({sum(1 for f in found if f[5] == 'withLock')} withLock, "
          f"{sum(1 for f in found if f[5] == 'ScopedLock')} ScopedLockType); top {a.top} by reading score:\n")
    print(f"{'score':>5}  {'lines':>5}  where")
    for s, rel, line, n, r, kind in found[:a.top]:
        print(f"{s:5d}  {n:5d}  {rel}:{line} ({kind}): {', '.join(r) if r else '-'}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
