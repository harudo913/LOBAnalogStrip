cmake_minimum_required(VERSION 3.22)
project(LOBAnalogStrip VERSION 0.1.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)
FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git GIT_TAG 8.0.6)
FetchContent_MakeAvailable(JUCE)

juce_add_plugin(LOBAnalogStrip
    COMPANY_NAME "LOB SOUND"
    BUNDLE_ID "com.lobsound.analogstrip"
    PLUGIN_MANUFACTURER_CODE LOBS
    PLUGIN_CODE LAnS
    FORMATS AU VST3 Standalone
    PRODUCT_NAME "LOB ANALOG STRIP"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
)

# JuceHeader.h 자동 생성
juce_generate_juce_header(LOBAnalogStrip)

target_sources(LOBAnalogStrip PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp
    Source/DSP/StripChain.cpp
)

target_compile_definitions(LOBAnalogStrip PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
)

target_link_libraries(LOBAnalogStrip PRIVATE
    juce::juce_audio_utils
    juce::juce_dsp
    PUBLIC juce::juce_recommended_config_flags
           juce::juce_recommended_lto_flags
           juce::juce_recommended_warning_flags
)
