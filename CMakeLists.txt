cmake_minimum_required(VERSION 3.22)
project(CAPSULE VERSION 1.0.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_OSX_DEPLOYMENT_TARGET "10.13" CACHE STRING "")

include(FetchContent)
FetchContent_Declare(JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.4
    GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(JUCE)

if(NOT CAPSULE_FORMATS)
    if(APPLE)
        set(CAPSULE_FORMATS VST3 AU)
    else()
        set(CAPSULE_FORMATS VST3)
    endif()
endif()

juce_add_plugin(CAPSULE
    COMPANY_NAME "LE2NY"
    PLUGIN_MANUFACTURER_CODE Le2n
    PLUGIN_CODE Caps
    FORMATS ${CAPSULE_FORMATS}
    PRODUCT_NAME "CAPSULE"
    BUNDLE_ID "com.le2ny.capsule"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    VST3_CATEGORIES Fx EQ
    AU_MAIN_TYPE kAudioUnitType_Effect)

file(GLOB CAPSULE_MIC_SVGS ${CMAKE_CURRENT_SOURCE_DIR}/Resources/mics/*.svg)
juce_add_binary_data(CapsuleData SOURCES
    ${CAPSULE_MIC_SVGS}
    Resources/fonts/PermanentMarker-Regular.ttf
    Resources/fonts/PatrickHand-Regular.ttf
    Resources/images/easter.jpg)

juce_generate_juce_header(CAPSULE)

target_sources(CAPSULE PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp
    Source/Sketch.cpp)

target_compile_definitions(CAPSULE PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0)

target_link_libraries(CAPSULE
    PRIVATE
        CapsuleData
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)

# Test hors-ligne du moteur (latence, annulation, stabilite)
option(CAPSULE_BUILD_TESTS "Build DSP tests" OFF)
if(CAPSULE_BUILD_TESTS)
    add_executable(capsule_dsp_test Tests/DspTest.cpp)
    target_include_directories(capsule_dsp_test PRIVATE Source)
endif()

option(CAPSULE_BUILD_SNAPSHOT "Build UI snapshot tool" OFF)
if(CAPSULE_BUILD_SNAPSHOT)
    add_executable(capsule_snapshot Tests/Snapshot.cpp)
    target_include_directories(capsule_snapshot PRIVATE Source ${CMAKE_CURRENT_BINARY_DIR}/CAPSULE_artefacts/JuceLibraryCode)
    target_include_directories(capsule_snapshot PRIVATE $<TARGET_PROPERTY:CAPSULE,INCLUDE_DIRECTORIES>)
    target_compile_definitions(capsule_snapshot PRIVATE $<TARGET_PROPERTY:CAPSULE,COMPILE_DEFINITIONS> JucePlugin_Build_Standalone=0)
    target_link_libraries(capsule_snapshot PRIVATE CAPSULE)
endif()
