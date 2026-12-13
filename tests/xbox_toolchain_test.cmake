if(NOT TEST_ROOT OR NOT PROTEUS_TOOLCHAIN)
  message(FATAL_ERROR "TEST_ROOT and PROTEUS_TOOLCHAIN are required")
endif()
file(REMOVE_RECURSE "${TEST_ROOT}")
set(_sdk "${TEST_ROOT}/nxdk")
set(_project "${TEST_ROOT}/project")
file(MAKE_DIRECTORY "${_sdk}/bin" "${_sdk}/share" "${_project}")
file(WRITE "${_sdk}/bin/nxdk-cc" "")
file(WRITE "${_sdk}/bin/nxdk-cxx" "")
file(WRITE "${_sdk}/share/toolchain-nxdk.cmake"
  "if(NOT DEFINED ENV{NXDK_DIR})\nmessage(FATAL_ERROR \"NXDK_DIR was not set while including the vendor toolchain\")\nendif()\n"
  "set(CMAKE_SYSTEM_NAME Generic)\nset(CMAKE_SYSTEM_PROCESSOR i686)\n"
  "set(CMAKE_C_COMPILER \"\$ENV{NXDK_DIR}/bin/nxdk-cc\" CACHE FILEPATH \"\" FORCE)\n"
  "set(CMAKE_CXX_COMPILER \"\$ENV{NXDK_DIR}/bin/nxdk-cxx\" CACHE FILEPATH \"\" FORCE)\n"
  "set(CMAKE_C_COMPILER_FORCED TRUE)\nset(CMAKE_CXX_COMPILER_FORCED TRUE)\n"
  "set(CMAKE_C_COMPILER_WORKS TRUE)\nset(CMAKE_CXX_COMPILER_WORKS TRUE)\n")
file(WRITE "${_project}/CMakeLists.txt"
  "cmake_minimum_required(VERSION 3.21)\nproject(nxdk_toolchain_fixture LANGUAGES C CXX)\n"
  "if(NOT CMAKE_C_COMPILER STREQUAL \"${_sdk}/bin/nxdk-cc\")\nmessage(FATAL_ERROR \"NXDK C wrapper path is wrong: ${CMAKE_C_COMPILER}\")\nendif()\n"
  "if(NOT CMAKE_CXX_COMPILER STREQUAL \"${_sdk}/bin/nxdk-cxx\")\nmessage(FATAL_ERROR \"NXDK C++ wrapper path is wrong: ${CMAKE_CXX_COMPILER}\")\nendif()\n"
  "if(NOT \"\$ENV{NXDK_DIR}\" STREQUAL \"${_sdk}\")\nmessage(FATAL_ERROR \"NXDK_DIR was not retained for compiler subprocesses\")\nendif()\n")
execute_process(COMMAND "${CMAKE_COMMAND}" -E env --unset=NXDK_DIR --unset=NXDK --unset=NXDK_ROOT
  "${CMAKE_COMMAND}" -S "${_project}" -B "${TEST_ROOT}/build"
  "-DCMAKE_TOOLCHAIN_FILE=${PROTEUS_TOOLCHAIN}" -DPROTEUS_PLATFORM=xbox
  "-DPROTEUS_WORKSPACE=${TEST_ROOT}/workspace"
  "-DPROTEUS_SDK_ROOT=${_sdk}" "-DPROTEUS_SDK_TOOLCHAIN=${_sdk}/share/toolchain-nxdk.cmake"
  "-DTEST_EXPECTED_C=${_sdk}/bin/nxdk-cc" "-DTEST_EXPECTED_CXX=${_sdk}/bin/nxdk-cxx"
  RESULT_VARIABLE _result OUTPUT_VARIABLE _stdout ERROR_VARIABLE _stderr)
if(NOT _result EQUAL 0)
  message(FATAL_ERROR "NXDK wrapper/compiler discovery fixture failed\n${_stdout}\n${_stderr}")
endif()
message(STATUS "NXDK C/C++ wrappers resolved from the selected SDK root")
