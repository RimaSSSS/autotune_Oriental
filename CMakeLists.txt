cmake_minimum_required(VERSION 3.15)

project(OrientalAutotune VERSION 0.0.3)

include(FetchContent)
FetchContent_Declare(
    juce
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG        master # Using master for latest macOS 15 support
)
FetchContent_MakeAvailable(juce)

juce_add_plugin(OrientalAutotune
    COMPANY_NAME "Antigravity"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    COPY_PLUGIN_AFTER_BUILD TRUE
    PLUGIN_MANUFACTURER_CODE Juce
    PLUGIN_CODE Dem0
    FORMATS AU VST3 Standalone
    PRODUCT_NAME "Oriental Autotune V3"
)

juce_generate_juce_header(OrientalAutotune)

target_sources(OrientalAutotune
    PRIVATE
        Source/PluginProcessor.cpp
        Source/PluginProcessor.h
        Source/PluginEditor.cpp
        Source/PluginEditor.h
        Source/DSP/PitchDetector.cpp
        Source/DSP/PitchDetector.h
        Source/DSP/ScaleManager.cpp
        Source/DSP/ScaleManager.h
        Source/DSP/PitchCorrector.cpp
        Source/DSP/PitchCorrector.h
        Source/UI/TunerDisplay.cpp
        Source/UI/TunerDisplay.h
        Source/UI/ControlPanel.cpp
        Source/UI/ControlPanel.h
)

target_compile_definitions(OrientalAutotune
    PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0
)

target_link_libraries(OrientalAutotune
    PRIVATE
        juce::juce_audio_utils
        juce::juce_dsp
        juce::juce_gui_basics
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags
)
