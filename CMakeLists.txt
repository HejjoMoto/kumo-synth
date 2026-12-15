cmake_minimum_required(VERSION 3.22)

project(KumoSynth VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

option(KUMO_BUILD_TESTS "Build the offline test programs" ON)
option(KUMO_BUILD_STANDALONE "Also build a standalone app" ON)
set(KUMO_JUCE_PATH "" CACHE PATH "Path to a local JUCE checkout (leave empty to download JUCE 8.0.10)")

if(KUMO_JUCE_PATH)
    add_subdirectory(${KUMO_JUCE_PATH} JUCE)
else()
    include(FetchContent)
    FetchContent_Declare(JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG 8.0.10
        GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(JUCE)
endif()

set(KUMO_FORMATS VST3)
if(KUMO_BUILD_STANDALONE)
    list(APPEND KUMO_FORMATS Standalone)
endif()

# The VST3 manifest (moduleinfo.json) is produced by running the built plugin,
# which is impossible when cross-compiling. Hosts do not require it.
if(CMAKE_CROSSCOMPILING)
    set(KUMO_VST3_MANIFEST FALSE)
else()
    set(KUMO_VST3_MANIFEST TRUE)
endif()

juce_add_plugin(KumoSynth
    COMPANY_NAME "Kumo Audio"
    COMPANY_WEBSITE ""
    BUNDLE_ID com.kumoaudio.kumosynth
    PLUGIN_MANUFACTURER_CODE Kumo
    PLUGIN_CODE Kmsy
    PRODUCT_NAME "Kumo Synth"
    VERSION ${PROJECT_VERSION}
    FORMATS ${KUMO_FORMATS}
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    VST3_CATEGORIES Instrument Synth
    VST3_AUTO_MANIFEST ${KUMO_VST3_MANIFEST})

target_sources(KumoSynth PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp
    Source/ChordEngine.cpp
    Source/SynthVoice.cpp
    Source/Presets.cpp)

target_include_directories(KumoSynth PRIVATE Source)

target_compile_definitions(KumoSynth PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0)

target_link_libraries(KumoSynth
    PRIVATE
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)

if(MINGW)
    # Self-contained DLL: no libstdc++/libgcc/winpthread DLLs needed next to it.
    target_link_options(KumoSynth PUBLIC -static -static-libgcc -static-libstdc++)
endif()

if(KUMO_BUILD_TESTS AND NOT CMAKE_CROSSCOMPILING)
    add_subdirectory(tests)
endif()
