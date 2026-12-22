cmake_minimum_required(VERSION 3.21)
project(ProteusEngine VERSION 0.0.23 LANGUAGES C CXX)
if(POLICY CMP0135)
  cmake_policy(SET CMP0135 NEW)
endif()
include(GNUInstallDirs)
include(CMakePackageConfigHelpers)
list(PREPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/../proteus-toolchain/modules")
include("${CMAKE_CURRENT_SOURCE_DIR}/../cmake/EnsureNativeDependencies.cmake")
option(PROTEUS_ENGINE_BUILD_TESTS "Build Proteus Engine tests" ON)
option(PROTEUS_ENGINE_BUILD_EXAMPLES "Build Proteus Engine examples" ON)
option(PROTEUS_ENGINE_BUILD_SDL2_TESTS "Build SDL2 portlib checks (cross builds compile/link only)" OFF)
option(PROTEUS_ENGINE_BUILD_PHYSICS_PROBES "Build optional physics link probes for cross targets" OFF)
set(_proteus_wiiu_input_default OFF)
if(PROTEUS_PLATFORM STREQUAL "wiiu")
  find_path(_proteus_wiiu_vpad_include vpad/input.h
    HINTS "$ENV{WUT_ROOT}/include" "$ENV{DEVKITPRO}/wut/include"
          "$ENV{DEVKITPRO_ROOT}/wut/include" "${PROTEUS_SDK_ROOT}/wut/include"
    NO_DEFAULT_PATH NO_CMAKE_FIND_ROOT_PATH)
  if(_proteus_wiiu_vpad_include)
    set(_proteus_wiiu_input_default ON)
  endif()
endif()
option(PROTEUS_ENGINE_BUILD_WIIU_INPUT "Build the native Wii U VPAD input adapter" ${_proteus_wiiu_input_default})
set(_proteus_ps3_input_default OFF)
if(PROTEUS_PLATFORM STREQUAL "ps3")
  find_path(_proteus_ps3_pad_include io/pad.h
    HINTS "$ENV{PS3DEV}/ppu/include" "$ENV{PSL1GHT}/ppu/include"
          "${PROTEUS_SDK_ROOT}/ppu/include"
    NO_DEFAULT_PATH NO_CMAKE_FIND_ROOT_PATH)
  if(_proteus_ps3_pad_include)
    set(_proteus_ps3_input_default ON)
  endif()
endif()
option(PROTEUS_ENGINE_BUILD_PS3_INPUT "Build the native PSL1GHT cellPad input adapter" ${_proteus_ps3_input_default})
set(_proteus_libogc_input_default OFF)
set(_proteus_wpad_input_default OFF)
if(PROTEUS_PLATFORM MATCHES "^(gamecube|wii)$")
  find_path(_proteus_libogc_input_include ogc/pad.h
    HINTS "$ENV{DEVKITPRO}/libogc/include" "$ENV{DEVKITPRO_ROOT}/libogc/include"
          "${PROTEUS_SDK_ROOT}/libogc/include"
    NO_DEFAULT_PATH NO_CMAKE_FIND_ROOT_PATH)
  if(_proteus_libogc_input_include)
    set(_proteus_libogc_input_default ON)
  endif()
  if(PROTEUS_PLATFORM STREQUAL "wii")
    find_path(_proteus_wpad_input_include wiiuse/wpad.h
      HINTS "$ENV{DEVKITPRO}/libogc/include" "$ENV{DEVKITPRO_ROOT}/libogc/include"
            "${PROTEUS_SDK_ROOT}/libogc/include"
      NO_DEFAULT_PATH NO_CMAKE_FIND_ROOT_PATH)
    if(_proteus_wpad_input_include)
      set(_proteus_wpad_input_default ON)
    endif()
  endif()
endif()
option(PROTEUS_ENGINE_BUILD_LIBOGC_INPUT "Build the native GameCube PAD input adapter" ${_proteus_libogc_input_default})
option(PROTEUS_ENGINE_BUILD_WPAD_INPUT "Build the native Wii WPAD and extension adapter" ${_proteus_wpad_input_default})
if(CMAKE_SYSTEM_NAME STREQUAL "Android")
  set(_proteus_android_input_default ON)
else()
  set(_proteus_android_input_default OFF)
endif()
option(PROTEUS_ENGINE_BUILD_ANDROID_INPUT "Build Android NDK phone sensor input adapter" ${_proteus_android_input_default})
option(PROTEUS_ENGINE_ENABLE_FFMPEG_VIDEO "Build the optional silent FFmpeg-to-SDL video player" OFF)
option(PROTEUS_ENGINE_ENABLE_LUA "Fetch and build the optional Lua scripting runtime" OFF)
option(PROTEUS_ENGINE_ENABLE_BOX2D "Fetch and build the optional Box2D 2D physics adapter" OFF)
option(PROTEUS_ENGINE_ENABLE_BULLET "Fetch and build the optional Bullet 3D physics adapter" OFF)
option(PROTEUS_ENGINE_ENABLE_GLTF "Fetch cgltf and build the glTF 2.0 importer" ON)
option(PROTEUS_ENGINE_ENABLE_SCENE_JSON "Build bounded runtime scene JSON support" ON)
option(PROTEUS_ENGINE_FETCH_JSONCPP "Fetch pinned JsonCpp when no selected target package exists" ON)
option(PROTEUS_ENGINE_ENABLE_OPENGL "Build the optional native OpenGL 3.3 reference renderer" ON)
option(PROTEUS_ENGINE_ENABLE_VULKAN "Build the optional native Vulkan offscreen reference renderer" OFF)
option(PROTEUS_ENGINE_FORCE_LIBPNG_IMAGE "Use the PNG-only image decoder instead of SDL2_image" OFF)
set(PROTEUS_CGLTF_SOURCE_DIR "" CACHE PATH "Existing cgltf checkout (v1.15) for offline Engine builds")
set(PROTEUS_BOX2D_SOURCE_DIR "" CACHE PATH "Existing pinned Box2D 2.4.1 checkout for offline Engine builds")
set(PROTEUS_BULLET_SOURCE_DIR "" CACHE PATH "Existing pinned Bullet 2.88 checkout for offline Engine builds")
set(PROTEUS_JSONCPP_SOURCE_DIR "" CACHE PATH "Existing JsonCpp 1.9.6 checkout to build into the Engine when no SDK package exists")
set(PROTEUS_JSONCPP_GIT_COMMIT "89e2973c754a9c02a49974d839779b151e95afd6" CACHE STRING
  "Pinned JsonCpp 1.9.6 commit used by Engine scene JSON")
set(PROTEUS_ENGINE_IMGUI_SOURCE "" CACHE PATH "Reviewed Dear ImGui v1.91.9b source for target-side SDL2 support")
option(PROTEUS_ENGINE_BUILD_NATIVE_CLEAR "Build the native GX, GX2, or RSX color-clear adapter" OFF)
option(PROTEUS_ENGINE_BUILD_GX_2D "Build the GX fixed-function colored 2D triangle adapter" OFF)
option(PROTEUS_ENGINE_BUILD_GX_3D "Build the GX fixed-function colored 3D triangle adapter" OFF)
option(PROTEUS_ENGINE_BUILD_GX2_RENDERER "Build the experimental native GX2 geometry renderer" OFF)
option(PROTEUS_ENGINE_BUILD_RSX_RENDERER "Build the experimental native PS3 RSX geometry renderer" OFF)
option(PROTEUS_ENGINE_BUILD_GX2_SHADER_ASSETS
  "Compile the reference GX2 GLSL shader pairs with a host CafeGLSL compiler" OFF)
set(PROTEUS_GX2_GLSL_COMPILER "" CACHE FILEPATH
  "Absolute path to a host CafeGLSL glslcompiler executable")
set(PROTEUS_RSX_CGCOMP "" CACHE FILEPATH "Absolute path to PSL1GHT's host cgcomp shader compiler")
set(PROTEUS_RSX_BIN2S "" CACHE FILEPATH "Absolute path to PSL1GHT's host bin2s data embedder")
function(proteus_engine_library target)
  add_library(${target} STATIC ${ARGN})
  add_library(Proteus::${target} ALIAS ${target})
  set_target_properties(${target} PROPERTIES EXPORT_NAME ${target} OUTPUT_NAME ${target})
  target_include_directories(${target} PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>)
  install(TARGETS ${target} EXPORT ProteusEngineTargets ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR})
endfunction()
set(PROTEUS_ENGINE_HAS_LUA OFF)
set(PROTEUS_ENGINE_HAS_BOX2D OFF)
set(PROTEUS_ENGINE_HAS_BULLET OFF)
set(PROTEUS_ENGINE_HAS_OPENGL OFF)
set(PROTEUS_ENGINE_HAS_VULKAN OFF)
if(PROTEUS_ENGINE_ENABLE_BOX2D)
  include(FetchContent)
  if(NOT FETCHCONTENT_BASE_DIR)
    set(FETCHCONTENT_BASE_DIR "${CMAKE_BINARY_DIR}/_deps" CACHE PATH
      "Proteus Engine dependency source/build cache")
  endif()
  set(BOX2D_BUILD_UNIT_TESTS OFF CACHE BOOL "" FORCE)
  set(BOX2D_BUILD_TESTBED OFF CACHE BOOL "" FORCE)
  set(BOX2D_BUILD_DOCS OFF CACHE BOOL "" FORCE)
  if(PROTEUS_BOX2D_SOURCE_DIR)
    if(NOT EXISTS "${PROTEUS_BOX2D_SOURCE_DIR}/CMakeLists.txt")
      message(FATAL_ERROR "PROTEUS_BOX2D_SOURCE_DIR must point to Box2D 2.4.1")
    endif()
    FetchContent_Declare(proteus_box2d SOURCE_DIR "${PROTEUS_BOX2D_SOURCE_DIR}")
  else()
    FetchContent_Declare(proteus_box2d
      GIT_REPOSITORY https://github.com/erincatto/box2d.git
      GIT_TAG 9ebbbcd960ad424e03e5de6e66a40764c16f51bc)
  endif()
  FetchContent_MakeAvailable(proteus_box2d)
  set(_proteus_box2d_source "${proteus_box2d_SOURCE_DIR}")
  if(NOT TARGET box2d)
    message(FATAL_ERROR "Pinned Box2D source did not define the expected box2d target")
  endif()
  if(NOT TARGET box2d::box2d)
    add_library(box2d::box2d ALIAS box2d)
  endif()
  proteus_engine_library(proteus-physics2d-box2d src/physics/box2d_world.cpp)
  target_compile_features(proteus-physics2d-box2d PUBLIC cxx_std_17)
  target_link_libraries(proteus-physics2d-box2d PRIVATE box2d::box2d)
  set(PROTEUS_ENGINE_HAS_BOX2D ON)
  if(EXISTS "${_proteus_box2d_source}/LICENSE")
    install(FILES "${_proteus_box2d_source}/LICENSE"
      DESTINATION "${CMAKE_INSTALL_DATADIR}/licenses/ProteusEngine"
      RENAME Box2D-LICENSE)
  endif()
  message(STATUS "Proteus Engine: optional Box2D 2.4.1 2D physics enabled")
endif()
if(PROTEUS_ENGINE_ENABLE_BULLET)
  include(FetchContent)
  if(NOT FETCHCONTENT_BASE_DIR)
    set(FETCHCONTENT_BASE_DIR "${CMAKE_BINARY_DIR}/_deps" CACHE PATH
      "Proteus Engine dependency source/build cache")
  endif()
  set(BUILD_BULLET3 OFF CACHE BOOL "" FORCE)
  set(BUILD_CPU_DEMOS OFF CACHE BOOL "" FORCE)
  set(BUILD_BULLET2_DEMOS OFF CACHE BOOL "" FORCE)
  set(BUILD_EXTRAS OFF CACHE BOOL "" FORCE)
  set(BUILD_UNIT_TESTS OFF CACHE BOOL "" FORCE)
  set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
  set(INSTALL_LIBS OFF CACHE BOOL "" FORCE)
  set(INSTALL_CMAKE_FILES OFF CACHE BOOL "" FORCE)
  set(USE_SOFT_BODY_MULTI_BODY_DYNAMICS_WORLD OFF CACHE BOOL "" FORCE)
  if(PROTEUS_BULLET_SOURCE_DIR)
    if(NOT EXISTS "${PROTEUS_BULLET_SOURCE_DIR}/CMakeLists.txt" OR
       NOT EXISTS "${PROTEUS_BULLET_SOURCE_DIR}/LICENSE.txt")
      message(FATAL_ERROR "PROTEUS_BULLET_SOURCE_DIR must point to pinned Bullet 2.88 sources")
    endif()
    FetchContent_Declare(proteus_bullet SOURCE_DIR "${PROTEUS_BULLET_SOURCE_DIR}")
  else()
    FetchContent_Declare(proteus_bullet
      GIT_REPOSITORY https://github.com/bulletphysics/bullet3.git
      GIT_TAG 126b6762200b1a9ec8df39b8fd53cb2ad62fb146
      GIT_SHALLOW FALSE)
  endif()
  FetchContent_MakeAvailable(proteus_bullet)
  foreach(_bullet_target BulletDynamics BulletCollision LinearMath)
    if(NOT TARGET ${_bullet_target})
      message(FATAL_ERROR "Pinned Bullet source did not define ${_bullet_target}")
    endif()
    set_target_properties(${_bullet_target} PROPERTIES
      INTERFACE_INCLUDE_DIRECTORIES
        "$<BUILD_INTERFACE:${proteus_bullet_SOURCE_DIR}/src>")
    if(PROTEUS_PLATFORM STREQUAL "ps3")
      target_include_directories(${_bullet_target} PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/compat/ps3")
    endif()
    install(TARGETS ${_bullet_target} EXPORT ProteusEngineTargets
      ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR})
  endforeach()
  foreach(_unused_bullet_target Bullet3Common BulletInverseDynamics BulletSoftBody)
    if(TARGET ${_unused_bullet_target})
      set_property(TARGET ${_unused_bullet_target} PROPERTY EXCLUDE_FROM_ALL TRUE)
    endif()
  endforeach()
  proteus_engine_library(proteus-physics3d-bullet src/physics/bullet_world.cpp)
  target_compile_features(proteus-physics3d-bullet PUBLIC cxx_std_17)
  target_include_directories(proteus-physics3d-bullet PRIVATE
    "${proteus_bullet_SOURCE_DIR}/src")
  if(PROTEUS_PLATFORM STREQUAL "ps3")
    target_include_directories(proteus-physics3d-bullet PRIVATE
      "${CMAKE_CURRENT_SOURCE_DIR}/compat/ps3")
  endif()
  target_link_libraries(proteus-physics3d-bullet PRIVATE
    BulletDynamics BulletCollision LinearMath)
  set(PROTEUS_ENGINE_HAS_BULLET ON)
  install(FILES "${proteus_bullet_SOURCE_DIR}/LICENSE.txt"
    DESTINATION "${CMAKE_INSTALL_DATADIR}/licenses/ProteusEngine"
    RENAME Bullet-LICENSE.txt)
  message(STATUS "Proteus Engine: optional Bullet 2.88 3D physics enabled")
endif()
if(PROTEUS_ENGINE_ENABLE_LUA)
  include(FetchContent)
  if(NOT FETCHCONTENT_BASE_DIR)
    set(FETCHCONTENT_BASE_DIR "${CMAKE_BINARY_DIR}/_deps" CACHE PATH
      "Proteus Engine dependency source/build cache")
  endif()
  FetchContent_Declare(proteus_lua
    URL https://www.lua.org/ftp/lua-5.4.9.tar.gz
    URL_HASH SHA256=2335b6c582a52654f94612bf10d2f4672805d05329aa6568b1d8cd9e5c6fb8e6)
  FetchContent_GetProperties(proteus_lua)
  if(NOT proteus_lua_POPULATED)
    FetchContent_Populate(proteus_lua)
  endif()
  file(GLOB lua_sources CONFIGURE_DEPENDS "${proteus_lua_SOURCE_DIR}/src/*.c")
  list(REMOVE_ITEM lua_sources
    "${proteus_lua_SOURCE_DIR}/src/lua.c"
    "${proteus_lua_SOURCE_DIR}/src/luac.c"
    "${proteus_lua_SOURCE_DIR}/src/ltests.c"
    "${proteus_lua_SOURCE_DIR}/src/onelua.c")
  if(NOT lua_sources)
    message(FATAL_ERROR "Lua source archive did not provide the expected src/*.c library files")
  endif()
  add_library(proteus-lua STATIC ${lua_sources})
  add_library(Proteus::proteus-lua ALIAS proteus-lua)
  set_target_properties(proteus-lua PROPERTIES EXPORT_NAME proteus-lua OUTPUT_NAME lua)
  target_compile_features(proteus-lua PUBLIC c_std_99)
  # devkitPPC's C++ limits headers hide LLONG_MAX without this feature macro.
  target_compile_definitions(proteus-lua PUBLIC __STDC_LIMIT_MACROS)
  if(NOT WIN32)
    target_link_libraries(proteus-lua PUBLIC m)
  endif()
  target_include_directories(proteus-lua PUBLIC
    $<BUILD_INTERFACE:${proteus_lua_SOURCE_DIR}/src>
    $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}/lua>)
  if(PROTEUS_PLATFORM STREQUAL "ps3" OR PROTEUS_PLATFORM STREQUAL "xbox")
    # PS3 GCC needs the C89 integer selection for LLONG_MAX. On nxdk, C89 mode
    # also disables unavailable Windows popen/_fseeki64 assumptions and keeps
    # the Lua integer ABI consistent between the library and its consumers.
    target_compile_definitions(proteus-lua PUBLIC LUA_USE_C89)
  endif()
  install(TARGETS proteus-lua EXPORT ProteusEngineTargets ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR})
  install(FILES
    "${proteus_lua_SOURCE_DIR}/src/lua.h"
    "${proteus_lua_SOURCE_DIR}/src/luaconf.h"
    "${proteus_lua_SOURCE_DIR}/src/lauxlib.h"
    "${proteus_lua_SOURCE_DIR}/src/lualib.h"
    "${proteus_lua_SOURCE_DIR}/src/lua.hpp"
    DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}/lua")
  set(PROTEUS_ENGINE_HAS_LUA ON)
  message(STATUS "Proteus Engine: Lua 5.4.9 enabled from ${proteus_lua_SOURCE_DIR}")
endif()
if(NOT CMAKE_CROSSCOMPILING)
  proteus_ensure_native_dependencies()
  set(PROTEUS_ENGINE_SDL_ORIGIN "fetched host prefix ${PROTEUS_NATIVE_DEPS_PREFIX}")
else()
  set(PROTEUS_ENGINE_SDL_ORIGIN "platform SDL2 fork")
endif()
message(STATUS "Proteus Engine SDL: ${PROTEUS_ENGINE_SDL_ORIGIN}")

proteus_engine_library(proteus-engine src/core/core.cpp)
target_compile_features(proteus-engine PUBLIC cxx_std_17)
target_compile_definitions(proteus-engine PRIVATE PROTEUS_ENGINE_VERSION="${PROJECT_VERSION}")
proteus_engine_library(proteus-input src/input/action_map.cpp)
target_compile_features(proteus-input PUBLIC cxx_std_17)
if(PROTEUS_ENGINE_BUILD_ANDROID_INPUT)
  if(NOT CMAKE_SYSTEM_NAME STREQUAL "Android")
    message(FATAL_ERROR "PROTEUS_ENGINE_BUILD_ANDROID_INPUT requires an Android NDK toolchain")
  endif()
  proteus_engine_library(proteus-input-android src/input/android_sensor.cpp)
  target_compile_features(proteus-input-android PUBLIC cxx_std_17)
  target_link_libraries(proteus-input-android PUBLIC proteus-input android)
endif()
if(PROTEUS_ENGINE_BUILD_WIIU_INPUT)
  if(NOT PROTEUS_PLATFORM STREQUAL "wiiu")
    message(FATAL_ERROR "PROTEUS_ENGINE_BUILD_WIIU_INPUT requires the Wii U Proteus toolchain")
  endif()
  if(NOT _proteus_wiiu_vpad_include)
    find_path(_proteus_wiiu_vpad_include vpad/input.h
      HINTS "$ENV{WUT_ROOT}/include" "$ENV{DEVKITPRO}/wut/include"
            "$ENV{DEVKITPRO_ROOT}/wut/include" "${PROTEUS_SDK_ROOT}/wut/include"
      NO_DEFAULT_PATH NO_CMAKE_FIND_ROOT_PATH REQUIRED)
  endif()
  proteus_engine_library(proteus-input-wiiu src/input/wiiu_vpad.cpp)
  target_compile_features(proteus-input-wiiu PUBLIC cxx_std_17)
  target_include_directories(proteus-input-wiiu PRIVATE "${_proteus_wiiu_vpad_include}")
  target_link_libraries(proteus-input-wiiu PUBLIC wut)
  add_executable(proteus_wiiu_input_link_probe tests/wiiu_input_link_probe.c)
  target_compile_features(proteus_wiiu_input_link_probe PRIVATE c_std_99)
  target_link_libraries(proteus_wiiu_input_link_probe PRIVATE proteus-input-wiiu)
  message(STATUS "Proteus Engine: native Wii U VPAD input enabled")
endif()
if(PROTEUS_ENGINE_BUILD_PS3_INPUT)
  if(NOT PROTEUS_PLATFORM STREQUAL "ps3")
    message(FATAL_ERROR "PROTEUS_ENGINE_BUILD_PS3_INPUT requires the PS3 Proteus toolchain")
  endif()
  if(NOT _proteus_ps3_pad_include)
    find_path(_proteus_ps3_pad_include io/pad.h
      HINTS "$ENV{PS3DEV}/ppu/include" "$ENV{PSL1GHT}/ppu/include"
            "${PROTEUS_SDK_ROOT}/ppu/include"
      NO_DEFAULT_PATH NO_CMAKE_FIND_ROOT_PATH REQUIRED)
  endif()
  proteus_engine_library(proteus-input-ps3 src/input/ps3_cellpad.cpp)
  target_compile_features(proteus-input-ps3 PUBLIC cxx_std_17)
  target_include_directories(proteus-input-ps3 PRIVATE "${_proteus_ps3_pad_include}")
  target_link_libraries(proteus-input-ps3 PUBLIC io)
  add_executable(proteus_ps3_input_link_probe tests/ps3_input_link_probe.c)
  target_compile_features(proteus_ps3_input_link_probe PRIVATE c_std_99)
  target_link_libraries(proteus_ps3_input_link_probe PRIVATE proteus-input-ps3)
  message(STATUS "Proteus Engine: native PS3 cellPad input enabled")
endif()
if(PROTEUS_ENGINE_BUILD_LIBOGC_INPUT)
  if(NOT PROTEUS_PLATFORM MATCHES "^(gamecube|wii)$")
    message(FATAL_ERROR "PROTEUS_ENGINE_BUILD_LIBOGC_INPUT requires GameCube or Wii")
  endif()
  if(NOT _proteus_libogc_input_include)
    find_path(_proteus_libogc_input_include ogc/pad.h
      HINTS "$ENV{DEVKITPRO}/libogc/include" "$ENV{DEVKITPRO_ROOT}/libogc/include"
            "${PROTEUS_SDK_ROOT}/libogc/include"
      NO_DEFAULT_PATH NO_CMAKE_FIND_ROOT_PATH REQUIRED)
  endif()
  proteus_engine_library(proteus-input-pad src/input/libogc_pad.cpp)
  target_compile_features(proteus-input-pad PUBLIC cxx_std_17)
  target_include_directories(proteus-input-pad PRIVATE "${_proteus_libogc_input_include}")
  target_link_libraries(proteus-input-pad PUBLIC ogc)
  add_executable(proteus_libogc_pad_link_probe tests/libogc_pad_link_probe.c)
  target_compile_features(proteus_libogc_pad_link_probe PRIVATE c_std_99)
  target_link_libraries(proteus_libogc_pad_link_probe PRIVATE proteus-input-pad)
  message(STATUS "Proteus Engine: native libogc PAD input enabled")
endif()
if(PROTEUS_ENGINE_BUILD_WPAD_INPUT)
  if(NOT PROTEUS_PLATFORM STREQUAL "wii")
    message(FATAL_ERROR "PROTEUS_ENGINE_BUILD_WPAD_INPUT requires the Wii Proteus toolchain")
  endif()
  if(NOT _proteus_wpad_input_include)
    find_path(_proteus_wpad_input_include wiiuse/wpad.h
      HINTS "$ENV{DEVKITPRO}/libogc/include" "$ENV{DEVKITPRO_ROOT}/libogc/include"
            "${PROTEUS_SDK_ROOT}/libogc/include"
      NO_DEFAULT_PATH NO_CMAKE_FIND_ROOT_PATH REQUIRED)
  endif()
  proteus_engine_library(proteus-input-wpad src/input/libogc_wpad.cpp)
  target_compile_features(proteus-input-wpad PUBLIC cxx_std_17)
  target_include_directories(proteus-input-wpad PRIVATE "${_proteus_wpad_input_include}")
  target_link_libraries(proteus-input-wpad PUBLIC ogc)
  add_executable(proteus_libogc_wpad_link_probe tests/libogc_wpad_link_probe.c)
  target_compile_features(proteus_libogc_wpad_link_probe PRIVATE c_std_99)
  target_link_libraries(proteus_libogc_wpad_link_probe PRIVATE proteus-input-wpad)
  message(STATUS "Proteus Engine: native Wii WPAD input enabled")
endif()
proteus_engine_library(proteus-scene src/scene/scene.cpp src/input/wiiu_scene.cpp)
target_compile_features(proteus-scene PUBLIC cxx_std_17)
target_link_libraries(proteus-scene PUBLIC proteus-engine proteus-input)
if(TARGET proteus-physics2d-box2d)
  proteus_engine_library(proteus-physics2d-scene src/physics/scene_physics2d.cpp)
  target_compile_features(proteus-physics2d-scene PUBLIC cxx_std_17)
  target_link_libraries(proteus-physics2d-scene PUBLIC
    proteus-scene proteus-physics2d-box2d)
endif()
if(TARGET proteus-physics3d-bullet)
  proteus_engine_library(proteus-physics3d-scene src/physics/scene_physics3d.cpp)
  target_compile_features(proteus-physics3d-scene PUBLIC cxx_std_17)
  target_link_libraries(proteus-physics3d-scene PUBLIC
    proteus-scene proteus-physics3d-bullet)
endif()

set(PROTEUS_ENGINE_HAS_SCENE_JSON OFF)
set(PROTEUS_ENGINE_SCENE_JSON_EXTERNAL_JSONCPP OFF)
if(PROTEUS_ENGINE_ENABLE_SCENE_JSON AND NOT CMAKE_CROSSCOMPILING)
  find_package(jsoncpp CONFIG QUIET NO_DEFAULT_PATH PATHS "${PROTEUS_NATIVE_DEPS_PREFIX}")
elseif(PROTEUS_ENGINE_ENABLE_SCENE_JSON)
  find_package(jsoncpp CONFIG QUIET)
endif()
if(PROTEUS_ENGINE_ENABLE_SCENE_JSON AND TARGET JsonCpp::JsonCpp)
  proteus_engine_library(proteus-scene-json src/scene/json_loader.cpp)
  target_compile_features(proteus-scene-json PUBLIC cxx_std_17)
  target_link_libraries(proteus-scene-json PUBLIC proteus-scene PRIVATE JsonCpp::JsonCpp)
  set(PROTEUS_ENGINE_SCENE_JSON_EXTERNAL_JSONCPP ON)
  set(PROTEUS_ENGINE_HAS_SCENE_JSON ON)
  message(STATUS "Proteus Engine: bounded runtime scene JSON enabled with JsonCpp")
elseif(PROTEUS_ENGINE_ENABLE_SCENE_JSON)
  set(_proteus_jsoncpp_source "${PROTEUS_JSONCPP_SOURCE_DIR}")
  if(NOT _proteus_jsoncpp_source AND PROTEUS_ENGINE_FETCH_JSONCPP)
    include(FetchContent)
    if(NOT FETCHCONTENT_BASE_DIR)
      set(FETCHCONTENT_BASE_DIR "${CMAKE_BINARY_DIR}/_deps" CACHE PATH
        "Proteus Engine dependency source/build cache")
    endif()
    FetchContent_Declare(proteus_jsoncpp
      GIT_REPOSITORY https://github.com/open-source-parsers/jsoncpp.git
      GIT_TAG "${PROTEUS_JSONCPP_GIT_COMMIT}"
      GIT_SHALLOW FALSE)
    FetchContent_GetProperties(proteus_jsoncpp)
    if(NOT proteus_jsoncpp_POPULATED)
      FetchContent_Populate(proteus_jsoncpp)
    endif()
    set(_proteus_jsoncpp_source "${proteus_jsoncpp_SOURCE_DIR}")
  endif()
  if(NOT _proteus_jsoncpp_source)
    message(STATUS "Proteus Engine: runtime scene JSON unavailable; install target JsonCpp or enable PROTEUS_ENGINE_FETCH_JSONCPP")
  else()
  foreach(_source src/lib_json/json_reader.cpp src/lib_json/json_value.cpp src/lib_json/json_writer.cpp)
    if(NOT EXISTS "${_proteus_jsoncpp_source}/${_source}")
      message(FATAL_ERROR "JsonCpp source must be a complete 1.9.6 checkout")
    endif()
  endforeach()
  if(NOT EXISTS "${_proteus_jsoncpp_source}/include/json/json.h" OR
     NOT EXISTS "${_proteus_jsoncpp_source}/include/json/version.h")
    message(FATAL_ERROR "JsonCpp source has no complete public headers")
  endif()
  file(STRINGS "${_proteus_jsoncpp_source}/include/json/version.h" _proteus_jsoncpp_version_line
    REGEX "^#define JSONCPP_VERSION_STRING \"[0-9]+\\.[0-9]+\\.[0-9]+\"")
  if(NOT _proteus_jsoncpp_version_line STREQUAL "#define JSONCPP_VERSION_STRING \"1.9.6\"")
    message(FATAL_ERROR "JsonCpp source must be the pinned 1.9.6 release")
  endif()
  proteus_engine_library(proteus-scene-json
    src/scene/json_loader.cpp
    "${_proteus_jsoncpp_source}/src/lib_json/json_reader.cpp"
    "${_proteus_jsoncpp_source}/src/lib_json/json_value.cpp"
    "${_proteus_jsoncpp_source}/src/lib_json/json_writer.cpp")
  target_compile_features(proteus-scene-json PUBLIC cxx_std_17)
  target_include_directories(proteus-scene-json PRIVATE "${_proteus_jsoncpp_source}/include")
  target_link_libraries(proteus-scene-json PUBLIC proteus-scene)
  if(PROTEUS_PLATFORM STREQUAL "xbox")
    # NXDK does not ship a C++ exception runtime. JsonCpp supports an explicit
    # no-exception mode; propagate it so consumers see the same public config.
    target_compile_definitions(proteus-scene-json PUBLIC JSON_USE_EXCEPTION=0)
  endif()
  if(PROTEUS_PLATFORM STREQUAL "ps3")
    # PS3Dev GCC 7.2's libstdc++ omits std::snprintf; JsonCpp expects it.
    set(_proteus_jsoncpp_sources
      "${_proteus_jsoncpp_source}/src/lib_json/json_reader.cpp"
      "${_proteus_jsoncpp_source}/src/lib_json/json_value.cpp"
      "${_proteus_jsoncpp_source}/src/lib_json/json_writer.cpp")
    set_source_files_properties(${_proteus_jsoncpp_sources} PROPERTIES
      COMPILE_OPTIONS "-include;${CMAKE_CURRENT_SOURCE_DIR}/src/scene/jsoncpp_ps3_compat.hpp")
  endif()
  install(FILES "${_proteus_jsoncpp_source}/LICENSE"
    DESTINATION "${CMAKE_INSTALL_DATADIR}/licenses/ProteusEngine" RENAME JsonCpp-LICENSE)
  set(PROTEUS_ENGINE_HAS_SCENE_JSON ON)
  message(STATUS "Proteus Engine: bounded runtime scene JSON enabled from JsonCpp 1.9.6 at ${_proteus_jsoncpp_source}")
  endif()
endif()
if(TARGET proteus-scene-json AND TARGET proteus-physics3d-scene)
  target_link_libraries(proteus-scene-json PRIVATE proteus-physics3d-scene)
  target_compile_definitions(proteus-scene-json PRIVATE PROTEUS_SCENE_JSON_HAS_PHYSICS3D=1)
endif()
if(TARGET proteus-scene-json AND TARGET proteus-physics2d-scene)
  target_link_libraries(proteus-scene-json PRIVATE proteus-physics2d-scene)
  target_compile_definitions(proteus-scene-json PRIVATE PROTEUS_SCENE_JSON_HAS_PHYSICS2D=1)
endif()

if(PROTEUS_ENGINE_ENABLE_GLTF)
  if(PROTEUS_CGLTF_SOURCE_DIR)
    set(_proteus_cgltf_source "${PROTEUS_CGLTF_SOURCE_DIR}")
    if(NOT EXISTS "${_proteus_cgltf_source}/cgltf.h")
      message(FATAL_ERROR "PROTEUS_CGLTF_SOURCE_DIR must contain cgltf.h")
    endif()
  else()
    include(ExternalProject)
    if(NOT FETCHCONTENT_BASE_DIR)
      set(FETCHCONTENT_BASE_DIR "${CMAKE_BINARY_DIR}/_deps" CACHE PATH
        "Proteus Engine dependency source/build cache")
    endif()
    set(_proteus_cgltf_source "${FETCHCONTENT_BASE_DIR}/proteus_cgltf-src")
    ExternalProject_Add(proteus_cgltf_source
      PREFIX "${FETCHCONTENT_BASE_DIR}/proteus_cgltf-build"
      SOURCE_DIR "${_proteus_cgltf_source}"
      GIT_REPOSITORY https://github.com/jkuhlmann/cgltf.git
      GIT_TAG 360db1a95480fe102ae9c69b27c5d101167ff5ba
      GIT_SHALLOW FALSE
      GIT_PROGRESS TRUE
      UPDATE_COMMAND ""
      CONFIGURE_COMMAND ""
      BUILD_COMMAND ""
      INSTALL_COMMAND ""
      LOG_DOWNLOAD TRUE)
    add_custom_target(proteus-cgltf-fetch DEPENDS proteus_cgltf_source)
  endif()
  proteus_engine_library(proteus-gltf src/gltf/gltf_import.cpp)
  target_compile_features(proteus-gltf PUBLIC cxx_std_17)
  target_include_directories(proteus-gltf PRIVATE "${_proteus_cgltf_source}")
  target_link_libraries(proteus-gltf PUBLIC proteus-engine)
  if(TARGET proteus-cgltf-fetch)
    add_dependencies(proteus-gltf proteus-cgltf-fetch)
  endif()
  install(FILES "${_proteus_cgltf_source}/LICENSE" DESTINATION ${CMAKE_INSTALL_DATADIR}/licenses/ProteusEngine RENAME cgltf-LICENSE)
  message(STATUS "Proteus Engine glTF: cgltf 1.15 enabled from ${_proteus_cgltf_source}")
endif()

if(NOT CMAKE_CROSSCOMPILING)
  set(SDL2_DIR "${PROTEUS_NATIVE_DEPS_PREFIX}/lib/cmake/SDL2" CACHE PATH "Fetched SDL2 config" FORCE)
  set(SDL2_image_DIR "${PROTEUS_NATIVE_DEPS_PREFIX}/lib/cmake/SDL2_image" CACHE PATH "Fetched SDL2_image config" FORCE)
  set(SDL2_mixer_DIR "${PROTEUS_NATIVE_DEPS_PREFIX}/lib/cmake/SDL2_mixer" CACHE PATH "Fetched SDL2_mixer config" FORCE)
  set(SDL2_ttf_DIR "${PROTEUS_NATIVE_DEPS_PREFIX}/lib/cmake/SDL2_ttf" CACHE PATH "Fetched SDL2_ttf config" FORCE)
  set(SDL2_net_DIR "${PROTEUS_NATIVE_DEPS_PREFIX}/lib/cmake/SDL2_net" CACHE PATH "Fetched SDL2_net config" FORCE)
  find_package(SDL2 REQUIRED CONFIG NO_DEFAULT_PATH PATHS "${PROTEUS_NATIVE_DEPS_PREFIX}")
  set(SDL2_TARGET SDL2::SDL2)
else()
  find_package(SDL2 QUIET MODULE)
endif()
if(NOT SDL2_FOUND AND NOT TARGET SDL2::SDL2 AND NOT TARGET SDL2::SDL2-static)
  message(STATUS "Proteus Engine: SDL2 unavailable; support libraries skipped")
endif()
if(TARGET SDL2::SDL2-static AND NOT TARGET SDL2::SDL2)
  add_library(SDL2::SDL2 ALIAS SDL2::SDL2-static)
endif()
set(PROTEUS_ENGINE_HAS_SDL2 OFF)
if(TARGET SDL2::SDL2 OR TARGET SDL2::SDL2-static)
  set(PROTEUS_ENGINE_HAS_SDL2 ON)
  if(TARGET proteus-gltf)
    target_compile_definitions(proteus-gltf PRIVATE PROTEUS_GLTF_SDL2_IO=1)
    target_link_libraries(proteus-gltf PRIVATE ${SDL2_TARGET})
  endif()
  proteus_engine_library(proteus-sdl2-compat src/compat/sdl2_compat.c)
  target_link_libraries(proteus-sdl2-compat PRIVATE ${SDL2_TARGET})
  proteus_engine_library(proteus-sdl2 src/sdl2/backend.cpp src/sdl2/renderer.cpp)
  target_compile_features(proteus-sdl2 PUBLIC cxx_std_17)
  target_link_libraries(proteus-sdl2 PUBLIC proteus-engine PRIVATE ${SDL2_TARGET} proteus-sdl2-compat)
  proteus_engine_library(proteus-filesystem-sdl2 src/filesystem/sdl2_file.cpp)
  target_compile_features(proteus-filesystem-sdl2 PUBLIC cxx_std_17)
  target_link_libraries(proteus-filesystem-sdl2 PRIVATE ${SDL2_TARGET})
  proteus_engine_library(proteus-threading-sdl2 src/threading/sdl2_threading.cpp)
  target_compile_features(proteus-threading-sdl2 PUBLIC cxx_std_17)
  target_link_libraries(proteus-threading-sdl2 PRIVATE ${SDL2_TARGET})
  proteus_engine_library(proteus-gfx-sdl2 src/gfx/sdl2_renderer.cpp)
  target_compile_features(proteus-gfx-sdl2 PUBLIC cxx_std_17)
  target_link_libraries(proteus-gfx-sdl2 PUBLIC ${SDL2_TARGET})
  proteus_engine_library(proteus-gfx src/gfx/facade_sdl2.cpp)
  target_compile_features(proteus-gfx PUBLIC cxx_std_17)
  target_link_libraries(proteus-gfx PUBLIC proteus-gfx-sdl2 ${SDL2_TARGET})
  proteus_engine_library(proteus-raylib-sdl2 src/raylib/raylib_sdl2.cpp)
  target_link_libraries(proteus-raylib-sdl2 PRIVATE proteus-sdl2 ${SDL2_TARGET} proteus-sdl2-compat)
endif()

if(PROTEUS_ENGINE_ENABLE_OPENGL AND NOT CMAKE_CROSSCOMPILING AND PROTEUS_ENGINE_HAS_SDL2)
  find_package(OpenGL QUIET)
  if(OpenGL_FOUND AND TARGET OpenGL::GL)
    proteus_engine_library(proteus-gfx-opengl src/gfx/opengl_renderer.cpp)
    target_compile_features(proteus-gfx-opengl PUBLIC cxx_std_17)
    target_link_libraries(proteus-gfx-opengl PRIVATE ${SDL2_TARGET} OpenGL::GL)
    target_compile_definitions(proteus-gfx PRIVATE PROTEUS_GFX_FACADE_OPENGL=1)
    target_link_libraries(proteus-gfx PUBLIC proteus-gfx-opengl)
    set(PROTEUS_ENGINE_HAS_OPENGL ON)
    message(STATUS "Proteus Engine: OpenGL 3.3 reference renderer enabled")
  else()
    message(STATUS "Proteus Engine: OpenGL development library unavailable; reference renderer skipped")
  endif()
endif()

if(PROTEUS_ENGINE_ENABLE_VULKAN AND NOT CMAKE_CROSSCOMPILING)
  find_package(Vulkan QUIET)
  if(Vulkan_FOUND)
    find_program(PROTEUS_GLSLANG_VALIDATOR NAMES glslangValidator
      NO_CMAKE_FIND_ROOT_PATH)
    if(PROTEUS_GLSLANG_VALIDATOR)
      set(vulkan_shader_dir "${CMAKE_CURRENT_BINARY_DIR}/vulkan")
      set(vulkan_vertex_spv "${vulkan_shader_dir}/color.vert.spv")
      set(vulkan_fragment_spv "${vulkan_shader_dir}/color.frag.spv")
      set(vulkan_shader_header "${vulkan_shader_dir}/proteus_vulkan_shaders.hpp")
      add_custom_command(OUTPUT "${vulkan_vertex_spv}" "${vulkan_fragment_spv}"
          "${vulkan_shader_header}"
        COMMAND "${CMAKE_COMMAND}" -E make_directory "${vulkan_shader_dir}"
        COMMAND "${PROTEUS_GLSLANG_VALIDATOR}" --target-env vulkan1.0 -V -S vert
          "${CMAKE_CURRENT_SOURCE_DIR}/shaders/vulkan/color.vert" -o "${vulkan_vertex_spv}"
        COMMAND "${PROTEUS_GLSLANG_VALIDATOR}" --target-env vulkan1.0 -V -S frag
          "${CMAKE_CURRENT_SOURCE_DIR}/shaders/vulkan/color.frag" -o "${vulkan_fragment_spv}"
        COMMAND "${CMAKE_COMMAND}"
          "-DVULKAN_VERTEX_SPV=${vulkan_vertex_spv}"
          "-DVULKAN_FRAGMENT_SPV=${vulkan_fragment_spv}"
          "-DVULKAN_HEADER_OUTPUT=${vulkan_shader_header}"
          -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/EmbedVulkanShaders.cmake"
        DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/shaders/vulkan/color.vert"
          "${CMAKE_CURRENT_SOURCE_DIR}/shaders/vulkan/color.frag"
          "${CMAKE_CURRENT_SOURCE_DIR}/cmake/EmbedVulkanShaders.cmake"
          "${PROTEUS_GLSLANG_VALIDATOR}"
        COMMENT "Compiling and embedding Proteus Vulkan reference shaders"
        VERBATIM)
      set_source_files_properties("${vulkan_shader_header}" PROPERTIES GENERATED TRUE)
      proteus_engine_library(proteus-gfx-vulkan src/gfx/vulkan_renderer.cpp
        "${vulkan_shader_header}")
      target_compile_features(proteus-gfx-vulkan PUBLIC cxx_std_17)
      target_include_directories(proteus-gfx-vulkan PRIVATE "${vulkan_shader_dir}")
      target_link_libraries(proteus-gfx-vulkan PUBLIC Vulkan::Vulkan)
      set(PROTEUS_ENGINE_HAS_VULKAN ON)
      message(STATUS "Proteus Engine: Vulkan 1.0 offscreen reference renderer enabled")
    else()
      message(STATUS "Proteus Engine: glslangValidator unavailable; Vulkan renderer skipped")
    endif()
  else()
    message(STATUS "Proteus Engine: Vulkan development package unavailable; Vulkan renderer skipped")
  endif()
elseif(PROTEUS_ENGINE_ENABLE_VULKAN)
  message(STATUS "Proteus Engine: native Vulkan renderer is disabled for cross builds")
endif()

if(PROTEUS_ENGINE_IMGUI_SOURCE)
  if(NOT PROTEUS_ENGINE_HAS_SDL2 OR NOT EXISTS "${PROTEUS_ENGINE_IMGUI_SOURCE}/imgui.cpp")
    message(FATAL_ERROR "Target ImGui requires SDL2 and a complete Dear ImGui source checkout")
  endif()
  set(imgui_src "${PROTEUS_ENGINE_IMGUI_SOURCE}")
  set(imgui_headers "${CMAKE_INSTALL_INCLUDEDIR}/proteus/vendor/imgui")
  include(CheckCXXSourceCompiles)
  set(_proteus_saved_required_libraries "${CMAKE_REQUIRED_LIBRARIES}")
  set(CMAKE_REQUIRED_LIBRARIES "${SDL2_TARGET}")
  check_cxx_source_compiles(
    "#include <SDL.h>\n#if !SDL_VERSION_ATLEAST(2, 0, 18)\n#error SDL_RenderGeometry requires SDL 2.0.18 or newer\n#endif\nint main() { return 0; }"
    PROTEUS_ENGINE_SDL2_HAS_RENDER_GEOMETRY)
  set(CMAKE_REQUIRED_LIBRARIES "${_proteus_saved_required_libraries}")
  if(PROTEUS_ENGINE_SDL2_HAS_RENDER_GEOMETRY)
    proteus_engine_library(proteus-imgui-sdl2 src/imgui/imgui_sdl2.cpp
      "${imgui_src}/imgui.cpp" "${imgui_src}/imgui_draw.cpp"
      "${imgui_src}/imgui_tables.cpp" "${imgui_src}/imgui_widgets.cpp"
      "${imgui_src}/backends/imgui_impl_sdl2.cpp" "${imgui_src}/backends/imgui_impl_sdlrenderer2.cpp")
    target_compile_features(proteus-imgui-sdl2 PRIVATE cxx_std_17)
    target_compile_definitions(proteus-imgui-sdl2 PRIVATE IMGUI_DISABLE_DEFAULT_SHELL_FUNCTIONS)
    target_include_directories(proteus-imgui-sdl2 PUBLIC
      $<BUILD_INTERFACE:${imgui_src}> $<INSTALL_INTERFACE:${imgui_headers}>
      PRIVATE "${imgui_src}/backends")
    target_link_libraries(proteus-imgui-sdl2 PRIVATE ${SDL2_TARGET})
  else()
    message(STATUS "Proteus Engine: target SDL2 lacks SDL_RenderGeometry (2.0.18+); skipping proteus-imgui-sdl2")
  endif()
  install(FILES "${imgui_src}/imgui.h" "${imgui_src}/imconfig.h" "${imgui_src}/LICENSE.txt"
    DESTINATION "${imgui_headers}")
endif()

if((PROTEUS_ENGINE_BUILD_GX_2D OR PROTEUS_ENGINE_BUILD_GX_3D) AND
   (NOT PROTEUS_ENGINE_BUILD_NATIVE_CLEAR OR NOT CMAKE_CROSSCOMPILING OR
    NOT PROTEUS_PLATFORM MATCHES "^(gamecube|wii)$"))
  message(FATAL_ERROR "GX fixed-function geometry requires native clear and a GameCube/Wii cross toolchain")
endif()

if(PROTEUS_ENGINE_BUILD_NATIVE_CLEAR)
  string(TOLOWER "${PROTEUS_PLATFORM}" gfx_platform)
  if(NOT CMAKE_CROSSCOMPILING OR NOT gfx_platform MATCHES "^(gamecube|wii|wiiu|ps3)$")
    message(FATAL_ERROR "Native clear requires a GameCube, Wii, Wii U, or PS3 Proteus cross toolchain")
  endif()
  proteus_engine_library(proteus-gfx-clear src/gfx/clear.cpp)
  target_compile_features(proteus-gfx-clear PRIVATE cxx_std_17)
  if(gfx_platform STREQUAL "gamecube" OR gfx_platform STREQUAL "wii")
    find_path(PROTEUS_GX_INCLUDE ogc/gx.h
      HINTS "$ENV{DEVKITPRO}/libogc/include" "$ENV{DEVKITPRO_ROOT}/libogc/include"
            "${PROTEUS_SDK_ROOT}/libogc/include"
      NO_CMAKE_FIND_ROOT_PATH REQUIRED)
    target_include_directories(proteus-gfx-clear PRIVATE "${PROTEUS_GX_INCLUDE}")
    target_compile_definitions(proteus-gfx-clear PRIVATE PROTEUS_GFX_GX)
    target_link_libraries(proteus-gfx-clear PRIVATE ogc)
    if(PROTEUS_ENGINE_BUILD_GX_2D OR PROTEUS_ENGINE_BUILD_GX_3D)
      target_sources(proteus-gfx-clear PRIVATE src/gfx/gx_renderer.cpp)
      if(PROTEUS_ENGINE_BUILD_GX_2D)
        target_compile_definitions(proteus-gfx-clear PRIVATE PROTEUS_GFX_GX_2D)
        add_executable(proteus_gx_geometry_link_probe tests/gfx_gx_link_probe.cpp)
        target_link_libraries(proteus_gx_geometry_link_probe PRIVATE proteus-gfx-clear)
      endif()
      if(PROTEUS_ENGINE_BUILD_GX_3D)
        target_compile_definitions(proteus-gfx-clear PRIVATE PROTEUS_GFX_GX_3D)
        add_executable(proteus_gx_3d_link_probe tests/gfx_gx_3d_link_probe.c)
        target_compile_features(proteus_gx_3d_link_probe PRIVATE c_std_99)
        target_link_libraries(proteus_gx_3d_link_probe PRIVATE proteus-gfx-clear)
      endif()
    endif()
  elseif(gfx_platform STREQUAL "wiiu")
    find_path(PROTEUS_GX2_INCLUDE gx2/clear.h
      HINTS "${WUT_ROOT}/include" "${PROTEUS_SDK_ROOT}/wut/include"
      NO_DEFAULT_PATH NO_CMAKE_FIND_ROOT_PATH REQUIRED)
    target_include_directories(proteus-gfx-clear PRIVATE "${PROTEUS_GX2_INCLUDE}")
    target_compile_definitions(proteus-gfx-clear PRIVATE PROTEUS_GFX_GX2)
    target_link_libraries(proteus-gfx-clear PRIVATE wut)
  else()
    find_path(PROTEUS_RSX_INCLUDE rsx/rsx.h REQUIRED)
    target_include_directories(proteus-gfx-clear PRIVATE "${PROTEUS_RSX_INCLUDE}")
    target_compile_definitions(proteus-gfx-clear PRIVATE PROTEUS_GFX_RSX)
    target_link_libraries(proteus-gfx-clear PRIVATE rsx gcm_sys)
  endif()
endif()

# A first native GX Control target. It intentionally renders Panel nodes only;
# other Controls remain scene containers until their input and draw paths exist.
if(TARGET proteus-gfx-clear AND TARGET proteus-scene AND
   PROTEUS_ENGINE_BUILD_GX_2D AND PROTEUS_PLATFORM MATCHES "^(gamecube|wii)$")
  proteus_engine_library(proteus-ui-gx src/ui/gx.cpp)
  target_compile_features(proteus-ui-gx PUBLIC cxx_std_17)
  target_link_libraries(proteus-ui-gx PUBLIC proteus-scene proteus-gfx-clear)
  if(PROTEUS_ENGINE_BUILD_SDL2_TESTS)
    add_executable(proteus_gx_ui_link_probe tests/gx_ui_link_probe.cpp)
    target_link_libraries(proteus_gx_ui_link_probe PRIVATE proteus-ui-gx)
  endif()
endif()

# CafeGLSL is an external, host-executed compiler. Keep it out of toolchain
# evaluation and invoke it only as an explicit build step for Wii U projects.
if(PROTEUS_ENGINE_BUILD_GX2_SHADER_ASSETS)
  string(TOLOWER "${PROTEUS_PLATFORM}" gx2_shader_platform)
  if(NOT CMAKE_CROSSCOMPILING OR NOT gx2_shader_platform STREQUAL "wiiu")
    message(FATAL_ERROR "GX2 shader assets require a Wii U cross build")
  endif()
  if(NOT IS_ABSOLUTE "${PROTEUS_GX2_GLSL_COMPILER}" OR
     NOT EXISTS "${PROTEUS_GX2_GLSL_COMPILER}" OR IS_DIRECTORY "${PROTEUS_GX2_GLSL_COMPILER}")
    message(FATAL_ERROR
      "Set PROTEUS_GX2_GLSL_COMPILER to an existing absolute host CafeGLSL glslcompiler path")
  endif()
  set(gx2_shader_source_dir "${CMAKE_CURRENT_SOURCE_DIR}/shaders/gx2")
  set(gx2_shader_binary "${CMAKE_CURRENT_BINARY_DIR}/gx2/proteus_shaders.gsh")
  set(gx2_shader_manifest "${CMAKE_CURRENT_BINARY_DIR}/gx2/proteus_shaders.manifest.txt")
  set(gx2_vertex_shader "${gx2_shader_source_dir}/basic.vert")
  set(gx2_pixel_shader "${gx2_shader_source_dir}/basic.frag")
  set(gx2_textured_vertex_shader "${gx2_shader_source_dir}/textured.vert")
  set(gx2_textured_pixel_shader "${gx2_shader_source_dir}/textured.frag")
  set(gx2_mvp_vertex_shader "${gx2_shader_source_dir}/mvp.vert")
  set(gx2_mvp_textured_vertex_shader "${gx2_shader_source_dir}/mvp_textured.vert")
  foreach(shader_source IN ITEMS "${gx2_vertex_shader}" "${gx2_pixel_shader}"
      "${gx2_textured_vertex_shader}" "${gx2_textured_pixel_shader}"
      "${gx2_mvp_vertex_shader}" "${gx2_mvp_textured_vertex_shader}")
    if(NOT EXISTS "${shader_source}")
      message(FATAL_ERROR "Missing Proteus GX2 shader source: ${shader_source}")
    endif()
  endforeach()
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
    "${gx2_vertex_shader}" "${gx2_pixel_shader}"
    "${gx2_textured_vertex_shader}" "${gx2_textured_pixel_shader}"
    "${gx2_mvp_vertex_shader}" "${gx2_mvp_textured_vertex_shader}"
    "${PROTEUS_GX2_GLSL_COMPILER}")
  file(SHA256 "${PROTEUS_GX2_GLSL_COMPILER}" gx2_compiler_sha256)
  file(SHA256 "${gx2_vertex_shader}" gx2_vertex_sha256)
  file(SHA256 "${gx2_pixel_shader}" gx2_pixel_sha256)
  file(SHA256 "${gx2_textured_vertex_shader}" gx2_textured_vertex_sha256)
  file(SHA256 "${gx2_textured_pixel_shader}" gx2_textured_pixel_sha256)
  file(SHA256 "${gx2_mvp_vertex_shader}" gx2_mvp_vertex_sha256)
  file(SHA256 "${gx2_mvp_textured_vertex_shader}" gx2_mvp_textured_vertex_sha256)
  file(WRITE "${gx2_shader_manifest}"
    "format=GFD/GX2 shader set\n"
    "shader_pairs=4\n"
    "compiler=CafeGLSL\n"
    "compiler_sha256=${gx2_compiler_sha256}\n"
    "uniform_mode=block\n"
    "vertex=basic.vert\n"
    "vertex_sha256=${gx2_vertex_sha256}\n"
    "pixel=basic.frag\n"
    "pixel_sha256=${gx2_pixel_sha256}\n"
    "textured_vertex=textured.vert\n"
    "textured_vertex_sha256=${gx2_textured_vertex_sha256}\n"
    "textured_pixel=textured.frag\n"
    "textured_pixel_sha256=${gx2_textured_pixel_sha256}\n"
    "mvp_vertex=mvp.vert\n"
    "mvp_vertex_sha256=${gx2_mvp_vertex_sha256}\n"
    "mvp_pixel=basic.frag\n"
    "mvp_textured_vertex=mvp_textured.vert\n"
    "mvp_textured_vertex_sha256=${gx2_mvp_textured_vertex_sha256}\n"
    "mvp_textured_pixel=textured.frag\n")
  add_custom_command(OUTPUT "${gx2_shader_binary}"
    COMMAND "${CMAKE_COMMAND}" -E make_directory "${CMAKE_CURRENT_BINARY_DIR}/gx2"
    COMMAND "${PROTEUS_GX2_GLSL_COMPILER}"
      -vs "${gx2_vertex_shader}" -ps "${gx2_pixel_shader}"
      -vs "${gx2_textured_vertex_shader}" -ps "${gx2_textured_pixel_shader}"
      -vs "${gx2_mvp_vertex_shader}" -ps "${gx2_pixel_shader}"
      -vs "${gx2_mvp_textured_vertex_shader}" -ps "${gx2_textured_pixel_shader}"
      --uniform-mode block -o "${gx2_shader_binary}"
    DEPENDS "${gx2_vertex_shader}" "${gx2_pixel_shader}"
      "${gx2_textured_vertex_shader}" "${gx2_textured_pixel_shader}"
      "${gx2_mvp_vertex_shader}" "${gx2_mvp_textured_vertex_shader}"
      "${PROTEUS_GX2_GLSL_COMPILER}"
    COMMENT "Compiling four Proteus GX2 shader pairs with CafeGLSL"
    VERBATIM)
  add_custom_target(proteus-gx2-shader-assets ALL DEPENDS "${gx2_shader_binary}")
  install(FILES "${gx2_shader_binary}" "${gx2_shader_manifest}"
    DESTINATION "${CMAKE_INSTALL_DATADIR}/proteus/shaders/gx2")
  message(STATUS "Proteus Engine: CafeGLSL GX2 shader packaging enabled")
endif()

if(PROTEUS_ENGINE_BUILD_GX2_RENDERER)
  string(TOLOWER "${PROTEUS_PLATFORM}" gx2_renderer_platform)
  if(NOT PROTEUS_ENGINE_BUILD_NATIVE_CLEAR OR NOT CMAKE_CROSSCOMPILING OR
     NOT gx2_renderer_platform STREQUAL "wiiu")
    message(FATAL_ERROR
      "PROTEUS_ENGINE_BUILD_GX2_RENDERER requires native clear and a Wii U cross toolchain")
  endif()
  find_path(PROTEUS_WHBGFX_INCLUDE whb/gfx.h
    HINTS "${WUT_ROOT}/include" "${PROTEUS_SDK_ROOT}/wut/include"
    NO_DEFAULT_PATH NO_CMAKE_FIND_ROOT_PATH REQUIRED)
  proteus_engine_library(proteus-gfx-gx2 src/gfx/gx2_renderer.cpp)
  target_compile_features(proteus-gfx-gx2 PRIVATE cxx_std_17)
  target_include_directories(proteus-gfx-gx2 PRIVATE "${PROTEUS_WHBGFX_INCLUDE}")
  target_link_libraries(proteus-gfx-gx2 PUBLIC wut)
  add_executable(proteus_gx2_geometry_link_probe tests/gfx_gx2_link_probe.cpp)
  target_link_libraries(proteus_gx2_geometry_link_probe PRIVATE proteus-gfx-gx2)
  message(STATUS "Proteus Engine: experimental GX2 clip-space geometry renderer enabled")
endif()

if(PROTEUS_ENGINE_BUILD_RSX_RENDERER)
  string(TOLOWER "${PROTEUS_PLATFORM}" rsx_renderer_platform)
  if(NOT PROTEUS_ENGINE_BUILD_NATIVE_CLEAR OR NOT CMAKE_CROSSCOMPILING OR
     NOT rsx_renderer_platform STREQUAL "ps3")
    message(FATAL_ERROR
      "PROTEUS_ENGINE_BUILD_RSX_RENDERER requires native clear and a PS3 cross toolchain")
  endif()
  if(NOT PROTEUS_RSX_CGCOMP)
    find_program(_proteus_rsx_cgcomp NAMES cgcomp HINTS "$ENV{PS3DEV}/bin" "$ENV{PSL1GHT}/bin"
      NO_CMAKE_FIND_ROOT_PATH REQUIRED)
    set(PROTEUS_RSX_CGCOMP "${_proteus_rsx_cgcomp}")
  endif()
  if(NOT PROTEUS_RSX_BIN2S)
    find_program(_proteus_rsx_bin2s NAMES bin2s HINTS "$ENV{PS3DEV}/bin" "$ENV{PSL1GHT}/bin"
      NO_CMAKE_FIND_ROOT_PATH REQUIRED)
    set(PROTEUS_RSX_BIN2S "${_proteus_rsx_bin2s}")
  endif()
  set(rsx_shader_dir "${CMAKE_CURRENT_SOURCE_DIR}/shaders/rsx")
  set(rsx_vertex_source "${rsx_shader_dir}/color.vcg")
  set(rsx_fragment_source "${rsx_shader_dir}/color.fcg")
  set(rsx_textured_vertex_source "${rsx_shader_dir}/textured.vcg")
  set(rsx_textured_fragment_source "${rsx_shader_dir}/textured.fcg")
  set(rsx_mvp_vertex_source "${rsx_shader_dir}/mvp_color.vcg")
  set(rsx_mvp_textured_vertex_source "${rsx_shader_dir}/mvp_textured.vcg")
  set(rsx_vertex_binary "${CMAKE_CURRENT_BINARY_DIR}/rsx/proteus_rsx_color.vpo")
  set(rsx_fragment_binary "${CMAKE_CURRENT_BINARY_DIR}/rsx/proteus_rsx_color.fpo")
  set(rsx_textured_vertex_binary "${CMAKE_CURRENT_BINARY_DIR}/rsx/proteus_rsx_textured.vpo")
  set(rsx_textured_fragment_binary "${CMAKE_CURRENT_BINARY_DIR}/rsx/proteus_rsx_textured.fpo")
  set(rsx_mvp_vertex_binary "${CMAKE_CURRENT_BINARY_DIR}/rsx/proteus_rsx_mvp_color.vpo")
  set(rsx_mvp_textured_vertex_binary "${CMAKE_CURRENT_BINARY_DIR}/rsx/proteus_rsx_mvp_textured.vpo")
  set(rsx_shader_assembly "${CMAKE_CURRENT_BINARY_DIR}/rsx/proteus_rsx_shaders.s")
  set(rsx_shader_object "${CMAKE_CURRENT_BINARY_DIR}/rsx/proteus_rsx_shaders.o")
  add_custom_command(OUTPUT "${rsx_vertex_binary}" "${rsx_fragment_binary}"
      "${rsx_textured_vertex_binary}" "${rsx_textured_fragment_binary}"
      "${rsx_mvp_vertex_binary}" "${rsx_mvp_textured_vertex_binary}"
      "${rsx_shader_assembly}" "${rsx_shader_object}"
    COMMAND "${CMAKE_COMMAND}" -E make_directory "${CMAKE_CURRENT_BINARY_DIR}/rsx"
    COMMAND "${PROTEUS_RSX_CGCOMP}" -v "${rsx_vertex_source}" "${rsx_vertex_binary}"
    COMMAND "${PROTEUS_RSX_CGCOMP}" -f "${rsx_fragment_source}" "${rsx_fragment_binary}"
    COMMAND "${PROTEUS_RSX_CGCOMP}" -v "${rsx_textured_vertex_source}" "${rsx_textured_vertex_binary}"
    COMMAND "${PROTEUS_RSX_CGCOMP}" -f "${rsx_textured_fragment_source}" "${rsx_textured_fragment_binary}"
    COMMAND "${PROTEUS_RSX_CGCOMP}" -v "${rsx_mvp_vertex_source}" "${rsx_mvp_vertex_binary}"
    COMMAND "${PROTEUS_RSX_CGCOMP}" -v "${rsx_mvp_textured_vertex_source}" "${rsx_mvp_textured_vertex_binary}"
    COMMAND "${CMAKE_COMMAND}"
      "-DRSX_BIN2S=${PROTEUS_RSX_BIN2S}"
      "-DRSX_VERTEX_BINARY=${rsx_vertex_binary}"
      "-DRSX_FRAGMENT_BINARY=${rsx_fragment_binary}"
      "-DRSX_TEXTURED_VERTEX_BINARY=${rsx_textured_vertex_binary}"
      "-DRSX_TEXTURED_FRAGMENT_BINARY=${rsx_textured_fragment_binary}"
      "-DRSX_MVP_VERTEX_BINARY=${rsx_mvp_vertex_binary}"
      "-DRSX_MVP_TEXTURED_VERTEX_BINARY=${rsx_mvp_textured_vertex_binary}"
      "-DRSX_ASSEMBLY_OUTPUT=${rsx_shader_assembly}"
      -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/EmbedRsxShaders.cmake"
    COMMAND "${CMAKE_C_COMPILER}" -c "${rsx_shader_assembly}" -o "${rsx_shader_object}"
    DEPENDS "${rsx_vertex_source}" "${rsx_fragment_source}"
      "${rsx_textured_vertex_source}" "${rsx_textured_fragment_source}"
      "${rsx_mvp_vertex_source}" "${rsx_mvp_textured_vertex_source}"
      "${PROTEUS_RSX_CGCOMP}" "${PROTEUS_RSX_BIN2S}"
      "${CMAKE_CURRENT_SOURCE_DIR}/cmake/EmbedRsxShaders.cmake"
    COMMENT "Compiling, embedding, and assembling Proteus RSX color shaders"
    VERBATIM)
  set_source_files_properties("${rsx_shader_object}" PROPERTIES
    EXTERNAL_OBJECT TRUE GENERATED TRUE)
  proteus_engine_library(proteus-gfx-rsx src/gfx/rsx_renderer.cpp "${rsx_shader_object}")
  target_compile_features(proteus-gfx-rsx PRIVATE cxx_std_17)
  target_include_directories(proteus-gfx-rsx PRIVATE "${PROTEUS_RSX_INCLUDE}")
  target_link_libraries(proteus-gfx-rsx PUBLIC rsx gcm_sys)
  add_executable(proteus_rsx_geometry_link_probe
    tests/gfx_rsx_link_probe.cpp tests/gfx_rsx_c_abi_probe.c)
  target_link_libraries(proteus_rsx_geometry_link_probe PRIVATE proteus-gfx-rsx)
  message(STATUS "Proteus Engine: experimental PS3 RSX geometry renderer enabled")
endif()

if(TARGET SDL2::SDL2 AND
   (PROTEUS_ENGINE_BUILD_SDL2_TESTS OR (PROTEUS_ENGINE_BUILD_TESTS AND NOT CMAKE_CROSSCOMPILING)))
  add_executable(proteus_sdl2_portlib_test tests/sdl2_portlib_test.c)
  if(TARGET SDL2::SDL2main)
    target_link_libraries(proteus_sdl2_portlib_test PRIVATE SDL2::SDL2main)
  endif()
  target_link_libraries(proteus_sdl2_portlib_test PRIVATE proteus-gfx ${SDL2_TARGET})
elseif(PROTEUS_ENGINE_BUILD_SDL2_TESTS)
  message(FATAL_ERROR "PROTEUS_ENGINE_BUILD_SDL2_TESTS is ON, but no SDL2 target was found")
endif()

set(PROTEUS_ENGINE_HAS_IMAGE OFF)
set(PROTEUS_ENGINE_HAS_LIBPNG_IMAGE OFF)
set(PROTEUS_ENGINE_HAS_MIXER OFF)
set(PROTEUS_ENGINE_HAS_TTF OFF)
set(PROTEUS_ENGINE_HAS_NET OFF)
set(PROTEUS_ENGINE_NET_BACKEND "none")
set(PROTEUS_ENGINE_HAS_FFMPEG_VIDEO OFF)
set(PROTEUS_ENGINE_HAS_RAYLIB OFF)
set(PROTEUS_ENGINE_RAYLIB_FIND 0)
set(PROTEUS_ENGINE_HOST_PREFIX "")
function(proteus_alias_static_sdl name)
  if(TARGET ${name}-static AND NOT TARGET ${name})
    add_library(${name} INTERFACE IMPORTED)
    set_target_properties(${name} PROPERTIES INTERFACE_LINK_LIBRARIES ${name}-static)
  endif()
endfunction()
if(NOT CMAKE_CROSSCOMPILING)
  set(PROTEUS_ENGINE_HOST_PREFIX "${PROTEUS_NATIVE_DEPS_PREFIX}")
  cmake_path(NORMAL_PATH PROTEUS_ENGINE_HOST_PREFIX)
  if(TARGET SDL2::SDL2-static)
    get_target_property(proteus_sdl_location SDL2::SDL2-static IMPORTED_LOCATION_RELEASE)
    if(NOT proteus_sdl_location)
      get_target_property(proteus_sdl_location SDL2::SDL2-static IMPORTED_LOCATION)
    endif()
    cmake_path(IS_PREFIX PROTEUS_ENGINE_HOST_PREFIX "${proteus_sdl_location}" NORMALIZE proteus_sdl_from_prefix)
    if(NOT proteus_sdl_from_prefix)
      message(FATAL_ERROR "Native SDL2 resolved outside the fetched prefix: ${proteus_sdl_location}")
    endif()
  endif()
  find_package(SDL2_image REQUIRED CONFIG NO_DEFAULT_PATH PATHS "${PROTEUS_NATIVE_DEPS_PREFIX}")
  find_package(SDL2_mixer REQUIRED CONFIG NO_DEFAULT_PATH PATHS "${PROTEUS_NATIVE_DEPS_PREFIX}")
  find_package(SDL2_ttf REQUIRED CONFIG NO_DEFAULT_PATH PATHS "${PROTEUS_NATIVE_DEPS_PREFIX}")
  find_package(SDL2_net REQUIRED CONFIG NO_DEFAULT_PATH PATHS "${PROTEUS_NATIVE_DEPS_PREFIX}")
  proteus_alias_static_sdl(SDL2_image::SDL2_image)
  proteus_alias_static_sdl(SDL2_mixer::SDL2_mixer)
  proteus_alias_static_sdl(SDL2_ttf::SDL2_ttf)
  proteus_alias_static_sdl(SDL2_net::SDL2_net)
  foreach(component image mixer ttf net)
    set(SDL2_${component}_TARGET SDL2_${component}::SDL2_${component})
  endforeach()
  set(proteus_raylib_archive "${PROTEUS_NATIVE_DEPS_PREFIX}/lib/libraylib.a")
  if(NOT EXISTS "${proteus_raylib_archive}")
    message(FATAL_ERROR "Fetched raylib archive missing: ${proteus_raylib_archive}")
  endif()
else()
  if(PROTEUS_ENGINE_HAS_SDL2)
    find_package(SDL2_image QUIET MODULE)
    find_package(SDL2_mixer QUIET MODULE)
    find_package(SDL2_ttf QUIET MODULE)
    find_package(SDL2_net QUIET MODULE)
  endif()
  find_package(raylib QUIET MODULE)
  set(PROTEUS_ENGINE_RAYLIB_FIND 1)
endif()
if(PROTEUS_ENGINE_HAS_SDL2 AND TARGET "${SDL2_image_TARGET}" AND
   NOT PROTEUS_ENGINE_FORCE_LIBPNG_IMAGE)
  proteus_engine_library(proteus-sdl2-image src/image/image.c)
  target_link_libraries(proteus-sdl2-image PRIVATE ${SDL2_TARGET} ${SDL2_image_TARGET} proteus-sdl2-compat)
  set(PROTEUS_ENGINE_HAS_IMAGE ON)
else()
  if(PROTEUS_ENGINE_HAS_SDL2)
    find_package(PNG QUIET)
  endif()
  if(PROTEUS_ENGINE_HAS_SDL2 AND PNG_FOUND)
    proteus_engine_library(proteus-sdl2-image src/image/image_png.cpp)
    target_compile_features(proteus-sdl2-image PRIVATE cxx_std_17)
    target_link_libraries(proteus-sdl2-image PRIVATE ${SDL2_TARGET} PNG::PNG)
    message(STATUS "Proteus Engine: using the libpng-only image decoder fallback")
    set(PROTEUS_ENGINE_HAS_LIBPNG_IMAGE ON)
    set(PROTEUS_ENGINE_HAS_IMAGE ON)
  else()
    message(STATUS "Proteus Engine: SDL2_image and libpng fallback unavailable for this toolchain")
  endif()
endif()
if(PROTEUS_ENGINE_HAS_SDL2 AND TARGET "${SDL2_mixer_TARGET}")
  proteus_engine_library(proteus-sdl2-mixer src/mixer/mixer.cpp)
  target_compile_features(proteus-sdl2-mixer PRIVATE cxx_std_17)
  # Some console SDL2_mixer package configs omit their SDL2 dependency. Keep
  # the SDL2 archive after the mixer archive for static linkers.
  target_link_libraries(proteus-sdl2-mixer PRIVATE ${SDL2_mixer_TARGET} ${SDL2_TARGET})
  set(PROTEUS_ENGINE_HAS_MIXER ON)
else()
  message(STATUS "Proteus Engine: SDL2_mixer not found for this toolchain")
endif()
if(PROTEUS_ENGINE_HAS_SDL2 AND TARGET "${SDL2_ttf_TARGET}")
  proteus_engine_library(proteus-sdl2-ttf src/ttf/ttf.c)
  target_link_libraries(proteus-sdl2-ttf PRIVATE ${SDL2_TARGET} ${SDL2_ttf_TARGET} proteus-sdl2-compat)
  set(PROTEUS_ENGINE_HAS_TTF ON)
else()
  message(STATUS "Proteus Engine: SDL2_ttf not found for this toolchain")
endif()
if(PROTEUS_ENGINE_HAS_SDL2 AND TARGET "${SDL2_net_TARGET}")
  proteus_engine_library(proteus-net src/net/net.cpp)
  target_compile_features(proteus-net PUBLIC cxx_std_17)
  target_link_libraries(proteus-net PUBLIC ${SDL2_net_TARGET} ${SDL2_TARGET})
  set(PROTEUS_ENGINE_HAS_NET ON)
  set(PROTEUS_ENGINE_NET_BACKEND "sdl2net")
elseif(PROTEUS_PLATFORM STREQUAL "ps3")
  find_path(PROTEUS_PS3_NET_INCLUDE_DIR net/net.h
    HINTS "$ENV{PS3DEV}/ppu/include" "$ENV{PSL1GHT}/ppu/include" "${PROTEUS_SDK_ROOT}/ppu/include"
    NO_DEFAULT_PATH NO_CMAKE_FIND_ROOT_PATH)
  find_library(PROTEUS_PS3_NET_LIBRARY NAMES net
    HINTS "$ENV{PS3DEV}/ppu/lib" "$ENV{PSL1GHT}/ppu/lib" "${PROTEUS_SDK_ROOT}/ppu/lib"
    NO_DEFAULT_PATH NO_CMAKE_FIND_ROOT_PATH)
  find_library(PROTEUS_PS3_SYSMODULE_LIBRARY NAMES sysmodule
    HINTS "$ENV{PS3DEV}/ppu/lib" "$ENV{PSL1GHT}/ppu/lib" "${PROTEUS_SDK_ROOT}/ppu/lib"
    NO_DEFAULT_PATH NO_CMAKE_FIND_ROOT_PATH)
  find_library(PROTEUS_PS3_LV2_LIBRARY NAMES lv2
    HINTS "$ENV{PS3DEV}/ppu/lib" "$ENV{PSL1GHT}/ppu/lib" "${PROTEUS_SDK_ROOT}/ppu/lib"
    NO_DEFAULT_PATH NO_CMAKE_FIND_ROOT_PATH)
  if(PROTEUS_PS3_NET_INCLUDE_DIR AND PROTEUS_PS3_NET_LIBRARY AND
     PROTEUS_PS3_SYSMODULE_LIBRARY AND PROTEUS_PS3_LV2_LIBRARY)
    proteus_engine_library(proteus-net src/net/net_ps3.cpp)
    target_compile_features(proteus-net PUBLIC cxx_std_17)
    target_include_directories(proteus-net PRIVATE "${PROTEUS_PS3_NET_INCLUDE_DIR}")
    target_link_libraries(proteus-net PUBLIC "${PROTEUS_PS3_NET_LIBRARY}" "${PROTEUS_PS3_SYSMODULE_LIBRARY}" "${PROTEUS_PS3_LV2_LIBRARY}")
    set(PROTEUS_ENGINE_HAS_NET ON)
    set(PROTEUS_ENGINE_NET_BACKEND "psl1ght-libnet")
    message(STATUS "Proteus Engine: using PSL1GHT libnet for PS3 networking")
  else()
    message(STATUS "Proteus Engine: PS3 libnet headers/library unavailable")
  endif()
else()
  message(STATUS "Proteus Engine: no supported network transport found for this toolchain")
endif()
if(TARGET proteus-net AND TARGET proteus-scene-json)
  proteus_engine_library(proteus-debug-protocol src/debug/debug_protocol.cpp)
  target_compile_features(proteus-debug-protocol PUBLIC cxx_std_17)
  target_link_libraries(proteus-debug-protocol PUBLIC proteus-net PRIVATE proteus-scene-json)
  if(TARGET JsonCpp::JsonCpp)
    target_link_libraries(proteus-debug-protocol PRIVATE JsonCpp::JsonCpp)
  elseif(_proteus_jsoncpp_source)
    target_include_directories(proteus-debug-protocol PRIVATE "${_proteus_jsoncpp_source}/include")
  endif()
  if(PROTEUS_ENGINE_BUILD_TESTS AND CMAKE_CROSSCOMPILING)
    add_executable(proteus_debug_protocol_link_probe tests/debug_protocol_link_probe.cpp)
    target_link_libraries(proteus_debug_protocol_link_probe PRIVATE proteus-debug-protocol)
  endif()
  if(PROTEUS_ENGINE_BUILD_TESTS AND NOT CMAKE_CROSSCOMPILING)
    add_executable(proteus_debug_protocol_test tests/debug_protocol_test.cpp)
    target_link_libraries(proteus_debug_protocol_test PRIVATE proteus-debug-protocol)
    add_test(NAME debug_protocol_schema COMMAND proteus_debug_protocol_test)
  endif()
else()
  message(STATUS "Proteus Engine: debug protocol unavailable without networking and JsonCpp")
endif()
if(PROTEUS_ENGINE_BUILD_SDL2_TESTS AND CMAKE_CROSSCOMPILING AND TARGET proteus-net)
  add_executable(proteus_net_link_probe tests/network_link_probe.c)
  target_link_libraries(proteus_net_link_probe PRIVATE proteus-net)
endif()
if(PROTEUS_ENGINE_ENABLE_FFMPEG_VIDEO)
  if(NOT TARGET SDL2::SDL2)
    message(FATAL_ERROR "FFmpeg video playback requires SDL2")
  endif()
  find_package(FFmpeg REQUIRED MODULE COMPONENTS avformat avcodec swscale avutil)
  proteus_engine_library(proteus-ffmpeg-video src/video/ffmpeg_video.c)
  target_link_libraries(proteus-ffmpeg-video PUBLIC ${SDL2_TARGET} FFmpeg::FFmpeg)
  set(PROTEUS_ENGINE_HAS_FFMPEG_VIDEO ON)
else()
  message(STATUS "Proteus Engine: FFmpeg video playback disabled (set PROTEUS_ENGINE_ENABLE_FFMPEG_VIDEO=ON to probe the target SDK)")
endif()

if(PROTEUS_ENGINE_HAS_SDL2)
  proteus_engine_library(proteus-ui-sdl2 src/ui/sdl2.cpp)
  target_compile_features(proteus-ui-sdl2 PUBLIC cxx_std_17)
  target_link_libraries(proteus-ui-sdl2 PUBLIC proteus-scene PRIVATE ${SDL2_TARGET} proteus-gfx-sdl2)
  set(PROTEUS_UI_HAS_IMAGE 0)
  set(PROTEUS_UI_HAS_TTF 0)
  set(PROTEUS_UI_HAS_MIXER 0)
  set(PROTEUS_UI_HAS_VIDEO 0)
  if(TARGET proteus-sdl2-image)
    if(PROTEUS_ENGINE_BUILD_SDL2_TESTS)
      add_executable(proteus_image_link_probe tests/image_link_probe.c)
      target_link_libraries(proteus_image_link_probe PRIVATE proteus-sdl2-image)
      add_executable(proteus_ui_image_link_probe tests/ui_image_link_probe.cpp)
      target_link_libraries(proteus_ui_image_link_probe PRIVATE proteus-ui-sdl2)
    endif()
    set(PROTEUS_UI_HAS_IMAGE 1)
    target_link_libraries(proteus-ui-sdl2 PRIVATE proteus-sdl2-image)
  endif()
  if(TARGET proteus-sdl2-ttf)
    set(PROTEUS_UI_HAS_TTF 1)
    target_link_libraries(proteus-ui-sdl2 PRIVATE proteus-sdl2-ttf)
  endif()
  if(TARGET proteus-sdl2-mixer)
    set(PROTEUS_UI_HAS_MIXER 1)
    target_link_libraries(proteus-ui-sdl2 PRIVATE proteus-sdl2-mixer)
  endif()
  if(TARGET proteus-ffmpeg-video)
    set(PROTEUS_UI_HAS_VIDEO 1)
    target_link_libraries(proteus-ui-sdl2 PRIVATE proteus-ffmpeg-video)
  endif()
  target_compile_definitions(proteus-ui-sdl2 PRIVATE
    PROTEUS_UI_HAS_IMAGE=${PROTEUS_UI_HAS_IMAGE}
    PROTEUS_UI_HAS_TTF=${PROTEUS_UI_HAS_TTF}
    PROTEUS_UI_HAS_MIXER=${PROTEUS_UI_HAS_MIXER}
    PROTEUS_UI_HAS_VIDEO=${PROTEUS_UI_HAS_VIDEO})
endif()
if(TARGET proteus-gfx-gx2 AND TARGET proteus-sdl2-image AND TARGET proteus-scene)
  proteus_engine_library(proteus-ui-gx2 src/ui/gx2.cpp)
  target_compile_features(proteus-ui-gx2 PUBLIC cxx_std_17)
  target_link_libraries(proteus-ui-gx2 PUBLIC proteus-scene proteus-gfx-gx2
    PRIVATE proteus-sdl2-image)
  set(PROTEUS_GX2_UI_HAS_TTF 0)
  if(TARGET proteus-sdl2-ttf)
    set(PROTEUS_GX2_UI_HAS_TTF 1)
    target_link_libraries(proteus-ui-gx2 PRIVATE proteus-sdl2-ttf)
  endif()
  target_compile_definitions(proteus-ui-gx2 PRIVATE
    PROTEUS_GX2_UI_HAS_IMAGE=1 PROTEUS_GX2_UI_HAS_TTF=${PROTEUS_GX2_UI_HAS_TTF})
  if(PROTEUS_ENGINE_BUILD_SDL2_TESTS)
    add_executable(proteus_gx2_ui_link_probe tests/gx2_ui_link_probe.cpp)
    target_link_libraries(proteus_gx2_ui_link_probe PRIVATE proteus-ui-gx2)
  endif()
endif()
if(TARGET proteus-gfx-rsx AND TARGET proteus-sdl2-image AND TARGET proteus-scene)
  proteus_engine_library(proteus-ui-rsx src/ui/rsx.cpp)
  target_compile_features(proteus-ui-rsx PUBLIC cxx_std_17)
  target_link_libraries(proteus-ui-rsx PUBLIC proteus-scene proteus-gfx-rsx
    PRIVATE proteus-sdl2-image)
  set(PROTEUS_RSX_UI_HAS_TTF 0)
  if(TARGET proteus-sdl2-ttf)
    set(PROTEUS_RSX_UI_HAS_TTF 1)
    target_link_libraries(proteus-ui-rsx PRIVATE proteus-sdl2-ttf)
  endif()
  target_compile_definitions(proteus-ui-rsx PRIVATE
    PROTEUS_RSX_UI_HAS_IMAGE=1 PROTEUS_RSX_UI_HAS_TTF=${PROTEUS_RSX_UI_HAS_TTF})
  if(PROTEUS_ENGINE_BUILD_SDL2_TESTS)
    add_executable(proteus_rsx_ui_link_probe tests/rsx_ui_link_probe.cpp)
    target_link_libraries(proteus_rsx_ui_link_probe PRIVATE proteus-ui-rsx)
  endif()
endif()
if(PROTEUS_ENGINE_IMGUI_SOURCE AND TARGET proteus-gfx-rsx)
  proteus_engine_library(proteus-imgui-rsx src/imgui/imgui_rsx.cpp
    "${imgui_src}/imgui.cpp" "${imgui_src}/imgui_draw.cpp"
    "${imgui_src}/imgui_tables.cpp" "${imgui_src}/imgui_widgets.cpp"
    "${imgui_src}/backends/imgui_impl_sdl2.cpp")
  target_compile_features(proteus-imgui-rsx PRIVATE cxx_std_17)
  target_compile_definitions(proteus-imgui-rsx PRIVATE IMGUI_DISABLE_DEFAULT_SHELL_FUNCTIONS)
  target_include_directories(proteus-imgui-rsx PUBLIC
    $<BUILD_INTERFACE:${imgui_src}> $<INSTALL_INTERFACE:${imgui_headers}>
    PRIVATE "${imgui_src}/backends")
  target_link_libraries(proteus-imgui-rsx PUBLIC proteus-gfx-rsx PRIVATE ${SDL2_TARGET})
  if(PROTEUS_ENGINE_BUILD_SDL2_TESTS)
    add_executable(proteus_imgui_rsx_link_probe tests/imgui_rsx_link_probe.cpp)
    target_link_libraries(proteus_imgui_rsx_link_probe PRIVATE proteus-imgui-rsx)
  endif()
endif()
if(PROTEUS_ENGINE_IMGUI_SOURCE AND TARGET proteus-gfx-gx2)
  proteus_engine_library(proteus-imgui-gx2 src/imgui/imgui_gx2.cpp
    "${imgui_src}/imgui.cpp" "${imgui_src}/imgui_draw.cpp"
    "${imgui_src}/imgui_tables.cpp" "${imgui_src}/imgui_widgets.cpp"
    "${imgui_src}/backends/imgui_impl_sdl2.cpp")
  target_compile_features(proteus-imgui-gx2 PRIVATE cxx_std_17)
  target_compile_definitions(proteus-imgui-gx2 PRIVATE IMGUI_DISABLE_DEFAULT_SHELL_FUNCTIONS)
  target_include_directories(proteus-imgui-gx2 PUBLIC
    $<BUILD_INTERFACE:${imgui_src}> $<INSTALL_INTERFACE:${imgui_headers}>
    PRIVATE "${imgui_src}/backends")
  target_link_libraries(proteus-imgui-gx2 PUBLIC proteus-gfx-gx2 PRIVATE ${SDL2_TARGET})
  if(PROTEUS_ENGINE_BUILD_SDL2_TESTS)
    add_executable(proteus_imgui_gx2_link_probe tests/imgui_gx2_link_probe.cpp)
    target_link_libraries(proteus_imgui_gx2_link_probe PRIVATE proteus-imgui-gx2)
  endif()
endif()
if(TARGET proteus-gltf AND TARGET proteus-gfx AND TARGET proteus-scene)
  proteus_engine_library(proteus-scene-gltf src/scene/gltf_renderer.cpp)
  target_compile_features(proteus-scene-gltf PUBLIC cxx_std_17)
  target_link_libraries(proteus-scene-gltf PUBLIC proteus-scene proteus-gfx PRIVATE proteus-gltf)
  if(TARGET proteus-sdl2-image)
    target_compile_definitions(proteus-scene-gltf PRIVATE PROTEUS_SCENE_GLTF_HAS_IMAGE=1)
    target_link_libraries(proteus-scene-gltf PRIVATE proteus-sdl2-image)
  else()
    target_compile_definitions(proteus-scene-gltf PRIVATE PROTEUS_SCENE_GLTF_HAS_IMAGE=0)
  endif()
endif()
if(NOT CMAKE_CROSSCOMPILING OR raylib_FOUND OR TARGET raylib)
  proteus_engine_library(proteus-raylib src/raylib/raylib_version.c)
  if(NOT CMAKE_CROSSCOMPILING)
    target_include_directories(proteus-raylib PRIVATE "${PROTEUS_NATIVE_DEPS_PREFIX}/include")
    target_link_libraries(proteus-raylib PRIVATE "${proteus_raylib_archive}" SDL2::SDL2 ${CMAKE_DL_LIBS})
  elseif(TARGET raylib)
    target_link_libraries(proteus-raylib PRIVATE raylib)
  else()
    target_link_libraries(proteus-raylib PRIVATE ${raylib_LIBRARY})
    target_include_directories(proteus-raylib PRIVATE ${raylib_INCLUDE_DIR})
  endif()
  if(CMAKE_CROSSCOMPILING AND PROTEUS_ENGINE_HAS_SDL2)
    target_link_libraries(proteus-raylib PRIVATE ${SDL2_TARGET})
  endif()
  set(PROTEUS_ENGINE_HAS_RAYLIB ON)
else()
  message(STATUS "Proteus Engine: raylib not found for this toolchain")
endif()

if(TARGET proteus-gfx-clear AND TARGET raylib)
  if(gfx_platform STREQUAL "gamecube" OR gfx_platform STREQUAL "wii")
    set(raylib_native_target proteus-raylib-gx)
  elseif(gfx_platform STREQUAL "wiiu")
    set(raylib_native_target proteus-raylib-gx2)
  else()
    set(raylib_native_target proteus-raylib-rsx)
  endif()
  proteus_engine_library(${raylib_native_target} src/raylib/raylib_native.cpp)
  target_compile_features(${raylib_native_target} PUBLIC cxx_std_17)
  target_link_libraries(${raylib_native_target} PUBLIC proteus-gfx-clear raylib)
endif()

if(TARGET proteus-physics2d-box2d AND
   (PROTEUS_ENGINE_BUILD_TESTS OR PROTEUS_ENGINE_BUILD_PHYSICS_PROBES))
  add_executable(proteus_physics2d_box2d_test tests/physics2d_box2d_test.cpp)
  target_link_libraries(proteus_physics2d_box2d_test PRIVATE proteus-physics2d-box2d)
  target_compile_features(proteus_physics2d_box2d_test PRIVATE cxx_std_17)
  add_executable(proteus_physics2d_box2d_c_test tests/physics2d_box2d_c_test.c)
  target_link_libraries(proteus_physics2d_box2d_c_test PRIVATE proteus-physics2d-box2d)
endif()
if(TARGET proteus-physics2d-scene AND
   (PROTEUS_ENGINE_BUILD_TESTS OR PROTEUS_ENGINE_BUILD_PHYSICS_PROBES))
  add_executable(proteus_scene_physics2d_test tests/scene_physics2d_test.cpp)
  target_link_libraries(proteus_scene_physics2d_test PRIVATE proteus-physics2d-scene)
  target_compile_features(proteus_scene_physics2d_test PRIVATE cxx_std_17)
endif()
if(TARGET proteus-physics3d-bullet AND
   (PROTEUS_ENGINE_BUILD_TESTS OR PROTEUS_ENGINE_BUILD_PHYSICS_PROBES))
  add_executable(proteus_physics3d_bullet_test tests/physics3d_bullet_test.cpp)
  target_link_libraries(proteus_physics3d_bullet_test PRIVATE proteus-physics3d-bullet)
  target_compile_features(proteus_physics3d_bullet_test PRIVATE cxx_std_17)
  add_executable(proteus_physics3d_bullet_c_test tests/physics3d_bullet_c_test.c)
  target_link_libraries(proteus_physics3d_bullet_c_test PRIVATE proteus-physics3d-bullet)
  add_executable(proteus_scene_physics3d_test tests/scene_physics3d_test.cpp)
  target_link_libraries(proteus_scene_physics3d_test PRIVATE proteus-physics3d-scene)
  target_compile_features(proteus_scene_physics3d_test PRIVATE cxx_std_17)
endif()

install(DIRECTORY include/ DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})
install(EXPORT ProteusEngineTargets NAMESPACE Proteus:: DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/ProteusEngine)
configure_package_config_file(cmake/ProteusEngineConfig.cmake.in ${CMAKE_CURRENT_BINARY_DIR}/ProteusEngineConfig.cmake
  INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/ProteusEngine)
write_basic_package_version_file(${CMAKE_CURRENT_BINARY_DIR}/ProteusEngineConfigVersion.cmake VERSION ${PROJECT_VERSION} COMPATIBILITY SameMajorVersion)
install(FILES ${CMAKE_CURRENT_BINARY_DIR}/ProteusEngineConfig.cmake ${CMAKE_CURRENT_BINARY_DIR}/ProteusEngineConfigVersion.cmake
  DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/ProteusEngine)
install(DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/../proteus-toolchain/modules/"
  DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/ProteusEngine/modules
  FILES_MATCHING PATTERN "*.cmake")

if(PROTEUS_ENGINE_BUILD_EXAMPLES)
  add_subdirectory(examples/hello)
endif()
if(PROTEUS_ENGINE_BUILD_TESTS)
  add_executable(proteus_engine_types_test tests/engine_types_test.cpp)
  target_include_directories(proteus_engine_types_test PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include)
  target_compile_features(proteus_engine_types_test PRIVATE cxx_std_17)
  add_executable(proteus_core_services_test tests/core_services_test.c)
  target_link_libraries(proteus_core_services_test PRIVATE proteus-engine)
  add_executable(proteus_scene_component_test tests/scene_component_test.cpp)
  target_link_libraries(proteus_scene_component_test PRIVATE proteus-scene)
  target_compile_features(proteus_scene_component_test PRIVATE cxx_std_17)
  if(TARGET proteus-filesystem-sdl2)
    add_executable(proteus_filesystem_link_probe tests/filesystem_link_probe.c)
    target_link_libraries(proteus_filesystem_link_probe PRIVATE proteus-filesystem-sdl2)
  endif()
  if(TARGET proteus-threading-sdl2)
    add_executable(proteus_threading_link_probe tests/threading_link_probe.c)
    target_link_libraries(proteus_threading_link_probe PRIVATE proteus-threading-sdl2)
  endif()
  if(TARGET proteus-net AND NOT CMAKE_CROSSCOMPILING)
    add_executable(proteus_network_loopback_test tests/network_loopback_test.cpp)
    target_link_libraries(proteus_network_loopback_test PRIVATE proteus-net)
    target_compile_features(proteus_network_loopback_test PRIVATE cxx_std_17)
    if(TARGET proteus-debug-protocol)
      target_link_libraries(proteus_network_loopback_test PRIVATE proteus-debug-protocol)
      target_compile_definitions(proteus_network_loopback_test PRIVATE PROTEUS_TEST_DEBUG_PROTOCOL=1)
    else()
      target_compile_definitions(proteus_network_loopback_test PRIVATE PROTEUS_TEST_DEBUG_PROTOCOL=0)
    endif()
  endif()
endif()
if(PROTEUS_ENGINE_BUILD_TESTS AND CMAKE_CROSSCOMPILING AND TARGET proteus-scene-json)
  # Cross builds do not execute CTest binaries, but still link the public scene
  # JSON API against the selected target JsonCpp package or source build.
  add_executable(proteus_scene_json_link_probe tests/scene_json_link_probe.cpp)
  target_link_libraries(proteus_scene_json_link_probe PRIVATE proteus-scene-json)
  target_compile_features(proteus_scene_json_link_probe PRIVATE cxx_std_17)
endif()
if(PROTEUS_ENGINE_BUILD_TESTS AND NOT CMAKE_CROSSCOMPILING)
  enable_testing()
  if(PROTEUS_ENGINE_HAS_LIBPNG_IMAGE)
    add_executable(proteus_image_png_test tests/image_png_test.cpp)
    target_link_libraries(proteus_image_png_test PRIVATE proteus-sdl2-image)
    target_compile_definitions(proteus_image_png_test PRIVATE
      PROTEUS_TEST_PNG_PATH="${CMAKE_CURRENT_SOURCE_DIR}/../templates/proteus-game-testbed/assets/icon.png")
    add_test(NAME image_libpng_decode COMMAND proteus_image_png_test)
  endif()
  if(TARGET proteus-physics2d-box2d)
    add_test(NAME physics2d_box2d_world COMMAND proteus_physics2d_box2d_test)
    add_test(NAME physics2d_box2d_c_abi COMMAND proteus_physics2d_box2d_c_test)
  endif()
  if(TARGET proteus-physics2d-scene)
    add_test(NAME physics2d_scene_sync COMMAND proteus_scene_physics2d_test)
  endif()
  if(TARGET proteus-physics3d-bullet)
    add_test(NAME physics3d_bullet_world COMMAND proteus_physics3d_bullet_test)
    add_test(NAME physics3d_bullet_c_abi COMMAND proteus_physics3d_bullet_c_test)
    add_test(NAME physics3d_scene_sync COMMAND proteus_scene_physics3d_test)
  endif()
  if(TARGET proteus_sdl2_portlib_test)
    add_test(NAME sdl2_portlib_checks COMMAND proteus_sdl2_portlib_test)
    set_tests_properties(sdl2_portlib_checks PROPERTIES
      ENVIRONMENT "SDL_VIDEODRIVER=dummy;SDL_AUDIODRIVER=dummy")
  endif()
  add_test(NAME engine_types COMMAND proteus_engine_types_test)
  add_test(NAME core_clock_and_logging COMMAND proteus_core_services_test)
  add_test(NAME scene_component_lifecycle COMMAND proteus_scene_component_test)
  if(TARGET proteus-filesystem-sdl2)
    add_executable(proteus_filesystem_test tests/filesystem_test.cpp)
    target_link_libraries(proteus_filesystem_test PRIVATE proteus-filesystem-sdl2)
    target_compile_features(proteus_filesystem_test PRIVATE cxx_std_17)
    add_test(NAME filesystem_sdl2_io COMMAND proteus_filesystem_test)
  endif()
  if(TARGET proteus-threading-sdl2)
    add_executable(proteus_threading_test tests/threading_test.cpp)
    target_link_libraries(proteus_threading_test PRIVATE proteus-threading-sdl2)
    target_compile_features(proteus_threading_test PRIVATE cxx_std_17)
    add_test(NAME threading_sdl2 COMMAND proteus_threading_test)
  endif()
  if(TARGET proteus_network_loopback_test)
    add_test(NAME network_tcp_framing COMMAND proteus_network_loopback_test)
  endif()
  add_executable(proteus_gx_texture_tiling_test tests/gfx_gx_texture_tiling_test.cpp)
  target_compile_features(proteus_gx_texture_tiling_test PRIVATE cxx_std_17)
  add_test(NAME gx_rgba8_texture_tiling COMMAND proteus_gx_texture_tiling_test)
  add_executable(proteus_gx_scissor_test tests/gfx_gx_scissor_test.cpp)
  target_compile_features(proteus_gx_scissor_test PRIVATE cxx_std_17)
  add_test(NAME gx_scissor_clipping COMMAND proteus_gx_scissor_test)
  add_executable(proteus_rsx_color_test tests/rsx_color_test.cpp)
  target_compile_features(proteus_rsx_color_test PRIVATE cxx_std_17)
  add_test(NAME rsx_color_packing COMMAND proteus_rsx_color_test)
  add_executable(proteus_rsx_matrix_test tests/rsx_matrix_test.cpp)
  target_compile_features(proteus_rsx_matrix_test PRIVATE cxx_std_17)
  add_test(NAME rsx_mvp_validation COMMAND proteus_rsx_matrix_test)
  add_executable(proteus_gx2_state_test tests/gx2_state_test.cpp)
  target_compile_features(proteus_gx2_state_test PRIVATE cxx_std_17)
  add_test(NAME gx2_display_target_state COMMAND proteus_gx2_state_test)
  add_executable(proteus_texture_upload_test tests/texture_upload_test.cpp)
  target_compile_features(proteus_texture_upload_test PRIVATE cxx_std_17)
  add_test(NAME gfx_texture_upload_rows COMMAND proteus_texture_upload_test)
  add_executable(proteus_gfx_memory_budget_test tests/gfx_memory_budget_test.cpp)
  target_include_directories(proteus_gfx_memory_budget_test PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include)
  target_compile_features(proteus_gfx_memory_budget_test PRIVATE cxx_std_17)
  find_package(Threads REQUIRED)
  target_link_libraries(proteus_gfx_memory_budget_test PRIVATE Threads::Threads)
  add_test(NAME gfx_memory_budget COMMAND proteus_gfx_memory_budget_test)
  add_executable(proteus_gx2_shader_contract_test tests/gx2_shader_contract_test.cpp)
  target_compile_features(proteus_gx2_shader_contract_test PRIVATE cxx_std_17)
  add_test(NAME gx2_shader_contract
    COMMAND proteus_gx2_shader_contract_test "${CMAKE_CURRENT_SOURCE_DIR}/shaders/gx2")
  find_program(PROTEUS_GLSLANG_VALIDATOR_EXECUTABLE glslangValidator)
  if(PROTEUS_GLSLANG_VALIDATOR_EXECUTABLE)
    foreach(shader_stage IN ITEMS
        basic.vert basic.frag textured.vert textured.frag mvp.vert mvp_textured.vert)
      if(shader_stage MATCHES "\\.vert$")
        set(shader_language_stage vert)
      else()
        set(shader_language_stage frag)
      endif()
      string(REPLACE "." "_" shader_test_suffix "${shader_stage}")
      add_test(NAME "gx2_glsl_${shader_test_suffix}"
        COMMAND "${PROTEUS_GLSLANG_VALIDATOR_EXECUTABLE}" -S "${shader_language_stage}"
          "${CMAKE_CURRENT_SOURCE_DIR}/shaders/gx2/${shader_stage}")
    endforeach()
    foreach(shader_pair IN ITEMS basic/basic textured/textured mvp/basic mvp_textured/textured)
      string(REPLACE "/" "_" shader_pair_suffix "${shader_pair}")
      string(REPLACE "/" ";" shader_pair_stages "${shader_pair}")
      list(GET shader_pair_stages 0 shader_vertex_base)
      list(GET shader_pair_stages 1 shader_fragment_base)
      add_test(NAME "gx2_glsl_link_${shader_pair_suffix}"
        COMMAND "${PROTEUS_GLSLANG_VALIDATOR_EXECUTABLE}" -G
          --auto-map-bindings --auto-map-locations -l
          "${CMAKE_CURRENT_SOURCE_DIR}/shaders/gx2/${shader_vertex_base}.vert"
          "${CMAKE_CURRENT_SOURCE_DIR}/shaders/gx2/${shader_fragment_base}.frag")
    endforeach()
  endif()
  add_executable(proteus_input_action_map_test tests/input_action_map_test.cpp)
  target_link_libraries(proteus_input_action_map_test PRIVATE proteus-input)
  add_test(NAME input_action_map COMMAND proteus_input_action_map_test)
  add_executable(proteus_input_action_map_c_test tests/input_action_map_c_test.c)
  target_link_libraries(proteus_input_action_map_c_test PRIVATE proteus-input)
  add_test(NAME input_action_map_c_abi COMMAND proteus_input_action_map_c_test)
  add_executable(proteus_scene_input_test tests/scene_input_test.cpp)
  target_link_libraries(proteus_scene_input_test PRIVATE proteus-scene)
  add_test(NAME scene_input_dispatch COMMAND proteus_scene_input_test)
  add_executable(proteus_wiiu_scene_input_test tests/wiiu_scene_input_test.cpp)
  target_link_libraries(proteus_wiiu_scene_input_test PRIVATE proteus-scene)
  add_test(NAME wiiu_scene_input_routing COMMAND proteus_wiiu_scene_input_test)
  if(TARGET proteus-ui-sdl2)
    add_executable(proteus_scene_display_ui_test tests/scene_display_ui_test.cpp)
    target_link_libraries(proteus_scene_display_ui_test PRIVATE proteus-ui-sdl2 ${SDL2_TARGET})
    target_compile_definitions(proteus_scene_display_ui_test PRIVATE
      PROTEUS_TEST_ASSET_DIR="${CMAKE_CURRENT_SOURCE_DIR}/../templates/proteus-game-testbed/assets")
    add_test(NAME scene_display_ui_routing COMMAND proteus_scene_display_ui_test)
    set_tests_properties(scene_display_ui_routing PROPERTIES
      ENVIRONMENT "SDL_VIDEODRIVER=dummy;SDL_AUDIODRIVER=dummy")
  endif()
  if(TARGET proteus-scene-json)
    add_executable(proteus_scene_json_test tests/scene_json_test.cpp)
    target_link_libraries(proteus_scene_json_test PRIVATE proteus-scene-json)
    if(TARGET proteus-physics3d-scene)
      target_link_libraries(proteus_scene_json_test PRIVATE proteus-physics3d-scene)
      target_compile_definitions(proteus_scene_json_test PRIVATE PROTEUS_SCENE_JSON_TEST_PHYSICS3D=1)
    endif()
    if(TARGET proteus-physics2d-scene)
      target_link_libraries(proteus_scene_json_test PRIVATE proteus-physics2d-scene)
      target_compile_definitions(proteus_scene_json_test PRIVATE PROTEUS_SCENE_JSON_TEST_PHYSICS2D=1)
    endif()
    add_test(NAME scene_json_runtime_load COMMAND proteus_scene_json_test)
  endif()
  if(TARGET proteus-scene-gltf)
    add_executable(proteus_scene_gltf_renderer_test tests/scene_gltf_renderer_test.cpp)
    target_link_libraries(proteus_scene_gltf_renderer_test PRIVATE proteus-scene-gltf ${SDL2_TARGET})
    target_compile_definitions(proteus_scene_gltf_renderer_test PRIVATE
      PROTEUS_TEST_GLTF_PATH="${CMAKE_CURRENT_SOURCE_DIR}/../templates/proteus-game-testbed/assets/model.gltf")
    add_test(NAME scene_gltf_render COMMAND proteus_scene_gltf_renderer_test)
  endif()
  if(TARGET proteus-gfx-opengl)
    add_executable(proteus_gfx_opengl_test tests/gfx_opengl_test.cpp)
    target_link_libraries(proteus_gfx_opengl_test PRIVATE proteus-gfx-opengl ${SDL2_TARGET} OpenGL::GL)
    add_test(NAME gfx_opengl_reference COMMAND proteus_gfx_opengl_test)
    set_tests_properties(gfx_opengl_reference PROPERTIES
      ENVIRONMENT "SDL_VIDEODRIVER=offscreen")
  endif()
  if(TARGET proteus-gfx-opengl)
    add_executable(proteus_gfx_facade_opengl_test tests/gfx_facade_opengl_test.cpp)
    target_link_libraries(proteus_gfx_facade_opengl_test PRIVATE proteus-gfx SDL2::SDL2 OpenGL::GL)
    add_test(NAME gfx_portable_facade_opengl COMMAND proteus_gfx_facade_opengl_test)
    set_tests_properties(gfx_portable_facade_opengl PROPERTIES ENVIRONMENT "SDL_VIDEODRIVER=offscreen")
    if(TARGET proteus-scene-gltf)
      add_executable(proteus_scene_gltf_depth_test tests/scene_gltf_depth_test.cpp)
      target_link_libraries(proteus_scene_gltf_depth_test PRIVATE proteus-scene-gltf SDL2::SDL2 OpenGL::GL)
      target_compile_definitions(proteus_scene_gltf_depth_test PRIVATE
        PROTEUS_TEST_GLTF_PATH="${CMAKE_CURRENT_SOURCE_DIR}/../templates/proteus-game-testbed/assets/model.gltf")
      add_test(NAME scene_gltf_depth COMMAND proteus_scene_gltf_depth_test)
      set_tests_properties(scene_gltf_depth PROPERTIES ENVIRONMENT "SDL_VIDEODRIVER=offscreen")
    endif()
  endif()
  if(TARGET proteus-gfx-vulkan)
    add_executable(proteus_gfx_vulkan_test tests/gfx_vulkan_test.cpp)
    target_link_libraries(proteus_gfx_vulkan_test PRIVATE proteus-gfx-vulkan)
    add_test(NAME gfx_vulkan_reference COMMAND proteus_gfx_vulkan_test)
  endif()
  if(PROTEUS_ENGINE_HAS_LUA)
    add_executable(proteus_lua_runtime_test tests/lua_runtime_test.cpp)
    target_link_libraries(proteus_lua_runtime_test PRIVATE proteus-lua)
    add_test(NAME lua_runtime COMMAND proteus_lua_runtime_test)
  endif()
  add_executable(proteus_gfx_sdl2_test tests/gfx_sdl2_test.cpp)
  target_link_libraries(proteus_gfx_sdl2_test PRIVATE proteus-gfx-sdl2 SDL2::SDL2)
  add_test(NAME gfx_sdl2_geometry COMMAND proteus_gfx_sdl2_test)
  set_tests_properties(gfx_sdl2_geometry PROPERTIES ENVIRONMENT "SDL_VIDEODRIVER=dummy")
  add_executable(proteus_gfx_facade_test tests/gfx_facade_test.cpp)
  target_link_libraries(proteus_gfx_facade_test PRIVATE proteus-gfx SDL2::SDL2)
  add_test(NAME gfx_portable_facade COMMAND proteus_gfx_facade_test)
  set_tests_properties(gfx_portable_facade PROPERTIES ENVIRONMENT "SDL_VIDEODRIVER=dummy")
  add_executable(proteus_engine_core_test tests/core_test.c)
  target_link_libraries(proteus_engine_core_test PRIVATE proteus-engine)
  add_test(NAME engine_core COMMAND proteus_engine_core_test "${PROJECT_VERSION}")
  if(TARGET proteus-sdl2)
    add_executable(proteus_input_sdl2_test tests/input_sdl2_test.cpp)
    target_link_libraries(proteus_input_sdl2_test PRIVATE proteus-sdl2 SDL2::SDL2)
    add_test(NAME input_sdl2_c_abi COMMAND proteus_input_sdl2_test)
    set_tests_properties(input_sdl2_c_abi PROPERTIES
      ENVIRONMENT "SDL_VIDEODRIVER=dummy;SDL_AUDIODRIVER=dummy")
  endif()
  add_executable(proteus_sdl2_probe tests/sdl2_probe.c)
  target_link_libraries(proteus_sdl2_probe PRIVATE SDL2::SDL2)
  add_test(NAME sdl2_probe COMMAND proteus_sdl2_probe)
  set_tests_properties(sdl2_probe PROPERTIES ENVIRONMENT "SDL_VIDEODRIVER=dummy;SDL_AUDIODRIVER=dummy")
  add_executable(proteus_sdl_compat_fallback tests/sdl_compat_fallback.c src/compat/sdl2_compat.c)
  target_include_directories(proteus_sdl_compat_fallback PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include)
  target_compile_definitions(proteus_sdl_compat_fallback PRIVATE PROTEUS_SDL_FORCE_COMPAT=1)
  target_link_libraries(proteus_sdl_compat_fallback PRIVATE SDL2::SDL2)
  add_test(NAME sdl_compat_fallback COMMAND proteus_sdl_compat_fallback)
  add_executable(proteus_support_test tests/support_test.c)
  target_link_libraries(proteus_support_test PRIVATE proteus-sdl2 proteus-raylib-sdl2 SDL2::SDL2)
  target_compile_definitions(proteus_support_test PRIVATE
    PROTEUS_HAS_IMAGE=$<BOOL:${PROTEUS_ENGINE_HAS_IMAGE}>
    PROTEUS_HAS_MIXER=$<BOOL:${PROTEUS_ENGINE_HAS_MIXER}>
    PROTEUS_HAS_TTF=$<BOOL:${PROTEUS_ENGINE_HAS_TTF}>
    PROTEUS_HAS_NET=$<BOOL:${PROTEUS_ENGINE_HAS_NET}>
    PROTEUS_HAS_RAYLIB=$<BOOL:${PROTEUS_ENGINE_HAS_RAYLIB}>)
  if(PROTEUS_ENGINE_HAS_IMAGE)
    target_link_libraries(proteus_support_test PRIVATE proteus-sdl2-image)
  endif()
  if(PROTEUS_ENGINE_HAS_MIXER)
    target_link_libraries(proteus_support_test PRIVATE proteus-sdl2-mixer)
  endif()
  if(PROTEUS_ENGINE_HAS_TTF)
    target_link_libraries(proteus_support_test PRIVATE proteus-sdl2-ttf)
  endif()
  if(PROTEUS_ENGINE_HAS_NET)
    target_link_libraries(proteus_support_test PRIVATE proteus-net)
  endif()
  if(PROTEUS_ENGINE_HAS_RAYLIB)
    target_link_libraries(proteus_support_test PRIVATE proteus-raylib)
  endif()
  add_test(NAME engine_support COMMAND proteus_support_test)
  set_tests_properties(engine_support PROPERTIES ENVIRONMENT "SDL_VIDEODRIVER=dummy;SDL_AUDIODRIVER=dummy")
endif()
