cmake_minimum_required(VERSION 3.22)

project(EventHorizon VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

add_subdirectory(external/JUCE)
add_subdirectory(external/clap-juce-extensions EXCLUDE_FROM_ALL)

set(EH_SOURCES
    src/PluginProcessor.cpp
    src/PluginEditor.cpp
    src/Parameters.cpp
    src/Presets.cpp
    src/DriftEngine.cpp)

juce_add_plugin(EventHorizon
    COMPANY_NAME "Event Horizon"
    PRODUCT_NAME "Event Horizon"
    PLUGIN_NAME "Event Horizon"
    PLUGIN_MANUFACTURER_CODE EvHz
    PLUGIN_CODE Evh1
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    VST3_CATEGORIES Fx Delay Reverb
    COPY_PLUGIN_AFTER_BUILD FALSE
    FORMATS Standalone VST3)

target_sources(EventHorizon PRIVATE ${EH_SOURCES})
target_compile_definitions(EventHorizon PUBLIC
    JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_DISPLAY_SPLASH_SCREEN=0)
target_link_libraries(EventHorizon
    PRIVATE juce::juce_audio_utils juce::juce_dsp
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags juce::juce_recommended_warning_flags)

clap_juce_extensions_plugin(TARGET EventHorizon
    CLAP_ID "com.eventhorizon.eventhorizon"
    CLAP_FEATURES audio-effect delay reverb stereo)

# Offline test: runs every preset/algorithm on a test signal, writes WAVs, snapshots the UI
juce_add_console_app(EventHorizonRender PRODUCT_NAME "EventHorizonRender")
target_sources(EventHorizonRender PRIVATE tools/RenderTest.cpp ${EH_SOURCES})
target_compile_definitions(EventHorizonRender PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_STANDALONE_APPLICATION=1)
target_link_libraries(EventHorizonRender PRIVATE
    juce::juce_audio_utils juce::juce_audio_formats juce::juce_dsp juce::juce_recommended_config_flags)

# Loads the built VST3 binary like a DAW would and checks it processes audio
juce_add_console_app(EventHorizonHostTest PRODUCT_NAME "EventHorizonHostTest")
target_sources(EventHorizonHostTest PRIVATE tools/HostTest.cpp)
target_compile_definitions(EventHorizonHostTest PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_PLUGINHOST_VST3=1)
target_link_libraries(EventHorizonHostTest PRIVATE juce::juce_audio_processors juce::juce_recommended_config_flags)
