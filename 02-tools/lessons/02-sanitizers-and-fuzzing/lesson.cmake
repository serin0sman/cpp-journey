# Provided, not an exercise: this lesson is always built with ASan + UBSan, so
# that memory errors fail the tests even in the debug preset. The two sanitizer
# families cannot be mixed, hence the exception for the tsan preset.
if(NOT LESSON_SANITIZER STREQUAL "thread")
  target_compile_options(${LESSON_TARGET} PRIVATE
    -fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer -g)
  target_link_options(${LESSON_TARGET} PRIVATE -fsanitize=address,undefined)
endif()
