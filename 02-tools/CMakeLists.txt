cmake_minimum_required(VERSION 3.24)
project(benchlab VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# ---------------------------------------------------------------------------
# Warnings + optional sanitizer flags, applied only to our targets.
# The acceptance tests live in tests/ and are run by CTest (Python 3 stdlib).
# ---------------------------------------------------------------------------
add_library(benchlab_flags INTERFACE)
target_compile_options(benchlab_flags INTERFACE
  -Wall -Wextra -Wpedantic -Wconversion -Wshadow
)

set(BENCHLAB_SANITIZER "none" CACHE STRING "Sanitizer: none, address, or thread")
if(BENCHLAB_SANITIZER STREQUAL "address")
  target_compile_options(benchlab_flags INTERFACE
    -fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer -g
  )
  target_link_options(benchlab_flags INTERFACE -fsanitize=address,undefined)
elseif(BENCHLAB_SANITIZER STREQUAL "thread")
  target_compile_options(benchlab_flags INTERFACE
    -fsanitize=thread -fno-omit-frame-pointer -g
  )
  target_link_options(benchlab_flags INTERFACE -fsanitize=thread)
endif()

# ---------------------------------------------------------------------------
# benchlab executable.
#
# src/main.cpp is a stub: it prints "not implemented" and exits 2. Replace it
# with your implementation and add your own source files to the list below.
# There is no implementation skeleton; the CLI/output contract is docs/SPEC.md
# and the acceptance tests in tests/ are the judge.
# ---------------------------------------------------------------------------
if(CMAKE_BUILD_TYPE)
  set(BENCHLAB_BUILD_TYPE_VALUE "${CMAKE_BUILD_TYPE}")
else()
  set(BENCHLAB_BUILD_TYPE_VALUE "unknown")
endif()

add_executable(benchlab
  src/main.cpp
  # Add your implementation files here, e.g.:
  # src/config.cpp
  # src/runner.cpp
  # src/stats.cpp
  # src/report.cpp
  # src/workloads.cpp
)

target_link_libraries(benchlab PRIVATE benchlab_flags)

# Build identity + host facts used by the run metadata required in
# docs/SPEC.md (report `metadata.build` and `metadata.host`).
target_compile_definitions(benchlab PRIVATE
  "BENCHLAB_VERSION=\"${PROJECT_VERSION}\""
  "BENCHLAB_BUILD_TYPE=\"${BENCHLAB_BUILD_TYPE_VALUE}\""
  "BENCHLAB_COMPILER=\"${CMAKE_CXX_COMPILER_ID} ${CMAKE_CXX_COMPILER_VERSION}\""
  "BENCHLAB_HOST_OS=\"${CMAKE_SYSTEM_NAME}\""
  "BENCHLAB_HOST_ARCH=\"${CMAKE_SYSTEM_PROCESSOR}\""
)

# ---------------------------------------------------------------------------
# Acceptance tests: deterministic black-box Python tests, one CTest entry per
# case. They exercise the CLI/output contract against the benchlab binary and
# fail until you implement docs/SPEC.md. Do not edit them to make them pass.
#
# Add your own unit tests (statistics, parser, golden reports, fuzz target) as
# separate CTest entries or Catch2 targets; this scaffold does not include any.
# ---------------------------------------------------------------------------
option(BENCHLAB_BUILD_TESTS "Register the acceptance tests with CTest" ON)
if(BENCHLAB_BUILD_TESTS)
  enable_testing()
  find_package(Python3 REQUIRED COMPONENTS Interpreter)

  execute_process(
    COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/run_acceptance.py" --list
    OUTPUT_VARIABLE BENCHLAB_ACCEPTANCE_TEST_IDS
    RESULT_VARIABLE BENCHLAB_ACCEPTANCE_LIST_RESULT
    OUTPUT_STRIP_TRAILING_WHITESPACE
  )
  if(NOT BENCHLAB_ACCEPTANCE_LIST_RESULT EQUAL 0)
    message(FATAL_ERROR "Could not list the acceptance tests (tests/run_acceptance.py --list failed)")
  endif()
  string(REPLACE "\n" ";" BENCHLAB_ACCEPTANCE_TEST_IDS "${BENCHLAB_ACCEPTANCE_TEST_IDS}")

  foreach(test_id IN LISTS BENCHLAB_ACCEPTANCE_TEST_IDS)
    add_test(
      NAME "${test_id}"
      COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/run_acceptance.py"
              --benchlab "$<TARGET_FILE:benchlab>" "${test_id}"
      WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
    )
    set_tests_properties("${test_id}" PROPERTIES TIMEOUT 60)
  endforeach()
endif()
