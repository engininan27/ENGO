cmake_minimum_required(VERSION 3.22)
project(EngoMelody VERSION 1.0.0 LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
# Static runtime, so users don't need the Visual C++ redistributable.
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

include(FetchContent)
FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
                     GIT_TAG 8.0.4 GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(JUCE)

juce_add_plugin(EngoMelody
    PRODUCT_NAME "ENGO Melody Generator"
    COMPANY_NAME "ENGO"
    PLUGIN_MANUFACTURER_CODE Engo
    PLUGIN_CODE Mgen
    FORMATS VST3 Standalone
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT TRUE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    VST3_CATEGORIES Instrument Generator)

target_sources(EngoMelody PRIVATE
    Source/Engine/Generator.cpp
    Source/PluginProcessor.cpp
    Source/UI/PianoRoll.cpp
    Source/UI/PluginEditor.cpp)

target_compile_definitions(EngoMelody PUBLIC
    JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)

target_link_libraries(EngoMelody
    PRIVATE juce::juce_audio_utils
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)

enable_testing()
add_executable(EngineTests Tests/EngineTests.cpp Source/Engine/Generator.cpp)
add_test(NAME engine COMMAND EngineTests)
