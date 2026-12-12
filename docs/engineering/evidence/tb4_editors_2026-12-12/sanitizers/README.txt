ASan + UBSan (clang 18.1.3, -fsanitize=address,undefined -fno-omit-frame-pointer -O1 -g; ASAN_OPTIONS=detect_leaks=0:halt_on_error=1,
UBSAN_OPTIONS=print_stacktrace=1:halt_on_error=1), tools/gui_audit built with PRV_TEST_VST3=OFF (a VST3 shared module can't link
the sanitizer runtime); TB7 hosts the normal (Release) build's VST3 test plug-ins via UI2_VST3_ROOT - uninstrumented plug-ins in
an instrumented host. Xvfb + openbox, Linux, this cloud VM, 12 Dec 2026, code b3bed20.
- asan_ubsan_editorReproduction.txt   TB5  7 / 7, no sanitizer report
- asan_ubsan_editorPresentation.txt   TB6 36 / 36, no sanitizer report
- asan_ubsan_nativeEditors.txt        TB7  8 / 8 (real VST3s, X11 views), no sanitizer report
- planted_editor_uaf_ubsan.txt        UI2_PLANT_EDITOR_UAF=1: an editor read after DETACH deleted it - UBSan's vptr check stops it
- planted_editor_uaf_asan.txt         the same with UBSan not halting: ASan heap-use-after-free, freed in
                                      PluginEditorArea::releaseEditor <- PluginHost::openWindow (the DETACH path), exit 1
- planted_access.txt                  UI2_PLANT_END=access: ASan SEGV report, exit 1
- full ui2_test under the sanitizers: ui2_test_asan_ubsan_full.txt (if present)
