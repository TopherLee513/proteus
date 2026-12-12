foreach(required SOURCE STAGING SCONS CXX AR RANLIB PLATFORM ARCH)
  if(NOT DEFINED ${required} OR "${${required}}" STREQUAL "")
    message(FATAL_ERROR "Missing -D${required}= for godot-cpp smoke check")
  endif()
endforeach()
if(NOT EXISTS "${SOURCE}/SConstruct" OR NOT EXISTS "${CXX}")
  message(FATAL_ERROR "godot-cpp checkout or target C++ compiler is missing")
endif()

# Build only in the CMake binary tree. The imported checkout is copied without
# its Git metadata and is never written by SCons.
file(MAKE_DIRECTORY "${STAGING}")
file(COPY "${SOURCE}/" DESTINATION "${STAGING}/source" PATTERN ".git" EXCLUDE PATTERN "bin" EXCLUDE)
set(_working "${STAGING}/source")
set(_archive "${_working}/bin/libgodot-cpp.linux.template_release.${ARCH}.nothreads.a")
set(_env_command "${CMAKE_COMMAND}" -E env "CXX=${CXX}" "AR=${AR}" "RANLIB=${RANLIB}")
execute_process(
  COMMAND ${_env_command} "${SCONS}" -C "${_working}" -j "${JOBS}"
    platform=linux "arch=${ARCH}" target=template_release threads=no use_hot_reload=no
    debug_symbols=no lto=none
  RESULT_VARIABLE _result
  OUTPUT_VARIABLE _stdout
  ERROR_VARIABLE _stderr)
if(NOT _result EQUAL 0)
  message(FATAL_ERROR "godot-cpp ${PLATFORM} compile smoke failed (exit ${_result})\n${_stdout}\n${_stderr}")
endif()
if(NOT EXISTS "${_archive}")
  message(FATAL_ERROR "godot-cpp ${PLATFORM} SCons build returned success without expected archive: ${_archive}\n${_stdout}\n${_stderr}")
endif()
message(STATUS "godot-cpp ${PLATFORM} bindings compiled with ${CXX}; artifact: ${_archive}")
