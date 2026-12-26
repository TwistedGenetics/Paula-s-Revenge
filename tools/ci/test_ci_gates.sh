#!/bin/bash
# The delivery build's two first gates, shown to refuse (no network: gh is played here). bash tools/ci/test_ci_gates.sh
set -uo pipefail
cd "$(dirname "$0")/../.." || exit 1; T="$(mktemp -d)"; bad=0; export T GITHUB_REPOSITORY=o/r
ok() { if [ "$1" = "$2" ]; then echo "ok   $3"; else echo "BAD  $3 (status $1, wanted $2)"; cat "$T/out"; bad=1; fi; }
mkdir -p "$T/bin"; cat > "$T/bin/gh" <<'G'
#!/bin/bash
if [ "$1" = api ]; then
  case "$2" in */workflows/*) cat "$T/runs" ;; */jobs*) id="${2#*/runs/}"; cat "$T/${id%%/*}/jobs" ;; */artifacts*) id="${2#*/runs/}"; ls "$T/${id%%/*}/artifacts" ;; esac
else shift 2; id="$1"; while [ $# -gt 0 ]; do case "$1" in -n) n="$2" ;; -D) d="$2" ;; esac; shift; done; cp -R "$T/$id/artifacts/$n/." "$d/"; fi
G
chmod +x "$T/bin/gh"; export PATH="$T/bin:$PATH"
make() {   # <run>: a good one
  local r="$T/$1" p n; mkdir -p "$r/artifacts/mac-preflight-identity"
  printf '%s=success\n' "Compile (Apple Silicon), window code, project files" windows whole alone-1 alone-2 alone-3 Report > "$r/jobs"
  tools/ci/build_identity.sh digest > "$r/artifacts/mac-preflight-identity/digest.txt"; echo "sha$1" > "$r/artifacts/mac-preflight-identity/commit.txt"
  printf 'JUCE x\nONNX Runtime a 1\nONNX Runtime b 2\nONNX Runtime c 3\n' > "$r/artifacts/mac-preflight-identity/dependencies.txt"
  mkdir -p "$r/artifacts/mac-preflight-evidence-build"; echo feed > "$r/artifacts/mac-preflight-evidence-build/ui2_test.sha256"
  for p in windows/a windows/b whole/w alone-1/a alone-2/a alone-3/a; do
    n="$r/artifacts/mac-preflight-evidence-${p%/*}/${p#*/}"; mkdir -p "$n"
    python3 -c 'import json,sys; json.dump({"sha256":"feed","runs":[{"label":sys.argv[1]+str(i),"kind":"passed"} for i in range(24)]}, open(sys.argv[2],"w"))' "$p" "$n/outcomes.json"
  done
}
pick() { rm -rf "$T/id"; tools/ci/select_preflight.sh b "$T/id" > "$T/out" 2>&1; }
A="$T/1/artifacts"; one() { rm -rf "$T/1"; make 1; echo "1 sha1 completed success" > "$T/runs"; }
one; pick; ok $? 0 "a good preflight is chosen"; [ -s "$T/id/dependencies.txt" ]; ok $? 0 "... and its identity handed on"
for c in "completed skipped" "completed failure" "completed cancelled" "in_progress null"; do one; echo "1 sha1 $c" > "$T/runs"; pick; ok $? 1 "refused: a run that is $c"; done
for j in "Compile (Apple Silicon), window code, project files" windows whole alone-1 alone-2 alone-3 Report; do
  one; grep -vxF "$j=success" "$T/1/jobs" > "$T/j"; cp "$T/j" "$T/1/jobs"; pick; ok $? 1 "refused: no job $j"; echo "$j=skipped" >> "$T/1/jobs"; pick; ok $? 1 "refused: job $j skipped"; done
for a in identity evidence-build evidence-windows evidence-whole evidence-alone-1 evidence-alone-2 evidence-alone-3; do one; rm -r "$A/mac-preflight-$a"; pick; ok $? 1 "refused: no artifact $a"; done
one; echo other > "$A/mac-preflight-identity/digest.txt"; pick; ok $? 1 "refused: other build files"
one; echo other > "$A/mac-preflight-identity/commit.txt"; pick; ok $? 1 "refused: another commit's identity"
one; : > "$A/mac-preflight-identity/dependencies.txt"; pick; ok $? 1 "refused: no dependencies listed"
one; rm "$A/mac-preflight-evidence-whole/w/outcomes.json"; pick; ok $? 1 "refused: evidence without outcomes"
one; sed -i.x 's/"passed"/"crash"/' "$A/mac-preflight-evidence-alone-2/a/outcomes.json"; pick; ok $? 1 "refused: a crash in the evidence"
one; sed -i.x 's/feed/beef/' "$A/mac-preflight-evidence-whole/w/outcomes.json"; pick; ok $? 1 "refused: another program tested"
one; for i in 2 3 4 5; do make $i; done; rm -r "$T/2/artifacts/mac-preflight-evidence-whole"; echo other > "$T/3/artifacts/mac-preflight-identity/digest.txt"; echo "whole=failure" > "$T/4/jobs"
printf '%s\n' "9 s completed skipped" "2 sha2 completed success" "3 sha3 completed success" "4 sha4 completed success" "8 s completed failure" "5 sha5 completed success" > "$T/runs"; pick; ok $? 0 "five unfit ones first: the valid one behind them is still found"; grep -q "rests on Mac preflight 5," "$T/out"; ok $? 0 "... and it is that one"
: > "$T/runs"; pick; ok $? 1 "refused: no runs at all"
# the dependencies, exactly as build.yml does it: run by bash -e, and what follows must not be reached
printf 'JUCE x\nONNX Runtime a 1\n' > "$T/a"; cp "$T/a" "$T/b"; gate() { printf 'tools/ci/build_identity.sh match "$T/a" "$T/%s"\necho COMPILING\n' "$1" | bash -e > "$T/out" 2>&1; }
gate b; ok $? 0 "the same dependencies: goes on"; grep -q COMPILING "$T/out"; ok $? 0 "... to compiling"
printf 'JUCE y\nONNX Runtime a 1\n' > "$T/c"; gate c; ok $? 1 "another JUCE: stopped"; grep -q COMPILING "$T/out"; ok $? 1 "... before compiling"
head -1 "$T/a" > "$T/d"; gate d; ok $? 1 "a dependency missing: stopped"; : > "$T/e"; gate e; ok $? 1 "nothing listed: stopped"; gate none; ok $? 1 "no list at all: stopped"
grep -q 'build_identity.sh match "\$RUNNER_TEMP/preflight/dependencies.txt" "\$RUNNER_TEMP/dependencies.txt"' .github/workflows/build.yml && grep -q 'select_preflight.sh "\$GITHUB_REF_NAME" "\$RUNNER_TEMP/preflight"' .github/workflows/build.yml; ok $? 0 "build.yml uses both"
rm -rf "$T"; [ "$bad" = 0 ] && echo "CI GATES PASSED" || { echo "CI GATES NOT PASSED"; exit 1; }
