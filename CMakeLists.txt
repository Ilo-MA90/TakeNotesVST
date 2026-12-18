cmake_minimum_required(VERSION 3.22)

# One plugin for both Apple Silicon and Intel Macs.
set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "")
set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "")

project(TakeNotes VERSION 1.0.0)

if(DEFINED JUCE_DIR)
    add_subdirectory(${JUCE_DIR} JUCE)
else()
    include(FetchContent)
    FetchContent_Declare(JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG 8.0.14
        GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(JUCE)
endif()

juce_add_plugin(TakeNotes
    COMPANY_NAME "BdV"
    BUNDLE_ID com.bdv.takenotes
    PLUGIN_MANUFACTURER_CODE BdVm
    PLUGIN_CODE TkNt
    FORMATS AU VST3
    PRODUCT_NAME "Take Notes"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    COPY_PLUGIN_AFTER_BUILD FALSE
    AU_MAIN_TYPE kAudioUnitType_Effect
    VST3_CATEGORIES Fx Tools)

target_sources(TakeNotes PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp
    Source/Skin.cpp)

juce_add_binary_data(TakeNotesData SOURCES
    Assets/signature.png
    Assets/fonts/montserrat_semibold.ttf
    Assets/fonts/montserrat_extrabold.ttf
    Assets/fonts/archivo_black.ttf
    Assets/fonts/bitter_italic.ttf
    Assets/fonts/crimson_semibold.ttf)

target_compile_features(TakeNotes PRIVATE cxx_std_17)

target_compile_definitions(TakeNotes PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0)

target_link_libraries(TakeNotes
    PRIVATE
        TakeNotesData
        juce::juce_audio_utils
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)
