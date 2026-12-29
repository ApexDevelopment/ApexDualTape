cmake_minimum_required(VERSION 3.15)
set(CMAKE_OSX_DEPLOYMENT_TARGET "10.9" CACHE STRING "Minimum OS X deployment target")
set(CMAKE_CXX_STANDARD 17)
project(ApexDualTape VERSION 2.11.4)
set(APEX_COMPANY_NAME "Apex")
set(APEX_DISPLAY_NAME "Apex Dual Tape")

if(IOS)
    option(CHOWTAPE_BUILD_CLAP "Create a CLAP target for ${APEX_DISPLAY_NAME}" OFF)
else()
    option(CHOWTAPE_BUILD_CLAP "Create a CLAP target for ${APEX_DISPLAY_NAME}" ON)
endif()

if (CHOWTAPE_BUILD_CLAP AND (CMAKE_VERSION VERSION_LESS 3.21.0))
    message(WARNING "CLAP builds require CMake version 3.21 or higher! To disable CLAP builds, run CMake configuration with \"-DCHOWTAPE_BUILD_CLAP=OFF\"")
endif()

# The pinned JUCE and its host build tool use std::exchange without <utility>.
if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    string(APPEND CMAKE_CXX_FLAGS " -include utility")
endif()

add_subdirectory(modules)
include_directories(modules/RTNeural)


if(IOS)
    set(JUCE_FORMATS Standalone AUv3)
else()
    set(JUCE_FORMATS AU VST3 Standalone)
endif()

# Build LV2 only on Linux
if(UNIX AND NOT APPLE)
    message(STATUS "Building LV2 plugin format")
    list(APPEND JUCE_FORMATS LV2)
endif()

# Build VST2 if SDK target exists
if(TARGET juce_vst2_sdk)
    message(STATUS "Building VST2 plugin format")
    list(APPEND JUCE_FORMATS VST)
endif()

# Build AAX if SDK target exists
if(TARGET juce_aax_sdk)
    message(STATUS "Building AAX plugin format")
    list(APPEND JUCE_FORMATS AAX)
endif()

juce_add_plugin(ApexDualTape
    COMPANY_NAME "${APEX_COMPANY_NAME}"
    BUNDLE_ID "com.ApexDevelopment.ApexDualTape"
    PLUGIN_MANUFACTURER_CODE Apex
    PLUGIN_CODE Adtp
    FORMATS ${JUCE_FORMATS}
    PRODUCT_NAME "${PROJECT_NAME}"
    PLUGIN_NAME "${APEX_DISPLAY_NAME}"
    DESCRIPTION "${APEX_DISPLAY_NAME}"

    VST2_CATEGORY kPlugCategEffect
    VST3_CATEGORIES Fx Distortion
    AU_MAIN_TYPE kAudioUnitType_Effect
    AAX_CATEGORY AAX_ePlugInCategory_Harmonic

    LV2_URI https://github.com/ApexDevelopment/ApexDualTape

    MICROPHONE_PERMISSION_ENABLED TRUE
    IPHONE_SCREEN_ORIENTATIONS UIInterfaceOrientationPortrait UIInterfaceOrientationPortraitUpsideDown UIInterfaceOrientationLandscapeLeft UIInterfaceOrientationLandscapeRight
    IPAD_SCREEN_ORIENTATIONS UIInterfaceOrientationPortrait UIInterfaceOrientationPortraitUpsideDown UIInterfaceOrientationLandscapeLeft UIInterfaceOrientationLandscapeRight
)

# create JUCE header
juce_generate_juce_header(ApexDualTape)

add_subdirectory(Source)

if(CHOWTAPE_BUILD_CLAP)
    clap_juce_extensions_plugin(
        TARGET ApexDualTape
        CLAP_ID "com.apexdevelopment.ApexDualTape"
        CLAP_FEATURES audio-effect distortion win32-dpi-aware
        CLAP_PROCESS_EVENTS_RESOLUTION_SAMPLES 64
        CLAP_USE_JUCE_PARAMETER_RANGES DISCRETE
    )
endif()

target_compile_definitions(ApexDualTape
    PUBLIC
        JUCE_DISPLAY_SPLASH_SCREEN=0
        JUCE_REPORT_APP_USAGE=0
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0
        JUCE_JACK=1
        JUCE_ALSA=1
)

target_link_libraries(ApexDualTape PUBLIC
    juce_plugin_modules
)

# we need these flags for notarization on MacOS
option(MACOS_RELEASE "Set build flags for MacOS Release" OFF)
if(MACOS_RELEASE)
    message(STATUS "Setting MacOS release flags...")
    set_target_properties(ApexDualTape_Standalone PROPERTIES
        XCODE_ATTRIBUTE_ENABLE_HARDENED_RUNTIME YES)
endif()

if(IOS)
    message(STATUS "Setting iOS-specific properties...")

    foreach(target IN ITEMS BinaryData RTNeural juce_plugin_modules ApexDualTape ApexDualTape_Standalone ApexDualTape_AUv3)
        set_target_properties(${target}
            PROPERTIES
                RUNTIME_OUTPUT_DIRECTORY "./"
                ARCHIVE_OUTPUT_DIRECTORY "./"
                LIBRARY_OUTPUT_DIRECTORY "./")
    endforeach()

    set_target_properties(ApexDualTape_Standalone PROPERTIES
            XCODE_ATTRIBUTE_INSTALL_PATH "$(LOCAL_APPS_DIR)"
            XCODE_ATTRIBUTE_SKIP_INSTALL "NO")

    set_target_properties(ApexDualTape_AUv3 PROPERTIES
            XCODE_ATTRIBUTE_INSTALL_PATH "$(LOCAL_APPS_DIR)/ApexDualTape.app/PlugIns"
            XCODE_ATTRIBUTE_SKIP_INSTALL "NO")
endif()
