set(_workspace "${TEST_WORKSPACE}")
file(REMOVE_RECURSE "${_workspace}")
set(_input_source "${_workspace}/input-source")
file(MAKE_DIRECTORY "${_input_source}")
file(COPY "${FIXTURE_SOURCE}/" DESTINATION "${_input_source}")
file(CREATE_LINK "marker.txt" "${_input_source}/alias.txt" SYMBOLIC RESULT _link_result)
if(NOT _link_result STREQUAL "0")
  message(FATAL_ERROR "could not create an in-tree source symlink for the fixture: ${_link_result}")
endif()
execute_process(
  COMMAND "${CMAKE_COMMAND}" -E env
    "PROTEUS_WORKSPACE=${_workspace}"
    "PROTEUS_PORTLIB_MANIFEST=${TEST_MANIFEST}"
    "${PROTEUS_EXE}" port-prepare wiiu --name patch-fixture --port-source "${_input_source}"
  RESULT_VARIABLE _result OUTPUT_VARIABLE _out ERROR_VARIABLE _err)
if(NOT _result EQUAL 0)
  message(FATAL_ERROR "port-prepare failed (${_result}): ${_out}${_err}")
endif()
if(NOT "${_out}${_err}" MATCHES "Applying patch tests/fixtures/portlib-sample.patch")
  message(FATAL_ERROR "port-prepare did not report the manifest patch: ${_out}${_err}")
endif()
file(GLOB _prepared LIST_DIRECTORIES true "${_workspace}/cache/prepared-portlibs/wiiu/patch-fixture/*")
list(LENGTH _prepared _prepared_count)
if(NOT _prepared_count EQUAL 1)
  message(FATAL_ERROR "expected one prepared source directory, got ${_prepared_count}")
endif()
list(GET _prepared 0 _prepared_dir)
file(READ "${_prepared_dir}/marker.txt" _patched)
file(READ "${FIXTURE_SOURCE}/marker.txt" _original)
if(NOT _patched STREQUAL "after patch\n" OR NOT _original STREQUAL "before patch\n" OR
   NOT IS_SYMLINK "${_prepared_dir}/alias.txt")
  message(FATAL_ERROR "patch did not change only the prepared copy")
endif()
execute_process(
  COMMAND "${CMAKE_COMMAND}" -E env
    "PROTEUS_WORKSPACE=${_workspace}"
    "PROTEUS_PORTLIB_MANIFEST=${TEST_MANIFEST}"
    "${PROTEUS_EXE}" port-prepare wiiu --name patch-fixture --port-source "${_input_source}"
  RESULT_VARIABLE _again OUTPUT_VARIABLE _again_out ERROR_VARIABLE _again_err)
if(_again EQUAL 0 OR NOT "${_again_out}${_again_err}" MATCHES "refusing to overwrite")
  message(FATAL_ERROR "port-prepare did not reject an existing prepared copy: ${_again_out}${_again_err}")
endif()
file(REMOVE_RECURSE "${_workspace}")
