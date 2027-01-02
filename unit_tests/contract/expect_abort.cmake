# Runs PROGRAM, which has to end with an error and print EXPECTED: a contract violation reported by the handler.
execute_process(
  COMMAND "${PROGRAM}"
  RESULT_VARIABLE result
  OUTPUT_VARIABLE output
  ERROR_VARIABLE output)
if(result
   EQUAL
   0)
  message(FATAL_ERROR "${PROGRAM} ended without an error, output:\n${output}")
endif()
string(
  FIND "${output}"
       "${EXPECTED}"
       found)
if(found
   EQUAL
   -1)
  message(FATAL_ERROR "${PROGRAM} ended with ${result} without \"${EXPECTED}\", output:\n${output}")
endif()
