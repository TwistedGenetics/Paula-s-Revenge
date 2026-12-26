#!/bin/bash
# Which Mac preflight does this delivery build rest on? select_preflight.sh <branch> <folder for its identity>
# The newest run on that branch whose every mandatory job succeeded, whose identity and test evidence are there and hold, and whose build-relevant files are exactly
# this commit's. A run that is none of that is passed over, with the reason; none left is an error. Needs gh and GITHUB_REPOSITORY. Tested by test_ci_gates.sh
set -uo pipefail
branch="$1"; into="$2"; here="$(cd "$(dirname "$0")" && pwd)"; R="repos/$GITHUB_REPOSITORY/actions"
JOBS="Compile (Apple Silicon), window code, project files|windows|whole|alone-1|alone-2|alone-3|Report"
PARTS="build windows whole alone-1 alone-2 alone-3"
mine="$("$here/build_identity.sh" digest)" || exit 1
work="$(mktemp -d)"

fits() {   # <run> <commit>; says why not
  local id="$1" sha="$2" d="$work/$1" jobs have name p
  jobs="$(gh api "$R/runs/$id/jobs?per_page=100" --jq '.jobs[] | "\(.name)=\(.conclusion)"' < /dev/null)" || { echo "its jobs can't be read"; return 1; }
  while IFS= read -r name; do grep -qxF "$name=success" <<< "$jobs" || { echo "mandatory job not successful: $name"; return 1; }; done <<< "$(tr '|' '\n' <<< "$JOBS")"
  have="$(gh api "$R/runs/$id/artifacts?per_page=100" --jq '.artifacts[] | select(.expired == false and .size_in_bytes > 0) | .name' < /dev/null)" || { echo "its artifacts can't be read"; return 1; }
  for p in identity $(printf 'evidence-%s ' $PARTS); do
    grep -qxF "mac-preflight-$p" <<< "$have" || { echo "artifact missing or expired: mac-preflight-$p"; return 1; }
    mkdir -p "$d/$p"; gh run download "$id" -R "$GITHUB_REPOSITORY" -n "mac-preflight-$p" -D "$d/$p" < /dev/null > /dev/null 2>&1 || { echo "artifact can't be downloaded: mac-preflight-$p"; return 1; }
  done
  [ "$(cat "$d/identity/commit.txt" 2>/dev/null)" = "$sha" ] || { echo "its identity is for another commit"; return 1; }
  [ "$(cat "$d/identity/digest.txt" 2>/dev/null)" = "$mine" ] || { echo "its build-relevant files are not this commit's"; return 1; }
  [ "$(grep -c '^ONNX Runtime ' "$d/identity/dependencies.txt" 2>/dev/null)" -gt 2 ] && grep -q '^JUCE ' "$d/identity/dependencies.txt" || { echo "its dependencies are not listed"; return 1; }
  python3 - "$d" <<'P' || return 1
import glob, json, sys
d = sys.argv[1]
try:
    want = open(glob.glob(d + "/evidence-build/**/ui2_test.sha256", recursive=True)[0]).read().strip()
    alone = set()
    for part, runs in (("windows", 2), ("whole", 1), ("alone-1", 1), ("alone-2", 1), ("alone-3", 1)):
        files = glob.glob(d + "/evidence-" + part + "/**/outcomes.json", recursive=True)
        if len(files) != runs: sys.exit(print("test evidence incomplete: " + part) or 1)
        for f in files:
            o = json.load(open(f))
            if o["sha256"] != want: sys.exit(print("tested another program: " + part) or 1)
            if not o["runs"] or any(r["kind"] != "passed" for r in o["runs"]): sys.exit(print("not everything passed: " + part) or 1)
            if part.startswith("alone"): alone |= {r["label"] for r in o["runs"]}
    if len(alone) < 60: sys.exit(print("only %d sections were run on their own" % len(alone)) or 1)
except Exception as e:
    sys.exit(print("test evidence can't be read: %s" % e) or 1)
P
}

runs="$(gh api "$R/workflows/mac-preflight.yml/runs?branch=$branch&per_page=30" --jq '.workflow_runs[] | "\(.id) \(.head_sha) \(.status) \(.conclusion)"')" || { echo "::error title=Mac preflight::the runs can't be read"; exit 1; }
while read -r id sha status conclusion; do
  [ -n "$id" ] || continue
  if [ "$status" != completed ] || [ "$conclusion" != success ]; then echo "preflight $id passed over: $status, $conclusion"; continue; fi
  if why="$(fits "$id" "$sha")"; then
    rm -rf "$into"; cp -R "$work/$id/identity" "$into" || exit 1
    echo "This build rests on Mac preflight $id, commit $sha: every mandatory job and test passed, every build-relevant file the same ($mine)"; exit 0
  fi
  echo "preflight $id passed over: $why"
done <<< "$runs"
echo "::error title=Mac preflight::no Mac preflight on this branch passed for exactly these files - nothing was built"; exit 1
