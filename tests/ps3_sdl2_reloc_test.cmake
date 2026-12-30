if(NOT TEST_ROOT OR NOT MODULE_DIR OR NOT TOOLCHAIN_FILE OR NOT CMAKE_C_COMPILER OR NOT CMAKE_CXX_COMPILER)
  message(FATAL_ERROR "TEST_ROOT, MODULE_DIR, TOOLCHAIN_FILE, and C/C++ compilers are required")
endif()

file(REMOVE_RECURSE "${TEST_ROOT}")
set(_sdk "${TEST_ROOT}/ps3dev")
set(_portlib "${_sdk}/portlibs/ppu")
set(_src "${TEST_ROOT}/src")
set(_build "${TEST_ROOT}/build")
set(_ci_prefix "/home/runner/work/ps3dev/ps3dev/ps3dev/portlibs/ppu")
file(MAKE_DIRECTORY
  "${_sdk}/ppu/include" "${_sdk}/ppu/bin"
  "${_portlib}/include/SDL2" "${_portlib}/lib" "${_portlib}/lib/cmake/SDL2"
  "${_src}")

file(WRITE "${_sdk}/ps3.toolchain.cmake"
  "set(CMAKE_SYSTEM_NAME Generic)\n"
  "set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)\n"
  "set(CMAKE_C_COMPILER \"${CMAKE_C_COMPILER}\" CACHE FILEPATH \"\" FORCE)\n"
  "set(CMAKE_CXX_COMPILER \"${CMAKE_CXX_COMPILER}\" CACHE FILEPATH \"\" FORCE)\n")
file(WRITE "${_portlib}/include/SDL2/SDL.h" "#pragma once\n")
file(WRITE "${_portlib}/lib/libSDL2.a" "ps3 sdl2 fixture")
file(WRITE "${_portlib}/lib/cmake/SDL2/sdl2-config.cmake" "
set(prefix \"${_ci_prefix}\")
add_library(SDL2::SDL2-static STATIC IMPORTED)
set_target_properties(SDL2::SDL2-static PROPERTIES
  INTERFACE_INCLUDE_DIRECTORIES \"${_ci_prefix}/include/SDL2\"
  IMPORTED_LOCATION \"${_ci_prefix}/lib/libSDL2.a\")
")
file(WRITE "${_src}/CMakeLists.txt" [=[
cmake_minimum_required(VERSION 3.21)
project(PS3SDL2RelocFixture C)
list(PREPEND CMAKE_MODULE_PATH "${MODULE_DIR}")
find_package(SDL2 REQUIRED MODULE)
get_target_property(_includes SDL2::SDL2-static INTERFACE_INCLUDE_DIRECTORIES)
get_target_property(_location SDL2::SDL2-static IMPORTED_LOCATION)
if(NOT _includes MATCHES "^${EXPECTED_PORTLIB}/include")
  message(FATAL_ERROR "PS3 SDL2 includes were not relocated to PS3DEV portlibs: '${_includes}'")
endif()
if(NOT _location STREQUAL "${EXPECTED_PORTLIB}/lib/libSDL2.a")
  message(FATAL_ERROR "PS3 SDL2 archive was not relocated to PS3DEV portlibs: '${_location}'")
endif()
if(NOT EXISTS "${_includes}/SDL.h" AND NOT EXISTS "${EXPECTED_PORTLIB}/include/SDL2/SDL.h")
  message(FATAL_ERROR "Relocated PS3 SDL2 include directory is missing SDL.h")
endif()
]=])

execute_process(COMMAND "${CMAKE_COMMAND}" -E env --unset=PS3DEV --unset=PSL1GHT
  "PS3DEV=${_sdk}"
  "${CMAKE_COMMAND}" -S "${_src}" -B "${_build}"
  "-DCMAKE_TOOLCHAIN_FILE=${TOOLCHAIN_FILE}"
  "-DMODULE_DIR=${MODULE_DIR}"
  "-DEXPECTED_PORTLIB=${_portlib}"
  "-DPROTEUS_PLATFORM=ps3"
  "-DPROTEUS_WORKSPACE=${TEST_ROOT}/workspace"
  RESULT_VARIABLE _result OUTPUT_VARIABLE _stdout ERROR_VARIABLE _stderr)
if(NOT _result EQUAL 0)
  message(FATAL_ERROR "PS3DEV SDL2 relocation fixture failed\n${_stdout}\n${_stderr}")
endif()
