cmake_minimum_required(VERSION 3.24)
project(workpool LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Header-only library target.
add_library(workpool INTERFACE)
target_include_directories(workpool INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_compile_features(workpool INTERFACE cxx_std_20)
add_library(workpool::workpool ALIAS workpool)

# Warnings + optional sanitizer flags, applied only to our targets.
add_library(workpool_flags INTERFACE)
target_compile_options(workpool_flags INTERFACE
  -Wall -Wextra -Wpedantic -Wconversion -Wshadow
)

set(WORKPOOL_SANITIZER "none" CACHE STRING "Sanitizer: none, address, or thread")
if(WORKPOOL_SANITIZER STREQUAL "address")
  target_compile_options(workpool_flags INTERFACE
    -fsanitize=address,undefined -fno-omit-frame-pointer -g
  )
  target_link_options(workpool_flags INTERFACE -fsanitize=address,undefined)
elseif(WORKPOOL_SANITIZER STREQUAL "thread")
  target_compile_options(workpool_flags INTERFACE
    -fsanitize=thread -fno-omit-frame-pointer -g
  )
  target_link_options(workpool_flags INTERFACE -fsanitize=thread)
endif()

option(WORKPOOL_BUILD_TESTS "Build the Catch2 test suite" ON)
if(WORKPOOL_BUILD_TESTS)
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

  add_executable(workpool_tests
    tests/test_bounded_queue.cpp
    tests/test_thread_pool.cpp
  )
  target_link_libraries(workpool_tests PRIVATE
    workpool::workpool
    workpool_flags
    Catch2::Catch2WithMain
  )
  catch_discover_tests(workpool_tests PROPERTIES TIMEOUT 120)
endif()

