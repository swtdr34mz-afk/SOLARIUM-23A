# SOLARIUM-23A: the plugin (VST3, AU on the Mac) and the standalone app, with JUCE 8.
#   cmake -B build -DCMAKE_BUILD_TYPE=Release && cmake --build build --config Release
# JUCE comes from GitHub (or -DS23_JUCE_DIR=/path/to/JUCE).
cmake_minimum_required(VERSION 3.22)

if(APPLE)
    set(CMAKE_OSX_DEPLOYMENT_TARGET "10.13" CACHE STRING "")
    if(NOT CMAKE_OSX_ARCHITECTURES)
        set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "" FORCE)
    endif()
endif()
# Windows: build the MSVC runtime into the plugin (no MSVCP140.dll needed). Must be set before project(),
# and MSVC is not known yet there, so check WIN32. Otherwise hosts with an older runtime DLL fail to scan it.
if(WIN32)
    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
endif()

# the version: the release's own number (VERSION), also the one the DAW shows in the plugin's info
file(STRINGS "${CMAKE_CURRENT_SOURCE_DIR}/VERSION" PLUGIN_VERSION LIMIT_COUNT 1)
string(STRIP "${PLUGIN_VERSION}" PLUGIN_VERSION)
project(SOLARIS23 VERSION ${PLUGIN_VERSION} LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(S23_JUCE_DIR "" CACHE PATH "a JUCE checkout (empty: from GitHub)")
if(S23_JUCE_DIR)
    add_subdirectory(${S23_JUCE_DIR} juce)
else()
    include(FetchContent)
    FetchContent_Declare(juce
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG 8.0.15
        GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(juce)
endif()

set(S23_FORMATS VST3 Standalone)
if(APPLE)
    list(APPEND S23_FORMATS AU)
endif()
if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    list(APPEND S23_FORMATS LV2)
endif()

juce_add_plugin(Solaris23
    ICON_BIG "${CMAKE_CURRENT_SOURCE_DIR}/res/icon.png"    # the app icon (tools/icon/make_icon.py in swtd-common)
    PRODUCT_NAME "SOLARIUM-23A"
    COMPANY_NAME "swtdr34mz"
    BUNDLE_ID "com.swtdr34mz.solaris23"
    LV2URI "https://github.com/swtdr34mz-afk/SOLARIUM-23A"
    PLUGIN_MANUFACTURER_CODE Swtd
    PLUGIN_CODE So23                     # (kept from SOLARIS-23, its name before v1.3: hosts find their projects)
    FORMATS ${S23_FORMATS}
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    VST3_CATEGORIES Instrument Synth
    AU_MAIN_TYPE kAudioUnitType_MusicDevice
    MICROPHONE_PERMISSION_ENABLED FALSE
    # the standalone's Audio/MIDI settings have a "Bluetooth MIDI" button; without this text macOS kills the app
    BLUETOOTH_PERMISSION_ENABLED TRUE
    BLUETOOTH_PERMISSION_TEXT "SOLARIUM-23A uses Bluetooth to connect Bluetooth MIDI keyboards and controllers.")

juce_add_binary_data(S23Data SOURCES
    fonts/FiraSans-SemiBold.ttf
    fonts/FiraSans-Bold.ttf
    fonts/FiraSans-ExtraBold.ttf
    fonts/AnonymousPro-Bold.ttf
    fonts/barlow-semi-condensed-600.ttf
    fonts/barlow-condensed-600.ttf
    fonts/barlow-semi-condensed-700.ttf
    fonts/barlow-semi-condensed-500.ttf
    res/skins/petrol-panel.jpg
    res/skins/petrol-parts.png
    res/skins/oxblood-panel.jpg
    res/skins/oxblood-parts.png
    res/skins/glacier-panel.jpg
    res/skins/glacier-parts.png
    res/skins/moss-panel.jpg
    res/skins/moss-parts.png
    res/swtdr34mz-tag.png
    common/toggle/toggle-dark.png)

target_sources(Solaris23 PRIVATE
    swtd-remote/SwtdRemote.cpp src/PluginProcessor.cpp
    src/PluginEditor.cpp
    src/ui/Look.cpp src/ui/Dark.cpp
    src/ui/Controls.cpp
    src/ui/Sections.cpp
    dsp/engine.cpp
    dsp/fx.cpp
    dsp/params.cpp
    dsp/presets.cpp)

target_include_directories(Solaris23 PRIVATE dsp src swtd-remote src/ui)

target_compile_definitions(Solaris23 PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0
    JUCE_REPORT_APP_USAGE=0)

target_link_libraries(Solaris23
    PRIVATE
        S23Data
        juce::juce_audio_utils
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)
