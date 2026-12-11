cmake_minimum_required(VERSION 3.22)
project(VolcaBassControl VERSION 1.0.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)
FetchContent_Declare(
  JUCE
  GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
  GIT_TAG 8.0.6
)
FetchContent_MakeAvailable(JUCE)

juce_add_plugin(VolcaBassControl
    COMPANY_NAME "Volca Tools"
    BUNDLE_ID "com.volcatools.volcabasscontrol"
    PLUGIN_MANUFACTURER_CODE Vctl
    PLUGIN_CODE VbC1
    PRODUCT_NAME "Volca Bass Control"
    DESCRIPTION "MIDI controller and step sequencer for Korg Volca Bass"
    FORMATS VST3 Standalone
    IS_MIDI_EFFECT TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT TRUE
    IS_SYNTH FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
)

target_sources(VolcaBassControl PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginProcessor.h
    Source/PluginEditor.cpp
    Source/PluginEditor.h
)

target_compile_definitions(VolcaBassControl PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
)

target_link_libraries(VolcaBassControl PRIVATE
    juce::juce_audio_utils
    juce::juce_audio_processors
    juce::juce_gui_extra
    PUBLIC
    juce::juce_recommended_config_flags
    juce::juce_recommended_lto_flags
    juce::juce_recommended_warning_flags
)


# Separate native Windows app with direct MIDI output device selection.
juce_add_gui_app(VolcaBassControlStandalone
    PRODUCT_NAME "Volca Bass Control"
    COMPANY_NAME "Volca Tools"
    BUNDLE_ID "com.volcatools.volcabasscontrol.standalone"
)
target_sources(VolcaBassControlStandalone PRIVATE Source/StandaloneMain.cpp)
target_compile_definitions(VolcaBassControlStandalone PRIVATE
    JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0
)
target_link_libraries(VolcaBassControlStandalone PRIVATE
    juce::juce_audio_utils
    juce::juce_gui_extra
    juce::juce_recommended_config_flags
    juce::juce_recommended_warning_flags
)
