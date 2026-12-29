cmake_minimum_required(VERSION 3.22)
project(SimkashVocalDelay VERSION 0.2.2 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(SIMKASH_BUILD_STANDALONE "Build a standalone test application too" ON)
set(JUCE_SOURCE_DIR "" CACHE PATH "Optional path to a local JUCE checkout")

if (JUCE_SOURCE_DIR AND EXISTS "${JUCE_SOURCE_DIR}/CMakeLists.txt")
    add_subdirectory("${JUCE_SOURCE_DIR}" JUCE)
else()
    include(FetchContent)
    FetchContent_Declare(
        JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG 9.0.7
        GIT_SHALLOW TRUE
    )
    FetchContent_MakeAvailable(JUCE)
endif()

set(SIMKASH_FORMATS VST3)
if (SIMKASH_BUILD_STANDALONE)
    list(APPEND SIMKASH_FORMATS Standalone)
endif()

juce_add_plugin(SimkashVocalDelay
    COMPANY_NAME "Qasim Baba Music"
    BUNDLE_ID "com.qasimbabamusic.simkashvocaldelay"
    PLUGIN_MANUFACTURER_CODE QbMu
    PLUGIN_CODE SkDl
    PRODUCT_NAME "Simkash Vocal Delay"
    DESCRIPTION "Tempo-synchronised vocal delay with six-band EQ"
    FORMATS ${SIMKASH_FORMATS}
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
)

target_sources(SimkashVocalDelay PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginProcessor.h
    Source/PluginEditor.cpp
    Source/PluginEditor.h
    Source/AI/DelayKnowledgeProfiles.h
)

target_compile_definitions(SimkashVocalDelay PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
)

target_link_libraries(SimkashVocalDelay PRIVATE
    juce::juce_audio_utils
    juce::juce_dsp
    juce::juce_recommended_config_flags
    juce::juce_recommended_lto_flags
    juce::juce_recommended_warning_flags
)

# The source files include <JuceHeader.h>. JUCE's CMake API generates this
# compatibility header and adds its generated include directory to the target.
juce_generate_juce_header(SimkashVocalDelay)
