cmake_minimum_required(VERSION 3.22)
project(prvgui LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 20)
set(PRV_SOURCE ${CMAKE_CURRENT_SOURCE_DIR}/../.. CACHE PATH "Paula's Revenge source")
# JUCE_DIR: pass -DJUCE_DIR=<juce checkout>
set(PRV_STEMS OFF CACHE BOOL "" FORCE)
set(PRV_BUILD_TESTS OFF CACHE BOOL "" FORCE)
# (Beta 3.1) the tools drive the message loop themselves (MessageManager::runDispatchLoopUntil), which JUCE only provides
# with modal loops allowed: for the tools and the JUCE code compiled with them (the app's own build is not affected)
add_compile_definitions(JUCE_MODAL_LOOPS_PERMITTED=1)
# (NEW-031) Windows: debug information in the test tools' build, so that ui2_test's run guard can name the function, file and
# line of a crash (ui2_test.pdb beside ui2_test.exe). The shipped app is built separately and is not affected
if(MSVC)
    add_compile_options(/Z7)
endif()
add_subdirectory(${PRV_SOURCE} prv)
add_executable(gui_audit gui_audit.cpp)
target_include_directories(gui_audit PRIVATE ${PRV_SOURCE}/Source $<TARGET_PROPERTY:PaulasRevenge,INCLUDE_DIRECTORIES>)
target_compile_definitions(gui_audit PRIVATE $<TARGET_PROPERTY:PaulasRevenge,COMPILE_DEFINITIONS>)
target_link_libraries(gui_audit PRIVATE PaulasRevenge prv_engine)

# (UI-2) the acceptance tests: controls, resizing, high-DPI, keyboard, GUI performance, the audio thread
add_executable(ui2_test ${CMAKE_CURRENT_SOURCE_DIR}/ui2_test.cpp ${CMAKE_CURRENT_SOURCE_DIR}/run_guard.cpp ${CMAKE_CURRENT_SOURCE_DIR}/native_check.cpp)
if(APPLE)
    # (TB4 owner feedback) the native editor checks: the NSView and window as the window server has them
    target_sources(ui2_test PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/native_check_mac.mm)
endif()
if(MSVC)
    target_link_options(ui2_test PRIVATE /DEBUG /OPT:REF)
endif()
if(WIN32)
    target_link_libraries(ui2_test PRIVATE dbghelp psapi)
    target_sources(ui2_test PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/native_focus_win.cpp)   # (NEW-043) the focus as Windows has it
endif()
target_include_directories(ui2_test PRIVATE $<TARGET_PROPERTY:gui_audit,INCLUDE_DIRECTORIES>)
target_compile_definitions(ui2_test PRIVATE $<TARGET_PROPERTY:PaulasRevenge,COMPILE_DEFINITIONS>)
target_link_libraries(ui2_test PRIVATE PaulasRevenge prv_engine)
if(TARGET prv_lame)
    add_dependencies(ui2_test prv_lame)
    target_compile_definitions(ui2_test PRIVATE PRV_LAME_PATH="$<TARGET_FILE:prv_lame>")   # (EXPORT MP3)
endif()

# (UI-4) the 13 synth pages: shots and layout / mapping checks
add_executable(ui4_shots ${CMAKE_CURRENT_SOURCE_DIR}/ui4_shots.cpp)
target_include_directories(ui4_shots PRIVATE $<TARGET_PROPERTY:gui_audit,INCLUDE_DIRECTORIES>)
target_compile_definitions(ui4_shots PRIVATE $<TARGET_PROPERTY:PaulasRevenge,COMPILE_DEFINITIONS>)
target_link_libraries(ui4_shots PRIVATE PaulasRevenge prv_engine)

# (Beta 1.1) CHOPPAGE's panel under every skin - compared across skins and builds with compare_chop.py
add_executable(chop_shots ${CMAKE_CURRENT_SOURCE_DIR}/chop_shots.cpp)
target_include_directories(chop_shots PRIVATE $<TARGET_PROPERTY:gui_audit,INCLUDE_DIRECTORIES>)
target_compile_definitions(chop_shots PRIVATE $<TARGET_PROPERTY:PaulasRevenge,COMPILE_DEFINITIONS>)
target_link_libraries(chop_shots PRIVATE PaulasRevenge prv_engine)

# (TB4 owner feedback, native validation) two VST3 test plug-ins - an effect and an instrument, each with a plain JUCE editor -
# built with ui2_test, which hosts them through the app's own PluginHost: real VST3s whose editors are native views (an NSView,
# an HWND, an X11 window) embedded in the FX and instrument pages and DETACHed to windows. Never installed or shipped; on the
# Mac, Apple's own Audio Units are hosted as well. -DPRV_TEST_VST3=OFF leaves them out (the native checks then say NOT RUN)
option(PRV_TEST_VST3 "Build the VST3 test plug-ins for ui2_test's native editor checks" ON)
if(PRV_TEST_VST3)
    foreach(kind FX SYNTH)
        if(kind STREQUAL "SYNTH")
            set(prv_is_synth TRUE)
            set(prv_code Ptsy)
            set(prv_cat Instrument)
            set(prv_synth_def 1)
        else()
            set(prv_is_synth FALSE)
            set(prv_code Ptfx)
            set(prv_cat Fx)
            set(prv_synth_def 0)
        endif()
        juce_add_plugin(PrvTest${kind}
            VERSION 1.0.0
            COMPANY_NAME "PRV Tests"
            BUNDLE_ID "com.twistedgenetics.prvtest.${kind}"
            PLUGIN_MANUFACTURER_CODE Prvt
            PLUGIN_CODE ${prv_code}
            FORMATS VST3
            PRODUCT_NAME "PRV Test ${kind}"
            IS_SYNTH ${prv_is_synth}
            NEEDS_MIDI_INPUT ${prv_is_synth}
            VST3_CATEGORIES ${prv_cat}
            COPY_PLUGIN_AFTER_BUILD FALSE)
        target_sources(PrvTest${kind} PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/test_vst3/TestVst3.cpp)
        target_compile_definitions(PrvTest${kind} PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0
                                   JUCE_DISPLAY_SPLASH_SCREEN=0 PRV_TEST_SYNTH=${prv_synth_def})
        target_link_libraries(PrvTest${kind} PRIVATE juce::juce_audio_utils PUBLIC juce::juce_recommended_config_flags)
        juce_generate_juce_header(PrvTest${kind})
        add_dependencies(ui2_test PrvTest${kind}_VST3)
    endforeach()
    # ui2_test finds them under its own build folder
    target_compile_definitions(ui2_test PRIVATE PRV_TEST_VST3_ROOT="${CMAKE_CURRENT_BINARY_DIR}")
endif()
