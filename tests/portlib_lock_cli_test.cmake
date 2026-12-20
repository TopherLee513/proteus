file(REMOVE "${LOCKFILE}" "${LOCKFILE}.partial")
execute_process(
  COMMAND "${CMAKE_COMMAND}" -E env
    "PROTEUS_WORKSPACE=${WORKSPACE}"
    "PROTEUS_PORTLIB_MANIFEST=${PORTLIB_MANIFEST}"
    "${PROTEUS_EXE}" port-lock wiiu --name libpng --lockfile "${LOCKFILE}"
  RESULT_VARIABLE _result OUTPUT_VARIABLE _stdout ERROR_VARIABLE _stderr)
if(NOT _result EQUAL 0)
  message(FATAL_ERROR "port-lock failed (${_result}): ${_stdout}${_stderr}")
endif()
if(NOT EXISTS "${LOCKFILE}")
  message(FATAL_ERROR "port-lock reported success without creating the lockfile")
endif()
file(READ "${LOCKFILE}" _lock)
string(JSON _schema GET "${_lock}" schema_version)
string(JSON _profile GET "${_lock}" profile)
string(JSON _requested GET "${_lock}" requested 0)
string(JSON _first GET "${_lock}" packages 0 id)
string(JSON _second GET "${_lock}" packages 1 id)
string(JSON _mode GET "${_lock}" packages 1 mode)
if(NOT _schema EQUAL 1 OR NOT _profile STREQUAL "release" OR NOT _requested STREQUAL "libpng" OR
   NOT _first STREQUAL "zlib" OR NOT _second STREQUAL "libpng" OR
   NOT _mode STREQUAL "source")
  message(FATAL_ERROR "port-lock output has unexpected schema, profile, dependency order, or mode: ${_lock}")
endif()
execute_process(
  COMMAND "${CMAKE_COMMAND}" -E env
    "PROTEUS_WORKSPACE=${WORKSPACE}"
    "PROTEUS_PORTLIB_MANIFEST=${PORTLIB_MANIFEST}"
    "${PROTEUS_EXE}" port-lock wiiu --name libpng --lockfile "${LOCKFILE}"
  RESULT_VARIABLE _overwrite_result OUTPUT_VARIABLE _overwrite_out ERROR_VARIABLE _overwrite_err)
if(_overwrite_result EQUAL 0)
  message(FATAL_ERROR "port-lock overwrote an existing lockfile")
endif()
execute_process(
  COMMAND "${CMAKE_COMMAND}" -E env
    "PROTEUS_WORKSPACE=${WORKSPACE}"
    "PROTEUS_PORTLIB_MANIFEST=${PORTLIB_MANIFEST}"
    "${PROTEUS_EXE}" port-lock-check wiiu --lockfile "${LOCKFILE}"
  RESULT_VARIABLE _check_result OUTPUT_VARIABLE _check_out ERROR_VARIABLE _check_err)
if(NOT _check_result EQUAL 0 OR NOT _check_out MATCHES "matches current catalog")
  message(FATAL_ERROR "port-lock-check rejected a matching lock: ${_check_out}${_check_err}")
endif()
string(JSON _changed SET "${_lock}" packages 1 cache_key "\"tampered\"")
file(WRITE "${LOCKFILE}" "${_changed}\n")
execute_process(
  COMMAND "${CMAKE_COMMAND}" -E env
    "PROTEUS_WORKSPACE=${WORKSPACE}"
    "PROTEUS_PORTLIB_MANIFEST=${PORTLIB_MANIFEST}"
    "${PROTEUS_EXE}" port-lock-check wiiu --lockfile "${LOCKFILE}"
  RESULT_VARIABLE _stale_result OUTPUT_VARIABLE _stale_out ERROR_VARIABLE _stale_err)
if(_stale_result EQUAL 0 OR NOT "${_stale_out}${_stale_err}" MATCHES "differ from the current catalog")
  message(FATAL_ERROR "port-lock-check did not reject changed inputs: ${_stale_out}${_stale_err}")
endif()
