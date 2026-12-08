# Root build file of the GoogleTest showcase.
#
# The usual way to build is ./build.sh and ./run_tests.sh. The equivalent plain CMake commands:
#
#   cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
#   cmake --build build
#   ctest --test-dir build --output-on-failure

cmake_minimum_required(VERSION 3.25)

project(
  GTestShowcase
  VERSION 1.0.0
  DESCRIPTION "Math and utility functions with a GoogleTest suite"
  LANGUAGES CXX)

# Compile everything as standard C++17, GoogleTest included, without compiler-specific
# extensions (-std=c++17 rather than -std=gnu++17).
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Write compile_commands.json, which clangd, clang-tidy and many editors use.
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Single-configuration generators (Makefiles, Ninja) build without optimization and without
# debug information when no build type is given. Default to Debug instead.
get_property(is_multi_config GLOBAL PROPERTY GENERATOR_IS_MULTI_CONFIG)
if(NOT is_multi_config AND NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Debug CACHE STRING "Build type" FORCE)
endif()

# Put executables in build/bin/<Config>/ with every generator. Without the $<CONFIG> generator
# expression, multi-configuration generators (Visual Studio, Xcode) add the configuration folder
# themselves while single-configuration ones do not, and the scripts need one predictable path.
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${PROJECT_BINARY_DIR}/bin/$<CONFIG>")

# Build the tests by default, but not when this project is pulled into another one with
# add_subdirectory() or FetchContent.
option(TOOLKIT_BUILD_TESTS "Build the GoogleTest unit tests" ${PROJECT_IS_TOP_LEVEL})

list(APPEND CMAKE_MODULE_PATH "${PROJECT_SOURCE_DIR}/cmake")
include(CompilerWarnings)

add_subdirectory(src)

if(TOOLKIT_BUILD_TESTS)
  enable_testing()
  add_subdirectory(tests)
endif()
