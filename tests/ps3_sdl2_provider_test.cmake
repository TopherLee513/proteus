if(NOT TEST_ROOT OR NOT MODULE_DIR OR NOT TOOLCHAIN_FILE OR NOT CMAKE_C_COMPILER OR NOT CMAKE_CXX_COMPILER)
  message(FATAL_ERROR "TEST_ROOT, MODULE_DIR, TOOLCHAIN_FILE, and C/C++ compilers are required")
endif()

file(REMOVE_RECURSE "${TEST_ROOT}")
set(_sdk "${TEST_ROOT}/ps3dev")
set(_portlib "${_sdk}/portlibs/ppu")
set(_workspace "${TEST_ROOT}/workspace")
set(_overlay "${_workspace}/platforms/ps3")
set(_src "${TEST_ROOT}/src")
file(MAKE_DIRECTORY
  "${_sdk}/ppu/include" "${_sdk}/ppu/bin"
  "${_portlib}/include/SDL2" "${_portlib}/lib/cmake/SDL2"
  "${_overlay}/include/SDL2" "${_overlay}/lib/cmake/SDL2"
  "${_src}")

file(WRITE "${_sdk}/ps3.toolchain.cmake"
  "set(CMAKE_SYSTEM_NAME Generic)\n"
  "set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)\n"
  "set(CMAKE_C_COMPILER \"${CMAKE_C_COMPILER}\" CACHE FILEPATH \"\" FORCE)\n"
  "set(CMAKE_CXX_COMPILER \"${CMAKE_CXX_COMPILER}\" CACHE FILEPATH \"\" FORCE)\n")

function(write_sdl2_fixture root major minor patch marker)
  file(WRITE "${root}/include/SDL2/SDL.h" "#pragma once\n#define PROTEUS_SDL2_FIXTURE_MARK \"${marker}\"\n")
  file(WRITE "${root}/include/SDL2/SDL_version.h"
    "#pragma once\n"
    "#define SDL_MAJOR_VERSION ${major}\n"
    "#define SDL_MINOR_VERSION ${minor}\n"
    "#define SDL_PATCHLEVEL ${patch}\n")
  file(WRITE "${root}/lib/libSDL2.a" "${marker}")
  file(WRITE "${root}/lib/cmake/SDL2/SDL2Config.cmake" "
add_library(SDL2::SDL2-static STATIC IMPORTED)
set_target_properties(SDL2::SDL2-static PROPERTIES
  INTERFACE_INCLUDE_DIRECTORIES \"${root}/include/SDL2\"
  IMPORTED_LOCATION \"${root}/lib/libSDL2.a\")
")
endfunction()

write_sdl2_fixture("${_portlib}" 2 0 13 sdk-2.0.13)
write_sdl2_fixture("${_overlay}" 2 32 10 overlay-2.32.10)

file(WRITE "${_src}/CMakeLists.txt" [=[
cmake_minimum_required(VERSION 3.21)
project(PS3SDL2ProviderFixture C)
list(PREPEND CMAKE_MODULE_PATH "${MODULE_DIR}")
find_package(SDL2 REQUIRED MODULE)
get_target_property(_location SDL2::SDL2-static IMPORTED_LOCATION)
if(NOT _location)
  get_target_property(_location SDL2::SDL2 IMPORTED_LOCATION)
endif()
if(NOT _location MATCHES "^${EXPECTED_SDL2_ROOT}/")
  message(FATAL_ERROR "SDL2 resolved to '${_location}', expected a package under ${EXPECTED_SDL2_ROOT}")
endif()
]=])

function(configure_provider provider expected_root)
  set(_build "${TEST_ROOT}/build-${provider}")
  execute_process(COMMAND "${CMAKE_COMMAND}" -E env --unset=PS3DEV --unset=PSL1GHT
    "PS3DEV=${_sdk}"
    "${CMAKE_COMMAND}" -S "${_src}" -B "${_build}"
    "-DCMAKE_TOOLCHAIN_FILE=${TOOLCHAIN_FILE}"
    "-DMODULE_DIR=${MODULE_DIR}"
    "-DEXPECTED_SDL2_ROOT=${expected_root}"
    "-DPROTEUS_PLATFORM=ps3"
    "-DPROTEUS_WORKSPACE=${_workspace}"
    "-DPROTEUS_SDL2_PROVIDER=${provider}"
    RESULT_VARIABLE _result OUTPUT_VARIABLE _stdout ERROR_VARIABLE _stderr)
  if(NOT _result EQUAL 0)
    message(FATAL_ERROR "PS3 SDL2 provider '${provider}' fixture failed\n${_stdout}\n${_stderr}")
  endif()
endfunction()

configure_provider(auto "${_overlay}")
configure_provider(sdk "${_portlib}")
configure_provider(overlay "${_overlay}")

set(_explicit "${TEST_ROOT}/explicit-sdl2")
file(MAKE_DIRECTORY "${_explicit}/include/SDL2" "${_explicit}/lib/cmake/SDL2")
write_sdl2_fixture("${_explicit}" 2 0 18 explicit-2.0.18)
set(_build_root "${TEST_ROOT}/build-root")
execute_process(COMMAND "${CMAKE_COMMAND}" -E env --unset=PS3DEV --unset=PSL1GHT
  "PS3DEV=${_sdk}"
  "${CMAKE_COMMAND}" -S "${_src}" -B "${_build_root}"
  "-DCMAKE_TOOLCHAIN_FILE=${TOOLCHAIN_FILE}"
  "-DMODULE_DIR=${MODULE_DIR}"
  "-DEXPECTED_SDL2_ROOT=${_explicit}"
  "-DPROTEUS_PLATFORM=ps3"
  "-DPROTEUS_WORKSPACE=${_workspace}"
  "-DPROTEUS_SDL2_PROVIDER=sdk"
  "-DPROTEUS_SDL2_ROOT=${_explicit}"
  RESULT_VARIABLE _root_result OUTPUT_VARIABLE _root_out ERROR_VARIABLE _root_err)
if(NOT _root_result EQUAL 0)
  message(FATAL_ERROR "PS3 SDL2 explicit root fixture failed\n${_root_out}\n${_root_err}")
endif()
