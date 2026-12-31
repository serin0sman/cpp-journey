# CTest labels, one per stage of docs/STAGES.md:
#     ctest --preset debug -L stage1
# Labels only: no test is added, removed or changed here. stage0 is everything
# that is already green on the untouched scaffold.

# Tests registered with add_test() exist already, so label them directly.
set_tests_properties(
  compile_fail.implicit_dimension_conversion
  compile_fail.implicit_lossy_conversion
  PROPERTIES LABELS stage0)
set_tests_properties(consumer_example_builds PROPERTIES LABELS "stage0;stage9")
set_tests_properties(compile_fail.conversion_to_wrong_unit PROPERTIES LABELS stage1)
set_tests_properties(
  compile_fail.add_length_and_time
  compile_fail.compare_length_and_time
  PROPERTIES LABELS stage5)

# Catch2 cases are only discovered after the build. Write a small script that
# ctest reads after Catch2's own list, naming each TEST_CASE.
set(stage_script "")
function(stage_cases label)
  foreach(name IN LISTS ARGN)
    string(APPEND stage_script
      "set_tests_properties([==[${name}]==] PROPERTIES LABELS ${label})\n")
  endforeach()
  set(stage_script "${stage_script}" PARENT_SCOPE)
endfunction()

stage_cases(stage0
  "dimension algebra composes at compile time"
  "unit catalog has unique symbols and the expected coverage"
  "construction and value access"
  "copies and moves preserve the value"
  "representation conversions are explicit")
stage_cases(stage1
  "conversions round-trip within tolerance")
stage_cases(stage2
  "every literal converts to its SI base unit"
  "from<Unit> scales into SI and in<Unit> scales back")
stage_cases(stage3
  "same-dimension addition and subtraction"
  "compound assignment keeps the dimension"
  "multiplication and division compose dimensions"
  "scalar arithmetic and inversion")
stage_cases(stage4
  "integer powers"
  "comparisons")
stage_cases(stage6
  "to_string formats values and canonical SI units"
  "operator<< matches to_string")
stage_cases(stage7
  "parser accepts numbers, signs and exponents"
  "parser applies unit scale factors"
  "parser composes unit expressions"
  "parser associativity and implicit multiplication"
  "parser rejects a dimension that does not match the expected type"
  "formatted quantities parse back to the same value")
stage_cases(stage8
  "parser reports unknown units with position"
  "parser reports invalid numbers"
  "parser reports malformed exponents"
  "parser rejects unexpected tokens and trailing input")

file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/stage_labels_catch2.cmake" "${stage_script}")
set_property(DIRECTORY APPEND PROPERTY TEST_INCLUDE_FILES
  "${CMAKE_CURRENT_BINARY_DIR}/stage_labels_catch2.cmake")
