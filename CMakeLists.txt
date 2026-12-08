cmake_minimum_required(VERSION 3.22)
project(PjesProEq VERSION 0.1.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if (NOT APPLE AND NOT WIN32)
    message(FATAL_ERROR "PJES PRO EQ supports macOS and Windows only.")
endif()

set(PJES_PLUGIN_FORMATS VST3)
if (APPLE)
    list(APPEND PJES_PLUGIN_FORMATS AU)
endif()

include(FetchContent)
FetchContent_Declare(
    JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 9.0.6
    GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(JUCE)

juce_add_plugin(PjesProEq
    COMPANY_NAME "PJES Technologies"
    BUNDLE_ID "com.pjestechnologies.pjesproeq"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    PLUGIN_MANUFACTURER_CODE Pjes
    PLUGIN_CODE PjEq
    FORMATS ${PJES_PLUGIN_FORMATS}
    PRODUCT_NAME "PJES PRO EQ"
)

target_sources(PjesProEq PRIVATE
    Source/DspEngine.h
    Source/DspEngine.cpp
    Source/PresetManager.h
    Source/PresetManager.cpp
    Source/PluginProcessor.h
    Source/PluginProcessor.cpp
    Source/PluginEditor.h
    Source/PluginEditor.cpp
)

target_compile_definitions(PjesProEq PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
)

target_link_libraries(PjesProEq PRIVATE
    juce::juce_audio_utils
    juce::juce_audio_processors
    juce::juce_dsp
    juce::juce_gui_extra
    juce::juce_recommended_config_flags
    juce::juce_recommended_lto_flags
    juce::juce_recommended_warning_flags
)

enable_testing()

add_executable(PjesProEq_DspTests
    Tests/DspEngineTests.cpp
    Source/DspEngine.cpp
)

target_include_directories(PjesProEq_DspTests PRIVATE Source)
target_compile_definitions(PjesProEq_DspTests PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0)
target_link_libraries(PjesProEq_DspTests PRIVATE
    juce::juce_audio_basics
    juce::juce_dsp
    juce::juce_recommended_config_flags
    juce::juce_recommended_warning_flags
)

add_test(NAME PjesProEq_DspTests COMMAND PjesProEq_DspTests)
