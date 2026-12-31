cmake_minimum_required(VERSION 3.24)
project(quantity VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# ---------------------------------------------------------------------------
# Warnings + optional sanitizer flags, applied only to our own targets.
# Consumers of the installed package never see these flags.
#
# The compiled library gets the flags directly (so nothing internal leaks into
# the exported package), and the tests get the same flags through an interface
# target that also carries the sanitizer link options.
# ---------------------------------------------------------------------------
set(QUANTITY_WARNING_FLAGS -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
set(QUANTITY_SANITIZER_COMPILE_FLAGS "")
set(QUANTITY_SANITIZER_LINK_FLAGS "")

set(QUANTITY_SANITIZER "none" CACHE STRING "Sanitizer: none, address, or thread")
set_property(CACHE QUANTITY_SANITIZER PROPERTY STRINGS none address thread)
if(QUANTITY_SANITIZER STREQUAL "address")
  set(QUANTITY_SANITIZER_COMPILE_FLAGS
    -fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer -g)
  set(QUANTITY_SANITIZER_LINK_FLAGS -fsanitize=address,undefined)
elseif(QUANTITY_SANITIZER STREQUAL "thread")
  set(QUANTITY_SANITIZER_COMPILE_FLAGS -fsanitize=thread -fno-omit-frame-pointer -g)
  set(QUANTITY_SANITIZER_LINK_FLAGS -fsanitize=thread)
elseif(NOT QUANTITY_SANITIZER STREQUAL "none")
  message(FATAL_ERROR "QUANTITY_SANITIZER must be one of: none, address, thread")
endif()

add_library(quantity_flags INTERFACE)
target_compile_options(quantity_flags INTERFACE
  ${QUANTITY_WARNING_FLAGS} ${QUANTITY_SANITIZER_COMPILE_FLAGS}
)
target_link_options(quantity_flags INTERFACE ${QUANTITY_SANITIZER_LINK_FLAGS})

# ---------------------------------------------------------------------------
# Library targets (one-directional: dimensions -> units -> io -> quantity)
# ---------------------------------------------------------------------------
# 1. Type-level dimension algebra (header-only).
add_library(quantity_dimensions INTERFACE)
add_library(quantity::dimensions ALIAS quantity_dimensions)
target_include_directories(quantity_dimensions INTERFACE
  $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
  $<INSTALL_INTERFACE:include>
)
target_compile_features(quantity_dimensions INTERFACE cxx_std_20)

# 2. Quantity type, unit catalog and literals (header-only, TODO stubs).
add_library(quantity_units INTERFACE)
add_library(quantity::units ALIAS quantity_units)
target_link_libraries(quantity_units INTERFACE quantity_dimensions)
target_compile_features(quantity_units INTERFACE cxx_std_20)

# 3. Parsing and IO (compiled: src/parse.cpp + src/io.cpp).
add_library(quantity_io STATIC
  src/parse.cpp
  src/io.cpp
)
add_library(quantity::io ALIAS quantity_io)
target_link_libraries(quantity_io PUBLIC quantity_units)
target_compile_options(quantity_io PRIVATE
  ${QUANTITY_WARNING_FLAGS} ${QUANTITY_SANITIZER_COMPILE_FLAGS}
)
target_compile_features(quantity_io PUBLIC cxx_std_20)

# 4. Consumer-facing umbrella target: link `quantity::quantity`.
add_library(quantity INTERFACE)
add_library(quantity::quantity ALIAS quantity)
target_link_libraries(quantity INTERFACE quantity_io quantity_units quantity_dimensions)
target_compile_features(quantity INTERFACE cxx_std_20)

# ---------------------------------------------------------------------------
# Install rules + CMake package (find_package(quantity CONFIG REQUIRED))
# ---------------------------------------------------------------------------
include(GNUInstallDirs)
include(CMakePackageConfigHelpers)

install(TARGETS quantity_dimensions quantity_units quantity_io quantity
  EXPORT quantityTargets
  ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
  LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
  RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)
install(DIRECTORY include/ DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})

configure_package_config_file(
  ${CMAKE_CURRENT_SOURCE_DIR}/cmake/quantityConfig.cmake.in
  ${CMAKE_CURRENT_BINARY_DIR}/quantityConfig.cmake
  INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/quantity
)
write_basic_package_version_file(
  ${CMAKE_CURRENT_BINARY_DIR}/quantityConfigVersion.cmake
  VERSION ${PROJECT_VERSION}
  COMPATIBILITY SameMajorVersion
)
install(EXPORT quantityTargets
  FILE quantityTargets.cmake
  NAMESPACE quantity::
  DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/quantity
)
install(FILES
  ${CMAKE_CURRENT_BINARY_DIR}/quantityConfig.cmake
  ${CMAKE_CURRENT_BINARY_DIR}/quantityConfigVersion.cmake
  DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/quantity
)

# ---------------------------------------------------------------------------
# Tests (Catch2 unit suite + compile-fail suite + consumer build check)
# ---------------------------------------------------------------------------
option(QUANTITY_BUILD_TESTS "Build the Catch2 test suite and acceptance tests" ON)
if(QUANTITY_BUILD_TESTS)
  enable_testing()

  include(FetchContent)
  FetchContent_Declare(
    catch2
    URL https://github.com/catchorg/Catch2/archive/refs/tags/v3.7.1.tar.gz
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
  )
  set(CATCH_INSTALL_DOCS OFF CACHE BOOL "" FORCE)
  set(CATCH_INSTALL_EXTRAS ON CACHE BOOL "" FORCE)
  FetchContent_MakeAvailable(catch2)
  list(APPEND CMAKE_MODULE_PATH "${catch2_SOURCE_DIR}/extras")
  include(Catch)

  add_executable(quantity_tests
    tests/test_dimensions.cpp
    tests/test_units.cpp
    tests/test_quantity.cpp
    tests/test_parse.cpp
    tests/test_io.cpp
  )
  target_link_libraries(quantity_tests PRIVATE
    quantity::quantity
    quantity_flags
    Catch2::Catch2WithMain
  )

  # Catch2 v3.7.1's TEST_CASE macro uses __COUNTER__, which clang 23 flags
  # under -Wpedantic as a C2y extension. That is third-party macro expansion,
  # not our code; silence only that warning, and only if the compiler knows
  # the flag (gcc ignores unknown -Wno-* flags).
  include(CheckCXXCompilerFlag)
  check_cxx_compiler_flag("-Wno-c2y-extensions" QUANTITY_HAS_NO_C2Y_EXTENSIONS)
  if(QUANTITY_HAS_NO_C2Y_EXTENSIONS)
    # Append to the flags target so this appears *after* -Wpedantic on the
    # command line; a later -Wno-* option is what actually disables it.
    target_compile_options(quantity_flags INTERFACE -Wno-c2y-extensions)
  endif()

  catch_discover_tests(quantity_tests PROPERTIES TIMEOUT 120)

  find_package(Python3 COMPONENTS Interpreter REQUIRED)

  # Compile-fail suite: one CTest test per *.cpp in tests/compile_fail/.
  # The expectations (including message-quality patterns) live in cases.json.
  file(GLOB QUANTITY_COMPILE_FAIL_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/tests/compile_fail/*.cpp"
  )
  foreach(source IN LISTS QUANTITY_COMPILE_FAIL_SOURCES)
    get_filename_component(case_name "${source}" NAME_WE)
    add_test(NAME compile_fail.${case_name}
      COMMAND ${Python3_EXECUTABLE}
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/compile_fail/run_compile_fail.py"
        --cxx "${CMAKE_CXX_COMPILER}"
        --include "${CMAKE_CURRENT_SOURCE_DIR}/include"
        --case "${case_name}"
      WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}"
    )
    set_tests_properties(compile_fail.${case_name} PROPERTIES TIMEOUT 120)
  endforeach()

  # Packaging check: install this build to a scratch prefix, configure and
  # build examples/ (a standalone CMake project) against the installed package.
  add_test(NAME consumer_example_builds
    COMMAND ${Python3_EXECUTABLE}
      "${CMAKE_CURRENT_SOURCE_DIR}/tests/run_consumer_test.py"
      --cmake "${CMAKE_COMMAND}"
      --build-dir "${CMAKE_CURRENT_BINARY_DIR}"
      --source-dir "${CMAKE_CURRENT_SOURCE_DIR}"
      --generator "${CMAKE_GENERATOR}"
      --cxx "${CMAKE_CXX_COMPILER}"
      --build-type "${CMAKE_BUILD_TYPE}"
      --sanitizer "${QUANTITY_SANITIZER}"
    WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}"
  )
  set_tests_properties(consumer_example_builds PROPERTIES TIMEOUT 240)

  # Per-stage labels for docs/STAGES.md (ctest -L stage1). Keep this last.
  include(cmake/stage_labels.cmake)
endif()
