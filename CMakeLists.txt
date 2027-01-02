cmake_minimum_required(VERSION 3.22)

project(PaulasRevenge VERSION 1.01.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "Minimum macOS version")

option(PRV_BUILD_TESTS "Build the engine test program" ON)

# JUCE: use a local checkout if given (-DJUCE_DIR=...), otherwise fetch it
if(JUCE_DIR)
    add_subdirectory(${JUCE_DIR} JUCE)
else()
    include(FetchContent)
    FetchContent_Declare(JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG        8.0.4
        GIT_SHALLOW    TRUE)
    FetchContent_MakeAvailable(JUCE)
endif()

# HELIX (Jamie's Twisted-Helix synth engine, vendored in third_party/helix-core)
file(GLOB PRV_HELIX_SRC CONFIGURE_DEPENDS third_party/helix-core/src/*.cpp)
add_library(helix_core STATIC ${PRV_HELIX_SRC})
target_include_directories(helix_core PUBLIC third_party/helix-core/include)
set_target_properties(helix_core PROPERTIES CXX_STANDARD 17 POSITION_INDEPENDENT_CODE ON)
if(MSVC)
    target_compile_definitions(helix_core PRIVATE _USE_MATH_DEFINES NOMINMAX)
    target_compile_options(helix_core PRIVATE /W0 /bigobj)
else()
    target_compile_options(helix_core PRIVATE -w)
endif()

# CRAFTY (Jamie's Crafty Synth engine, vendored in third_party/crafty)
add_library(crafty_core STATIC
    third_party/crafty/core/cr_patch.c
    third_party/crafty/core/cr_arp.c
    third_party/crafty/core/cr_text.c
    third_party/crafty/dsp/cr_filter.c
    third_party/crafty/dsp/cr_fx.c
    third_party/crafty/dsp/cr_synth.c
    third_party/crafty/dsp/cr_wt.c
    third_party/crafty/host/cr_inst.c
    third_party/crafty/host/cr_proto.c
    third_party/crafty/host/cr_wav.c
    third_party/crafty/host/cr_tables.c)
target_include_directories(crafty_core PUBLIC
    third_party/crafty/core third_party/crafty/dsp third_party/crafty/host third_party/crafty/gen)
set_target_properties(crafty_core PROPERTIES C_STANDARD 11 POSITION_INDEPENDENT_CODE ON)
if(MSVC)
    target_compile_definitions(crafty_core PRIVATE _USE_MATH_DEFINES _CRT_SECURE_NO_WARNINGS)
    target_compile_options(crafty_core PRIVATE /W0)
else()
    target_compile_options(crafty_core PRIVATE -w)
endif()

# CHOPPAGE (Jamie's break chopper, vendored in third_party/choppage): its engine, plain C++
add_library(choppage_core STATIC
    third_party/choppage/src/Akaizer.cpp
    third_party/choppage/src/Analysis.cpp
    third_party/choppage/src/RexFile.cpp
    third_party/choppage/src/Preset.cpp
    third_party/choppage/src/AudioFile.cpp
    third_party/choppage/src/Engine.cpp
    third_party/choppage/src/Generator.cpp
    third_party/choppage/src/Params.cpp
    third_party/choppage/src/PerfFx.cpp
    third_party/choppage/src/Session.cpp
    third_party/choppage/src/SliceVoice.cpp
    third_party/choppage/src/SoundChain.cpp
    third_party/choppage/src/TransientDetector.cpp)
target_include_directories(choppage_core PUBLIC third_party/choppage/include)
set_target_properties(choppage_core PROPERTIES POSITION_INDEPENDENT_CODE ON)
find_package(Threads REQUIRED)
target_link_libraries(choppage_core PUBLIC Threads::Threads)
if(MSVC)
    target_compile_definitions(choppage_core PRIVATE _USE_MATH_DEFINES NOMINMAX _CRT_SECURE_NO_WARNINGS)
    target_compile_options(choppage_core PRIVATE /W0)
else()
    target_compile_options(choppage_core PRIVATE -w)
endif()

# Plain C++ tracker engine (no JUCE) - shared by the plugin and the tests
add_library(prv_engine STATIC
    Source/engine/Player.cpp
    Source/engine/ModuleIO.cpp
    Source/engine/SongOps.cpp
    Source/engine/Commands.cpp
    Source/engine/TimeStretch.cpp
    Source/engine/Slicer.cpp
    Source/engine/MixerTypes.cpp
    Source/engine/Effects.cpp
    Source/engine/StudioFx.cpp
    Source/engine/StudioFx2.cpp
    Source/engine/Modulation.cpp
    Source/engine/DeviceMods.cpp
    Source/engine/FactoryTables.cpp
    Source/engine/FxLibrary.cpp
    Source/engine/Mixer.cpp
    Source/engine/PluginSynth.cpp
    Source/engine/MidiOut.cpp
    Source/engine/Bounce.cpp
    Source/engine/Chords.cpp
    Source/engine/Blep.cpp
    Source/engine/Capture.cpp
    Source/engine/ChordDetect.cpp
    Source/engine/Recorder.cpp
    Source/engine/SampleTools.cpp
    Source/engine/CvOut.cpp
    Source/engine/Utility.cpp
    Source/engine/Groove.cpp
    Source/engine/BreakTools.cpp
    Source/engine/BreakLab.cpp
    Source/engine/DrumLayers.cpp
    Source/engine/StretchSync.cpp
    Source/engine/Radio.cpp
    Source/engine/RadioFormats.cpp
    Source/engine/ChordDatabase.cpp
    Source/engine/BuiltinSynths.cpp
    Source/engine/DrumLab.cpp
    Source/engine/DrumLabOps.cpp
    Source/engine/ReeseSynth.cpp
    Source/engine/RaveSynth.cpp
    Source/engine/RomSynth.cpp
    Source/engine/RomBank.cpp
    Source/engine/MorphFilter.cpp
    Source/engine/MorphSynth.cpp
    Source/engine/AcidSynth.cpp
    Source/engine/Tg101Synth.cpp
    Source/engine/HelixSynth.cpp
    Source/engine/CraftySynth.cpp
    Source/engine/DrumSynth.cpp
    Source/engine/MegaFilter.cpp
    Source/engine/mega/Filter.cpp
    Source/engine/PadSynth.cpp
    Source/engine/LiveFx.cpp
    Source/engine/Crunch.cpp
    Source/engine/LowEnd.cpp
    Source/engine/GearMaps.cpp
    Source/engine/AkaiSysex.cpp)
target_include_directories(prv_engine PUBLIC Source)
target_link_libraries(prv_engine PRIVATE helix_core crafty_core)
# STEMS: Demucs v4 in ONNX Runtime (Microsoft's prebuilt library, downloaded here; shipped with the app)
if(APPLE OR WIN32)
    option(PRV_STEMS "Build STEMS (ONNX Runtime)" ON)
else()
    option(PRV_STEMS "Build STEMS (ONNX Runtime)" OFF)
endif()
target_sources(prv_engine PRIVATE Source/engine/stems/Stems.cpp)
if(PRV_STEMS)
    set(ORT_VERSION 1.20.1)
    if(APPLE)
        set(ORT_URL https://github.com/microsoft/onnxruntime/releases/download/v${ORT_VERSION}/onnxruntime-osx-universal2-${ORT_VERSION}.tgz)
    elseif(WIN32)
        set(ORT_URL https://github.com/microsoft/onnxruntime/releases/download/v${ORT_VERSION}/onnxruntime-win-x64-${ORT_VERSION}.zip)
    else()
        set(ORT_URL https://github.com/microsoft/onnxruntime/releases/download/v${ORT_VERSION}/onnxruntime-linux-x64-${ORT_VERSION}.tgz)
    endif()
    # (v1.00) ONNX Runtime: GitHub's release first; if that fails (its downloads went 404 for a while), the same
    # version from NuGet, laid out the same way (include/, lib/, LICENSE). Kept in _deps/onnxruntime-src (cached in CI)
    set(ORT_DIR ${CMAKE_BINARY_DIR}/_deps/onnxruntime-src)
    if(NOT EXISTS ${ORT_DIR}/include/onnxruntime_cxx_api.h)
        set(ORT_TMP ${CMAKE_BINARY_DIR}/_deps/onnxruntime-tmp)
        file(REMOVE_RECURSE ${ORT_TMP} ${ORT_DIR})
        file(MAKE_DIRECTORY ${ORT_TMP})
        get_filename_component(ORT_ARCHIVE_NAME ${ORT_URL} NAME)
        set(ORT_OK FALSE)
        foreach(ORT_TRY RANGE 1 3)
            file(DOWNLOAD ${ORT_URL} ${ORT_TMP}/${ORT_ARCHIVE_NAME} STATUS ORT_ST)
            list(GET ORT_ST 0 ORT_CODE)
            if(ORT_CODE EQUAL 0)
                set(ORT_OK TRUE)
                break()
            endif()
            message(STATUS "ONNX Runtime from GitHub: try ${ORT_TRY} failed (${ORT_ST})")
        endforeach()
        if(ORT_OK)
            file(ARCHIVE_EXTRACT INPUT ${ORT_TMP}/${ORT_ARCHIVE_NAME} DESTINATION ${ORT_TMP}/x)
            file(GLOB ORT_TOP LIST_DIRECTORIES true ${ORT_TMP}/x/onnxruntime-*)
            file(RENAME ${ORT_TOP} ${ORT_DIR})
        else()
            message(STATUS "ONNX Runtime: from NuGet instead")
            set(ORT_NUPKG https://api.nuget.org/v3-flatcontainer/microsoft.ml.onnxruntime/${ORT_VERSION}/microsoft.ml.onnxruntime.${ORT_VERSION}.nupkg)
            file(DOWNLOAD ${ORT_NUPKG} ${ORT_TMP}/ort.zip STATUS ORT_ST)
            list(GET ORT_ST 0 ORT_CODE)
            if(NOT ORT_CODE EQUAL 0)
                message(FATAL_ERROR "ONNX Runtime ${ORT_VERSION}: neither GitHub nor NuGet would download it (${ORT_ST}) - or build with -DPRV_STEMS=OFF")
            endif()
            file(ARCHIVE_EXTRACT INPUT ${ORT_TMP}/ort.zip DESTINATION ${ORT_TMP}/n)
            set(N ${ORT_TMP}/n)
            file(MAKE_DIRECTORY ${ORT_DIR}/lib)
            file(COPY ${N}/build/native/include/ DESTINATION ${ORT_DIR}/include)
            file(GLOB ORT_LIC ${N}/LICENSE*)
            if(ORT_LIC)
                list(GET ORT_LIC 0 ORT_LIC1)
                file(COPY_FILE ${ORT_LIC1} ${ORT_DIR}/LICENSE)
            endif()
            if(APPLE)
                # one universal dylib from the two, named and identified as the GitHub one is
                execute_process(COMMAND lipo -create ${N}/runtimes/osx-arm64/native/libonnxruntime.dylib ${N}/runtimes/osx-x64/native/libonnxruntime.dylib
                                        -output ${ORT_DIR}/lib/libonnxruntime.${ORT_VERSION}.dylib RESULT_VARIABLE ORT_R)
                if(NOT ORT_R EQUAL 0)
                    message(FATAL_ERROR "ONNX Runtime: lipo failed")
                endif()
                execute_process(COMMAND install_name_tool -id @rpath/libonnxruntime.${ORT_VERSION}.dylib ${ORT_DIR}/lib/libonnxruntime.${ORT_VERSION}.dylib)
            elseif(WIN32)
                file(COPY ${N}/runtimes/win-x64/native/onnxruntime.dll ${N}/runtimes/win-x64/native/onnxruntime.lib DESTINATION ${ORT_DIR}/lib)
            else()
                file(COPY_FILE ${N}/runtimes/linux-x64/native/libonnxruntime.so ${ORT_DIR}/lib/libonnxruntime.so.${ORT_VERSION})
            endif()
        endif()
        file(REMOVE_RECURSE ${ORT_TMP})
    endif()
    add_library(prv_onnxruntime SHARED IMPORTED GLOBAL)
    if(APPLE)
        set(ORT_LIB ${ORT_DIR}/lib/libonnxruntime.${ORT_VERSION}.dylib)
        set_target_properties(prv_onnxruntime PROPERTIES IMPORTED_LOCATION ${ORT_LIB})
    elseif(WIN32)
        set(ORT_LIB ${ORT_DIR}/lib/onnxruntime.dll)
        set_target_properties(prv_onnxruntime PROPERTIES IMPORTED_LOCATION ${ORT_LIB} IMPORTED_IMPLIB ${ORT_DIR}/lib/onnxruntime.lib)
    else()
        set(ORT_LIB ${ORT_DIR}/lib/libonnxruntime.so.${ORT_VERSION})
        set_target_properties(prv_onnxruntime PROPERTIES IMPORTED_LOCATION ${ORT_LIB} IMPORTED_SONAME libonnxruntime.so.1)
    endif()
    set_target_properties(prv_onnxruntime PROPERTIES INTERFACE_INCLUDE_DIRECTORIES ${ORT_DIR}/include)
    target_sources(prv_engine PRIVATE Source/engine/stems/OnnxModel.cpp)
    target_link_libraries(prv_engine PUBLIC prv_onnxruntime)
    target_compile_definitions(prv_engine PUBLIC PRV_STEMS=1)
else()
    target_sources(prv_engine PRIVATE Source/engine/stems/OnnxNone.cpp)
endif()

# the internet radio's AAC: the computer's own decoder (none on Linux, where only the tests run)
if(APPLE)
    target_sources(prv_engine PRIVATE Source/engine/aac/AacMac.cpp)
    target_link_libraries(prv_engine PUBLIC "-framework AudioToolbox" "-framework CoreFoundation")
elseif(WIN32)
    target_sources(prv_engine PRIVATE Source/engine/aac/AacWin.cpp)
    target_link_libraries(prv_engine PUBLIC mfplat mfuuid wmcodecdspuuid ole32)
else()
    target_sources(prv_engine PRIVATE Source/engine/aac/AacNone.cpp)
endif()
set_target_properties(prv_engine PROPERTIES POSITION_INDEPENDENT_CODE ON)

# v0.8: the standalone app only (no plug-in builds)
set(PRV_FORMATS Standalone)

juce_add_plugin(PaulasRevenge
    COMPANY_NAME "Twisted Genetics"
    BUNDLE_ID "com.twistedgenetics.paulasrevenge"
    # (PF-010, owner's decision at checkpoint 4) the application is "Twisted Tracker". The bundle identifier and the
    # manufacturer / plug-in codes are unchanged, as are the settings file and the data folders (still "Paula's Revenge").
    PRODUCT_NAME "Twisted Tracker"
    PLUGIN_MANUFACTURER_CODE Twgn
    PLUGIN_CODE PlRv
    FORMATS ${PRV_FORMATS}
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    COPY_PLUGIN_AFTER_BUILD FALSE
    VST3_CATEGORIES Instrument Synth Sampler
    AU_MAIN_TYPE kAudioUnitType_MusicDevice
    MICROPHONE_PERMISSION_ENABLED TRUE
    MICROPHONE_PERMISSION_TEXT "Twisted Tracker records audio into instruments on its SAMPLE page."
    # INTERNET RADIO: many stations stream over plain http
    PLIST_TO_MERGE "<plist><dict><key>NSAppTransportSecurity</key><dict><key>NSAllowsArbitraryLoads</key><true/></dict></dict></plist>"
    ICON_BIG "${CMAKE_CURRENT_SOURCE_DIR}/Resources/icon_1024.png"
    ICON_SMALL "${CMAKE_CURRENT_SOURCE_DIR}/Resources/icon_32.png")

juce_generate_juce_header(PaulasRevenge)

target_sources(PaulasRevenge PRIVATE
    Source/PluginProcessor.cpp
    Source/History.cpp
    Source/PluginUndo.cpp
    Source/PluginEditor.cpp
    Source/EditorModern.cpp
    Source/EditorPolarR2.cpp
    Source/EditorProject.cpp
    Source/Mp3Export.cpp
    Source/SongFile.cpp
    Source/TableBankFile.cpp
    Source/ui/PixelFont.cpp
    Source/ui/Widgets.cpp
    Source/ui/PolarScheme.cpp Source/ui/SchemeFile.cpp Source/ui/modern/ModernTheme.cpp Source/ui/modern/PolarPaint.cpp
    Source/ui/PatternEditor.cpp
    Source/ui/Panels.cpp
    Source/ui/LanePads.cpp
    Source/ui/PhraseView.cpp
    Source/ui/EnginePage.cpp
    Source/ui/DrumLabPage.cpp
    Source/ui/DrumLabEditor.cpp
    Source/ui/HelixTables.cpp
    Source/ui/LivePage.cpp
    Source/ui/VisualsPage.cpp
    Source/ui/Spectrum.cpp
    Source/ui/SampleEditor.cpp
    Source/ui/SampleBrowser.cpp
    Source/ui/ParamsPage.cpp
    Source/ui/ArrangePage.cpp
    Source/ui/MixerPage.cpp
    Source/ui/ModPage.cpp
    Source/ui/BankEdit.cpp
    Source/ui/BankDock.cpp
    Source/ui/ModMatrix.cpp
    Source/ui/ModOverview.cpp
    Source/ui/PluginParamList.cpp
    Source/ui/FeedbackStore.cpp
    Source/ui/ModGraph.cpp
    Source/ui/PresetBrowser.cpp
    Source/ui/DeviceModPanel.cpp
    Source/ui/GateStepEditor.cpp
    Source/ui/AutomationPanel.cpp
    Source/ui/SeqEditor.cpp
    Source/ui/CommandPicker.cpp
    Source/ui/SynthPage.cpp
    Source/ui/MidiOutPage.cpp
    Source/ui/AkaiPanel.cpp
    Source/ui/HelpPage.cpp
    Source/ui/ChordsPage.cpp
    Source/ui/ChordPicker.cpp
    Source/ui/CommandPalette.cpp
    Source/ui/NotesPanel.cpp
    Source/ui/StoragePage.cpp
    Source/ui/BreakPage.cpp
    Source/ui/BreakPagePaint.cpp
    Source/ui/BreakPageLayers.cpp
    Source/ui/TablePage.cpp
    Source/ui/SamplePage.cpp
    Source/ui/CvPage.cpp
    Source/ui/EqGraph.cpp
    Source/ui/BouncePanel.cpp
    Source/ui/RangeExportPanel.cpp
    Source/ui/RenderJob.cpp
    Source/ui/RadioPage.cpp
    Source/RadioHost.cpp
    Source/Diagnostics.cpp
    Source/StemsJob.cpp
    Source/OutputFollower.cpp
    Source/PluginHost.cpp
    Source/PluginWindowFront.cpp
    Source/SystemMotion.cpp
    Source/ui/LogoMark.cpp
    Source/ClipboardImage.cpp
    Source/ui/PluginEditorArea.cpp
    Source/MidiOutHost.cpp
    Source/StandaloneApp.cpp
    # CHOPPAGE's own window and the processor Paula hosts (third_party/choppage/desktop)
    third_party/choppage/desktop/ChoppageProcessor.cpp
    third_party/choppage/desktop/ChoppageEditor.cpp
    third_party/choppage/desktop/ChopUI/Widgets.cpp
    third_party/choppage/desktop/ChopUI/Tabs.cpp)
# (PW-WP3) projects, archives, notes files, storage: plain files and JUCE, used by the app and tested by prv_project_test
set(PRV_PROJECT_SOURCES Source/project/FileSafe.cpp Source/project/ZipStream.cpp Source/project/NotesSync.cpp Source/project/ProjectAssets.cpp
    Source/project/ProjectFolder.cpp Source/project/ProjectArchive.cpp Source/project/Installer.cpp Source/project/StorageLocations.cpp)
add_library(prv_miniz STATIC third_party/miniz/miniz.c)
target_include_directories(prv_miniz PUBLIC third_party/miniz)
target_compile_definitions(prv_miniz PUBLIC MINIZ_NO_ZLIB_COMPATIBLE_NAMES MINIZ_NO_STDIO)
target_sources(PaulasRevenge PRIVATE ${PRV_PROJECT_SOURCES})
target_include_directories(PaulasRevenge PRIVATE third_party/choppage/desktop)
file(READ third_party/instruments.json PRV_INSTRUMENTS_JSON)
# (Private Beta 1) the build's identity in the DIAGNOSTICS log and report, for bug reports: a label ("beta.1" on a beta
# branch, empty on main) and the commit it was built from (read when CMake configures; CI configures every build)
set(PRV_BUILD_LABEL "pw.21" CACHE STRING "pre-release label shown after the version in DIAGNOSTICS (e.g. beta.1)")
execute_process(COMMAND git rev-parse --short=12 HEAD WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
                OUTPUT_VARIABLE PRV_GIT_COMMIT OUTPUT_STRIP_TRAILING_WHITESPACE ERROR_QUIET)
if(NOT PRV_GIT_COMMIT)
    set(PRV_GIT_COMMIT "unknown")
endif()
target_compile_definitions(PaulasRevenge PRIVATE PRV_BUILD_LABEL="${PRV_BUILD_LABEL}" PRV_GIT_COMMIT="${PRV_GIT_COMMIT}")
string(JSON PRV_CHOPPAGE_VERSION GET "${PRV_INSTRUMENTS_JSON}" choppage version)
target_compile_definitions(PaulasRevenge PRIVATE PRV_EMBED_CHOPPAGE=1 PRV_CHOPPAGE_VERSION="${PRV_CHOPPAGE_VERSION}")

if(APPLE)
    target_sources(PaulasRevenge PRIVATE Source/mac/FullScreen.mm Source/mac/DefaultOutput.cpp Source/mac/PluginWindowFront.mm Source/mac/SystemMotion.mm Source/mac/ClipboardImage.mm)
elseif(WIN32)
    target_sources(PaulasRevenge PRIVATE Source/win/DefaultOutput.cpp)
    target_link_libraries(PaulasRevenge PRIVATE ole32)
endif()

target_compile_definitions(PaulasRevenge PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0
    JUCE_REPORT_APP_USAGE=0
    JUCE_USE_CUSTOM_PLUGIN_STANDALONE_APP=1
    JUCE_PLUGINHOST_VST3=1
    JUCE_PLUGINHOST_AU=$<IF:$<PLATFORM_ID:Darwin>,1,0>
    JUCE_WASAPI=1
    JUCE_DIRECTSOUND=1)

# ASIO (Windows, v0.89): with -DPRV_ASIO_SDK=<the ASIO SDK folder> (the build fetches it from Steinberg; see build.yml),
# the app can play through an interface's ASIO driver - straight to the hardware, past Windows' sound processing.
# ASIO is a trademark and software of Steinberg Media Technologies GmbH (used under Steinberg's ASIO licence agreement)
set(PRV_ASIO_SDK "" CACHE PATH "The Steinberg ASIO SDK folder (Windows): builds in ASIO")
# (Windows candidate, 14 Dec 2026) the SDK is pinned to 2.3.4 (2025-10-15), the version Test Build 3 built with: its interface
# declares long, which JUCE 8.0.4's ASIO code is written against (Steinberg's newer SDKs declare ASIOInt32 and do not compile
# with it). asio.h and asiosys.h are pinned by SHA-256 of their text (line endings ignored: an archive may carry CRLF);
# iasiodrv.h by its interface (copies differ in their include lines), its hash printed so it can be recorded against
# Steinberg's archive. Anything else stops the configure: an SDK is either the pinned one or not used.
# PRV_REQUIRE_ASIO=ON (distribution builds): no ASIO stops the configure - no ASIO-less Windows package by accident.
option(PRV_REQUIRE_ASIO "Windows: stop if ASIO can't be built in (distribution builds)" OFF)
set(PRV_ASIO_PINNED_VERSION "2.3.4")
set(PRV_ASIO_PIN_asio.h    "6d83d9b6815d21c002b055c628860e8b0a1ca94c5ae1d9d18f137e308ba98096")
set(PRV_ASIO_PIN_asiosys.h "387fc21d036c3f39d7f74704bebb1e9cfe0bd8564ccd48088827162b06afe583")
function(prv_asio_text_sha256 file out)
    file(READ "${file}" t)
    string(REPLACE "\r" "" t "${t}")
    string(SHA256 h "${t}")
    set(${out} "${h}" PARENT_SCOPE)
endfunction()
set(PRV_ASIO_ON OFF)
if(WIN32 AND PRV_ASIO_SDK)
    set(_asio "${PRV_ASIO_SDK}/common")
    foreach(f asio.h asiosys.h iasiodrv.h)
        if(NOT EXISTS "${_asio}/${f}")
            message(FATAL_ERROR "ASIO: ${_asio}/${f} is missing - not the pinned ASIO SDK ${PRV_ASIO_PINNED_VERSION}")
        endif()
    endforeach()
    foreach(f asio.h asiosys.h)
        prv_asio_text_sha256("${_asio}/${f}" h)
        if(NOT h STREQUAL "${PRV_ASIO_PIN_${f}}")
            message(FATAL_ERROR "ASIO: ${f} is not ASIO SDK ${PRV_ASIO_PINNED_VERSION}'s (text SHA-256 ${h}, pinned ${PRV_ASIO_PIN_${f}})")
        endif()
    endforeach()
    file(READ "${_asio}/iasiodrv.h" _iasio)
    if(_iasio MATCHES "ASIOInt32" OR NOT _iasio MATCHES "getChannels\\(long \\*numInputChannels, long \\*numOutputChannels\\)")
        message(FATAL_ERROR "ASIO: iasiodrv.h is not ASIO SDK ${PRV_ASIO_PINNED_VERSION}'s interface (JUCE 8.0.4 needs its long declarations)")
    endif()
    prv_asio_text_sha256("${_asio}/iasiodrv.h" _ih)
    set(PRV_ASIO_ON ON)
    message(STATUS "ASIO: on - ASIO SDK ${PRV_ASIO_PINNED_VERSION} (${PRV_ASIO_SDK}); asio.h, asiosys.h as pinned; iasiodrv.h text SHA-256 ${_ih}")
    target_compile_definitions(PaulasRevenge PUBLIC JUCE_ASIO=1 PRV_ASIO_SDK_VERSION="${PRV_ASIO_PINNED_VERSION}")
    target_include_directories(PaulasRevenge PRIVATE "${_asio}")
elseif(WIN32)
    message(STATUS "ASIO: off (no PRV_ASIO_SDK)")
endif()
if(WIN32 AND PRV_REQUIRE_ASIO AND NOT PRV_ASIO_ON)
    message(FATAL_ERROR "ASIO: required (PRV_REQUIRE_ASIO=ON) but not built in - a Windows package without ASIO is never distributed")
endif()

# STEMS: ONNX Runtime goes with the app (inside the Mac bundle, next to the Windows .exe)
if(PRV_STEMS)
    if(APPLE)
        set_target_properties(PaulasRevenge_Standalone PROPERTIES BUILD_RPATH "@executable_path/../Frameworks" INSTALL_RPATH "@executable_path/../Frameworks")
        add_custom_command(TARGET PaulasRevenge_Standalone POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E make_directory "$<TARGET_BUNDLE_CONTENT_DIR:PaulasRevenge_Standalone>/Frameworks"
            COMMAND ${CMAKE_COMMAND} -E copy_if_different ${ORT_LIB} "$<TARGET_BUNDLE_CONTENT_DIR:PaulasRevenge_Standalone>/Frameworks/"
            VERBATIM)   # (the ' in "Paula's Revenge" needs quoting)
    elseif(WIN32)
        add_custom_command(TARGET PaulasRevenge_Standalone POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different ${ORT_LIB} "$<TARGET_FILE_DIR:PaulasRevenge_Standalone>"
            VERBATIM)
    endif()
endif()

# EXPORT MP3 (PF-020): LAME 4.1, a program of its own beside the app's, with its licence, its whole source and how it is built (third_party/lame/SOURCE.md). Not on Windows yet
if(NOT WIN32)
    set(PRV_LAME_DIR "${CMAKE_CURRENT_SOURCE_DIR}/third_party/lame")
    add_subdirectory(third_party/lame)
    add_dependencies(PaulasRevenge_Standalone prv_lame)
    if(APPLE)
        set(_at "$<TARGET_BUNDLE_CONTENT_DIR:PaulasRevenge_Standalone>/Helpers")
        set(_papers "$<TARGET_BUNDLE_CONTENT_DIR:PaulasRevenge_Standalone>/Resources/LAME")
    else()
        set(_at "$<TARGET_FILE_DIR:PaulasRevenge_Standalone>")
        set(_papers "$<TARGET_FILE_DIR:PaulasRevenge_Standalone>/LAME")
    endif()
    add_custom_command(TARGET PaulasRevenge_Standalone POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E make_directory "${_at}" "${_papers}"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different "$<TARGET_FILE:prv_lame>" "${_at}/lame"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different "${PRV_LAME_DIR}/lame-4.1.tar.gz" "${PRV_LAME_DIR}/SOURCE.md" "${PRV_LAME_DIR}/CMakeLists.txt" "${PRV_LAME_DIR}/config.h" "${_papers}"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different "${CMAKE_CURRENT_BINARY_DIR}/third_party/lame/lame-4.1/COPYING" "${_papers}/LAME LICENCE (COPYING).txt"
        VERBATIM)
endif()

# (PW.16) whose work is in the app: the notices its libraries and typefaces ask for (tools/make_notices.py)
if(APPLE)
    set(_notices "$<TARGET_BUNDLE_CONTENT_DIR:PaulasRevenge_Standalone>/Resources")
else()
    set(_notices "$<TARGET_FILE_DIR:PaulasRevenge_Standalone>")
endif()
add_custom_command(TARGET PaulasRevenge_Standalone POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E make_directory "${_notices}"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different "${CMAKE_CURRENT_SOURCE_DIR}/Resources/THIRD_PARTY_NOTICES.txt" "${_notices}/THIRD_PARTY_NOTICES.txt"
    VERBATIM)

# the manual, built in (PF-024; tools/make_docs.sh makes all of it from docs/manual-src): HELP's pages and pictures, and the PDFs
juce_add_binary_data(PaulasRevengeDocs
    NAMESPACE PrvDocs
    SOURCES docs/manual/help.zip docs/manual/Twisted-Tracker-Manual.pdf docs/manual/Twisted-Tracker-Keys.pdf docs/manual/Twisted-Tracker-FX-Commands.pdf docs/design/table-help/TABLE_HELP.txt)   # (+ Test Build 4: the TABLE page's ? help)

# the typefaces (all SIL Open Font License: Resources/fonts)
juce_add_binary_data(PaulasRevengeFonts
    HEADER_NAME PrvFonts.h
    NAMESPACE PrvFonts
    SOURCES Resources/fonts/JetBrainsMono-Bold.ttf
            Resources/fonts/BarlowCondensed-SemiBold.ttf
            Resources/fonts/AtkinsonHyperlegible-Regular.ttf Resources/fonts/AtkinsonHyperlegible-Bold.ttf)

target_link_libraries(PaulasRevenge
    PRIVATE
        prv_engine
        prv_miniz
        choppage_core
        PaulasRevengeDocs
        PaulasRevengeFonts
        juce::juce_audio_utils
        juce::juce_audio_formats
        juce::juce_dsp
        juce::juce_cryptography
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_warning_flags)
# (build speed) link-time optimisation for every target that links the app. PRV_DEV_FAST=ON skips it for local development
# builds only: each of the dozen executables otherwise re-optimises the whole program at link (minutes each). It changes no
# compiler or floating-point flag; CI and every release package keep LTO (the default). ctest heritage.baseline proves a
# dev build renders the protected engines the same.
option(PRV_DEV_FAST "Local development build: no link-time optimisation (never for releases)" OFF)
if(NOT PRV_DEV_FAST)
    target_link_libraries(PaulasRevenge PUBLIC juce::juce_recommended_lto_flags)
endif()

if(PRV_BUILD_TESTS)
    add_executable(prv_engine_test Tests/EngineTest.cpp)
    target_link_libraries(prv_engine_test PRIVATE prv_engine)
    if(PRV_STEMS AND WIN32)
        add_custom_command(TARGET prv_engine_test POST_BUILD COMMAND ${CMAKE_COMMAND} -E copy_if_different ${ORT_LIB} "$<TARGET_FILE_DIR:prv_engine_test>" VERBATIM)
    endif()
    if (MSVC)
        # the tests kept Players on the stack; Windows gives 1 MB by default. (Test Build 6 WP15: a Player is ~1 MB since D8 and an
        # ASan run overflowed Linux's 8 MB - EngineTest's Songs and Players are on the heap now (NEW-036's rule); the size is as it was)
        target_link_options(prv_engine_test PRIVATE /STACK:16777216)
    endif()

    # the DSP laboratory's render harness (docs/engineering/DSP_LAB.md)
    add_executable(prv_dsp_lab Tests/DspLab.cpp)
    target_link_libraries(prv_dsp_lab PRIVATE prv_engine)
    add_test(NAME lab.smoke COMMAND prv_dsp_lab oversample ${CMAKE_CURRENT_BINARY_DIR}/lab-smoke)
    set_tests_properties(lab.smoke PROPERTIES LABELS "lab" TIMEOUT 300)
    find_package(Python3 COMPONENTS Interpreter QUIET)
    if(Python3_FOUND)
        add_test(NAME lab.calibrate COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tools/dsplab/dsplab.py calibrate)
        set_tests_properties(lab.calibrate PROPERTIES LABELS "lab" TIMEOUT 300)
        add_test(NAME lab.gate COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tools/dsplab/dsplab.py gate $<TARGET_FILE:prv_dsp_lab> ${CMAKE_CURRENT_BINARY_DIR}/lab-gate)
        set_tests_properties(lab.gate PROPERTIES LABELS "lab;quick" TIMEOUT 900)
    endif()

    # (PR-SW-001..004) song files and autosaves, damaged on purpose: a JUCE console program (SongFile.cpp needs JUCE)
    juce_add_console_app(prv_file_test PRODUCT_NAME "prv_file_test")
    juce_generate_juce_header(prv_file_test)
    target_sources(prv_file_test PRIVATE Tests/FileTest.cpp Source/SongFile.cpp)
    target_compile_definitions(prv_file_test PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_STANDALONE_APPLICATION=1)
    target_link_libraries(prv_file_test PRIVATE prv_engine juce::juce_core juce::juce_audio_basics juce::juce_audio_formats juce::juce_recommended_config_flags)
    if (MSVC)
        # (TB4 native run 48865063311: Windows files.robustness stopped at start, SegFault) the test's main holds many Songs
        # (~265 KB each with the TABLE BANK) on the stack; 8 MB as macOS and Linux give a main thread (as prv_engine_test)
        target_link_options(prv_file_test PRIVATE /STACK:8388608)
    endif()
    add_test(NAME files.robustness COMMAND prv_file_test)
    # (item 34) TWISTED DRUM LAB: played against the same drums on tracks, its timing, its patterns' changes; its file, kits, exports and bounce
    add_executable(prv_drumlab_test Tests/DrumLabTest.cpp)
    target_link_libraries(prv_drumlab_test PRIVATE prv_engine)
    add_test(NAME engine.drumlab COMMAND prv_drumlab_test)
    set_tests_properties(engine.drumlab PROPERTIES LABELS "engine" TIMEOUT 900)
    juce_add_console_app(prv_drumlab_file_test PRODUCT_NAME "prv_drumlab_file_test")
    juce_generate_juce_header(prv_drumlab_file_test)
    target_sources(prv_drumlab_file_test PRIVATE Tests/DrumLabFileTest.cpp Source/SongFile.cpp)
    target_compile_definitions(prv_drumlab_file_test PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_STANDALONE_APPLICATION=1)
    target_link_libraries(prv_drumlab_file_test PRIVATE prv_engine juce::juce_core juce::juce_audio_basics juce::juce_audio_formats juce::juce_recommended_config_flags)
    add_test(NAME engine.drumlabfile COMMAND prv_drumlab_file_test)
    set_tests_properties(engine.drumlabfile PROPERTIES LABELS "engine" TIMEOUT 900)
    juce_add_console_app(prv_pw14_test PRODUCT_NAME "prv_pw14_test")   # (PW.14: an export against what is heard, ANTI-CLICK, 8CH GRIT's shut tracks)
    juce_generate_juce_header(prv_pw14_test)
    target_sources(prv_pw14_test PRIVATE Tests/Pw14Test.cpp Source/SongFile.cpp)
    target_include_directories(prv_pw14_test PRIVATE Source)
    target_compile_definitions(prv_pw14_test PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_STANDALONE_APPLICATION=1)
    target_link_libraries(prv_pw14_test PRIVATE prv_engine juce::juce_core juce::juce_audio_basics juce::juce_audio_formats juce::juce_recommended_config_flags)
    add_test(NAME engine.pw14 COMMAND prv_pw14_test)
    set_tests_properties(engine.pw14 PROPERTIES LABELS "engine" TIMEOUT 900)
    juce_add_console_app(prv_pw15_test PRODUCT_NAME "prv_pw15_test")   # (PW.15: NOTE RELEASE)
    juce_generate_juce_header(prv_pw15_test)
    target_sources(prv_pw15_test PRIVATE Tests/Pw15Test.cpp Source/SongFile.cpp)
    target_include_directories(prv_pw15_test PRIVATE Source)
    target_compile_definitions(prv_pw15_test PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_STANDALONE_APPLICATION=1)
    target_link_libraries(prv_pw15_test PRIVATE prv_engine juce::juce_core juce::juce_audio_basics juce::juce_audio_formats juce::juce_recommended_config_flags)
    add_test(NAME engine.pw15 COMMAND prv_pw15_test)
    set_tests_properties(engine.pw15 PROPERTIES LABELS "engine" TIMEOUT 900)
    juce_add_console_app(prv_pw19_test PRODUCT_NAME "prv_pw19_test")   # (PW.19: BREAK LAB)
    juce_generate_juce_header(prv_pw19_test)
    target_sources(prv_pw19_test PRIVATE Tests/Pw19Test.cpp Source/SongFile.cpp)
    target_include_directories(prv_pw19_test PRIVATE Source)
    target_compile_definitions(prv_pw19_test PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_STANDALONE_APPLICATION=1)
    target_link_libraries(prv_pw19_test PRIVATE prv_engine juce::juce_core juce::juce_audio_basics juce::juce_audio_formats juce::juce_recommended_config_flags)
    add_test(NAME engine.pw19 COMMAND prv_pw19_test)
    set_tests_properties(engine.pw19 PROPERTIES LABELS "engine" TIMEOUT 900)
    juce_add_console_app(prv_pw20_test PRODUCT_NAME "prv_pw20_test")   # (PW.20: live drum layers)
    juce_generate_juce_header(prv_pw20_test)
    target_sources(prv_pw20_test PRIVATE Tests/Pw20Test.cpp Source/SongFile.cpp)
    target_include_directories(prv_pw20_test PRIVATE Source)
    target_compile_definitions(prv_pw20_test PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_STANDALONE_APPLICATION=1)
    target_link_libraries(prv_pw20_test PRIVATE prv_engine juce::juce_core juce::juce_audio_basics juce::juce_audio_formats juce::juce_recommended_config_flags)
    add_test(NAME engine.pw20 COMMAND prv_pw20_test)
    set_tests_properties(engine.pw20 PROPERTIES LABELS "engine" TIMEOUT 900)
    juce_add_console_app(prv_pw21_test PRODUCT_NAME "prv_pw21_test")   # (PW.21: how a new note starts a built-in synth; PW.21's corrections)
    juce_generate_juce_header(prv_pw21_test)
    target_sources(prv_pw21_test PRIVATE Tests/Pw21Test.cpp Source/SongFile.cpp)
    target_include_directories(prv_pw21_test PRIVATE Source)
    target_compile_definitions(prv_pw21_test PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_STANDALONE_APPLICATION=1)
    target_link_libraries(prv_pw21_test PRIVATE prv_engine juce::juce_core juce::juce_audio_basics juce::juce_audio_formats juce::juce_recommended_config_flags)
    add_test(NAME engine.pw21 COMMAND prv_pw21_test)
    set_tests_properties(engine.pw21 PROPERTIES LABELS "engine" TIMEOUT 900)
    juce_add_console_app(prv_pw16_test PRODUCT_NAME "prv_pw16_test")   # (PW.16: songs of formats 1-42; the LOW-END CHECK)
    juce_generate_juce_header(prv_pw16_test)
    target_sources(prv_pw16_test PRIVATE Tests/Pw16Test.cpp Source/SongFile.cpp)
    target_include_directories(prv_pw16_test PRIVATE Source)
    target_compile_definitions(prv_pw16_test PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_STANDALONE_APPLICATION=1)
    target_link_libraries(prv_pw16_test PRIVATE prv_engine juce::juce_core juce::juce_audio_basics juce::juce_audio_formats juce::juce_recommended_config_flags)
    add_test(NAME engine.pw16 COMMAND prv_pw16_test)
    set_tests_properties(engine.pw16 PROPERTIES LABELS "engine" TIMEOUT 900)
    # (PW-WP3) projects, Song Notes.md, assets, archives, installers, storage places: made, moved, damaged and interrupted on purpose
    juce_add_console_app(prv_project_test PRODUCT_NAME "prv_project_test")
    juce_generate_juce_header(prv_project_test)
    target_sources(prv_project_test PRIVATE Tests/ProjectTest.cpp Source/SongFile.cpp ${PRV_PROJECT_SOURCES})
    target_compile_definitions(prv_project_test PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_STANDALONE_APPLICATION=1 PRV_PROJECT_TEST=1)
    target_link_libraries(prv_project_test PRIVATE prv_engine prv_miniz juce::juce_core juce::juce_data_structures juce::juce_cryptography juce::juce_audio_basics juce::juce_audio_formats juce::juce_recommended_config_flags)
    if(MSVC)
        target_link_options(prv_project_test PRIVATE /STACK:8388608)
    endif()
    add_test(NAME files.project COMMAND prv_project_test)
    set_tests_properties(files.project PROPERTIES LABELS "quick;engine" TIMEOUT 600)
    set_tests_properties(files.robustness PROPERTIES LABELS "quick;engine" TIMEOUT 300)

    # (PF-020) EXPORT MP3: LAME's own program, every quality, its files read back and decoded; what goes wrong leaves the file that was there
    if(NOT WIN32)
        juce_add_console_app(prv_mp3_test PRODUCT_NAME "prv_mp3_test")
        juce_generate_juce_header(prv_mp3_test)
        target_sources(prv_mp3_test PRIVATE Tests/Mp3Test.cpp Source/Mp3Export.cpp Source/project/FileSafe.cpp)
        target_compile_definitions(prv_mp3_test PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_STANDALONE_APPLICATION=1 PRV_LAME_PATH="$<TARGET_FILE:prv_lame>")
        target_link_libraries(prv_mp3_test PRIVATE prv_engine juce::juce_core juce::juce_audio_basics juce::juce_audio_formats juce::juce_recommended_config_flags)
        add_dependencies(prv_mp3_test prv_lame)
        add_test(NAME engine.mp3 COMMAND prv_mp3_test)
        set_tests_properties(engine.mp3 PROPERTIES LABELS "engine" TIMEOUT 300)
    endif()

    # (PR-AUD-002 / -016) the audio processor itself, headless: oversized blocks, saving without the audio lock
    add_executable(prv_processor_test Tests/ProcessorTest.cpp)
    target_include_directories(prv_processor_test PRIVATE Source $<TARGET_PROPERTY:PaulasRevenge,INCLUDE_DIRECTORIES>)
    target_compile_definitions(prv_processor_test PRIVATE $<TARGET_PROPERTY:PaulasRevenge,COMPILE_DEFINITIONS>)
    target_link_libraries(prv_processor_test PRIVATE PaulasRevenge prv_engine)
    add_test(NAME app.processor COMMAND prv_processor_test)
    add_test(NAME app.pb002 COMMAND prv_processor_test defect-pb-002)     # (PB-002: Delete in a side list never clears an instrument or a position)
    add_test(NAME app.pb004 COMMAND prv_processor_test defect-pb-004)     # (PB-004: UNDO / REDO never stop playback)
    add_test(NAME app.new022 COMMAND prv_processor_test defect-new-022)   # (NEW-022: undo brings a plug-in back as it was)
    add_test(NAME app.new030 COMMAND prv_processor_test defect-new-030)   # (NEW-030: LOAD INSTRUMENT frees and allocates nothing inside the audio lock)
    add_test(NAME app.new030lifetime COMMAND prv_processor_test new030-lifetime)   # (NEW-030, CP10 review: real LOAD INSTRUMENT / UNDO / REDO while the slot plays; run under ASan and TSan too)
    add_test(NAME app.tablepreview COMMAND prv_processor_test table-preview)       # (PR-AUD-001 table preview, CP10 review: the player never writes the switch; run under TSan too)
    add_test(NAME app.stack512 COMMAND prv_processor_test stack-512)               # (TB4 native: macOS bus error - song file work on macOS's 512 KB thread stack; PRV_PLANT_STACK=1 the control)
    add_test(NAME app.tablepublish COMMAND prv_processor_test table-publish)       # (NEW-032, CP12 review: the TABLE page reads published atomics; run under TSan with PRV_PLANT_RACE as the control)
    add_test(NAME app.tb6browse COMMAND prv_processor_test tb6-browse)              # (Test Build 6 WP15: meters and the preset browsers' loading against the audio thread; run under TSan with PRV_PLANT_RACE as the control)
    add_test(NAME app.monitor COMMAND prv_processor_test monitor)                    # (PW.4 C04: MONITOR - the listening level only; exports identical at any setting)
    add_test(NAME app.mf007taps COMMAND prv_processor_test mf007-taps)              # (Mac feedback MF-007: the spectrum taps keep a tail after STOP, stop in silence, clear on a song load; nothing allocated or locked)
    add_test(NAME app.mftelemetry COMMAND prv_processor_test mf-telemetry)          # (Mac feedback MF-003 / MF-004: the playback mode and the effects' live values against the audio thread; run under TSan with PRV_PLANT_RACE as the control)
    add_test(NAME profile.new030holds COMMAND prv_processor_test new030-holds)     # (NEW-030, CP10 review: the lock's hold, assignment against swap; measurements only)
    add_test(NAME study.pb008sr COMMAND prv_processor_test pb008-song-replacement)   # (checkpoint 8, DSP-Lab R16 s5: PB008-SR-01..05, study path only)
    add_test(NAME study.new029 COMMAND prv_processor_test new029-limiter)          # (checkpoint 9, NEW-029: the limiter across a song load, retained / reset study / cold)
    # (Beta 2, PR-AUD-001 / PR-AUD-018) measurements, not pass / fail: the audio lock's longest holds on this machine (incl. the
    # rank-1 render copy, inside the lock and outside it) and the PR-AUD-018 wait study. CI runs them on macOS and Windows at
    # integration checkpoints (label "profile"; not in the "engine" run) and keeps the output.
    add_test(NAME profile.lockholds COMMAND prv_processor_test lockprofile 3)
    add_test(NAME profile.aud018 COMMAND prv_processor_test aud018-study 100 0)
    set_tests_properties(profile.lockholds profile.aud018 PROPERTIES LABELS "profile" TIMEOUT 900)
    # (Beta 3.1 Test Build 2, checkpoint 6 s14) DSP-Lab's native measurements: the active-tail candidate, the end-of-sample
    # guard and the audition release, all test-only. Measurements, not pass / fail tests: the "profile" run keeps their output
    add_test(NAME profile.activetail COMMAND prv_active_tail_study)
    add_test(NAME profile.endguard COMMAND prv_end_guard_study)
    add_test(NAME profile.audition COMMAND prv_audition_study)
    set_tests_properties(profile.activetail profile.endguard profile.audition PROPERTIES LABELS "profile" TIMEOUT 900)
    # (Test Build 6, WP15) the built-in effects' cost with SMOOTH FX MOVES off / on and the factory libraries' memory and search:
    # measurements only (exit 1 only on an invariant), natively in the next scheduled build's profile run
    # (Test Build 6, the delivery list) matrices and preset inventories written from the code; not a test, built on request
    add_executable(prv_tb6_inventory EXCLUDE_FROM_ALL Tests/Tb6Inventory.cpp)
    target_include_directories(prv_tb6_inventory PRIVATE Source $<TARGET_PROPERTY:PaulasRevenge,INCLUDE_DIRECTORIES>)
    target_compile_definitions(prv_tb6_inventory PRIVATE $<TARGET_PROPERTY:PaulasRevenge,COMPILE_DEFINITIONS>)
    target_link_libraries(prv_tb6_inventory PRIVATE PaulasRevenge prv_engine)
    add_executable(prv_fx_cost_study Tests/FxCostStudy.cpp)
    target_include_directories(prv_fx_cost_study PRIVATE Source $<TARGET_PROPERTY:PaulasRevenge,INCLUDE_DIRECTORIES>)
    target_compile_definitions(prv_fx_cost_study PRIVATE $<TARGET_PROPERTY:PaulasRevenge,COMPILE_DEFINITIONS>)
    target_link_libraries(prv_fx_cost_study PRIVATE PaulasRevenge prv_engine)
    add_test(NAME profile.fxcost COMMAND prv_fx_cost_study 3)
    set_tests_properties(profile.fxcost PROPERTIES LABELS "profile" TIMEOUT 1800)
    add_test(NAME profile.new027 COMMAND prv_reverse_study)   # (checkpoint 11, NEW-027: reverse vs forward per model; measurements, natively in the next scheduled build)
    set_tests_properties(profile.new027 PROPERTIES LABELS "profile" TIMEOUT 600)
    # (checkpoint 8; DSP-Lab handover R16 s3) Test Build 3's native matrix: 44.1 / 48 / 96 / 192 kHz, blocks 32-512, the
    # section E loads plus 2 / 3 ms releases and STOP. Measurements only; in the existing "profile" run, no build of its own.
    add_test(NAME profile.matrix COMMAND prv_active_tail_study matrix 3)
    set_tests_properties(profile.matrix PROPERTIES LABELS "profile" TIMEOUT 1800)
    set_tests_properties(app.new022 app.new030 app.pb004 app.pb002 PROPERTIES LABELS "engine;quick" TIMEOUT 120)
    set_tests_properties(app.new030lifetime app.tablepreview app.tablepublish app.tb6browse app.mftelemetry app.mf007taps app.stack512 app.monitor PROPERTIES LABELS "engine;quick" TIMEOUT 300)   # (app.mftelemetry: unlabelled in run 49382975310, so the native engine step did not run it - labelled from the next native run)
    set_tests_properties(profile.new030holds PROPERTIES LABELS "profile" TIMEOUT 600)
    # (Test Build 6, TB6 CP2 review s3) the modulator-capacity study: the engine alone at 16 (earlier builds), 32 (the product
    # since D8 - the same configuration) and 64 -
    # memory, routing, run() cost at 44.1-192 kHz and blocks of 32-1024, no audio-thread allocation. Measurements (its only
    # failures are the safety checks); in the existing "profile" run, so natively at the next scheduled build
    foreach(cap 16 32 64)
        add_executable(prv_modcap_${cap} Tests/ModCapacityStudy.cpp Source/engine/Modulation.cpp)
        target_include_directories(prv_modcap_${cap} PRIVATE Source)
        target_compile_definitions(prv_modcap_${cap} PRIVATE PRV_MOD_CAPACITY=${cap})
        add_test(NAME profile.modcap${cap} COMMAND prv_modcap_${cap} 3)
        set_tests_properties(profile.modcap${cap} PROPERTIES LABELS "profile" TIMEOUT 1200)
    endforeach()
    # (Modulation V4, MOD-V4 D) the banks' capacity: 63 instruments' banks and the mixer's, 9 sources each, through the BankEngine - memory, run
    # cost at 44.1-192 kHz and blocks of 32-1024, no audio-thread allocation. Measurements (its only failures are the safety checks)
    add_executable(prv_modbankcap Tests/ModBankCapacity.cpp Source/engine/Modulation.cpp)
    target_include_directories(prv_modbankcap PRIVATE Source)
    add_test(NAME profile.modbank COMMAND prv_modbankcap 3)
    set_tests_properties(profile.modbank PROPERTIES LABELS "profile" TIMEOUT 1500)
    # (PW.6 corrections, R05) a studio song's whole load at the owner's settings (48 kHz / 256) with and without its modulation; in the existing
    # "profile" run, so measured natively at the next scheduled build. Measurements (its only failures are the safety checks)
    add_executable(prv_studio_load Tests/StudioLoadStudy.cpp)
    target_link_libraries(prv_studio_load PRIVATE prv_engine)
    add_test(NAME profile.studio COMMAND prv_studio_load 6)
    set_tests_properties(profile.studio PROPERTIES LABELS "profile" TIMEOUT 600)
    # (PW.13) every built-in instrument and effect played for the first time, each in a process of its own: nothing may ask for memory
    if(NOT WIN32)
        add_executable(prv_first_use Tests/FirstUseStudy.cpp)
        target_link_libraries(prv_first_use PRIVATE prv_engine)
        add_test(NAME engine.firstuse COMMAND prv_first_use)
        set_tests_properties(engine.firstuse PROPERTIES LABELS "engine" TIMEOUT 300)
    endif()
    set_tests_properties(study.pb008sr PROPERTIES LABELS "engine" TIMEOUT 300)
    set_tests_properties(study.new029 PROPERTIES LABELS "profile" TIMEOUT 300)   # (checkpoint 10: it had no label, so neither CI run ran it; Test Build 3 runs it natively in the profile run)
    set_tests_properties(app.processor PROPERTIES LABELS "engine;quick" TIMEOUT 300)

    # (Engineering integration, Dec 2026) the built-in instruments' integration checks: CRAFTY and CHOPPAGE as Paula runs
    # them - instances, threads, rates, block sizes, timing, bounds, state, real-time rules (Tests/InstrumentTest.cpp)
    add_executable(prv_instrument_test Tests/InstrumentTest.cpp)
    target_include_directories(prv_instrument_test PRIVATE Source $<TARGET_PROPERTY:PaulasRevenge,INCLUDE_DIRECTORIES>)
    target_compile_definitions(prv_instrument_test PRIVATE $<TARGET_PROPERTY:PaulasRevenge,COMPILE_DEFINITIONS>)
    target_link_libraries(prv_instrument_test PRIVATE PaulasRevenge prv_engine)
    add_test(NAME instruments.integration COMMAND prv_instrument_test)
    set_tests_properties(instruments.integration PROPERTIES LABELS "engine;quick" TIMEOUT 900)

    # (Private Beta 1) the essential user journeys on three genre projects, and the stress set (Tests/JourneyTest.cpp)
    add_executable(prv_journey_test Tests/JourneyTest.cpp)
    target_include_directories(prv_journey_test PRIVATE Source $<TARGET_PROPERTY:PaulasRevenge,INCLUDE_DIRECTORIES>)
    target_compile_definitions(prv_journey_test PRIVATE $<TARGET_PROPERTY:PaulasRevenge,COMPILE_DEFINITIONS>)
    target_link_libraries(prv_journey_test PRIVATE PaulasRevenge prv_engine)
    add_test(NAME beta.journeys COMMAND prv_journey_test)
    # (HERITAGE_DSP_POLICY) the protected playback engines against their approved reference renders: any change fails
    # (PB-005 / PB-006) the 808 / 909 hit again while ringing: no edge beyond the drum's own attack
    add_executable(prv_drum_click_test Tests/DrumClickTest.cpp)
    target_include_directories(prv_drum_click_test PRIVATE Source $<TARGET_PROPERTY:PaulasRevenge,INCLUDE_DIRECTORIES>)
    target_compile_definitions(prv_drum_click_test PRIVATE $<TARGET_PROPERTY:PaulasRevenge,COMPILE_DEFINITIONS>)
    target_link_libraries(prv_drum_click_test PRIVATE PaulasRevenge prv_engine)
    add_test(NAME drums.rehit COMMAND prv_drum_click_test)
    set_tests_properties(drums.rehit PROPERTIES LABELS "engine;quick" TIMEOUT 120)
    add_executable(prv_notetiming_test Tests/NoteTimingTest.cpp)   # (NEW-102, NEW-103)
    target_link_libraries(prv_notetiming_test PRIVATE prv_engine)
    add_test(NAME engine.notetiming COMMAND prv_notetiming_test)
    set_tests_properties(engine.notetiming PROPERTIES LABELS "engine;quick" TIMEOUT 120)
    add_executable(prv_heritage_test Tests/HeritageTest.cpp)
    target_include_directories(prv_heritage_test PRIVATE Source $<TARGET_PROPERTY:PaulasRevenge,INCLUDE_DIRECTORIES>)
    target_compile_definitions(prv_heritage_test PRIVATE $<TARGET_PROPERTY:PaulasRevenge,COMPILE_DEFINITIONS>)
    target_link_libraries(prv_heritage_test PRIVATE PaulasRevenge prv_engine)
    add_test(NAME heritage.baseline COMMAND prv_heritage_test check ${CMAKE_CURRENT_SOURCE_DIR}/Tests/data/heritage_reference)
    # (checkpoint 8, review s5) automatic slice points against refineSliceOnsets on synthetic breaks with known onsets. Not a test.
    add_executable(prv_slice_onset_study EXCLUDE_FROM_ALL Tests/SliceOnsetStudy.cpp)   # (built on request)
    target_link_libraries(prv_slice_onset_study PRIVATE prv_engine)
    # (Beta 3.1, Phase B) measurements for the owner's audio reports: what the sample engine does at a trigger. Not a test.
    add_executable(prv_audio_review_study EXCLUDE_FROM_ALL Tests/AudioReviewStudy.cpp)   # (PW.14: PB-008's and NEW-065's figures and listening files; built on request)
    target_include_directories(prv_audio_review_study PRIVATE Source)
    target_link_libraries(prv_audio_review_study PRIVATE prv_engine)
    add_executable(prv_trigger_study EXCLUDE_FROM_ALL Tests/TriggerClickStudy.cpp)   # (built on request: cmake --build . --target prv_trigger_study)
    target_include_directories(prv_trigger_study PRIVATE Source $<TARGET_PROPERTY:PaulasRevenge,INCLUDE_DIRECTORIES>)
    target_compile_definitions(prv_trigger_study PRIVATE $<TARGET_PROPERTY:PaulasRevenge,COMPILE_DEFINITIONS>)
    target_link_libraries(prv_trigger_study PRIVATE PaulasRevenge prv_engine)
    # (Beta 3.1, PB-008) what happens when a sounding sample is cut or replaced, and a study-only release tail. Not a test.
    add_executable(prv_voice_replace_study EXCLUDE_FROM_ALL Tests/VoiceReplaceStudy.cpp)   # (built on request: cmake --build . --target prv_voice_replace_study)
    target_include_directories(prv_voice_replace_study PRIVATE Source $<TARGET_PROPERTY:PaulasRevenge,INCLUDE_DIRECTORIES>)
    target_compile_definitions(prv_voice_replace_study PRIVATE $<TARGET_PROPERTY:PaulasRevenge,COMPILE_DEFINITIONS>)
    target_link_libraries(prv_voice_replace_study PRIVATE PaulasRevenge prv_engine)
    # (Beta 3.1 checkpoint 6, PB-008) DSP-Lab's active-tail candidate, test-only: saturation, bursts, cost. Not a test.
    # (Beta 3.1 Test Build 2) built with everything now, so the native builds measure it: run by the "profile" tests below,
    # never by the app (the study code stays off in the application)
    add_executable(prv_active_tail_study Tests/ActiveTailStudy.cpp)
    target_include_directories(prv_active_tail_study PRIVATE Source $<TARGET_PROPERTY:PaulasRevenge,INCLUDE_DIRECTORIES>)
    target_compile_definitions(prv_active_tail_study PRIVATE $<TARGET_PROPERTY:PaulasRevenge,COMPILE_DEFINITIONS>)
    target_link_libraries(prv_active_tail_study PRIVATE PaulasRevenge prv_engine)
    # (Beta 3.1 checkpoint 6, PB-008) the natural-termination guard and the audition release, test-only. Not tests.
    # (checkpoint 11, NEW-027) reverse against forward playback per model: measurements only, nothing switched
    foreach(t prv_end_guard_study:EndGuardStudy prv_audition_study:AuditionStudy prv_reverse_study:ReverseStudy)
        string(REPLACE ":" ";" tp ${t})
        list(GET tp 0 tname)
        list(GET tp 1 tsrc)
        add_executable(${tname} Tests/${tsrc}.cpp)   # (Beta 3.1 Test Build 2: built with everything, run by the "profile" tests)
        target_include_directories(${tname} PRIVATE Source $<TARGET_PROPERTY:PaulasRevenge,INCLUDE_DIRECTORIES>)
        target_compile_definitions(${tname} PRIVATE $<TARGET_PROPERTY:PaulasRevenge,COMPILE_DEFINITIONS>)
        target_link_libraries(${tname} PRIVATE PaulasRevenge prv_engine)
    endforeach()
    # (Beta 3.1, PB-009) Amiga 8-bit playback across device rates, settings, live and offline. Not a test.
    add_executable(prv_amiga8_study EXCLUDE_FROM_ALL Tests/Amiga8Study.cpp)   # (built on request: cmake --build . --target prv_amiga8_study)
    target_include_directories(prv_amiga8_study PRIVATE Source $<TARGET_PROPERTY:PaulasRevenge,INCLUDE_DIRECTORIES>)
    target_compile_definitions(prv_amiga8_study PRIVATE $<TARGET_PROPERTY:PaulasRevenge,COMPILE_DEFINITIONS>)
    target_link_libraries(prv_amiga8_study PRIVATE PaulasRevenge prv_engine)
    # (Beta 3.1, PR-AUD-001) a model of three ways for the audio to share the song with the editor. Stand-alone: nothing
    # from Source/, not production code, not a test.
    add_executable(prv_edit_queue_prototype EXCLUDE_FROM_ALL Tests/prototypes/EditQueuePrototype.cpp)   # (built on request: cmake --build . --target prv_edit_queue_prototype)
    if (NOT MSVC)
        target_compile_options(prv_edit_queue_prototype PRIVATE -Wno-mismatched-new-delete)
    endif()
    set_tests_properties(heritage.baseline PROPERTIES LABELS "engine;quick")
    set_tests_properties(beta.journeys PROPERTIES LABELS "engine" TIMEOUT 1800)
    add_executable(prv_reliability_study EXCLUDE_FROM_ALL Tests/ReliabilityStudy.cpp)   # (PW.14, PR-AUD-001: built on request; it runs in real time)
    target_include_directories(prv_reliability_study PRIVATE Source $<TARGET_PROPERTY:PaulasRevenge,INCLUDE_DIRECTORIES>)
    target_compile_definitions(prv_reliability_study PRIVATE $<TARGET_PROPERTY:PaulasRevenge,COMPILE_DEFINITIONS>)
    target_link_libraries(prv_reliability_study PRIVATE PaulasRevenge prv_engine)
    # (Private Beta 1) the real-time soak: prv_soak_test MINUTES [DIR] - not in ctest (it runs in real time)
    add_executable(prv_soak_test Tests/SoakTest.cpp)
    target_include_directories(prv_soak_test PRIVATE Source $<TARGET_PROPERTY:PaulasRevenge,INCLUDE_DIRECTORIES>)
    target_compile_definitions(prv_soak_test PRIVATE $<TARGET_PROPERTY:PaulasRevenge,COMPILE_DEFINITIONS>)
    target_link_libraries(prv_soak_test PRIVATE PaulasRevenge prv_engine)

    if (MSVC)
        # (as prv_engine_test: Songs and Players on the stack; Windows gives 1 MB by default - the file test crashed there)
        foreach(t prv_file_test prv_project_test prv_processor_test prv_dsp_lab prv_instrument_test prv_journey_test prv_heritage_test prv_drum_click_test
                  prv_active_tail_study prv_end_guard_study prv_audition_study)
            target_link_options(${t} PRIVATE /STACK:16777216)
        endforeach()
    endif()

    # (PR-QA-006) CTest: the whole engine suite, plus the quick groups on their own (ctest -L quick);
    # the DSP lab's checks (docs/engineering/DSP_LAB.md) under the "lab" label
    enable_testing()
    add_test(NAME engine.all COMMAND prv_engine_test)
    set_tests_properties(engine.all PROPERTIES LABELS "engine" TIMEOUT 3600)
    foreach(group helix tg101 ring studio audit modext)
        add_test(NAME engine.${group} COMMAND prv_engine_test)
        set_tests_properties(engine.${group} PROPERTIES ENVIRONMENT "PRV_ONLY=${group}" LABELS "quick" TIMEOUT 900)
    endforeach()
endif()
