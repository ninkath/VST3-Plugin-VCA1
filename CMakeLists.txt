cmake_minimum_required(VERSION 3.22)

project(VCA1 VERSION 1.0.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Link the MSVC runtime statically, so the plugins work on PCs without the
# Visual C++ redistributable installed.
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

# JUCE is downloaded automatically the first time CMake runs.
include(FetchContent)
FetchContent_Declare(JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG        9.0.7
    GIT_SHALLOW    TRUE)
FetchContent_MakeAvailable(JUCE)

set(VCA1_SOURCES
    Source/DSP/VcaCompressor.cpp
    Source/GUI/StompLookAndFeel.cpp
    Source/GUI/Vca1Components.cpp
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp)

# One codebase, three plugins. VCA1_VARIANT picks the instrument:
# 0 = Guitar, 1 = Bass, 2 = Drums (voices and colours are in Source/Variant.h).
function(vca1_add_plugin target productName pluginCode variant)
    juce_add_plugin(${target}
        COMPANY_NAME                "Homebrew"
        PLUGIN_MANUFACTURER_CODE    Hmbr
        PLUGIN_CODE                 ${pluginCode}
        FORMATS                     VST3 Standalone
        PRODUCT_NAME                "${productName}"
        VST3_CATEGORIES             Fx Dynamics
        IS_SYNTH                    FALSE
        NEEDS_MIDI_INPUT            FALSE
        NEEDS_MIDI_OUTPUT           FALSE
        COPY_PLUGIN_AFTER_BUILD     FALSE
        NEEDS_WEB_BROWSER           FALSE
        NEEDS_CURL                  FALSE)

    target_sources(${target} PRIVATE ${VCA1_SOURCES})

    target_compile_definitions(${target}
        PUBLIC
            VCA1_VARIANT=${variant}
            JUCE_WEB_BROWSER=0
            JUCE_USE_CURL=0
            JUCE_VST3_CAN_REPLACE_VST2=0
            JUCE_DISPLAY_SPLASH_SCREEN=0)

    target_link_libraries(${target}
        PRIVATE
            juce::juce_audio_utils
            juce::juce_dsp
        PUBLIC
            juce::juce_recommended_config_flags
            juce::juce_recommended_lto_flags
            juce::juce_recommended_warning_flags)
endfunction()

vca1_add_plugin(VCA1Guitar "VCA1 Guitar" V1gt 0)
vca1_add_plugin(VCA1Bass   "VCA1 Bass"   V1bs 1)
vca1_add_plugin(VCA1Drums  "VCA1 Drums"  V1dr 2)

# Optional developer tests (DSP measurements and GUI screenshots).
option(VCA1_BUILD_TESTS "Build VCA1 test programs" OFF)
if(VCA1_BUILD_TESTS)
    add_subdirectory(tests)
endif()
