cmake_minimum_required (VERSION 3.22)

# macOS 12.7 (Monterey) or later; iOS / iPadOS 13 or later
if (CMAKE_SYSTEM_NAME STREQUAL "iOS")
    set (CMAKE_OSX_DEPLOYMENT_TARGET "13.0" CACHE STRING "Minimum iOS version")
else()
    set (CMAKE_OSX_DEPLOYMENT_TARGET "12.7" CACHE STRING "Minimum macOS version")
    if (APPLE AND NOT CMAKE_OSX_ARCHITECTURES)
        set (CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "Universal binary")
    endif()
endif()

project (Workhorse VERSION 1.1.0 LANGUAGES C CXX)

set (CMAKE_CXX_STANDARD 17)
set (CMAKE_CXX_STANDARD_REQUIRED ON)

option (WORKHORSE_TESTS_ONLY "Build only the DSP tests (no JUCE needed)" OFF)
option (WORKHORSE_SNAPSHOT   "Also build the faceplate screenshot tool" OFF)
set (WORKHORSE_JUCE_DIR "" CACHE PATH "Use a local JUCE checkout instead of downloading it")

#===============================================================================
# DSP tests
#===============================================================================
add_executable (workhorse_tests tests/core_test.cpp)
target_include_directories (workhorse_tests PRIVATE Source)
if (MSVC)
    target_compile_options (workhorse_tests PRIVATE /W4)
else()
    target_compile_options (workhorse_tests PRIVATE -Wall -Wextra -O2)
endif()
if (WORKHORSE_TESTS_ONLY)
    return()
endif()

#===============================================================================
# JUCE
#===============================================================================
if (WORKHORSE_JUCE_DIR)
    add_subdirectory ("${WORKHORSE_JUCE_DIR}" JUCE EXCLUDE_FROM_ALL)
else()
    include (FetchContent)
    FetchContent_Declare (JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG        8.0.4
        GIT_SHALLOW    ON)
    FetchContent_MakeAvailable (JUCE)
endif()

# Formats per platform (override with -DWORKHORSE_FORMATS="VST3;Standalone")
if (NOT WORKHORSE_FORMATS)
    if (CMAKE_SYSTEM_NAME STREQUAL "iOS")
        set (WORKHORSE_FORMATS AUv3 Standalone)
    elseif (APPLE)
        set (WORKHORSE_FORMATS AU VST3 Standalone)
    else()
        set (WORKHORSE_FORMATS VST3 Standalone)
    endif()
endif()

set (BUNDLE_ID "com.humblebexaraudio.workhorse67")

juce_add_plugin (Workhorse
    PRODUCT_NAME              "Workhorse 67"
    COMPANY_NAME              "Humble Bexar Audio"
    COMPANY_WEBSITE           "https://humblebexaraudio.com"
    BUNDLE_ID                 "${BUNDLE_ID}"
    PLUGIN_MANUFACTURER_CODE  Hmbx
    PLUGIN_CODE               Wh67
    FORMATS                   ${WORKHORSE_FORMATS}
    IS_SYNTH                  FALSE
    NEEDS_MIDI_INPUT          FALSE
    NEEDS_MIDI_OUTPUT         FALSE
    IS_MIDI_EFFECT            FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    AU_MAIN_TYPE              kAudioUnitType_Effect
    VST3_CATEGORIES           Fx Dynamics
    DESCRIPTION               "Variable-mu stereo limiter"
    MICROPHONE_PERMISSION_ENABLED TRUE
    MICROPHONE_PERMISSION_TEXT "Workhorse 67 processes audio from your input when used as a standalone app."
    HARDENED_RUNTIME_ENABLED  TRUE
    REQUIRES_FULL_SCREEN      FALSE
    IPHONE_SCREEN_ORIENTATIONS UIInterfaceOrientationLandscapeLeft UIInterfaceOrientationLandscapeRight
    IPAD_SCREEN_ORIENTATIONS   UIInterfaceOrientationLandscapeLeft UIInterfaceOrientationLandscapeRight
    COPY_PLUGIN_AFTER_BUILD   $<IF:$<PLATFORM_ID:Darwin>,TRUE,FALSE>)

juce_add_binary_data (WorkhorseBinaryData SOURCES
    Resources/badge.png
    Resources/fonts/LiberationSans-Bold.ttf
    Resources/fonts/LiberationSerif-Bold.ttf
    Resources/fonts/DejaVuSansCondensed-Bold.ttf)

target_sources (Workhorse PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp)

target_compile_definitions (Workhorse PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0)

# Humble Bexar bear head logo for the faceplate label (Source/BexarLogo.h)
juce_add_binary_data(WorkhorseBexarLogoData HEADER_NAME BexarLogoData.h NAMESPACE BexarLogoData SOURCES
    ${CMAKE_CURRENT_SOURCE_DIR}/Resources/logo/humble-bexar-bear-head.png
    ${CMAKE_CURRENT_SOURCE_DIR}/Resources/logo/humble-bexar-bear-head-cream.png)
set_target_properties(WorkhorseBexarLogoData PROPERTIES POSITION_INDEPENDENT_CODE ON)
target_link_libraries(Workhorse PRIVATE WorkhorseBexarLogoData)

target_link_libraries (Workhorse
    PRIVATE
        WorkhorseBinaryData
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)

#===============================================================================
# Screenshot tool: renders the faceplate in every finish to docs/images
#===============================================================================
if (WORKHORSE_SNAPSHOT)
    juce_add_console_app (workhorse_snapshot PRODUCT_NAME "workhorse_snapshot")
    target_link_libraries(workhorse_snapshot PRIVATE WorkhorseBexarLogoData)
    target_sources (workhorse_snapshot PRIVATE
        tools/snapshot.cpp
        Source/PluginProcessor.cpp
        Source/PluginEditor.cpp)
    target_compile_definitions (workhorse_snapshot PRIVATE
        JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_ALSA=0 JUCE_JACK=0
        JucePlugin_Name="Workhorse 67" JucePlugin_IsSynth=0 JucePlugin_WantsMidiInput=0
        JucePlugin_ProducesMidiOutput=0 JucePlugin_IsMidiEffect=0
        JUCE_STANDALONE_APPLICATION=1 WORKHORSE_SNAPSHOT_TOOL=1)
    target_link_libraries (workhorse_snapshot PRIVATE
        WorkhorseBinaryData
        juce::juce_audio_processors juce::juce_audio_utils juce::juce_dsp
        juce::juce_recommended_config_flags)
endif()
