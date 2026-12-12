if(NOT TEST_ROOT OR NOT MODULE_DIR OR NOT TOOLCHAIN_FILE OR NOT CMAKE_C_COMPILER OR NOT CMAKE_CXX_COMPILER)
  message(FATAL_ERROR "TEST_ROOT, MODULE_DIR, TOOLCHAIN_FILE, and C/C++ compilers are required")
endif()
file(REMOVE_RECURSE "${TEST_ROOT}")
set(_sdk "${TEST_ROOT}/sdk")
set(_sdk_build "${TEST_ROOT}/sdk-build")
set(_src "${TEST_ROOT}/src")
set(_build "${TEST_ROOT}/build")
file(MAKE_DIRECTORY "${_sdk}/include/SDL2" "${_sdk}/lib" "${_src}")

# This tiny SDL2-shaped static library lives in the SDK tree so the test checks
# real include propagation and symbol resolution through the Proteus bridge.
file(WRITE "${_sdk}/include/SDL2/SDL.h" [=[
#pragma once
typedef unsigned int Uint32;
typedef struct SDL_Surface SDL_Surface;
typedef struct SDL_Event { unsigned int type; } SDL_Event;
#define SDL_INIT_VIDEO 0x00000020u
#define SDL_INIT_AUDIO 0x00000010u
#define SDL_INIT_GAMECONTROLLER 0x00002000u
#define SDL_QUIT 0x100u
#define SDL_BYTEORDER 1234
#ifdef __cplusplus
extern "C" {
#endif
int SDL_Init(Uint32 flags);
void SDL_Quit(void);
int SDL_PollEvent(SDL_Event *event);
const char *SDL_GetError(void);
#ifdef __cplusplus
}
#endif
]=])
file(WRITE "${_sdk}/sdl2.c" [=[
#include <SDL.h>
int SDL_Init(Uint32 flags) { return flags == 0; }
void SDL_Quit(void) {}
int SDL_PollEvent(SDL_Event *event) { (void)event; return 0; }
const char *SDL_GetError(void) { return "fixture"; }
]=])
foreach(_component image mixer ttf net)
  if(_component STREQUAL "image")
    set(_header SDL_image.h)
  elseif(_component STREQUAL "mixer")
    set(_header SDL_mixer.h)
  elseif(_component STREQUAL "ttf")
    set(_header SDL_ttf.h)
  else()
    set(_header SDL_net.h)
  endif()
  file(WRITE "${_sdk}/include/SDL2/${_header}" "#pragma once\n")
  file(WRITE "${_sdk}/${_component}.c" "int proteus_sdl2_${_component}_fixture(void) { return 0; }\n")
endforeach()
file(WRITE "${_sdk}/CMakeLists.txt" [=[
cmake_minimum_required(VERSION 3.21)
project(SDL2Fixture C)
add_library(SDL2 STATIC sdl2.c)
target_include_directories(SDL2 PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include/SDL2")
set_target_properties(SDL2 PROPERTIES ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/lib")
foreach(component image mixer ttf net)
  add_library(SDL2_${component} STATIC "${component}.c")
  set_target_properties(SDL2_${component} PROPERTIES ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/lib")
endforeach()
]=])
execute_process(COMMAND "${CMAKE_COMMAND}" -S "${_sdk}" -B "${_sdk_build}" "-DCMAKE_C_COMPILER=${CMAKE_C_COMPILER}"
  RESULT_VARIABLE _sdk_configure OUTPUT_VARIABLE _out ERROR_VARIABLE _err)
if(NOT _sdk_configure EQUAL 0)
  message(FATAL_ERROR "SDL2 fixture configure failed\n${_out}\n${_err}")
endif()
execute_process(COMMAND "${CMAKE_COMMAND}" --build "${_sdk_build}"
  RESULT_VARIABLE _sdk_build_result OUTPUT_VARIABLE _out ERROR_VARIABLE _err)
if(NOT _sdk_build_result EQUAL 0)
  message(FATAL_ERROR "SDL2 fixture archive build failed\n${_out}\n${_err}")
endif()

file(WRITE "${TEST_ROOT}/sdk-toolchain.cmake" [=[
set(CMAKE_SYSTEM_NAME Generic)
set(CMAKE_C_COMPILER "${HOST_C_COMPILER}")
set(CMAKE_CXX_COMPILER "${HOST_CXX_COMPILER}")
set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)
]=])
file(WRITE "${_src}/CMakeLists.txt" [=[
cmake_minimum_required(VERSION 3.21)
project(SDL2BridgeProbe C CXX)
list(PREPEND CMAKE_MODULE_PATH "${MODULE_DIR}")
find_package(SDL2 REQUIRED MODULE)
find_package(SDL2_image REQUIRED MODULE)
find_package(SDL2_mixer REQUIRED MODULE)
find_package(SDL2_ttf REQUIRED MODULE)
find_package(SDL2_net REQUIRED MODULE)
get_target_property(_sdl2_location SDL2::SDL2 IMPORTED_LOCATION)
if(NOT _sdl2_location OR NOT _sdl2_location MATCHES "^${EXPECTED_SDL2_ROOT}/")
  message(FATAL_ERROR "SDL2 resolved outside the selected SDK: ${_sdl2_location}")
endif()
foreach(_component_target SDL2_image::SDL2_image SDL2_mixer::SDL2_mixer SDL2_ttf::SDL2_ttf SDL2_net::SDL2_net)
  get_target_property(_component_location ${_component_target} IMPORTED_LOCATION)
  if(NOT _component_location OR NOT _component_location MATCHES "^${EXPECTED_SDL2_ROOT}/")
    message(FATAL_ERROR "${_component_target} resolved outside the selected SDK: ${_component_location}")
  endif()
endforeach()
add_library(proteus-sdl2-bridge STATIC "${BRIDGE_SOURCE}")
target_include_directories(proteus-sdl2-bridge PRIVATE "${BRIDGE_INCLUDE_DIR}")
target_link_libraries(proteus-sdl2-bridge PUBLIC SDL2::SDL2)
add_executable(sdl2_bridge_link main.c)
target_include_directories(sdl2_bridge_link PRIVATE "${BRIDGE_INCLUDE_DIR}")
target_link_libraries(sdl2_bridge_link PRIVATE proteus-sdl2-bridge SDL2::SDL2
  SDL2_image::SDL2_image SDL2_mixer::SDL2_mixer SDL2_ttf::SDL2_ttf SDL2_net::SDL2_net)
]=])
file(WRITE "${_src}/main.c" [=[
#include <proteus/sdl2.h>
int main(void) { int status = proteus_sdl2_init(); proteus_sdl2_shutdown(); return status; }
]=])
execute_process(COMMAND "${CMAKE_COMMAND}" -E env --unset=DEVKITPRO --unset=PS3DEV --unset=PSL1GHT --unset=NXDK
  "${CMAKE_COMMAND}" -S "${_src}" -B "${_build}"
  "-DCMAKE_TOOLCHAIN_FILE=${TOOLCHAIN_FILE}"
  "-DMODULE_DIR=${MODULE_DIR}"
  "-DEXPECTED_SDL2_ROOT=${_sdk}"
  "-DBRIDGE_SOURCE=${BRIDGE_SOURCE}"
  "-DBRIDGE_INCLUDE_DIR=${BRIDGE_INCLUDE_DIR}"
  "-DPROTEUS_PLATFORM=wiiu" "-DPROTEUS_SDK_ROOT=${_sdk}"
  "-DPROTEUS_PORTLIB_ROOT=${_sdk}"
  "-DPROTEUS_SDK_TOOLCHAIN=${TEST_ROOT}/sdk-toolchain.cmake"
  "-DPROTEUS_WORKSPACE=${TEST_ROOT}/workspace"
  "-DHOST_C_COMPILER=${CMAKE_C_COMPILER}"
  "-DHOST_CXX_COMPILER=${CMAKE_CXX_COMPILER}"
  RESULT_VARIABLE _configure_result OUTPUT_VARIABLE _configure_out ERROR_VARIABLE _configure_err)
if(NOT _configure_result EQUAL 0)
  message(FATAL_ERROR "Bridge configure failed\n${_configure_out}\n${_configure_err}")
endif()
execute_process(COMMAND "${CMAKE_COMMAND}" --build "${_build}"
  RESULT_VARIABLE _build_result OUTPUT_VARIABLE _build_out ERROR_VARIABLE _build_err)
if(NOT _build_result EQUAL 0)
  message(FATAL_ERROR "Bridge SDL2 link failed\n${_build_out}\n${_build_err}")
endif()
