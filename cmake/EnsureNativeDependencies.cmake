include("${CMAKE_CURRENT_LIST_DIR}/NativeDependencyPins.cmake")
get_filename_component(PROTEUS_REPO_DIR "${CMAKE_CURRENT_LIST_DIR}/.." ABSOLUTE)
string(SHA256 PROTEUS_NATIVE_DEPS_ID
  "${PROTEUS_NATIVE_DEPS_PINS};C=${CMAKE_C_COMPILER}:${CMAKE_C_COMPILER_VERSION};CXX=${CMAKE_CXX_COMPILER}:${CMAKE_CXX_COMPILER_VERSION};target=${CMAKE_SYSTEM_PROCESSOR}")
set(_proteus_legacy_native_prefix "${PROTEUS_REPO_DIR}/build/host-deps")
set(_proteus_default_native_prefix "${PROTEUS_REPO_DIR}/build/dependencies/native")
if(NOT DEFINED PROTEUS_NATIVE_DEPS_PREFIX)
  if(DEFINED PROTEUS_HOST_PREFIX)
    set(PROTEUS_NATIVE_DEPS_PREFIX "${PROTEUS_HOST_PREFIX}" CACHE PATH
      "Installed native Workbench and Engine dependencies")
  elseif(EXISTS "${_proteus_legacy_native_prefix}/.proteus-host-deps-stamp")
    set(PROTEUS_NATIVE_DEPS_PREFIX "${_proteus_legacy_native_prefix}" CACHE PATH
      "Installed native Workbench and Engine dependencies")
  else()
    set(PROTEUS_NATIVE_DEPS_PREFIX "${_proteus_default_native_prefix}" CACHE PATH
      "Installed native Workbench and Engine dependencies")
  endif()
endif()
if(NOT DEFINED PROTEUS_NATIVE_DEPS_BUILD)
  if(DEFINED PROTEUS_HOST_DEPS_BUILD)
    set(PROTEUS_NATIVE_DEPS_BUILD "${PROTEUS_HOST_DEPS_BUILD}" CACHE PATH
      "Native dependency source/build tree")
  else()
    set(PROTEUS_NATIVE_DEPS_BUILD "${PROTEUS_REPO_DIR}/build/_deps/dependencies/native" CACHE PATH
      "Native dependency source/build tree")
  endif()
endif()
if(EXISTS "${PROTEUS_NATIVE_DEPS_BUILD}/CMakeCache.txt")
  file(STRINGS "${PROTEUS_NATIVE_DEPS_BUILD}/CMakeCache.txt" _native_deps_source REGEX "^CMAKE_HOME_DIRECTORY:INTERNAL=")
  string(REPLACE "CMAKE_HOME_DIRECTORY:INTERNAL=" "" _native_deps_source "${_native_deps_source}")
  if(NOT _native_deps_source STREQUAL "${PROTEUS_REPO_DIR}/dependencies/host")
    message(STATUS "Moving native dependency build tree to a fresh directory because its source path changed")
    set(PROTEUS_NATIVE_DEPS_BUILD "${PROTEUS_REPO_DIR}/build/_deps/dependencies/native" CACHE PATH
      "Native dependency source/build tree" FORCE)
  endif()
endif()
# Preserve older CMake consumers while presenting the shared host/Engine bundle
# under native-dependency names in current configurations.
set(PROTEUS_HOST_PREFIX "${PROTEUS_NATIVE_DEPS_PREFIX}" CACHE PATH
  "Deprecated alias for PROTEUS_NATIVE_DEPS_PREFIX" FORCE)
set(PROTEUS_HOST_DEPS_BUILD "${PROTEUS_NATIVE_DEPS_BUILD}" CACHE PATH
  "Deprecated alias for PROTEUS_NATIVE_DEPS_BUILD" FORCE)

function(proteus_ensure_native_dependencies)
  if(CMAKE_CROSSCOMPILING)
    return()
  endif()
  set(stamp "${PROTEUS_NATIVE_DEPS_PREFIX}/.proteus-native-deps-stamp")
  if(EXISTS "${stamp}" AND EXISTS "${PROTEUS_NATIVE_DEPS_PREFIX}/lib/cmake/SDL2/SDL2Config.cmake")
    file(READ "${stamp}" current)
    string(STRIP "${current}" current)
    if(current STREQUAL "${PROTEUS_NATIVE_DEPS_ID}")
      set(PROTEUS_HOST_PREFIX "${PROTEUS_NATIVE_DEPS_PREFIX}" PARENT_SCOPE)
      set(PROTEUS_NATIVE_DEPS_PREFIX "${PROTEUS_NATIVE_DEPS_PREFIX}" PARENT_SCOPE)
      return()
    endif()
  endif()
  # Migrate a complete legacy prefix only when its old dependency stamp and
  # build cache prove that it was built from these pins with this same compiler.
  set(legacy_stamp "${PROTEUS_NATIVE_DEPS_PREFIX}/.proteus-host-deps-stamp")
  set(legacy_cache "${PROTEUS_REPO_DIR}/build/_deps/host-deps-build/CMakeCache.txt")
  if(EXISTS "${legacy_stamp}" AND EXISTS "${legacy_cache}" AND
     EXISTS "${PROTEUS_NATIVE_DEPS_PREFIX}/lib/cmake/SDL2/SDL2Config.cmake")
    file(READ "${legacy_stamp}" legacy_id)
    string(STRIP "${legacy_id}" legacy_id)
    file(STRINGS "${legacy_cache}" old_c REGEX "^CMAKE_C_COMPILER:[^=]+=")
    file(STRINGS "${legacy_cache}" old_cxx REGEX "^CMAKE_CXX_COMPILER:[^=]+=")
    string(REGEX REPLACE "^[^=]+=" "" old_c "${old_c}")
    string(REGEX REPLACE "^[^=]+=" "" old_cxx "${old_cxx}")
    if(legacy_id STREQUAL PROTEUS_NATIVE_DEPS_PINS AND
       old_c STREQUAL CMAKE_C_COMPILER AND old_cxx STREQUAL CMAKE_CXX_COMPILER)
      file(WRITE "${stamp}" "${PROTEUS_NATIVE_DEPS_ID}\n")
      message(STATUS "Migrated the complete native dependency prefix after matching legacy pins and compiler")
      set(PROTEUS_HOST_PREFIX "${PROTEUS_NATIVE_DEPS_PREFIX}" PARENT_SCOPE)
      set(PROTEUS_NATIVE_DEPS_PREFIX "${PROTEUS_NATIVE_DEPS_PREFIX}" PARENT_SCOPE)
      return()
    endif()
  endif()
  find_program(PROTEUS_NINJA ninja)
  if(PROTEUS_NINJA)
    set(generator Ninja)
  else()
    set(generator "Unix Makefiles")
  endif()
  message(STATUS "Building native Workbench/Engine dependencies into ${PROTEUS_NATIVE_DEPS_PREFIX}")
  execute_process(
    COMMAND "${CMAKE_COMMAND}" -S "${PROTEUS_REPO_DIR}/dependencies/host" -B "${PROTEUS_NATIVE_DEPS_BUILD}"
      -G "${generator}"
      -DCMAKE_BUILD_TYPE=Release
      -DCMAKE_INSTALL_PREFIX=${PROTEUS_NATIVE_DEPS_PREFIX}
      -DCMAKE_C_COMPILER=${CMAKE_C_COMPILER}
      -DCMAKE_CXX_COMPILER=${CMAKE_CXX_COMPILER}
    RESULT_VARIABLE configure_rc)
  if(configure_rc)
    message(FATAL_ERROR "Host dependency configure failed (${configure_rc})")
  endif()
  execute_process(
    COMMAND "${CMAKE_COMMAND}" --build "${PROTEUS_NATIVE_DEPS_BUILD}" --parallel 2
    RESULT_VARIABLE build_rc)
  if(build_rc)
    message(FATAL_ERROR "Host dependency build failed (${build_rc})")
  endif()
  file(WRITE "${stamp}" "${PROTEUS_NATIVE_DEPS_ID}\n")
  set(PROTEUS_HOST_PREFIX "${PROTEUS_NATIVE_DEPS_PREFIX}" PARENT_SCOPE)
  set(PROTEUS_NATIVE_DEPS_PREFIX "${PROTEUS_NATIVE_DEPS_PREFIX}" PARENT_SCOPE)
endfunction()
