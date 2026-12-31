find_package(OpenMP REQUIRED)
target_link_libraries(${LESSON_TARGET} PRIVATE OpenMP::OpenMP_CXX)

# GCC's OpenMP runtime is invisible to ThreadSanitizer (it reports false races), and the
# tests need that runtime, so under the tsan preset this lesson is built without TSan.
if(LESSON_SANITIZER STREQUAL "thread")
  message(STATUS "${LESSON_TARGET}: built without ThreadSanitizer (false reports with GCC OpenMP)")
  get_target_property(libs ${LESSON_TARGET} LINK_LIBRARIES)
  list(REMOVE_ITEM libs lesson_flags)  # carries -fsanitize=thread and the warning flags
  set_property(TARGET ${LESSON_TARGET} PROPERTY LINK_LIBRARIES ${libs})
  target_compile_options(${LESSON_TARGET} PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
  if(HAS_NO_C2Y_EXTENSIONS)
    target_compile_options(${LESSON_TARGET} PRIVATE -Wno-c2y-extensions)
  endif()
endif()
