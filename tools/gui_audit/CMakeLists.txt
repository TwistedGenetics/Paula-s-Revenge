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
add_executable(ui2_test ${CMAKE_CURRENT_SOURCE_DIR}/ui2_test.cpp ${CMAKE_CURRENT_SOURCE_DIR}/run_guard.cpp)
if(MSVC)
    target_link_options(ui2_test PRIVATE /DEBUG /OPT:REF)
endif()
if(WIN32)
    target_link_libraries(ui2_test PRIVATE dbghelp psapi)
endif()
target_include_directories(ui2_test PRIVATE $<TARGET_PROPERTY:gui_audit,INCLUDE_DIRECTORIES>)
target_compile_definitions(ui2_test PRIVATE $<TARGET_PROPERTY:PaulasRevenge,COMPILE_DEFINITIONS>)
target_link_libraries(ui2_test PRIVATE PaulasRevenge prv_engine)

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
