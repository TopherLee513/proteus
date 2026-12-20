execute_process(
  COMMAND "${PYTHON}" "${SCRIPT}" psp --fixture "${FIXTURE}"
  RESULT_VARIABLE result OUTPUT_VARIABLE output ERROR_VARIABLE error)
if(NOT result EQUAL 0)
  message(FATAL_ERROR "PSP release resolver failed: ${output}${error}")
endif()
string(STRIP "${output}" output)
string(REPLACE "\n" ";" lines "${output}")
list(LENGTH lines line_count)
if(NOT line_count EQUAL 2)
  message(FATAL_ERROR "PSP release resolver returned an unexpected number of fields: ${output}")
endif()
list(GET lines 0 url)
list(GET lines 1 digest)
string(LENGTH "${digest}" digest_length)
if(NOT url STREQUAL "https://github.com/pspdev/pspdev/releases/download/v20261203/pspdev-ubuntu-latest-x86_64.tar.gz" OR
   NOT digest_length EQUAL 64 OR NOT digest MATCHES "^[0-9a-f]+$")
  message(FATAL_ERROR "PSP release resolver selected an unexpected asset or digest: ${output}")
endif()
