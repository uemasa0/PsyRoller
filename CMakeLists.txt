cmake_minimum_required(VERSION 3.22)
project(PsyRoller VERSION 1.0.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_OSX_DEPLOYMENT_TARGET "10.13" CACHE STRING "")

# JUCE is downloaded automatically. To use a local copy instead:
#   cmake -B build -DFETCHCONTENT_SOURCE_DIR_JUCE=/path/to/JUCE
include(FetchContent)
FetchContent_Declare(JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG        8.0.4
    GIT_SHALLOW    TRUE)
FetchContent_MakeAvailable(JUCE)

juce_add_plugin(PsyRoller
    COMPANY_NAME            "PsyRoller"
    PRODUCT_NAME            "PsyRoller"
    IS_SYNTH                TRUE
    NEEDS_MIDI_INPUT        TRUE
    NEEDS_MIDI_OUTPUT       FALSE
    IS_MIDI_EFFECT          FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    PLUGIN_MANUFACTURER_CODE Psyr
    PLUGIN_CODE             Prl1
    FORMATS                 VST3 AU Standalone
    VST3_CATEGORIES         Instrument Synth
    AU_MAIN_TYPE            kAudioUnitType_MusicDevice)

juce_generate_juce_header(PsyRoller)

target_sources(PsyRoller PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp)

target_compile_definitions(PsyRoller PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0)

target_link_libraries(PsyRoller
    PRIVATE
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)

# Optional offline render test (renders a WAV + GUI screenshot)
option(PSYROLLER_BUILD_TESTS "Build offline render test" OFF)
if(PSYROLLER_BUILD_TESTS)
    juce_add_console_app(PsyRollerTest PRODUCT_NAME "PsyRollerTest")
    juce_generate_juce_header(PsyRollerTest)
    target_sources(PsyRollerTest PRIVATE
        Tests/RenderTest.cpp
        Source/PluginProcessor.cpp
        Source/PluginEditor.cpp)
    target_include_directories(PsyRollerTest PRIVATE Source)
    target_compile_definitions(PsyRollerTest PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0)
    target_link_libraries(PsyRollerTest PRIVATE
        juce::juce_audio_utils juce::juce_dsp
        juce::juce_recommended_config_flags)
endif()
