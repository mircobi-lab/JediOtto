cmake_minimum_required(VERSION 3.22)

# MBStudio91 JediOtto - synth a 4 tones sul modello del JD-800, motore e onde scritti da zero.
project(JediOtto VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

if(APPLE)
    if(NOT CMAKE_OSX_ARCHITECTURES)
        set(CMAKE_OSX_ARCHITECTURES "x86_64;arm64" CACHE STRING "" FORCE)
    endif()
    if(NOT CMAKE_OSX_DEPLOYMENT_TARGET)
        set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "" FORCE)
    endif()
endif()

include(FetchContent)
set(JUCE_DIR "" CACHE PATH "Percorso di una copia locale di JUCE")
if(JUCE_DIR AND EXISTS "${JUCE_DIR}/CMakeLists.txt")
    add_subdirectory("${JUCE_DIR}" JUCE)
else()
    FetchContent_Declare(JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG 9.0.5
        GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(JUCE)
endif()

# Motore senza JUCE: serve anche allo strumento di prova
add_library(jediotto_engine STATIC Source/Engine.cpp Source/Waves.cpp Source/JdRom.cpp)
target_include_directories(jediotto_engine PUBLIC Source)
target_compile_definitions(jediotto_engine PUBLIC _USE_MATH_DEFINES)

add_executable(jediotto_render tools/render.cpp)
target_link_libraries(jediotto_render PRIVATE jediotto_engine)
add_executable(jediotto_rom_test tools/rom_test.cpp)
target_link_libraries(jediotto_rom_test PRIVATE jediotto_engine)
add_executable(jediotto_release_test tools/release_test.cpp)
target_link_libraries(jediotto_release_test PRIVATE jediotto_engine)

set(JO_FORMATS VST3 Standalone)
if(APPLE)
    list(APPEND JO_FORMATS AU)
endif()

juce_add_plugin(JediOtto
    COMPANY_NAME "MBStudio91"
    COMPANY_WEBSITE "https://mbstudio91.fun"
    BUNDLE_ID "fun.mbstudio91.jediotto"
    PRODUCT_NAME "JediOtto"
    VERSION ${PROJECT_VERSION}
    PLUGIN_MANUFACTURER_CODE Mbst
    PLUGIN_CODE Mjd8
    FORMATS ${JO_FORMATS}
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    VST3_CATEGORIES Instrument Synth
    AU_MAIN_TYPE kAudioUnitType_MusicDevice
    HARDENED_RUNTIME_ENABLED TRUE
    ICON_BIG "${CMAKE_CURRENT_SOURCE_DIR}/Assets/brand/jediotto_icon.png")

include(MBStudioUI/MBStudioUI.cmake)
mbstudio_ui_add(JediOtto)

set(JO_SOURCES Source/PluginProcessor.cpp Source/PluginEditor.cpp Source/Params.cpp)
target_sources(JediOtto PRIVATE ${JO_SOURCES})

target_compile_definitions(JediOtto PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_JACK=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0
    JUCE_REPORT_APP_USAGE=0)

target_link_libraries(JediOtto
    PRIVATE
        jediotto_engine
        juce::juce_audio_utils
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags)

# Prova del pannello senza DAW (solo per lo sviluppo)
option(JO_SNAPSHOT "Compila lo strumento di prova del pannello" OFF)
if(JO_SNAPSHOT)
    juce_add_gui_app(JediOttoSnapshot PRODUCT_NAME "JediOtto Snapshot")
    mbstudio_ui_add(JediOttoSnapshot)
    target_sources(JediOttoSnapshot PRIVATE tools/snapshot.cpp ${JO_SOURCES})
    target_compile_definitions(JediOttoSnapshot PRIVATE JUCE_MODAL_LOOPS_PERMITTED=1 JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0
        JucePlugin_Name="JediOtto" JucePlugin_IsSynth=1 JucePlugin_WantsMidiInput=1 JucePlugin_ProducesMidiOutput=0 JucePlugin_IsMidiEffect=0)
    target_link_libraries(JediOttoSnapshot PRIVATE jediotto_engine juce::juce_audio_utils)
endif()
