# Again and Again: AU, VST3, CLAP and Standalone. Set up like Grid Theory. See BUILDING.md.
cmake_minimum_required(VERSION 3.22)
# Before project(), which otherwise fills these in with this machine's own and quietly drops the other half.
if(CMAKE_HOST_SYSTEM_NAME STREQUAL "Darwin")
    set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "")
    set(CMAKE_OSX_DEPLOYMENT_TARGET "12.0" CACHE STRING "")
endif()
# The one place the version lives. PATCH for fixes, MINOR for features, 1.0.0 only when released.
project(AgainAndAgain VERSION 0.1.0 LANGUAGES C CXX)   # C as well: juce_graphics has a C library in it

# Off in tools/package-macos.sh, so a release build never leaves copies that hide the installed plugin.
option(AA_COPY_PLUGIN_AFTER_BUILD "Copy the plugins to ~/Library/Audio/Plug-Ins after building" ON)

if(NOT EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/JUCE/CMakeLists.txt")
    message(FATAL_ERROR "JUCE 8 not found: link or clone it to ./JUCE")
endif()
add_subdirectory(JUCE EXCLUDE_FROM_ALL)

set(AA_FORMATS VST3 Standalone)
if(APPLE)
    list(PREPEND AA_FORMATS AU)
endif()

juce_add_plugin(AgainAndAgain
    COMPANY_NAME                "AMFAS"
    COMPANY_WEBSITE             "https://allmyfriendsaresynths.com"
    PRODUCT_NAME                "Again and Again"
    DESCRIPTION                 "Record it. Play it into a room. Record that."
    BUNDLE_ID                   "com.amfas.againandagain"
    PLUGIN_MANUFACTURER_CODE    Amfs
    PLUGIN_CODE                 AgAg
    FORMATS                     ${AA_FORMATS}
    IS_SYNTH                    FALSE
    IS_MIDI_EFFECT              FALSE
    NEEDS_MIDI_INPUT            FALSE
    NEEDS_MIDI_OUTPUT           FALSE
    AU_MAIN_TYPE                kAudioUnitType_Effect
    VST3_CATEGORIES             Fx Reverb
    MICROPHONE_PERMISSION_ENABLED TRUE
    MICROPHONE_PERMISSION_TEXT  "Again and Again plays what it hears into a room, again and again."
    COPY_PLUGIN_AFTER_BUILD     ${AA_COPY_PLUGIN_AFTER_BUILD})

target_sources(AgainAndAgain PRIVATE Source/PluginProcessor.cpp Source/PluginEditor.cpp Source/RoomScene.cpp Source/TapeEngine.cpp Source/RoomResponse.cpp)
target_include_directories(AgainAndAgain PRIVATE Source)
juce_generate_juce_header(AgainAndAgain)
target_compile_features(AgainAndAgain PUBLIC cxx_std_17)
target_compile_definitions(AgainAndAgain PUBLIC JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0)
target_link_libraries(AgainAndAgain
    PRIVATE juce::juce_audio_utils juce::juce_dsp
    PUBLIC  juce::juce_recommended_config_flags juce::juce_recommended_lto_flags)

# CLAP, pinned to the commit Grid Theory uses.
include(FetchContent)
FetchContent_Declare(clap-juce-extensions
    GIT_REPOSITORY https://github.com/free-audio/clap-juce-extensions.git
    GIT_TAG        16e9d4ca7b1e86c76e04584b2c08e85a764bcda8)
FetchContent_MakeAvailable(clap-juce-extensions)
clap_juce_extensions_plugin(TARGET AgainAndAgain CLAP_ID "com.amfas.againandagain" CLAP_FEATURES audio-effect reverb stereo)

# JUCE signs the AU and VST3 for local use; the CLAP wrapper signs nothing.
if(APPLE)
    add_custom_command(TARGET AgainAndAgain_CLAP POST_BUILD
        COMMAND /usr/bin/codesign --force --sign - "$<TARGET_BUNDLE_DIR:AgainAndAgain_CLAP>" VERBATIM)
    if(AA_COPY_PLUGIN_AFTER_BUILD)
        add_custom_command(TARGET AgainAndAgain_CLAP POST_BUILD
            COMMAND /usr/bin/codesign --force --sign - "$ENV{HOME}/Library/Audio/Plug-Ins/CLAP/Again and Again.clap" VERBATIM)
    endif()
endif()

# ---------- on demand: cmake --build build --target EngineTests ProcessorTests Snapshot Render Reference Art ----------
foreach(tool IN ITEMS EngineTests:Tests/EngineTests.cpp ProcessorTests:Tests/ProcessorTests.cpp Snapshot:tools/ui-snapshot/Snapshot.cpp Render:tools/render/Render.cpp Reference:tools/manual/Reference.cpp Art:tools/manual/Art.cpp)
    string(REPLACE ":" ";" pair ${tool})
    list(GET pair 0 name)
    list(GET pair 1 file)
    add_executable(${name} EXCLUDE_FROM_ALL ${file})
    # links the very code the plugins link, so it must see it the same way
    target_include_directories(${name} PRIVATE Source $<TARGET_PROPERTY:AgainAndAgain,INCLUDE_DIRECTORIES>)
    target_compile_definitions(${name} PRIVATE $<TARGET_PROPERTY:AgainAndAgain,COMPILE_DEFINITIONS>)
    target_link_libraries(${name} PRIVATE AgainAndAgain)
endforeach()
