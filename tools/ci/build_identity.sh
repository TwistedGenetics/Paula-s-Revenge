#!/bin/bash
# (Owner / ChatGPT, 26 Dec 2026: the delivered app must correspond to the revision that passed the Mac preflight)
#   build_identity.sh digest [commit]        one line: a digest of every tracked file that can affect a build, at that commit
#   build_identity.sh changed <a> <b>        the files that differ between two commits and can affect a build (none: exit status 0; any: 1)
#   build_identity.sh dependencies <_deps>   JUCE and ONNX Runtime as they are on this machine; JUCE must be the pinned commit, unmodified
#   build_identity.sh match <a> <b>          two such lists: the same, or it ends with an error
# EVERY tracked file counts: sources, tests, tools, workflows, CMake, third_party, Resources, Packaging, INSTALL texts, and the documents built into the app or
# packed with it (README.md, docs/manual, docs/design/table-help, docs/screenshot.png, docs/SIGNING.md). A new file counts until it is named here.
# Only these are left out - records nothing builds, tests or packs:
set -euo pipefail
excluded='^(STATUS[.]md|TASK[.]md|CLAUDE[.]md|[.]github/delivery-request[.]txt|docs/(engineering|tasks|gui)/.*|docs/design/.*)$'
although='^docs/design/table-help/'   # (built into the app)
JUCE=e929d107f59a7d14d826236bbe66fcc4ee46fdc8   # 8.0.18-security

relevant() { awk -F'\t' -v x="$excluded" -v k="$although" '$NF !~ x || $NF ~ k'; }
listing() { git -c core.quotepath=off ls-tree -r "$1" | relevant; }
case "${1:-}" in
  digest)
    l="$(listing "${2:-HEAD}")"; n="$(wc -l <<< "$l" | tr -d ' ')"
    [ "$n" -gt 500 ] || { echo "build_identity: only $n files at ${2:-HEAD}" >&2; exit 2; }
    echo "$(git hash-object --stdin <<< "$l") $n files" ;;
  changed)
    a="$(listing "$2")"; b="$(listing "$3")"   # (a commit that isn't here ends this with an error, never with "the same")
    d="$(diff <(cat <<< "$a") <(cat <<< "$b") || true)"
    [ -z "$d" ] && exit 0
    cut -f2- <<< "$(grep '^[<>]' <<< "$d")" | sort -u; exit 1 ;;
  dependencies)
    j="$(git -C "$2/juce-src" rev-parse HEAD)"
    [ "$j" = "$JUCE" ] || { echo "build_identity: JUCE is $j, not the pinned $JUCE" >&2; exit 1; }
    m="$(git -C "$2/juce-src" status --porcelain)"
    [ -z "$m" ] || { echo "build_identity: JUCE's files were changed: $m" >&2; exit 1; }
    echo "JUCE $j"
    o="$(shasum -a 256 "$2"/onnxruntime-src/lib/libonnxruntime.1.20.1.dylib | cut -d' ' -f1)"
    [ "$o" = b7b762db4fe82fbc681e7c738bc9dfb686f61f7da5d1c903f0bdba1a62641c5c ] || echo "build_identity: note - ONNX Runtime is not the file of Microsoft's GitHub release (sha256 $o)" >&2
    find "$2/onnxruntime-src/lib" "$2/onnxruntime-src/include" -type f | LC_ALL=C sort | while IFS= read -r f; do echo "ONNX Runtime ${f#"$2"/onnxruntime-src/} $(git hash-object "$f")"; done ;;
  match)
    [ -s "$2" ] && [ -s "$3" ] || { echo "build_identity: a list of dependencies is missing or empty" >&2; exit 1; }
    if ! d="$(diff "$2" "$3")"; then echo "::error title=Dependencies::not the ones the preflight was built with" >&2; head -20 <<< "$d" >&2; exit 1; fi
    echo "dependencies: the same as the preflight's, $(grep -c . "$2") files" ;;
  *) echo "usage: build_identity.sh digest [commit] | changed <a> <b> | dependencies <_deps> | match <list> <list>" >&2; exit 2 ;;
esac
