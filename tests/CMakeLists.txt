# Unit tests for the chord engine (pure logic, no plugin host needed)
juce_add_console_app(ChordEngineTests PRODUCT_NAME "ChordEngineTests")
target_sources(ChordEngineTests PRIVATE ChordEngineTests.cpp ../Source/ChordEngine.cpp)
target_include_directories(ChordEngineTests PRIVATE ../Source)
target_compile_definitions(ChordEngineTests PRIVATE JUCE_USE_CURL=0 JUCE_WEB_BROWSER=0)
target_link_libraries(ChordEngineTests PRIVATE juce::juce_audio_basics
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)

# Loads the built VST3 like a DAW would and renders audio offline
juce_add_console_app(HostRenderTest PRODUCT_NAME "HostRenderTest")
target_sources(HostRenderTest PRIVATE HostRenderTest.cpp)
target_compile_definitions(HostRenderTest PRIVATE
    JUCE_PLUGINHOST_VST3=1 JUCE_USE_CURL=0 JUCE_WEB_BROWSER=0)
target_link_libraries(HostRenderTest PRIVATE
    juce::juce_audio_processors juce::juce_audio_formats juce::juce_gui_basics
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)

# Drives the editor's chord buttons against the real processor, in-process
juce_add_console_app(InProcessTest PRODUCT_NAME "InProcessTest")
target_sources(InProcessTest PRIVATE InProcessTest.cpp
    ../Source/PluginProcessor.cpp ../Source/PluginEditor.cpp ../Source/ChordEngine.cpp
    ../Source/SynthVoice.cpp ../Source/Presets.cpp)
target_include_directories(InProcessTest PRIVATE ../Source)
target_compile_definitions(InProcessTest PRIVATE JucePlugin_Name="Kumo Synth" JUCE_USE_CURL=0 JUCE_WEB_BROWSER=0)
target_link_libraries(InProcessTest PRIVATE juce::juce_audio_utils juce::juce_dsp
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)
