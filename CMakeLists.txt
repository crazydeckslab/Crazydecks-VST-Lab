cmake_minimum_required(VERSION 3.22)
project(ADSR_Crazydecks_Lab VERSION 0.3.0)

# JUCE must be available as a subdirectory named JUCE.
add_subdirectory(JUCE)

juce_add_plugin(ADSR
    COMPANY_NAME "Crazydecks Lab"
    BUNDLE_ID com.crazydeckslab.adsr
    PLUGIN_MANUFACTURER_CODE Ckdk
    PLUGIN_CODE Adsr
    FORMATS VST3
    PRODUCT_NAME "Crazydecks Lab ADSR v0.3.0"
    DESCRIPTION "Audio-triggered ADSR envelope effect with transient retriggering"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
)

juce_generate_juce_header(ADSR)

target_sources(ADSR PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginProcessor.h
    Source/PluginEditor.cpp
    Source/PluginEditor.h
)

target_compile_features(ADSR PRIVATE cxx_std_17)
target_compile_definitions(ADSR PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
)

target_link_libraries(ADSR PRIVATE
    juce::juce_audio_utils
    juce::juce_audio_processors
    juce::juce_gui_extra
    PUBLIC
    juce::juce_recommended_config_flags
    juce::juce_recommended_lto_flags
    juce::juce_recommended_warning_flags
)
