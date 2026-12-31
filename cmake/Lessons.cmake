# Shared build for every module's lessons/ folder.
# Each subfolder named NN-something that contains tests.cpp is one lesson.
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

set(LESSON_SANITIZER "none" CACHE STRING "Sanitizer: none, address, or thread")
set(LESSONS "" CACHE STRING "Build only these lesson numbers, e.g. 01;05 (empty = all)")

add_library(lesson_flags INTERFACE)
target_compile_options(lesson_flags INTERFACE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
if(LESSON_SANITIZER STREQUAL "address")
  target_compile_options(lesson_flags INTERFACE
    -fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer -g)
  target_link_options(lesson_flags INTERFACE -fsanitize=address,undefined)
elseif(LESSON_SANITIZER STREQUAL "thread")
  target_compile_options(lesson_flags INTERFACE -fsanitize=thread -fno-omit-frame-pointer -g)
  target_link_options(lesson_flags INTERFACE -fsanitize=thread)
endif()

enable_testing()
include(FetchContent)
FetchContent_Declare(catch2
  URL https://github.com/catchorg/Catch2/archive/refs/tags/v3.7.1.tar.gz
  DOWNLOAD_EXTRACT_TIMESTAMP TRUE)
FetchContent_MakeAvailable(catch2)
list(APPEND CMAKE_MODULE_PATH "${catch2_SOURCE_DIR}/extras")
include(Catch)

include(CheckCXXCompilerFlag)
check_cxx_compiler_flag("-Wc2y-extensions" HAS_C2Y_EXTENSIONS)  # GCC accepts any -Wno-*, so test the positive form
if(HAS_C2Y_EXTENSIONS)
  target_compile_options(lesson_flags INTERFACE -Wno-c2y-extensions)
endif()
find_package(Threads REQUIRED)

file(GLOB lesson_dirs CONFIGURE_DEPENDS RELATIVE "${CMAKE_CURRENT_SOURCE_DIR}"
  "${CMAKE_CURRENT_SOURCE_DIR}/[0-9][0-9]-*")
list(SORT lesson_dirs)
foreach(lesson IN LISTS lesson_dirs)
  set(dir "${CMAKE_CURRENT_SOURCE_DIR}/${lesson}")
  string(SUBSTRING "${lesson}" 0 2 num)
  if(NOT EXISTS "${dir}/tests.cpp" OR (LESSONS AND NOT num IN_LIST LESSONS))
    continue()
  endif()
  file(GLOB sources CONFIGURE_DEPENDS "${dir}/*.cpp")
  set(LESSON_TARGET lesson${num})
  add_executable(${LESSON_TARGET} ${sources})
  target_include_directories(${LESSON_TARGET} PRIVATE "${dir}")
  target_link_libraries(${LESSON_TARGET} PRIVATE lesson_flags Catch2::Catch2WithMain Threads::Threads)
  # Optional per-lesson extras (extra flags or libraries for ${LESSON_TARGET}).
  if(EXISTS "${dir}/lesson.cmake")
    include("${dir}/lesson.cmake")
  endif()
  catch_discover_tests(${LESSON_TARGET} TEST_PREFIX "L${num}/" PROPERTIES LABELS "L${num}" TIMEOUT 30)
endforeach()
