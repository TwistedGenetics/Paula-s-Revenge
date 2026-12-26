#!/bin/bash
# The Mac only: launch_check.sh <Twisted Tracker.app>. The signature is whole, and the app starts and is still running 25 seconds later, with no crash report.
set -euo pipefail
app="$1"; exe="$app/Contents/MacOS/$(/usr/libexec/PlistBuddy -c 'Print :CFBundleExecutable' "$app/Contents/Info.plist")"
codesign --verify --deep --strict --verbose=2 "$app"
stamp="$(mktemp)"; log="$(mktemp)"
"$exe" > "$log" 2>&1 & pid=$!
for i in $(seq 25); do
  sleep 1
  if ! kill -0 "$pid" 2>/dev/null; then s=0; wait "$pid" || s=$?; echo "launch check: NOT PASSED - the app ended by itself after $i s (exit status $s)"; tail -40 "$log"
    sleep 8; find "$HOME/Library/Logs/DiagnosticReports" -type f -newer "$stamp" -exec sh -c 'echo "--- $1"; head -c 6000 "$1"' _ {} \; ; exit 1; fi
done
kill -TERM "$pid"; wait "$pid" 2>/dev/null || true; sleep 3
reports="$(find "$HOME/Library/Logs/DiagnosticReports" -type f -newer "$stamp" -name 'Twisted*' 2>/dev/null || true)"
if [ -n "$reports" ]; then echo "launch check: NOT PASSED - macOS wrote a crash report"; exit 1; fi
echo "launch check: PASSED (running after 25 s): $app"
