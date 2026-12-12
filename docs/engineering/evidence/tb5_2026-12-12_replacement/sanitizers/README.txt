ASan + UBSan (clang 18.1.3, -fsanitize=address,undefined -fno-omit-frame-pointer -O1 -g; ASAN_OPTIONS=detect_leaks=0:halt_on_error=1,
UBSAN_OPTIONS=print_stacktrace=1:halt_on_error=1), tools/gui_audit with PRV_TEST_VST3=OFF (a VST3 module can't link the sanitizer
runtime); TB7 hosts the Release build's VST3 test plug-ins (UI2_VST3_ROOT). Xvfb + openbox, Linux, 12 Dec 2026, code 1093d1d
(the Test Build 5 review corrections). Linux only: not native validation.
- ui2_test_asan_ubsan_full.txt   the whole ui2_test: 1107 / 1107, no sanitizer report (TB5-TB9 included, the new NEW-040 /
                                 NEW-041 / NEW-042 checks with them)
- planted_editor_uaf_asan.txt    UI2_ONLY=editorPresentation UI2_PLANT_EDITOR_UAF=1 (UBSan not halting): ASan's
                                 heap-use-after-free, exit 1 - the check can fail (the planted control)
