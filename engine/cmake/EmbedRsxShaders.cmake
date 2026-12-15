if(NOT IS_ABSOLUTE "${RSX_BIN2S}" OR NOT EXISTS "${RSX_BIN2S}" OR
   NOT EXISTS "${RSX_VERTEX_BINARY}" OR NOT EXISTS "${RSX_FRAGMENT_BINARY}" OR
   NOT IS_ABSOLUTE "${RSX_ASSEMBLY_OUTPUT}")
  message(FATAL_ERROR "RSX shader embedding requires bin2s and both compiled shader binaries")
endif()

execute_process(
  COMMAND "${RSX_BIN2S}" "${RSX_VERTEX_BINARY}" "${RSX_FRAGMENT_BINARY}"
  OUTPUT_FILE "${RSX_ASSEMBLY_OUTPUT}"
  RESULT_VARIABLE result
  ERROR_VARIABLE error_output)
if(NOT result EQUAL 0)
  message(FATAL_ERROR "PSL1GHT bin2s failed (${result}): ${error_output}")
endif()
