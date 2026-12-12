set(_sdk "${TEST_ROOT}/sdk")
set(_project "${TEST_ROOT}/project")
file(MAKE_DIRECTORY "${_sdk}/ppu/bin" "${_project}")
file(WRITE "${_sdk}/ppu/bin/ppu-gcc" "")
file(WRITE "${_sdk}/ppu/bin/ppu-g++" "")
file(WRITE "${_sdk}/ps3.toolchain.cmake"
  "set(CMAKE_SYSTEM_NAME Generic)\n"
  "set(CMAKE_C_COMPILER \"\${TEST_ROOT}/sdk/ppu/bin/ppu-gcc\" CACHE FILEPATH \"\" FORCE)\n"
  "set(CMAKE_CXX_COMPILER \"\${TEST_ROOT}/sdk/ppu/bin/ppu-gcc\" CACHE FILEPATH \"\" FORCE)\n"
  "set(CMAKE_C_COMPILER_FORCED TRUE)\nset(CMAKE_CXX_COMPILER_FORCED TRUE)\n"
  "set(CMAKE_C_COMPILER_WORKS TRUE)\nset(CMAKE_CXX_COMPILER_WORKS TRUE)\n")
file(WRITE "${_project}/CMakeLists.txt"
  "cmake_minimum_required(VERSION 3.21)\nproject(ps3_compiler_fixture LANGUAGES C CXX)\n"
  "if(NOT CMAKE_CXX_COMPILER STREQUAL TEST_EXPECTED_CXX)\nmessage(FATAL_ERROR \"PS3 C++ compiler was not corrected: \${CMAKE_CXX_COMPILER}\")\nendif()\n")
execute_process(COMMAND "${CMAKE_COMMAND}" -S "${_project}" -B "${TEST_ROOT}/build-fresh"
  "-DCMAKE_TOOLCHAIN_FILE=${PROTEUS_TOOLCHAIN}" -DPROTEUS_PLATFORM=ps3
  "-DPROTEUS_WORKSPACE=${TEST_ROOT}/workspace"
  "-DPROTEUS_SDK_ROOT=${_sdk}" "-DPROTEUS_SDK_TOOLCHAIN=${_sdk}/ps3.toolchain.cmake"
  "-DTEST_ROOT=${TEST_ROOT}" "-DTEST_EXPECTED_CXX=${_sdk}/ppu/bin/ppu-g++"
  RESULT_VARIABLE _result OUTPUT_VARIABLE _stdout ERROR_VARIABLE _stderr)
if(NOT _result EQUAL 0)
  message(FATAL_ERROR "PS3 C++ compiler override fixture failed\n${_stdout}\n${_stderr}")
endif()
message(STATUS "PS3 wrapper selects ppu-g++ when a vendor file aliases C++ to ppu-gcc")
