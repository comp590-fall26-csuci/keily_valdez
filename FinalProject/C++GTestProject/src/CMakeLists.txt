# The toolkit library. Its public headers live in include/toolkit/ and are included as
# "toolkit/<name>.hpp".
add_library(
  toolkit STATIC
  fraction.cpp
  math_utils.cpp
  monte_carlo.cpp
  statistics.cpp
  string_utils.cpp)

# Other targets link to the namespaced alias toolkit::toolkit. CMake knows a name containing "::"
# must be a target, so a typo is reported at configure time instead of becoming a bad linker flag.
add_library(toolkit::toolkit ALIAS toolkit)

# PUBLIC: the include directory is used to compile the library and by everything linking to it.
target_include_directories(toolkit PUBLIC "${PROJECT_SOURCE_DIR}/include")

toolkit_enable_warnings(toolkit)
