cmake_minimum_required(VERSION 3.22)
project(CHROMA_HybridSynth VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)
FetchContent_Declare(
    JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.4
    GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(JUCE)

juce_add_binary_data(ChromaWebAssets
    SOURCES
        web/index.html
        web/manifest.json
        web/sw.js
)

juce_add_plugin(ChromaSynth
    COMPANY_NAME "CHROMA Audio"
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT TRUE
    NEEDS_WEBVIEW2 TRUE
    NEEDS_WEB_BROWSER TRUE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    COPY_PLUGIN_AFTER_BUILD FALSE
    PLUGIN_MANUFACTURER_CODE Chrm
    PLUGIN_CODE Chr1
    FORMATS VST3 AU Standalone
    PRODUCT_NAME "CHROMA Hybrid Synth"
    BUNDLE_ID "com.chromaaudio.chromahybridsynth"
)

target_sources(ChromaSynth
    PRIVATE
        Source/PluginProcessor.h
        Source/PluginProcessor.cpp
        Source/PluginEditor.h
        Source/PluginEditor.cpp
)

target_compile_definitions(ChromaSynth
    PUBLIC
        JUCE_USE_CURL=0
        JUCE_USE_WIN_WEBVIEW2_WITH_STATIC_LINKING=1
        JUCE_VST3_CAN_REPLACE_VST2=0
)

target_link_libraries(ChromaSynth
    PRIVATE
        ChromaWebAssets
        juce::juce_audio_utils
        juce::juce_audio_processors
        juce::juce_dsp
        juce::juce_gui_extra
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags
)

option(CHROMA_BUILD_TESTS "Build headless DSP parity renderer" OFF)
if(CHROMA_BUILD_TESTS)
    juce_add_console_app(ChromaRenderTest
        PRODUCT_NAME "ChromaRenderTest"
        NEEDS_WEB_BROWSER TRUE)
    target_sources(ChromaRenderTest PRIVATE
        Tests/RenderPatch.cpp
        Source/PluginProcessor.cpp
        Source/PluginEditor.cpp
    )
    target_compile_definitions(ChromaRenderTest PRIVATE
        JUCE_USE_CURL=0
        JUCE_WEB_BROWSER=1
        JUCE_VST3_CAN_REPLACE_VST2=0
    )
    target_link_libraries(ChromaRenderTest PRIVATE
        ChromaWebAssets
        juce::juce_audio_formats
        juce::juce_audio_processors
        juce::juce_audio_utils
        juce::juce_dsp
        juce::juce_gui_extra
    )
endif()
