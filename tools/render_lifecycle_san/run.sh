#!/bin/sh
# Paula's Revenge - (CP19 review s2) build and run the render lifecycle harness under ASan + UBSan and TSan (Linux; g++ by default, CXX= to change). Local
# evidence only - not part of CI. Usage: run.sh <JUCE modules dir> <dir holding the app's JuceLibraryCode/JuceHeader.h> <out dir>
# The planted run must be REPORTED by each sanitizer; the normal run must come out clean.
set -u
CXX=${CXX:-g++}
MODS=$1; JLC=$2; OUT=$3
SRC=$(cd "$(dirname "$0")/../.." && pwd)
mkdir -p "$OUT"
DEFS="-DJUCE_GLOBAL_MODULE_SETTINGS_INCLUDED=1 -DJUCE_STANDALONE_APPLICATION=1 -DJUCE_USE_CURL=0 -DJUCE_WEB_BROWSER=0 -DJUCE_MODULE_AVAILABLE_juce_core=1 -DJUCE_MODULE_AVAILABLE_juce_events=1 -DJUCE_DISPLAY_SPLASH_SCREEN=0 -DJUCE_REPORT_APP_USAGE=0 -DDEBUG=1 -D_DEBUG=1"
INC="-I$SRC/Source -I$MODS -I$JLC"
for SAN in address,undefined thread; do
  TAG=$(echo $SAN | cut -c1-4)
  F="-std=gnu++20 -g -O1 -fno-omit-frame-pointer -fsanitize=$SAN $DEFS $INC"
  # (the harness gets the app's JuceHeader.h for the engine types; it links only juce_core and juce_events)
  $CXX $F -c "$MODS/juce_core/juce_core.cpp" -o "$OUT/core_$TAG.o" &&
  $CXX $F -c "$MODS/juce_core/juce_core_CompilationTime.cpp" -o "$OUT/ctime_$TAG.o" &&
  $CXX $F -c "$MODS/juce_events/juce_events.cpp" -o "$OUT/events_$TAG.o" &&
  $CXX $F -c "$SRC/tools/render_lifecycle_san/stubs.cpp" -o "$OUT/stubs_$TAG.o" &&
  $CXX $F -c "$SRC/Source/ui/RenderJob.cpp" -o "$OUT/renderjob_$TAG.o" &&
  $CXX $F -c "$SRC/tools/render_lifecycle_san/main.cpp" -o "$OUT/main_$TAG.o" &&
  $CXX -fsanitize=$SAN "$OUT/main_$TAG.o" "$OUT/renderjob_$TAG.o" "$OUT/core_$TAG.o" "$OUT/ctime_$TAG.o" "$OUT/events_$TAG.o" "$OUT/stubs_$TAG.o" -lpthread -ldl -lrt -o "$OUT/san_$TAG" || { echo "BUILD FAILED ($SAN)"; exit 1; }
  echo "== $SAN: normal"; "$OUT/san_$TAG" > "$OUT/normal_$TAG.txt" 2>&1; echo "exit $?" >> "$OUT/normal_$TAG.txt"; tail -3 "$OUT/normal_$TAG.txt"
  echo "== $SAN: planted"; "$OUT/san_$TAG" planted > "$OUT/planted_$TAG.txt" 2>&1; echo "exit $?" >> "$OUT/planted_$TAG.txt"; grep -m2 -E "ERROR: (AddressSanitizer|ThreadSanitizer)|WARNING: ThreadSanitizer" "$OUT/planted_$TAG.txt"; tail -1 "$OUT/planted_$TAG.txt"
done
