if(NOT TEST_ROOT OR NOT PROTEUS_TOOLCHAIN)
  message(FATAL_ERROR "TEST_ROOT and PROTEUS_TOOLCHAIN are required")
endif()
file(REMOVE_RECURSE "${TEST_ROOT}")
set(_sdk "${TEST_ROOT}/sdk")
set(_project "${TEST_ROOT}/project")
file(MAKE_DIRECTORY "${_sdk}/ppu/bin" "${_sdk}/ppu/share/ps3dev" "${_project}")
file(WRITE "${_sdk}/ppu/bin/powerpc64-ps3-elf-gcc" "")
file(WRITE "${_sdk}/ppu/bin/powerpc64-ps3-elf-g++" "")
file(WRITE "${_sdk}/ppu/share/ps3dev/ps3.toolchain.cmake"
  "set(CMAKE_SYSTEM_NAME Generic)\n"
  "if(NOT DEFINED ENV{PS3DEV})\nget_filename_component(PS3DEV \"\${CMAKE_CURRENT_LIST_DIR}\" DIRECTORY)\nset(ENV{PS3DEV} \"\${PS3DEV}\")\nelse()\nset(PS3DEV \"\$ENV{PS3DEV}\")\nendif()\n"
  "set(CMAKE_C_COMPILER \"\${PS3DEV}/ppu/bin/powerpc64-ps3-elf-gcc\" CACHE FILEPATH \"\" FORCE)\n"
  "set(CMAKE_CXX_COMPILER \"\${PS3DEV}/ppu/bin/powerpc64-ps3-elf-gcc\" CACHE FILEPATH \"\" FORCE)\n"
  "set(CMAKE_C_COMPILER_FORCED TRUE)\nset(CMAKE_CXX_COMPILER_FORCED TRUE)\n"
  "set(CMAKE_C_COMPILER_WORKS TRUE)\nset(CMAKE_CXX_COMPILER_WORKS TRUE)\n")
file(WRITE "${_project}/CMakeLists.txt"
  "cmake_minimum_required(VERSION 3.21)\nproject(ps3_compiler_fixture LANGUAGES C CXX)\n"
  "if(NOT CMAKE_C_COMPILER STREQUAL TEST_EXPECTED_C)\nmessage(FATAL_ERROR \"PS3 C compiler retained bad sibling path: \${CMAKE_C_COMPILER}\")\nendif()\n"
  "if(NOT CMAKE_CXX_COMPILER STREQUAL TEST_EXPECTED_CXX)\nmessage(FATAL_ERROR \"PS3 C++ compiler was not corrected: \${CMAKE_CXX_COMPILER}\")\nendif()\n")
execute_process(COMMAND "${CMAKE_COMMAND}" -E env --unset=PS3DEV --unset=PSL1GHT
  "${CMAKE_COMMAND}" -S "${_project}" -B "${TEST_ROOT}/build-fresh"
  "-DCMAKE_TOOLCHAIN_FILE=${PROTEUS_TOOLCHAIN}" -DPROTEUS_PLATFORM=ps3
  "-DPROTEUS_WORKSPACE=${TEST_ROOT}/workspace"
  "-DPROTEUS_SDK_ROOT=${_sdk}" "-DPROTEUS_SDK_TOOLCHAIN=${_sdk}/ppu/share/ps3dev/ps3.toolchain.cmake"
  "-DTEST_ROOT=${TEST_ROOT}" "-DTEST_EXPECTED_C=${_sdk}/ppu/bin/powerpc64-ps3-elf-gcc"
  "-DTEST_EXPECTED_CXX=${_sdk}/ppu/bin/powerpc64-ps3-elf-g++"
  RESULT_VARIABLE _result OUTPUT_VARIABLE _stdout ERROR_VARIABLE _stderr)
if(NOT _result EQUAL 0)
  message(FATAL_ERROR "PS3 C++ compiler override fixture failed\n${_stdout}\n${_stderr}")
endif()
message(STATUS "PS3 wrapper replaces missing sibling compiler paths and selects the PPU C++ driver")
