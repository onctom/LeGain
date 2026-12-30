cmake_minimum_required(VERSION 3.22)

# macOS platform defaults must be in the cache before the compiler is detected,
# so presets and -D overrides are respected for every target.
if(APPLE)
    set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "Minimum macOS version")
    set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "macOS architectures")
endif()

project(LeGain
    VERSION 1.0.0
    DESCRIPTION "Stereo gain utility plug-in with one rotary control"
    LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

#===============================================================================
# Options
#===============================================================================
option(LEGAIN_BUILD_TESTS "Build the DSP, processor and editor tests" ON)
option(LEGAIN_BUILD_PREVIEW "Build the off-screen interface renderer" OFF)
option(LEGAIN_ENABLE_LV2 "Also build an LV2 plug-in on Linux" OFF)

set(JUCE_DIR "$ENV{JUCE_DIR}" CACHE PATH
    "Path to a local JUCE 9 source tree. If empty, ~/JUCE is used when present, otherwise JUCE is fetched.")
if(NOT JUCE_DIR)
    if(EXISTS "$ENV{HOME}/JUCE/CMakeLists.txt")
        set(JUCE_DIR "$ENV{HOME}/JUCE" CACHE PATH
            "Path to a local JUCE 9 source tree. If empty, ~/JUCE is used when present, otherwise JUCE is fetched." FORCE)
    elseif(DEFINED ENV{USERPROFILE} AND EXISTS "$ENV{USERPROFILE}/JUCE/CMakeLists.txt")
        set(JUCE_DIR "$ENV{USERPROFILE}/JUCE" CACHE PATH
            "Path to a local JUCE 9 source tree. If empty, ~/JUCE is used when present, otherwise JUCE is fetched." FORCE)
    endif()
endif()

if(JUCE_DIR)
    message(STATUS "LeGain: using local JUCE from ${JUCE_DIR}")
    add_subdirectory("${JUCE_DIR}" "${CMAKE_BINARY_DIR}/JUCE" EXCLUDE_FROM_ALL)
else()
    message(STATUS "LeGain: fetching JUCE 9.0.7 from GitHub")
    include(FetchContent)
    FetchContent_Declare(JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG 9.0.7
        GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(JUCE)
endif()

#===============================================================================
# Plug-in formats (VST3 + Standalone everywhere, AU on macOS, optional LV2)
#===============================================================================
set(LEGAIN_FORMATS VST3 Standalone)
if(APPLE)
    list(APPEND LEGAIN_FORMATS AU)
elseif(UNIX AND LEGAIN_ENABLE_LV2)
    list(APPEND LEGAIN_FORMATS LV2)
endif()

#===============================================================================
# Embedded artwork, brand lock-up and open-licensed typefaces
#===============================================================================
juce_add_binary_data(LeGainAssets
    HEADER_NAME LeGainAssets.h
    NAMESPACE LeGainAssets
    SOURCES
        Assets/LeGainPanel.png
        Assets/onctom_lockup.png
        Assets/fonts/BarlowSemiCondensed-Medium.ttf
        Assets/fonts/BarlowSemiCondensed-SemiBold.ttf)

#===============================================================================
# Shared sources
#===============================================================================
set(LEGAIN_SOURCES
    Source/Version.h
    Source/Parameters.cpp
    Source/Parameters.h
    Source/dsp/GainEngine.cpp
    Source/dsp/GainEngine.h
    Source/PluginProcessor.cpp
    Source/PluginProcessor.h
    Source/PluginEditor.cpp
    Source/PluginEditor.h
    Source/ui/Theme.cpp
    Source/ui/Theme.h
    Source/ui/KnobComponent.cpp
    Source/ui/KnobComponent.h
    Source/ui/LedIndicator.cpp
    Source/ui/LedIndicator.h
    Source/ui/MainPanel.cpp
    Source/ui/MainPanel.h)

set(LEGAIN_COMMON_DEFINITIONS
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_REPORT_APP_USAGE=0)

#===============================================================================
# Plug-in target (VST3 + Standalone; AU on macOS; optional LV2 on Linux)
#===============================================================================
juce_add_plugin(LeGain
    COMPANY_NAME "oncTom"
    BUNDLE_ID "com.onctom.legain"
    PRODUCT_NAME "LeGain"
    PLUGIN_NAME "LeGain"
    DESCRIPTION "Stereo gain utility with one rotary control"
    VERSION ${PROJECT_VERSION}
    BUILD_VERSION ${PROJECT_VERSION}
    PLUGIN_MANUFACTURER_CODE Onct
    PLUGIN_CODE Lgan
    IS_SYNTH FALSE
    IS_MIDI_EFFECT FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    VST3_CATEGORIES Fx
    AU_MAIN_TYPE "kAudioUnitType_Effect"
    LV2URI "urn:onctom:legain"
    ICON_BIG "Assets/onctom_icon.png"
    ICON_SMALL "Assets/onctom_icon.png"
    FORMATS ${LEGAIN_FORMATS}
    COPY_PLUGIN_AFTER_BUILD FALSE)

target_sources(LeGain PRIVATE ${LEGAIN_SOURCES})
target_include_directories(LeGain PRIVATE Source)
target_compile_definitions(LeGain PRIVATE ${LEGAIN_COMMON_DEFINITIONS})
target_link_libraries(LeGain
    PRIVATE
        LeGainAssets
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_warning_flags)

#===============================================================================
# Off-screen preview renderer (documentation screenshots)
#===============================================================================
if(LEGAIN_BUILD_PREVIEW)
    juce_add_console_app(LeGainPreview PRODUCT_NAME "LeGainPreview")
    target_sources(LeGainPreview PRIVATE Tools/PreviewRender.cpp ${LEGAIN_SOURCES})
    target_include_directories(LeGainPreview PRIVATE Source)
    target_compile_definitions(LeGainPreview PRIVATE
        ${LEGAIN_COMMON_DEFINITIONS}
        JUCE_MODAL_LOOPS_PERMITTED=1)
    target_link_libraries(LeGainPreview
        PRIVATE
            LeGainAssets
            juce::juce_audio_utils
            juce::juce_dsp
            juce::juce_gui_extra
        PUBLIC
            juce::juce_recommended_config_flags
            juce::juce_recommended_warning_flags)
endif()

#===============================================================================
# Tests
#===============================================================================
if(LEGAIN_BUILD_TESTS)
    juce_add_console_app(LeGainTests PRODUCT_NAME "LeGainTests")
    target_sources(LeGainTests PRIVATE Tests/SmokeTests.cpp ${LEGAIN_SOURCES})
    target_include_directories(LeGainTests PRIVATE Source)
    target_compile_definitions(LeGainTests PRIVATE
        ${LEGAIN_COMMON_DEFINITIONS}
        JUCE_MODAL_LOOPS_PERMITTED=1)
    target_link_libraries(LeGainTests
        PRIVATE
            LeGainAssets
            juce::juce_audio_utils
            juce::juce_dsp
            juce::juce_gui_extra
        PUBLIC
            juce::juce_recommended_config_flags
            juce::juce_recommended_warning_flags)

    enable_testing()
    add_test(NAME LeGainTests COMMAND LeGainTests)
endif()
