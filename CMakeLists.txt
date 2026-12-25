cmake_minimum_required(VERSION 3.22)

# Universal binary for Apple Silicon + Intel (works whether Live runs natively or under Rosetta)
set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "")
set(CMAKE_OSX_DEPLOYMENT_TARGET "10.13" CACHE STRING "")

project(ReTune VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# --- JUCE: use a local copy if JUCE_DIR is given, otherwise download it
if(DEFINED JUCE_DIR)
    add_subdirectory(${JUCE_DIR} JUCE)
else()
    include(FetchContent)
    FetchContent_Declare(JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG        9.0.4
        GIT_SHALLOW    TRUE
        GIT_PROGRESS   TRUE)
    FetchContent_MakeAvailable(JUCE)
endif()

juce_add_plugin(ReTune
    COMPANY_NAME                "klinkam.xyz"
    BUNDLE_ID                   "com.retune.retune"
    PLUGIN_MANUFACTURER_CODE    Rtun
    PLUGIN_CODE                 Rtn1
    FORMATS                     VST3 AU
    PRODUCT_NAME                "Re-Tune"          # file name on disk
    PLUGIN_NAME                 "RE-TUNE"          # name shown in Ableton (no | : VST3 uses it as a separator)
    DESCRIPTION                 "Real-time pitch correction"
    IS_SYNTH                    FALSE
    NEEDS_MIDI_INPUT            FALSE
    NEEDS_MIDI_OUTPUT           FALSE
    IS_MIDI_EFFECT              FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    VST3_CATEGORIES             Fx "Pitch Shift"
    AU_MAIN_TYPE                kAudioUnitType_Effect
    COPY_PLUGIN_AFTER_BUILD     TRUE)   # installs into ~/Library/Audio/Plug-Ins automatically

target_sources(ReTune PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp)

target_include_directories(ReTune PRIVATE Source)

# Fonts (Doto, Pixelify Sans: SIL OFL 1.1) and the spiral logo, compiled into the plug-in
juce_add_binary_data(ReTuneAssets SOURCES
    Resources/Doto-Black.ttf
    Resources/PixelifySans-Regular.ttf
    Resources/PixelifySans-Bold.ttf
    Resources/spiral.png)

target_compile_definitions(ReTune PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0)

target_link_libraries(ReTune
    PRIVATE
        ReTuneAssets
        juce::juce_audio_utils
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)
