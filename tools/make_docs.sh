#!/bin/sh
# Paula's Revenge - every document, made together from one source (PF-024; docs/manual-src and README.md):
#   docs/manual/index.html + img (searchable, offline), the three PDFs, and help.zip (what HELP in the app reads).
#   sh tools/make_docs.sh <ui2_test> [work folder]     (PW13_SHOTS=folder: use the pictures already taken there)
# The pictures and the command and shortcut lists come from ui2_test, so from the app itself. HELP shows the pictures of the app built BEFORE
# this run: after a change to a page, build, run this, and build again. Needs Node with Playwright, Python 3 with Pillow and pikepdf, xvfb.
set -e
cd "$(dirname "$0")/.."; R="$PWD"; D="$R/docs/manual"; T="$1"; W="${2:-$(mktemp -d)}"; S="${PW13_SHOTS:-$W/shots}"; mkdir -p "$S" "$W/data" "$D/img"
run() { xvfb-run -a -s "-screen 0 2600x1600x24" sh -c "openbox >/dev/null 2>&1 & sleep 1; '$T' '$1'"; }
UI2_ONLY=manualData run "$W/data" | grep PASSED
if [ -z "$PW13_SHOTS" ]; then
    N=$(grep -ho '!\[.*](\([a-z0-9_]*\)' docs/manual-src/chapters/*.md | sed 's/.*(//' | sort -u | tr '\n' ' ')
    PW7_SCALE=2 PW7_ONLY="m_playing $N" PW7_SIZES=1440x940 UI2_ONLY=pw7Shots run "$S" | tail -2
fi
rm -rf "$W/img"; python3 tools/make_manual.py "$S" "$W/data/data.json" "$W"
rm -f "$D"/img/*; cp "$W"/img/*.png "$D/img/"; cp "$W/index.html" "$D/index.html"
pdf() { node tools/pdf.js "$W/$1.html" "$W/$1.pdf" "$3" | head -1; python3 tools/pdf_index.py "$W/$1.pdf" "$D/$2.pdf"; }
pdf print Twisted-Tracker-Manual "TWISTED TRACKER MANUAL"; pdf keys Twisted-Tracker-Keys "TWISTED TRACKER KEYBOARD GUIDE"; pdf fx Twisted-Tracker-FX-Commands "TWISTED TRACKER FX COMMANDS"
ls -la "$D"/*.pdf "$D/help.zip"
