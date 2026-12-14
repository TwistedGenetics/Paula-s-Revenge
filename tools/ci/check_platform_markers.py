#!/usr/bin/env python3
# Paula's Revenge - (Mac feedback candidate, ChatGPT's review: "platform-specific build markers cannot bypass full release validation")
# Reads .github/workflows/build.yml and evaluates its jobs' own `if:` conditions - the macOS and Windows jobs and the release job - for
# every kind of run (a push to main, release/**, an integration branch, a tag, a pull request, a manual run) with every marker
# combination ([mac only], [windows only], both, neither). Checks:
#   1. main, release/**, tags, pull requests and manual runs build both platforms, whatever the commit message says;
#   2. a marker only ever skips the other platform on an integration branch, and never both platforms at once;
#   3. the release job runs only on main and needs both platform jobs (so it can't run on a one-platform build).
# usage: check_platform_markers.py [path/to/build.yml]   (exit 0: every check holds)
import re
import sys

path = sys.argv[1] if len(sys.argv) > 1 else ".github/workflows/build.yml"
text = open(path, encoding="utf-8").read()

def job_block(name):
    m = re.search(r"^  " + re.escape(name) + r":\n(.*?)(?=^  [A-Za-z0-9_-]+:\n|\Z)", text, re.S | re.M)
    if not m:
        sys.exit("no job '%s' in %s" % (name, path))
    return m.group(1)

def job_if(name):
    m = re.search(r"^    if: (.+)$", job_block(name), re.M)
    return m.group(1).strip() if m else None

def job_needs(name):
    m = re.search(r"^    needs: \[(.*)\]$", job_block(name), re.M)
    return [x.strip() for x in m.group(1).split(",")] if m else []

def evaluate(expr, ctx):
    """A GitHub expression of the kinds the workflow uses: ! && || == != startsWith contains, strings, github.* values"""
    if expr is None:
        return True
    e = expr.strip()
    if e.startswith("${{") and e.endswith("}}"):
        e = e[3:-2].strip()
    e = re.sub(r"\bstartsWith\(", "_starts(", e)
    e = re.sub(r"\bcontains\(", "_contains(", e)
    e = e.replace("&&", " and ").replace("||", " or ")
    e = re.sub(r"!(?!=)", " not ", e)
    e = re.sub(r"\bgithub\.event\.head_commit\.message\b", "_msg", e)
    e = re.sub(r"\bgithub\.event_name\b", "_event", e)
    e = re.sub(r"\bgithub\.ref\b", "_ref", e)
    if "github." in e:
        sys.exit("unknown value in: " + expr)
    env = {
        "_starts": lambda a, b: a is not None and str(a).lower().startswith(str(b).lower()),
        "_contains": lambda a, b: a is not None and str(b).lower() in str(a).lower(),
        "_msg": ctx.get("msg"), "_event": ctx["event"], "_ref": ctx["ref"],
    }
    return bool(eval(e, {"__builtins__": {}}, env))

runs = [
    ("push", "refs/heads/main", "main"), ("push", "refs/heads/release/1.01", "release"), ("push", "refs/tags/v1.01.0", "tag"),
    ("push", "refs/heads/integration/mac-feedback-1", "integration"), ("pull_request", "refs/pull/7/merge", "pull request"),
    ("workflow_dispatch", "refs/heads/main", "manual (main)"), ("workflow_dispatch", "refs/heads/integration/x", "manual (integration)"),
]
markers = {"none": "Mac feedback candidate", "mac": "Mac test build [mac only]", "windows": "Windows candidate [windows only]",
           "both": "both [mac only] [windows only]"}
mac_if, win_if, rel_if = job_if("macos"), job_if("windows"), job_if("release")
mac_only = "[mac only]" in (win_if or "")   # (the proposed marker; without it [mac only] must change nothing)
needs = job_needs("release")
bad = 0
def check(ok, what):
    global bad
    print(("  ok    " if ok else "  FAIL  ") + what)
    bad += 0 if ok else 1

print("platform markers in " + path)
print("  macos   if: " + str(mac_if) + "\n  windows if: " + str(win_if) + "\n  release if: " + str(rel_if) + "  needs: " + ", ".join(needs))
for event, ref, kind in runs:
    for mk, msg in markers.items():
        ctx = {"event": event, "ref": ref, "msg": None if event != "push" else msg}   # (head_commit exists only on a push)
        mac, win = evaluate(mac_if, ctx), evaluate(win_if, ctx)
        # the release job: its condition, and (implied success()) every job it needs must have run and passed
        rel = evaluate(rel_if, ctx) and all({"macos": mac, "windows": win}.get(n, True) for n in needs)
        if kind == "integration":
            want_mac = mk not in ("windows", "both")    # ([windows only] skips macOS - with [mac only] too: Windows still builds)
            want_win = not (mac_only and mk == "mac")   # ([mac only], where the workflow has it, skips Windows)
            check(mac == want_mac and win == want_win and (mac or win),
                  "%-22s %-8s builds%s%s" % (kind, mk, " macOS" if mac else "", " Windows" if win else ""))
        else:
            check(mac and win, "%-22s %-8s builds both" % (kind, mk))
        if ref == "refs/heads/main" and event != "pull_request":
            check(rel and mac and win, "%-22s %-8s the release job runs, after both platforms" % (kind, mk))
        elif rel:
            check(False, "%-22s %-8s the release job would run off main" % (kind, mk))
check(set(needs) >= {"macos", "windows"}, "the release job needs both platform jobs")
check(rel_if is not None and "refs/heads/main" in rel_if and not re.search(r"always\(\)|failure\(\)|cancelled\(\)", rel_if or ""),
      "the release job runs on main only and never past a failed or skipped platform (no always() / failure())")
print("ALL CHECKS HOLD" if bad == 0 else "%d FAILED" % bad)
sys.exit(1 if bad else 0)
