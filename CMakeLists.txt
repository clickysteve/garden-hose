# Garden Hose: AU, VST3, CLAP and Standalone. See BUILDING.md.
cmake_minimum_required(VERSION 3.22)
# Before project(), which otherwise fills these in with this machine's own and quietly drops the other half.
if(CMAKE_HOST_SYSTEM_NAME STREQUAL "Darwin")
    set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "")
    set(CMAKE_OSX_DEPLOYMENT_TARGET "12.0" CACHE STRING "")
endif()
# The one place the version lives. PATCH for fixes, MINOR for features, 1.0.0 only when released.
project(GardenHose VERSION 0.5.0 LANGUAGES C CXX)   # C as well: juce_graphics has a C library in it
set(GH_VERSION_LABEL "0.5 beta")   # what people see

# Off in tools/package-macos.sh, so a release build never leaves copies that hide the installed plugin.
option(GH_COPY_PLUGIN_AFTER_BUILD "Copy the plugins to ~/Library/Audio/Plug-Ins after building" ON)

if(NOT EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/JUCE/CMakeLists.txt")
    message(FATAL_ERROR "JUCE 8 not found: link or clone it to ./JUCE")
endif()
add_subdirectory(JUCE EXCLUDE_FROM_ALL)

set(GH_FORMATS VST3 Standalone)
if(APPLE)
    list(PREPEND GH_FORMATS AU)
endif()

juce_add_plugin(GardenHose
    COMPANY_NAME                "AMFAS"
    COMPANY_WEBSITE             "https://allmyfriendsaresynths.com"
    PRODUCT_NAME                "Garden Hose"
    DESCRIPTION                 "Sound goes in. Sound comes out later."
    BUNDLE_ID                   "com.amfas.gardenhose"
    PLUGIN_MANUFACTURER_CODE    Amfs
    PLUGIN_CODE                 GHos
    FORMATS                     ${GH_FORMATS}
    IS_SYNTH                    FALSE
    IS_MIDI_EFFECT              FALSE
    NEEDS_MIDI_INPUT            FALSE
    NEEDS_MIDI_OUTPUT           FALSE
    AU_MAIN_TYPE                kAudioUnitType_Effect
    VST3_CATEGORIES             Fx Delay
    MICROPHONE_PERMISSION_ENABLED TRUE
    MICROPHONE_PERMISSION_TEXT  "Garden Hose puts what it hears down a hose."
    COPY_PLUGIN_AFTER_BUILD     ${GH_COPY_PLUGIN_AFTER_BUILD})

target_sources(GardenHose PRIVATE Source/PluginProcessor.cpp Source/PluginEditor.cpp Source/GardenScene.cpp)
target_include_directories(GardenHose PRIVATE Source)
juce_generate_juce_header(GardenHose)
target_compile_features(GardenHose PUBLIC cxx_std_17)
target_compile_definitions(GardenHose PUBLIC JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 GH_VERSION_LABEL="${GH_VERSION_LABEL}")
target_link_libraries(GardenHose
    PRIVATE juce::juce_audio_utils
    PUBLIC  juce::juce_recommended_config_flags juce::juce_recommended_lto_flags)

# CLAP, pinned to a commit.
include(FetchContent)
FetchContent_Declare(clap-juce-extensions
    GIT_REPOSITORY https://github.com/free-audio/clap-juce-extensions.git
    GIT_TAG        16e9d4ca7b1e86c76e04584b2c08e85a764bcda8)
FetchContent_MakeAvailable(clap-juce-extensions)
clap_juce_extensions_plugin(TARGET GardenHose CLAP_ID "com.amfas.gardenhose" CLAP_FEATURES audio-effect delay stereo)

# JUCE signs the AU and VST3 for local use; the CLAP wrapper signs nothing.
if(APPLE)
    add_custom_command(TARGET GardenHose_CLAP POST_BUILD
        COMMAND /usr/bin/codesign --force --sign - "$<TARGET_BUNDLE_DIR:GardenHose_CLAP>" VERBATIM)
    if(GH_COPY_PLUGIN_AFTER_BUILD)
        add_custom_command(TARGET GardenHose_CLAP POST_BUILD
            COMMAND /usr/bin/codesign --force --sign - "$ENV{HOME}/Library/Audio/Plug-Ins/CLAP/Garden Hose.clap" VERBATIM)
    endif()
endif()

# ---------- on demand: cmake --build build --target EngineTests ProcessorTests Snapshot Render Art Clips ----------
add_executable(EngineTests EXCLUDE_FROM_ALL Tests/EngineTests.cpp)
target_include_directories(EngineTests PRIVATE Source)
target_compile_features(EngineTests PRIVATE cxx_std_17)
foreach(tool IN ITEMS ProcessorTests:Tests/ProcessorTests.cpp Snapshot:tools/ui-snapshot/Snapshot.cpp Render:tools/render/Render.cpp Art:tools/manual/Art.cpp Clips:tools/manual/Clips.cpp)
    string(REPLACE ":" ";" pair ${tool})
    list(GET pair 0 name)
    list(GET pair 1 file)
    add_executable(${name} EXCLUDE_FROM_ALL ${file})
    # links the very code the plugins link, so it must see it the same way
    target_include_directories(${name} PRIVATE Source $<TARGET_PROPERTY:GardenHose,INCLUDE_DIRECTORIES>)
    target_compile_definitions(${name} PRIVATE $<TARGET_PROPERTY:GardenHose,COMPILE_DEFINITIONS>)
    target_link_libraries(${name} PRIVATE GardenHose)
endforeach()
