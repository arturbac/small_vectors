# Merges the profiles written by ctest and writes the coverage report of the library headers:
# COVERAGE_DIR/report.txt (files, functions, lines, branches), COVERAGE_DIR/html, COVERAGE_DIR/coverage.lcov.
# The profiles are removed after the merge, so every report comes from the last run of ctest.
file(GLOB profraw_files "${COVERAGE_DIR}/profraw/*.profraw")
if(NOT profraw_files)
  message(FATAL_ERROR "no profiles in ${COVERAGE_DIR}/profraw: run ctest of this build first")
endif()
set(profdata "${COVERAGE_DIR}/coverage.profdata")
execute_process(COMMAND "${PROFDATA}" merge -sparse ${profraw_files} -o "${profdata}" COMMAND_ERROR_IS_FATAL ANY)
file(REMOVE ${profraw_files})

string(
  REPLACE "|"
          ";"
          objects
          "${OBJECTS}")
list(POP_FRONT objects first_object)
set(object_args)
foreach(object IN LISTS objects)
  list(APPEND object_args -object "${object}")
endforeach()
set(common_args "${first_object}" ${object_args} "-instr-profile=${profdata}")

execute_process(
  COMMAND "${LLVM_COV}" report ${common_args} -show-functions=false "${SOURCES}"
  OUTPUT_FILE "${COVERAGE_DIR}/report.txt" COMMAND_ERROR_IS_FATAL ANY)
execute_process(
  COMMAND "${LLVM_COV}" show ${common_args} -format=html -show-branches=count "-output-dir=${COVERAGE_DIR}/html"
          "${SOURCES}" COMMAND_ERROR_IS_FATAL ANY)
execute_process(
  COMMAND "${LLVM_COV}" export ${common_args} -format=lcov "${SOURCES}"
  OUTPUT_FILE "${COVERAGE_DIR}/coverage.lcov" COMMAND_ERROR_IS_FATAL ANY)
message(STATUS "coverage report: ${COVERAGE_DIR}/report.txt, ${COVERAGE_DIR}/html/index.html")
