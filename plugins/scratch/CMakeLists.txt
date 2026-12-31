cmake_minimum_required(VERSION 3.24)
project(Scratch VERSION 0.1.0 LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)

include(FetchContent)
FetchContent_Declare(JUCE
    URL https://codeload.github.com/juce-framework/JUCE/tar.gz/refs/tags/8.0.8
    URL_HASH SHA256=08abd711eb0345972974d589648f5c8829cb478bc513ddb34836664b0b36d152)
FetchContent_MakeAvailable(JUCE)

juce_add_plugin(Scratch
    COMPANY_NAME "Music Tools"
    BUNDLE_ID org.musictools.scratch
    PLUGIN_MANUFACTURER_CODE MuTl
    PLUGIN_CODE ScFl
    FORMATS VST3
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE)
target_sources(Scratch PRIVATE Plugin.cpp)
target_compile_definitions(Scratch PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0)
target_link_libraries(Scratch PRIVATE juce::juce_audio_utils)

enable_testing()
add_executable(ScratchTests Tests.cpp)
add_test(NAME scratch COMMAND ScratchTests)

target_link_libraries(ScratchTests PRIVATE Scratch)
target_include_directories(ScratchTests PRIVATE $<TARGET_PROPERTY:Scratch,INCLUDE_DIRECTORIES>)
target_compile_definitions(ScratchTests PRIVATE JUCE_GLOBAL_MODULE_SETTINGS_INCLUDED=1)
