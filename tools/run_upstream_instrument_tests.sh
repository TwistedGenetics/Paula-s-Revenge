#!/bin/sh
# Upstream's own instrument tests, built against PAULA'S copies of the instruments (not upstream's): evidence that the
# code Paula ships passes the tests its authors wrote for the corrections Paula synced -
#   CHOPPAGE tests/test_core.cpp: PR-DSP-034 (ECHO tempo glide), PR-DSP-042 (slice reads only its own samples),
#                                 PR-DSP-043 (stutter timing), PR-AUD-033 (MIDI overflow), PR-AUD-034 (session access)
#   CRAFTY tests/host/synth_test.c: PR-DSP-039 (no clipping in band-limited user wavetables), PR-SW-007 (per-instance
#                                 scratch: the factory banks built both ways are bit-identical)
# Usage: tools/run_upstream_instrument_tests.sh <Choppage clone> <Crafty-Synth clone> [out-dir]
# The clones are checked out at the commits third_party/instruments.json pins (detached), only for their test files.
set -e
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
CHOP="$1"; CRAFTY="$2"; OUT="${3:-/tmp/prv-upstream-tests}"
mkdir -p "$OUT"
pin() { python3 -c "import json,sys; print(json.load(open('$ROOT/third_party/instruments.json'))['$1']['commit'])"; }
git -C "$CHOP" checkout -q --detach "$(pin choppage)"
git -C "$CRAFTY" checkout -q --detach "$(pin crafty)"
echo "== CHOPPAGE test_core.cpp at $(git -C "$CHOP" rev-parse --short HEAD), against Paula's third_party/choppage"
CXX="${CXX:-c++}"
$CXX -std=c++17 -O2 -I"$ROOT/third_party/choppage/include" -I"$ROOT/third_party/choppage/third_party/velociloops" \
    "$CHOP/tests/test_core.cpp" "$ROOT"/third_party/choppage/src/*.cpp \
    -lpthread -o "$OUT/chop_test_core"
(cd "$CHOP/tests" && "$OUT/chop_test_core") > "$OUT/choppage_test_core.log" 2>&1 && echo "   $(tail -1 "$OUT/choppage_test_core.log")" || { echo "   FAILED: see $OUT/choppage_test_core.log"; tail -5 "$OUT/choppage_test_core.log"; exit 1; }
echo "== CRAFTY synth_test.c at $(git -C "$CRAFTY" rev-parse --short HEAD), against Paula's third_party/crafty"
CC="${CC:-cc}"
C="$ROOT/third_party/crafty"
$CC -O2 -std=c99 -Wall -Wextra -Wno-unused-function -I"$C/core" -I"$C/dsp" -I"$C/gen" -I"$CRAFTY/src/app" \
    "$CRAFTY/tests/host/synth_test.c" "$C/core/cr_patch.c" "$C/core/cr_arp.c" "$C/core/cr_text.c" "$C/dsp/cr_synth.c" "$C/dsp/cr_wt.c" "$C/dsp/cr_filter.c" "$C/dsp/cr_fx.c" \
    -lm -o "$OUT/crafty_synth_test"
"$OUT/crafty_synth_test" "$OUT" > "$OUT/crafty_synth_test.log" 2>&1 && echo "   $(tail -1 "$OUT/crafty_synth_test.log")" || { echo "   FAILED: see $OUT/crafty_synth_test.log"; tail -5 "$OUT/crafty_synth_test.log"; exit 1; }
