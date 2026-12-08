include(FetchContent)

# Download GoogleTest (which includes GoogleMock) at configure time and build it with the project.
# The release is pinned and its SHA-256 hash checked, so every build uses identical code.
FetchContent_Declare(
  googletest
  URL https://github.com/google/googletest/releases/download/v1.18.0/googletest-1.18.0.tar.gz
  URL_HASH SHA256=6e3191c1455468b3fc35a417fb565c1c5071aee1b7e7f85e30cf48a98d37d8b5)

# MSVC: link GoogleTest against the same C runtime library (/MD) as the rest of the project.
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
# GoogleTest is only needed to build the tests, so keep it out of `cmake --install`.
set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)

FetchContent_MakeAvailable(googletest)

# Mark GoogleTest's targets as SYSTEM, so their headers are included as system headers and the
# strict warning flags below apply to our code only, not to GoogleTest's. (FetchContent_Declare
# has a SYSTEM option for this, but CMake 3.25.1, the version in Debian 12, mishandles it.)
set_target_properties(gtest gtest_main gmock gmock_main PROPERTIES SYSTEM TRUE)

# All test files are compiled into one test executable.
add_executable(
  toolkit_tests
  fraction_test.cpp
  math_utils_test.cpp
  monte_carlo_test.cpp
  ring_buffer_test.cpp
  statistics_test.cpp
  string_utils_test.cpp)

# GTest::gmock_main provides main() and links both GoogleTest and GoogleMock.
target_link_libraries(toolkit_tests PRIVATE toolkit::toolkit GTest::gmock_main)

toolkit_enable_warnings(toolkit_tests)

# The tests read an environment variable with std::getenv, which MSVC deprecates in favor of its
# own _dupenv_s (warning C4996). std::getenv is standard C++, so silence that warning.
if(MSVC)
  target_compile_definitions(toolkit_tests PRIVATE _CRT_SECURE_NO_WARNINGS)
endif()

# Register every test case with CTest individually, so `ctest` can list, filter and run them one
# by one. PRE_TEST asks the test binary for its test list when ctest runs instead of right after
# linking, so a successful build never depends on being able to run the binary.
include(GoogleTest)
gtest_discover_tests(toolkit_tests DISCOVERY_MODE PRE_TEST)
