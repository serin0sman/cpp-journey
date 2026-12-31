# OpenMP for exercise 5. Built without it (the pragma is then ignored) when:
#  - tsan: GCC's OpenMP runtime is invisible to ThreadSanitizer and reports false races;
#  - the compiler has no OpenMP (e.g. clang without libomp). Never fail the configure for
#    that: it would take the other lessons down with it.
if(NOT LESSON_SANITIZER STREQUAL "thread")
  find_package(OpenMP COMPONENTS CXX)
endif()
if(NOT LESSON_SANITIZER STREQUAL "thread" AND OpenMP_CXX_FOUND)
  target_link_libraries(${LESSON_TARGET} PRIVATE OpenMP::OpenMP_CXX)
else()
  target_compile_options(${LESSON_TARGET} PRIVATE -Wno-unknown-pragmas)
  if(NOT LESSON_SANITIZER STREQUAL "thread")
    message(WARNING "OpenMP not found: lesson 05 exercise 5 builds and runs serially.")
  endif()
endif()
