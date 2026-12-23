cmake_minimum_required(VERSION 3.22)
project(AMTunerV3 VERSION 3.0.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Path to JUCE (set -DJUCE_DIR=path/to/JUCE or place JUCE beside this folder)
set(JUCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/JUCE" CACHE PATH "Path to JUCE")
add_subdirectory("${JUCE_DIR}" JUCE)

# Optional proprietary SDK paths for VST2, AAX, and ARA
set(VST2_SDK_DIR "" CACHE PATH "Steinberg VST2 SDK path (optional)")
set(AAX_SDK_DIR  "" CACHE PATH "Avid AAX SDK path (optional)")
set(ARA_SDK_DIR  "" CACHE PATH "Celemony ARA SDK path (optional)")

set(ARAB_TUNE_FORMATS Standalone VST3)
if(EXISTS "${VST2_SDK_DIR}")
    juce_set_vst2_sdk_path("${VST2_SDK_DIR}")
    list(APPEND ARAB_TUNE_FORMATS VST)
endif()
if(EXISTS "${AAX_SDK_DIR}")
    juce_set_aax_sdk_path("${AAX_SDK_DIR}")
    list(APPEND ARAB_TUNE_FORMATS AAX)
endif()

set(ARAB_TUNE_IS_ARA FALSE)
if(EXISTS "${ARA_SDK_DIR}")
    juce_set_ara_sdk_path("${ARA_SDK_DIR}")
    set(ARAB_TUNE_IS_ARA TRUE)
endif()

juce_add_plugin(AMTunerV3
    COMPANY_NAME "Ashraf M Prd"
    PLUGIN_MANUFACTURER_CODE AshM
    PLUGIN_CODE AmT3
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_ARA_EFFECT ${ARAB_TUNE_IS_ARA}
    FORMATS ${ARAB_TUNE_FORMATS}
    PRODUCT_NAME "AM Tuner V3"
)

target_sources(AMTunerV3 PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp
)

target_compile_definitions(AMTunerV3 PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
)

target_link_libraries(AMTunerV3 PRIVATE
    juce::juce_audio_utils
    juce::juce_dsp
    juce::juce_recommended_config_flags
    juce::juce_recommended_lto_flags
    juce::juce_recommended_warning_flags
)
