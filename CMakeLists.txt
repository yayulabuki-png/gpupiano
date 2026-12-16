cmake_minimum_required(VERSION 3.22)

project(GPUPiano VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(GPUPIANO_BUILD_TESTS "Build unit and integration tests" ON)
option(GPUPIANO_BUILD_STANDALONE "Build standalone application" ON)
option(GPUPIANO_BUILD_VST3 "Build VST3 plugin" ON)

set(GPUPIANO_HAS_JUCE OFF)
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/libs/JUCE/CMakeLists.txt")
    add_subdirectory(libs/JUCE)
    set(GPUPIANO_HAS_JUCE ON)
else()
    message(WARNING "JUCE not found at libs/JUCE. Plugin/standalone targets skipped.")
endif()

add_library(gpupiano_physics STATIC
    source/physics/CoupledPianoCourse.cpp
    source/physics/PianoScale.cpp
    source/physics/MovingBridgeString.cpp
    source/physics/Soundboard.cpp
    source/physics/PianoEngine.cpp
)

target_include_directories(gpupiano_physics
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/source
)

target_compile_features(gpupiano_physics PUBLIC cxx_std_20)

if(MSVC)
    target_compile_options(gpupiano_physics PRIVATE /W4 /permissive-)
else()
    target_compile_options(gpupiano_physics PRIVATE -Wall -Wextra -Wpedantic)
endif()

if(GPUPIANO_HAS_JUCE AND (GPUPIANO_BUILD_VST3 OR GPUPIANO_BUILD_STANDALONE))
    juce_add_plugin(GPUPianoPlugin
        COMPANY_NAME "gpupiano"
        PLUGIN_MANUFACTURER_CODE GpPn
        PLUGIN_CODE GpPn
        FORMATS VST3 Standalone
        PRODUCT_NAME "GPUPiano"
        IS_SYNTH TRUE
        NEEDS_MIDI_INPUT TRUE
        NEEDS_MIDI_OUTPUT FALSE
        IS_MIDI_EFFECT FALSE
        EDITOR_WANTS_KEYBOARD_FOCUS FALSE
        COPY_PLUGIN_AFTER_BUILD FALSE
    )

    target_sources(GPUPianoPlugin
        PRIVATE
            source/plugin/PluginProcessor.cpp
            source/plugin/PluginProcessor.h
    )

    target_link_libraries(GPUPianoPlugin
        PRIVATE
            gpupiano_physics
            juce::juce_audio_utils
        PUBLIC
            juce::juce_recommended_config_flags
            juce::juce_recommended_lto_flags
            juce::juce_recommended_warning_flags
    )

    target_compile_definitions(GPUPianoPlugin
        PUBLIC
            JUCE_WEB_BROWSER=0
            JUCE_USE_CURL=0
            JUCE_VST3_CAN_REPLACE_VST2=0
    )
endif()

if(GPUPIANO_BUILD_TESTS)
    enable_testing()

    add_executable(gpupiano_gate_a_tests tests/physics/GateA_StringCourseTests.cpp)
    target_link_libraries(gpupiano_gate_a_tests PRIVATE gpupiano_physics)
    add_test(NAME GateA_StringCourse COMMAND gpupiano_gate_a_tests)

    add_executable(gpupiano_moving_bridge_tests tests/physics/MovingBridgeStringTests.cpp)
    target_link_libraries(gpupiano_moving_bridge_tests PRIVATE gpupiano_physics)
    add_test(NAME MovingBridgeString COMMAND gpupiano_moving_bridge_tests)

    add_executable(gpupiano_engine_tests tests/physics/PianoEngineTests.cpp)
    target_link_libraries(gpupiano_engine_tests PRIVATE gpupiano_physics)
    add_test(NAME PianoEngine COMMAND gpupiano_engine_tests)

    add_executable(gpupiano_offline_render tests/diagnostics/OfflineRenderMain.cpp)
    target_link_libraries(gpupiano_offline_render PRIVATE gpupiano_physics)

    add_executable(gpupiano_multinote_render tests/diagnostics/MultiNoteRenderMain.cpp)
    target_link_libraries(gpupiano_multinote_render PRIVATE gpupiano_physics)

    add_executable(gpupiano_chromatic_sweep tests/diagnostics/ChromaticSweepMain.cpp)
    target_link_libraries(gpupiano_chromatic_sweep PRIVATE gpupiano_physics)
endif()

message(STATUS "GPUPiano physics configured. Verdict remains FAILED until Gate F.")
