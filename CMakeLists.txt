cmake_minimum_required(VERSION 3.22)

# MBStudio91 SetteRitmi - sette batterie elettroniche, suoni sintetizzati da zero.
project(SetteRitmi VERSION 0.1.0 LANGUAGES C CXX)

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
add_library(setteritmi_engine STATIC Source/Drums.cpp)
target_include_directories(setteritmi_engine PUBLIC Source)
target_compile_definitions(setteritmi_engine PUBLIC _USE_MATH_DEFINES)

add_executable(setteritmi_render tools/render.cpp)
target_link_libraries(setteritmi_render PRIVATE setteritmi_engine)

set(SR_FORMATS VST3 Standalone)
if(APPLE)
    list(APPEND SR_FORMATS AU)
endif()

juce_add_plugin(SetteRitmi
    COMPANY_NAME "MBStudio91"
    COMPANY_WEBSITE "https://mbstudio91.fun"
    BUNDLE_ID "fun.mbstudio91.setteritmi"
    PRODUCT_NAME "SetteRitmi"
    VERSION ${PROJECT_VERSION}
    PLUGIN_MANUFACTURER_CODE Mbst
    PLUGIN_CODE Msr7
    FORMATS ${SR_FORMATS}
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    VST3_CATEGORIES Instrument Drum
    AU_MAIN_TYPE kAudioUnitType_MusicDevice
    HARDENED_RUNTIME_ENABLED TRUE
    ICON_BIG "${CMAKE_CURRENT_SOURCE_DIR}/Assets/brand/setteritmi_icon.png")

include(MBStudioUI/MBStudioUI.cmake)
mbstudio_ui_add(SetteRitmi)

set(SR_SOURCES Source/PluginProcessor.cpp Source/PluginEditor.cpp)
target_sources(SetteRitmi PRIVATE ${SR_SOURCES})

target_compile_definitions(SetteRitmi PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_JACK=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0
    JUCE_REPORT_APP_USAGE=0
    JUCE_USE_MP3AUDIOFORMAT=1)

target_link_libraries(SetteRitmi
    PRIVATE
        setteritmi_engine
        juce::juce_audio_utils
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags)

# Prova del pannello senza DAW (solo per lo sviluppo)
option(SR_SNAPSHOT "Compila lo strumento di prova del pannello" OFF)
if(SR_SNAPSHOT)
    juce_add_gui_app(SetteRitmiSnapshot PRODUCT_NAME "SetteRitmi Snapshot")
    mbstudio_ui_add(SetteRitmiSnapshot)
    target_sources(SetteRitmiSnapshot PRIVATE tools/snapshot.cpp ${SR_SOURCES})
    target_compile_definitions(SetteRitmiSnapshot PRIVATE JUCE_MODAL_LOOPS_PERMITTED=1 JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0
        JucePlugin_Name="SetteRitmi" JucePlugin_IsSynth=1 JucePlugin_WantsMidiInput=1 JucePlugin_ProducesMidiOutput=0 JucePlugin_IsMidiEffect=0)
    target_link_libraries(SetteRitmiSnapshot PRIVATE setteritmi_engine juce::juce_audio_utils)
endif()
