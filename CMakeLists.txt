cmake_minimum_required(VERSION 3.22)

project(bpbp1 VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(BPBP1_BUILD_TESTS "Build unit and integration tests" ON)
option(BPBP1_BUILD_STANDALONE "Build standalone application" ON)
option(BPBP1_BUILD_VST3 "Build VST3 plugin" ON)

set(BPBP1_HAS_JUCE OFF)
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/libs/JUCE/CMakeLists.txt")
    add_subdirectory(libs/JUCE)
    set(BPBP1_HAS_JUCE ON)
else()
    message(WARNING "JUCE not found at libs/JUCE. Plugin/standalone targets skipped.")
endif()

add_library(bpbp1_physics STATIC
    source/physics/CoupledPianoCourse.cpp
    source/physics/PianoScale.cpp
    source/physics/MovingBridgeString.cpp
    source/physics/Soundboard.cpp
    source/physics/PianoEngine.cpp
)

target_include_directories(bpbp1_physics
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/source
)

target_compile_features(bpbp1_physics PUBLIC cxx_std_20)

if(MSVC)
    target_compile_options(bpbp1_physics PRIVATE /W4 /permissive-)
else()
    target_compile_options(bpbp1_physics PRIVATE -Wall -Wextra -Wpedantic)
endif()

if(BPBP1_HAS_JUCE AND (BPBP1_BUILD_VST3 OR BPBP1_BUILD_STANDALONE))
    juce_add_plugin(bpbp1Plugin
        COMPANY_NAME "bpbp1"
        PLUGIN_MANUFACTURER_CODE Bpbp
        PLUGIN_CODE Bpbp
        FORMATS VST3 Standalone
        PRODUCT_NAME "bpbp1"
        IS_SYNTH TRUE
        NEEDS_MIDI_INPUT TRUE
        NEEDS_MIDI_OUTPUT FALSE
        IS_MIDI_EFFECT FALSE
        EDITOR_WANTS_KEYBOARD_FOCUS FALSE
        COPY_PLUGIN_AFTER_BUILD FALSE
    )

    target_sources(bpbp1Plugin
        PRIVATE
            source/plugin/PluginProcessor.cpp
            source/plugin/PluginProcessor.h
    )

    target_link_libraries(bpbp1Plugin
        PRIVATE
            bpbp1_physics
            juce::juce_audio_utils
        PUBLIC
            juce::juce_recommended_config_flags
            juce::juce_recommended_lto_flags
            juce::juce_recommended_warning_flags
    )

    target_compile_definitions(bpbp1Plugin
        PUBLIC
            JUCE_WEB_BROWSER=0
            JUCE_USE_CURL=0
            JUCE_VST3_CAN_REPLACE_VST2=0
    )
endif()

if(BPBP1_BUILD_TESTS)
    enable_testing()

    add_executable(bpbp1_gate_a_tests tests/physics/GateA_StringCourseTests.cpp)
    target_link_libraries(bpbp1_gate_a_tests PRIVATE bpbp1_physics)
    add_test(NAME GateA_StringCourse COMMAND bpbp1_gate_a_tests)

    add_executable(bpbp1_moving_bridge_tests tests/physics/MovingBridgeStringTests.cpp)
    target_link_libraries(bpbp1_moving_bridge_tests PRIVATE bpbp1_physics)
    add_test(NAME MovingBridgeString COMMAND bpbp1_moving_bridge_tests)

    add_executable(bpbp1_engine_tests tests/physics/PianoEngineTests.cpp)
    target_link_libraries(bpbp1_engine_tests PRIVATE bpbp1_physics)
    add_test(NAME PianoEngine COMMAND bpbp1_engine_tests)

    add_executable(bpbp1_offline_render tests/diagnostics/OfflineRenderMain.cpp)
    target_link_libraries(bpbp1_offline_render PRIVATE bpbp1_physics)

    add_executable(bpbp1_multinote_render tests/diagnostics/MultiNoteRenderMain.cpp)
    target_link_libraries(bpbp1_multinote_render PRIVATE bpbp1_physics)

    add_executable(bpbp1_chromatic_sweep tests/diagnostics/ChromaticSweepMain.cpp)
    target_link_libraries(bpbp1_chromatic_sweep PRIVATE bpbp1_physics)
endif()

message(STATUS "bpbp1 physics configured. Verdict remains FAILED until Gate F.")
