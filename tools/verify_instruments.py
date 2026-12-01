#!/usr/bin/env python3
"""Verify that Paula's copies of the built-in instruments are exactly what third_party/instruments.json says.

    python3 tools/verify_instruments.py <clones-folder>   (holding Crafty-Synth, Choppage, Twisted-Helix clones)

For each instrument: the upstream repo at the manifest's commit, with the manifest's renames and #include rewrites
applied, is compared file by file with Paula's copy. Files the manifest lists as patched on purpose are reported
separately (with the size of Paula's difference from upstream), and so are generated files. Exit code 0 when every
unpatched file is identical and nothing is missing or extra.

(Engineering integration, 1 December 2026: evidence for Gate 1 - "upstream changes correctly integrated".)
"""
import json, os, subprocess, sys, tempfile, difflib, hashlib

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
MANIFEST = os.path.join(ROOT, "third_party", "instruments.json")
CLONE = {"TwistedGenetics/Crafty-Synth": "Crafty-Synth", "TwistedGenetics/Choppage": "Choppage", "TwistedGenetics/Twisted-Helix": "Twisted-Helix"}


def main():
    clones = sys.argv[1] if len(sys.argv) > 1 else os.path.expanduser("~")
    data = json.load(open(MANIFEST))
    bad = 0
    for key, inst in data.items():
        if key.startswith("_"):
            continue
        repo = os.path.join(clones, CLONE[inst["repo"]])
        tmp = tempfile.mkdtemp(prefix="prv-verify-")
        subprocess.run(f"git -C '{repo}' archive {inst['commit']} | tar -x -C '{tmp}'", shell=True, check=True)
        renames, rewrites, patched = inst.get("rename", []), inst.get("rewrite", []), set(inst.get("patched", []))
        same = diff = 0
        lines = []
        expected = set()
        for s, d in inst["copy"]:
            sdir, ddir = os.path.join(tmp, s), os.path.join(ROOT, d)
            for base, _, names in os.walk(sdir):
                for n in names:
                    full = os.path.join(base, n)
                    rel = os.path.relpath(full, sdir)
                    repo_rel = s + "/" + rel
                    drel = rel
                    for a, b in renames:
                        drel = drel.replace(a, b)
                    target = os.path.join(ddir, drel)
                    expected.add(os.path.normpath(target))
                    up = open(full, "rb").read()
                    if rewrites and n.endswith((".h", ".cpp", ".c", ".hpp")):
                        t = up.decode("utf-8", "surrogateescape")
                        for a, b in rewrites:
                            t = t.replace(a, b)
                        up = t.encode("utf-8", "surrogateescape")
                    if not os.path.exists(target):
                        bad += 1; lines.append(f"  MISSING  {os.path.relpath(target, ROOT)}")
                        continue
                    ours = open(target, "rb").read()
                    if repo_rel in patched:
                        dl = list(difflib.unified_diff(up.decode("utf-8", "replace").splitlines(), ours.decode("utf-8", "replace").splitlines(), lineterm="", n=0))
                        add = sum(1 for x in dl if x.startswith("+") and not x.startswith("+++"))
                        rem = sum(1 for x in dl if x.startswith("-") and not x.startswith("---"))
                        lines.append(f"  PATCHED  {os.path.relpath(target, ROOT)}: Paula's copy differs from upstream by +{add} / -{rem} lines (on purpose: merge by hand)")
                        continue
                    if up == ours:
                        same += 1
                    else:
                        diff += 1; bad += 1
                        lines.append(f"  DIFFERS  {os.path.relpath(target, ROOT)}  (upstream sha256 {hashlib.sha256(up).hexdigest()[:12]}, Paula {hashlib.sha256(ours).hexdigest()[:12]})")
            # files in Paula's copy that upstream does not have
            for base, _, names in os.walk(ddir):
                for n in names:
                    p = os.path.normpath(os.path.join(base, n))
                    if p not in expected and not n.endswith((".upstream", ".md")):
                        gen = inst.get("generated_into") and p.startswith(os.path.normpath(os.path.join(ROOT, inst["generated_into"])))
                        lines.append(f"  {'GENERATED' if gen else 'EXTRA   '} {os.path.relpath(p, ROOT)}")
                        if not gen:
                            bad += 1
        print(f"{inst['name']} {inst['version']} at {inst['commit'][:12]} ({inst['repo']}): {same} files identical, {diff} differ")
        for l in lines:
            print(l)
        subprocess.run(["rm", "-rf", tmp])
    print("RESULT: " + ("every unpatched file is identical to upstream" if bad == 0 else f"{bad} problem(s)"))
    return 0 if bad == 0 else 1


if __name__ == "__main__":
    sys.exit(main())
