cmake_minimum_required(VERSION 3.22)
project(JunoDiVST VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)
set(FETCHCONTENT_QUIET OFF)

FetchContent_Declare(JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG        7.0.12
    GIT_SHALLOW    ON)

# TinySoundFont: biblioteca de um unico header (tsf.h), licenca MIT.
# SOURCE_SUBDIR inexistente evita que o CMake tente add_subdirectory().
FetchContent_Declare(TinySoundFont
    GIT_REPOSITORY https://github.com/schellingb/TinySoundFont.git
    GIT_TAG        master
    GIT_SHALLOW    ON
    SOURCE_SUBDIR  _nao_existe_)

FetchContent_MakeAvailable(JUCE TinySoundFont)

juce_add_plugin(JunoDi
    COMPANY_NAME                "JunoDiVST"
    PLUGIN_MANUFACTURER_CODE    JdVs
    PLUGIN_CODE                 JnDi
    FORMATS                     VST3 Standalone
    PRODUCT_NAME                "JunoDi VST"
    IS_SYNTH                    TRUE
    NEEDS_MIDI_INPUT            TRUE
    NEEDS_MIDI_OUTPUT           FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD     FALSE
    VST3_CATEGORIES             Instrument Synth)

target_sources(JunoDi PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp
    Source/SoundEngine.cpp)

target_include_directories(JunoDi PRIVATE Source ${tinysoundfont_SOURCE_DIR})

target_compile_definitions(JunoDi PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0)

target_link_libraries(JunoDi
    PRIVATE
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags)
