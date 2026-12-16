cmake_minimum_required(VERSION 3.22)

project(GPUPiano VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# ---------------------------------------------------------------------------
# Options
# ---------------------------------------------------------------------------
option(GPUPIANO_BUILD_TESTS "Build unit and integration tests" ON)
option(GPUPIANO_BUILD_STANDALONE "Build standalone application" ON)
option(GPUPIANO_BUILD_VST3 "Build VST3 plugin" ON)

# ---------------------------------------------------------------------------
# JUCE (expected as sibling or via FetchContent / submodule)
# ---------------------------------------------------------------------------
# Users should provide JUCE 8.0.10. Example:
#   git submodule add https://github.com/juce-framework/JUCE.git libs/JUCE
#   git -C libs/JUCE checkout 8.0.10
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/libs/JUCE/CMakeLists.txt")
    add_subdirectory(libs/JUCE)
else()
    message(WARNING "JUCE not found at libs/JUCE. Plugin and standalone targets will be skipped until JUCE is provided.")
endif()

# ---------------------------------------------------------------------------
# Core physics library (sample-free)
# ---------------------------------------------------------------------------
add_library(gpupiano_physics STATIC
    source/physics/CoupledPianoCourse.cpp
    source/physics/PianoScale.cpp
)

target_include_directories(gpupiano_physics
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/source
)

target_compile_features(gpupiano_physics PUBLIC cxx_std_20)

# ---------------------------------------------------------------------------
# Tests
# ---------------------------------------------------------------------------
if(GPUPIANO_BUILD_TESTS)
    enable_testing()

    add_executable(gpupiano_gate_a_tests
        tests/physics/GateA_StringCourseTests.cpp
    )
    target_link_libraries(gpupiano_gate_a_tests PRIVATE gpupiano_physics)
    add_test(NAME GateA_StringCourse COMMAND gpupiano_gate_a_tests)
endif()

# ---------------------------------------------------------------------------
# Placeholder for future JUCE plugin / standalone targets
# ---------------------------------------------------------------------------
# When JUCE is present, PluginProcessor will own an array of CoupledPianoCourse
# voices and drive them from processBlock(). No legacy StiffString path will be
# re-introduced.

message(STATUS "GPUPiano: physics library configured. Project verdict remains FAILED until Gate F.")
