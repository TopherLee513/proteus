set(_workspace "${TEST_WORKSPACE}")
file(REMOVE_RECURSE "${_workspace}")
execute_process(
  COMMAND "${CMAKE_COMMAND}" -E env
    "PROTEUS_WORKSPACE=${_workspace}"
    "${PROTEUS_EXE}" port-build-cmake linux --name fixture-zlib
      --port-source "${FIXTURE_SOURCE}" --jobs 2
  RESULT_VARIABLE _build_result OUTPUT_VARIABLE _build_out ERROR_VARIABLE _build_err)
if(NOT _build_result EQUAL 0)
  message(FATAL_ERROR "port-build-cmake failed (${_build_result}): ${_build_out}${_build_err}")
endif()
set(_stage "${_workspace}/cache/staged-portlibs/linux/fixture-zlib/release")
if(NOT EXISTS "${_stage}/lib/libportlib_fixture.a" OR
   NOT EXISTS "${_stage}/include/portlib_fixture.h" OR
   NOT EXISTS "${_stage}/.proteus-portlib.json")
  message(FATAL_ERROR "staged CMake package or provenance receipt is incomplete")
endif()
file(READ "${_stage}/.proteus-portlib.json" _receipt)
string(JSON _id GET "${_receipt}" id)
string(JSON _platform GET "${_receipt}" platform)
string(JSON _configuration GET "${_receipt}" configuration)
if(NOT _id STREQUAL "fixture-zlib" OR NOT _platform STREQUAL "linux" OR
   NOT _configuration STREQUAL "release")
  message(FATAL_ERROR "staged package provenance does not match request: ${_receipt}")
endif()
execute_process(
  COMMAND "${CMAKE_COMMAND}" -E env
    "PROTEUS_WORKSPACE=${_workspace}"
    "${PROTEUS_EXE}" port-build-cmake linux --name fixture-zlib
      --port-source "${FIXTURE_SOURCE}" --jobs 2
  RESULT_VARIABLE _overwrite_result OUTPUT_VARIABLE _overwrite_out ERROR_VARIABLE _overwrite_err)
if(_overwrite_result EQUAL 0 OR NOT "${_overwrite_out}${_overwrite_err}" MATCHES "refusing to overwrite")
  message(FATAL_ERROR "port-build-cmake did not protect an existing stage: ${_overwrite_out}${_overwrite_err}")
endif()
file(REMOVE_RECURSE "${_workspace}")
