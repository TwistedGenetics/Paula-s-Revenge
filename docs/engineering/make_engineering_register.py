#!/usr/bin/env python3
"""ENGINEERING_ISSUE_REGISTER.md: the 121 original audit findings (and the 17 found since) in the classification and
status scheme of the 1 December 2026 integration instruction (Phase H).

    python3 docs/engineering/make_engineering_register.py      (from the repo, on engineering-audit)

Reads issues.json (written by register_data.py - nothing is renumbered or removed) and adds, mechanically:
  * the corrective commit(s): every commit on engineering-audit or engineering/dsp-held whose message names the ID
  * the relevant test(s): every test function in Tests/ whose name or body names the ID
  * whether the recorded location (verified at e9348ec) still exists at this commit (file present; function named)
Classification and status are mapped from the interim six-class register (STATUS_REGISTER.md) by the rules in MAP below.
No finding is closed here: a correction with our own test evidence is "Awaiting verification" until the independent
reviewer (ChatGPT) confirms it.
"""
import json, os, re, subprocess, collections

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
issues = json.load(open(os.path.join(HERE, "issues.json")))["issues"]

def git(*a):
    return subprocess.run(["git", "-C", ROOT, *a], capture_output=True, text=True).stdout

HEAD = git("rev-parse", "--short=12", "HEAD").strip()
# commits per ID: messages on the two engineering branches (not on main)
log = git("log", "--format=%h%x09%s%x09%b%x1e", "origin/main..origin/engineering-audit", "origin/main..origin/engineering/dsp-held", "origin/main..HEAD")
commits = []
for rec in log.split("\x1e"):
    rec = rec.strip()
    if not rec: continue
    h, subj, body = (rec.split("\t") + ["", ""])[:3]
    commits.append((h, subj, subj + "\n" + body))
def forms(i):
    f = {i}
    if i.startswith("PR-"): f.add(i[3:])          # PR-AUD-026 is often written AUD-026
    return f
def pat(i):
    return re.compile(r"(?<![A-Z0-9-])(" + "|".join(re.escape(x) for x in forms(i)) + r")(?![0-9])")
# tests: function bodies in Tests/*.cpp that name the ID
tests = {}
for fn in sorted(os.listdir(os.path.join(ROOT, "Tests"))):
    if not fn.endswith(".cpp"): continue
    src = open(os.path.join(ROOT, "Tests", fn), encoding="utf-8", errors="replace").read()
    for m in re.finditer(r"^static (?:void|bool|int) (\w+)\s*\([^)]*\)\s*\n\{(.*?)^\}", src, re.S | re.M):
        tests.setdefault(fn, []).append((m.group(1), m.group(0)))

MAP_CLASS = {   # interim class -> (classification, status)
    "CORRECTED":   ("Confirmed defect",              "Awaiting verification"),
    "OUTSTANDING": ("Confirmed defect",              "Open"),
    "INVESTIGATE": ("Potential risk",                "Open"),
    "DSP-LAB":     ("Potential risk",                "Deferred"),
    "PRESERVE":    ("Intentional DSP characteristic", "Not applicable, with justification"),
    "N/A":         ("Potential risk",                "Not applicable, with justification"),
}
COMPONENT = [  # (pattern in location, component)
    ("third_party/crafty", "CRAFTY (built-in)"), ("CraftySynth", "CRAFTY (built-in)"), ("third_party/choppage", "CHOPPAGE (built-in)"),
    ("Choppage", "CHOPPAGE (built-in)"), ("helix", "HELIX (built-in)"), ("Helix", "HELIX (built-in)"), ("Effects", "Effects"),
    ("Fx", "Effects"), ("Player", "Player / sequencer"), ("PluginProcessor", "Audio processor"), ("PluginHost", "Plug-in hosting"),
    ("SongFile", "Project files"), ("Autosave", "Project files"), ("Diagnostics", "Diagnostics"), ("Tests", "Test suite"),
    ("Synth", "Built-in synths"), ("Paula", "Amiga emulation"), ("Sample", "Samples"), ("Oversampl", "Oversampling"),
]
def component(r):
    loc = r["location"] + " " + r["title"]
    for p, c in COMPONENT:
        if p in loc: return c
    return {"QA": "Test suite / measurement", "PERF": "Performance", "SW": "Software reliability", "AUD": "Audio engine", "DSP": "DSP"}.get(r["id"].split("-")[1] if r["id"].startswith("PR-") else "", "Engine")

def location_now(loc):
    m = re.search(r"((?:Source|third_party|Tests|tools|\.github)/[\w./+-]+)", loc)
    if not m: return "n/a (no file named)"
    path = m.group(1).rstrip(".:,")
    path = re.sub(r":\d+(-\d+)?$", "", path)
    if not os.path.exists(os.path.join(ROOT, path)) and any(os.path.exists(os.path.join(ROOT, path + e)) for e in (".cpp", ".h", ".c")):
        return f"`{path}.*` present"
    if not os.path.exists(os.path.join(ROOT, path)):
        return f"`{path}`: **not found at {HEAD}** (moved or renamed: re-verify)"
    fn = re.search(r"\d\s+(\w+)\b", loc[m.end():][:60]) or re.search(r"\s(\w+)\s*\(", loc[m.end():][:60])
    if fn:
        name = fn.group(1)
        if name and name not in open(os.path.join(ROOT, path), encoding="utf-8", errors="replace").read():
            return f"`{path}` present; `{name}` **not found** (re-verify)"
        return f"`{path}` present" + (f"; `{name}` present" if name else "")
    return f"`{path}` present"

# ---- private-beta release impact (Private Beta Release Programme, 1 Dec 2026, section 4). Separate from the technical
# severity and classification, which are unchanged. Rules, then the items decided one by one (with why)
BETA_ITEM = {
 "PR-AUD-001": ("P2 (proposed; was P1 provisional)", "Measured in a 60-minute real-time soak with ~20 edits/s and autosave (REALTIME_SAFETY_REPORT): longest audio-thread wait 1.57 ms, 4 waits over 1 ms in the hour, none coinciding with a block over budget in CPU time. Not a release blocker on this evidence; operating note: buffers of 128+ samples for long editing sessions. Reviewer to accept or reject."),
 "NEW-014":    ("P2", "Older song files (v1-v36) are read by code with no frozen fixtures; the owner's own older projects are the practical test (OWNER_TESTING_GUIDE)."),
 "PR-DSP-021": ("P2", "LOW-END CHECK meter speed depends on block size: display only."),
 "NEW-016":    ("P2", "MIDI notes below C-1: rare; owner decision on behaviour."),
 "PR-DSP-022": ("P3", "A metering feature, not a fault."),
 "PR-AUD-011": ("P3", "CPU cost question; no dropout evidence."),
 "NEW-019":    ("P0 (corrected)", "Project data loss on a failed save: corrected before the beta; its test is in the beta regression run."),
 "NEW-020":    ("P0 (corrected)", "Project data loss by saving over a cut-short file: corrected before the beta; its test is in the beta regression run."),
 "NEW-021":    ("P0 (corrected)", "A long take recorded at 88.2 kHz or above reopened wrong (project data loss): corrected before the beta; its test is in the beta regression run."),
}
def beta_impact(r, status):
    if r["id"] in BETA_ITEM: return BETA_ITEM[r["id"]]
    if r["class"] == "CORRECTED": return ("- (corrected)", "Corrected; its test is in the beta regression run.")
    if r["class"] == "PRESERVE": return ("- (intended)", "Intended character.")
    if r["class"] == "N/A": return ("-", "Not applicable (see justification).")
    if r["status"] == "HELD": return ("P3", "Held DSP improvement: not in the beta (reference DSP).")
    if r["class"] == "DSP-LAB": return ("P3", "Sound-quality measurement for DSP-Lab; reference DSP ships in the beta.")
    if r["id"].startswith("PR-PERF"): return ("P3", "CPU optimisation; promoted only if beta use shows dropouts it would cure.")
    raise SystemExit("no beta impact for " + r["id"])

rows, counts = [], collections.Counter()
beta_counts = collections.Counter()
for r in issues:
    p = pat(r["id"])
    cs = [h for h, s, full in commits if p.search(full)]
    ts = [f"{fn}:{name}" for fn, lst in tests.items() for name, body in lst if p.search(body)]
    # (sections of a test's main that name the ID - FileTest, ProcessorTest - by file and line)
    if not ts:
        for fn in sorted(os.listdir(os.path.join(ROOT, "Tests"))):
            if not fn.endswith(".cpp"): continue
            for k, line in enumerate(open(os.path.join(ROOT, "Tests", fn), encoding="utf-8", errors="replace"), 1):
                if p.search(line): ts.append(f"{fn}:{k}"); break
    # (the DSP lab's gate - ctest lab.gate - names what each of its checks holds)
    if not ts:
        for k, line in enumerate(open(os.path.join(ROOT, "tools", "dsplab", "dsplab.py"), encoding="utf-8"), 1):
            if p.search(line): ts.append(f"tools/dsplab/dsplab.py:{k} (ctest lab.gate)"); break
    # (upstream's own tests built against Paula's instrument copies: tools/run_upstream_instrument_tests.sh)
    if not ts:
        for k, line in enumerate(open(os.path.join(ROOT, "tools", "run_upstream_instrument_tests.sh"), encoding="utf-8"), 1):
            if line.startswith("#") and p.search(line): ts.append(f"tools/run_upstream_instrument_tests.sh:{k} (upstream tests on Paula's copy)"); break
    # (test functions the Fix line names)
    for name in re.findall(r"\b(test[A-Z]\w+)", r.get("fix") or ""):
        for fn, lst in tests.items():
            if any(n == name for n, _ in lst) and f"{fn}:{name}" not in ts: ts.append(f"{fn}:{name}")
    if not ts and re.search(r"engine `?audit`? group|testAudit|lab (rt|numeric|events|blocks|spectra)|dsplab|prv_dsp_lab", r.get("fix") or ""):
        ts.append("as named in the Fix line (engine audit group / DSP lab)")
    cls, status = MAP_CLASS[r["class"]]
    if r["class"] == "CORRECTED" and not ts: status = "Correction implemented"   # (committed; no test names it: evidence to be linked)
    if r["status"] == "HELD": status = "Deferred"
    if r["status"] == "IN-PROGRESS": status = "Open"
    if r["class"] == "INVESTIGATE" and ("owner" in r["class_note"].lower() or "field data" in r["class_note"].lower()): status = "Blocked"
    counts[(cls, status)] += 1
    measured = (r.get("fix") or r.get("class_note") or "").replace("|", "/").replace("\n", " ")
    risk = {"Awaiting verification": "Independent verification pending (Gate 5).",
            "Correction implemented": "No test names this ID: verification evidence to be linked; independent verification pending.",
            "Open": "As described; not yet corrected.", "Blocked": "Needs field data or an owner decision.",
            "Deferred": "Decided by DSP-Lab measurement (M3) / held DSP change awaiting acceptance.",
            "Not applicable, with justification": r.get("class_note") or "See justification."}[status]
    bi, bwhy = beta_impact(r, status)
    beta_counts[bi.split(" ")[0]] += 1
    rows.append((r, cls, status, cs, ts, measured, risk, bi, bwhy))

out = []
out.append("# Engineering issue register (Phase H reconciliation)\n")
out.append(f"Generated by `docs/engineering/make_engineering_register.py` at `{HEAD}` from `issues.json` (itself generated by "
           "`register_data.py`; full evidence per item in [ISSUE_REGISTER.md](ISSUE_REGISTER.md), interim classes in "
           "[STATUS_REGISTER.md](STATUS_REGISTER.md)). Source audit: *Paula's Revenge Master Engineering Audit*, revision 1.0, "
           "29 November 2026, 121 items, baseline `e9348ec` - archived in [source/](source/).\n")
nnew = sum(1 for r in issues if r["id"].startswith("NEW-"))
out.append(f"**No finding was removed or renumbered.** 121 original IDs + {nnew} found while checking (NEW-001..{nnew:03d}) = "
           f"{len(issues)}. Locations were verified at `e9348ec` when the register was made; the column *Location now* re-checks "
           f"each against `{HEAD}` mechanically (file present; the named function present).\n")
out.append("**Status rules.** A correction is never *Verified pass* here: that needs the independent reviewer. Corrected items "
           "with a test that names them are *Awaiting verification*; corrected items no test names are *Correction implemented* "
           "(their evidence is in ISSUE_REGISTER.md's Fix line and must be linked). Items for DSP-Lab, and the three held DSP "
           "changes, are *Deferred*. Items that need field data or an owner decision are *Blocked*.\n")
out.append("## Summary\n")
out.append("| Classification | Status | Items |\n|---|---|---|")
for (c, s), n in sorted(counts.items()):
    out.append(f"| {c} | {s} | {n} |")
out.append(f"| **All** | | **{len(issues)}** |\n")
out.append("### Private-beta release impact (separate from severity; PRIVATE_BETA_RELEASE_PLAN.md)\n")
out.append("| Impact | Items |\n|---|---|")
for k, n in sorted(beta_counts.items()): out.append(f"| {k} | {n} |")
out.append("")
out.append("## Findings\n")
out.append("| ID | Description | Sev | Component | Location (at e9348ec) | Location now | Classification | Status | Private beta | Corrective commit(s) | Relevant test(s) | Measured result / note | Remaining risk |")
out.append("|---|---|---|---|---|---|---|---|---|---|---|---|---|")
for r, cls, status, cs, ts, measured, risk, bi, bwhy in rows:
    short = measured if len(measured) < 400 else measured[:400] + "... (see ISSUE_REGISTER.md)"
    out.append(f"| [{r['id']}](ISSUE_REGISTER.md#{r['id'].lower()}) | {r['title']} | {r['priority']} | {component(r)} | "
               f"{r['location'].replace('|', '/')} | {location_now(r['location'])} | {cls} | {status} | **{bi}**: {bwhy} | "
               f"{', '.join('`'+c+'`' for c in cs) or '-'} | {', '.join('`'+t+'`' for t in ts) or '-'} | {short or '-'} | {risk} |")
open(os.path.join(HERE, "ENGINEERING_ISSUE_REGISTER.md"), "w").write("\n".join(out) + "\n")
print(f"{len(issues)} findings; " + ", ".join(f"{c} / {s}: {n}" for (c, s), n in sorted(counts.items())))
print("beta impact: " + ", ".join(f"{k}: {n}" for k, n in sorted(beta_counts.items())))
