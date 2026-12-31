cmake_minimum_required(VERSION 3.24)
project(minigemm LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Warnings + optional sanitizer flags, applied only to our targets.
add_library(minigemm_scaffold_flags INTERFACE)
target_compile_options(minigemm_scaffold_flags INTERFACE
  -Wall -Wextra -Wpedantic -Wconversion -Wshadow
)

set(MINIGEMM_SANITIZER "none" CACHE STRING "Sanitizer: none, address, or thread")
set_property(CACHE MINIGEMM_SANITIZER PROPERTY STRINGS none address thread)
if(MINIGEMM_SANITIZER STREQUAL "address")
  target_compile_options(minigemm_scaffold_flags INTERFACE
    -fsanitize=address,undefined -fno-omit-frame-pointer -g
  )
  target_link_options(minigemm_scaffold_flags INTERFACE -fsanitize=address,undefined)
elseif(MINIGEMM_SANITIZER STREQUAL "thread")
  target_compile_options(minigemm_scaffold_flags INTERFACE
    -fsanitize=thread -fno-omit-frame-pointer -g
  )
  target_link_options(minigemm_scaffold_flags INTERFACE -fsanitize=thread)
elseif(NOT MINIGEMM_SANITIZER STREQUAL "none")
  message(FATAL_ERROR "MINIGEMM_SANITIZER must be none, address or thread (got '${MINIGEMM_SANITIZER}')")
endif()

# ---------------------------------------------------------------------------
# Scaffold library: reference GEMM, checker, config, stats, oracle adapter.
# The oracle checker and benchmark harness link this. You normally do not edit
# these files; they are the oracle and the measuring instrument.
# ---------------------------------------------------------------------------
add_library(minigemm_scaffold STATIC
  oracle/checker.cpp
  harness/config.cpp
  harness/bench_stats.cpp
  adapter/oracle_adapter.cpp
)
target_include_directories(minigemm_scaffold PUBLIC
  "${CMAKE_CURRENT_SOURCE_DIR}/adapter"
  "${CMAKE_CURRENT_SOURCE_DIR}/oracle"
  "${CMAKE_CURRENT_SOURCE_DIR}/harness"
  "${CMAKE_CURRENT_SOURCE_DIR}/include"
)
target_link_libraries(minigemm_scaffold PUBLIC minigemm_scaffold_flags)
target_compile_definitions(minigemm_scaffold PUBLIC
  MINIGEMM_DEFAULT_CONFIG_PATH="${CMAKE_CURRENT_SOURCE_DIR}/harness/thresholds.json"
  MINIGEMM_BUILD_TYPE="$<CONFIG>"
)

# ---------------------------------------------------------------------------
# Your implementation target. adapter/student_adapter.cpp is your entry point;
# every src/**/*.cpp is compiled into this target automatically, and
# include/ is on the include path (so "minigemm/your_header.hpp" resolves).
# Do not put ISA flags (-mavx512f, -march=native) on this target: they would reach
# your scalar fallback too. Use per-file flags (set_source_files_properties) or
# per-function target attributes; see docs/SCAFFOLD.md section 2.
# ---------------------------------------------------------------------------
file(GLOB_RECURSE MINIGEMM_STUDENT_SOURCES CONFIGURE_DEPENDS
  "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp"
)
add_library(minigemm_student STATIC
  adapter/student_adapter.cpp
  ${MINIGEMM_STUDENT_SOURCES}
)
target_include_directories(minigemm_student PUBLIC
  "${CMAKE_CURRENT_SOURCE_DIR}/include"
  "${CMAKE_CURRENT_SOURCE_DIR}/adapter"
)
target_link_libraries(minigemm_student PUBLIC minigemm_scaffold_flags)

# ---------------------------------------------------------------------------
# User-facing tools.
# ---------------------------------------------------------------------------
add_executable(minigemm_oracle_check harness/minigemm_oracle_check.cpp)
target_link_libraries(minigemm_oracle_check PRIVATE minigemm_scaffold minigemm_student)

add_executable(minigemm_bench harness/minigemm_bench.cpp)
target_link_libraries(minigemm_bench PRIVATE minigemm_scaffold minigemm_student)

# ---------------------------------------------------------------------------
# CTest: three scaffold self-tests plus the student correctness acceptance test
# (which stays PENDING/failing until the adapter is implemented).
# ---------------------------------------------------------------------------
option(MINIGEMM_BUILD_TESTS "Register scaffold self-tests and student acceptance with CTest" ON)
if(MINIGEMM_BUILD_TESTS)
  enable_testing()

  add_executable(minigemm_scaffold_selftest tests/scaffold_selftest.cpp)
  target_link_libraries(minigemm_scaffold_selftest PRIVATE minigemm_scaffold)

  add_test(NAME scaffold_selftest COMMAND $<TARGET_FILE:minigemm_scaffold_selftest>)
  add_test(NAME oracle_selfcheck COMMAND $<TARGET_FILE:minigemm_oracle_check> --candidate oracle)
  add_test(NAME harness_selftest
    COMMAND $<TARGET_FILE:minigemm_bench> --candidate oracle --precision float --sizes 64 --warmup 1 --reps 3
            --json "${CMAKE_CURRENT_BINARY_DIR}/harness-selftest.json"
  )
  add_test(NAME student_correctness COMMAND $<TARGET_FILE:minigemm_oracle_check> --candidate student)

  set_tests_properties(scaffold_selftest oracle_selfcheck harness_selftest PROPERTIES
    LABELS "scaffold"
    TIMEOUT 300
  )
  set_tests_properties(student_correctness PROPERTIES
    LABELS "acceptance"
    TIMEOUT 300
  )
endif()
