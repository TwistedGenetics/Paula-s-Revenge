#!/bin/bash
# (NEW-089) the Mac only: files.project once more, started from a small signed app, so that macOS's own codesign and hdiutil judge it.
# signed_project_test.sh <prv_project_test> <working folder>
set -euo pipefail
bin="$1"; app="$2/PrvSigned.app"
test -x "$bin"; rm -rf "$app"; mkdir -p "$app/Contents/MacOS" "$app/Contents/Resources"
cp "$bin" "$app/Contents/MacOS/PrvSigned"; echo "as signed" > "$app/Contents/Resources/note.txt"
cat > "$app/Contents/Info.plist" <<'P'
<?xml version="1.0" encoding="UTF-8"?>
<!DOCTYPE plist PUBLIC "-//Apple//DTD PLIST 1.0//EN" "http://www.apple.com/DTDs/PropertyList-1.0.dtd">
<plist version="1.0"><dict><key>CFBundleExecutable</key><string>PrvSigned</string><key>CFBundleIdentifier</key><string>com.twistedgenetics.test.signed</string>
<key>CFBundleName</key><string>PrvSigned</string><key>CFBundlePackageType</key><string>APPL</string><key>CFBundleVersion</key><string>1</string></dict></plist>
P
codesign --force --deep --sign - "$app"; codesign --verify --deep --strict --verbose=2 "$app"
out="$2/signed_project_test.txt"; status=0
"$app/Contents/MacOS/PrvSigned" > "$out" 2>&1 || status=$?
sed -n '/== NEW-089: a signed app/,/^== /p' "$out"; grep -E "^FAIL|checks,|^PASSED|^FAILED" "$out" || true
# passed only with its own section run, its summary and status 0
if [ "$status" != 0 ] || ! grep -q "== NEW-089: a signed app, looked into by macOS itself" "$out" || ! grep -qx PASSED "$out"; then echo "signed_project_test: NOT PASSED (exit status $status)"; tail -20 "$out"; exit 1; fi
echo "signed_project_test: PASSED"
