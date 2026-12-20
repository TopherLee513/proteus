if(NOT TEST_ROOT OR NOT PROTEUS_TOOLCHAIN)
  message(FATAL_ERROR "TEST_ROOT and PROTEUS_TOOLCHAIN are required")
endif()

file(REMOVE_RECURSE "${TEST_ROOT}")
set(_sdk "${TEST_ROOT}/xsdk")
set(_compiler "${TEST_ROOT}/xsdk-gcc")
set(_project "${TEST_ROOT}/project")
file(MAKE_DIRECTORY "${_sdk}/cmake" "${_compiler}/bin" "${_project}")
file(WRITE "${_compiler}/bin/powerpc-xsdk-elf-gcc" "")
file(WRITE "${_compiler}/bin/powerpc-xsdk-elf-g++" "")
file(WRITE "${_sdk}/cmake/xsdk.cmake"
  "if(NOT DEFINED ENV{XSDK_ROOT} OR NOT DEFINED ENV{XSDK_TOOLCHAIN})\n"
  "  message(FATAL_ERROR \"XSDK environment was not retained for vendor toolchain\")\n"
  "endif()\n"
  "set(CMAKE_SYSTEM_NAME Generic)\n"
  "set(CMAKE_SYSTEM_PROCESSOR powerpc64)\n"
  "set(CMAKE_C_COMPILER \"\$ENV{XSDK_TOOLCHAIN}/bin/powerpc-xsdk-elf-gcc\" CACHE FILEPATH \"\" FORCE)\n"
  "set(CMAKE_CXX_COMPILER \"\$ENV{XSDK_TOOLCHAIN}/bin/powerpc-xsdk-elf-g++\" CACHE FILEPATH \"\" FORCE)\n"
  "set(CMAKE_C_COMPILER_FORCED TRUE)\nset(CMAKE_CXX_COMPILER_FORCED TRUE)\n"
  "set(CMAKE_C_COMPILER_WORKS TRUE)\nset(CMAKE_CXX_COMPILER_WORKS TRUE)\n"
  "set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)\n")
file(WRITE "${_project}/CMakeLists.txt"
  "cmake_minimum_required(VERSION 3.21)\nproject(xsdk_toolchain_fixture LANGUAGES C CXX)\n"
  "if(NOT CMAKE_C_COMPILER STREQUAL \"${_compiler}/bin/powerpc-xsdk-elf-gcc\")\n"
  "  message(FATAL_ERROR \"XSDK C compiler path is wrong: \${CMAKE_C_COMPILER}\")\nendif()\n"
  "if(NOT CMAKE_CXX_COMPILER STREQUAL \"${_compiler}/bin/powerpc-xsdk-elf-g++\")\n"
  "  message(FATAL_ERROR \"XSDK C++ compiler path is wrong: \${CMAKE_CXX_COMPILER}\")\nendif()\n"
  "if(NOT PROTEUS_SDK_ROOT STREQUAL \"${_sdk}\")\n"
  "  message(FATAL_ERROR \"XSDK source root was not selected: \${PROTEUS_SDK_ROOT}\")\nendif()\n"
  "if(NOT XSDK_TOOLCHAIN STREQUAL \"${_compiler}\")\n"
  "  message(FATAL_ERROR \"XSDK compiler prefix was not selected: \${XSDK_TOOLCHAIN}\")\nendif()\n")

execute_process(
  COMMAND "${CMAKE_COMMAND}" -E env
    "XSDK_ROOT=${_sdk}" "XSDK_TOOLCHAIN=${_compiler}"
    "${CMAKE_COMMAND}" -S "${_project}" -B "${TEST_ROOT}/build"
      "-DCMAKE_TOOLCHAIN_FILE=${PROTEUS_TOOLCHAIN}"
      -DPROTEUS_PLATFORM=xbox360-xsdk
      "-DPROTEUS_WORKSPACE=${TEST_ROOT}/workspace"
  RESULT_VARIABLE _result OUTPUT_VARIABLE _stdout ERROR_VARIABLE _stderr)
if(NOT _result EQUAL 0)
  message(FATAL_ERROR "Xbox 360 XSDK dispatcher fixture failed\n${_stdout}\n${_stderr}")
endif()
message(STATUS "XSDK source root and compiler prefix reached the selected vendor toolchain")
