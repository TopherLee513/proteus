include("${CMAKE_CURRENT_LIST_DIR}/HostDepsPins.cmake")
get_filename_component(PROTEUS_REPO_DIR "${CMAKE_CURRENT_LIST_DIR}/.." ABSOLUTE)
set(PROTEUS_HOST_PREFIX "${PROTEUS_REPO_DIR}/build/host-deps" CACHE PATH "Installed fetched host libraries")
set(PROTEUS_HOST_DEPS_BUILD "${PROTEUS_REPO_DIR}/build/_deps/host-deps-build" CACHE PATH "Build tree for fetched host libraries")

function(proteus_ensure_host_deps)
  if(CMAKE_CROSSCOMPILING)
    return()
  endif()
  set(stamp "${PROTEUS_HOST_PREFIX}/.proteus-host-deps-stamp")
  if(EXISTS "${stamp}" AND EXISTS "${PROTEUS_HOST_PREFIX}/lib/cmake/SDL2/SDL2Config.cmake")
    file(READ "${stamp}" current)
    string(STRIP "${current}" current)
    if(current STREQUAL "${PROTEUS_HOST_DEPS_ID}")
      set(PROTEUS_HOST_PREFIX "${PROTEUS_HOST_PREFIX}" PARENT_SCOPE)
      return()
    endif()
  endif()
  find_program(PROTEUS_NINJA ninja)
  if(PROTEUS_NINJA)
    set(generator Ninja)
  else()
    set(generator "Unix Makefiles")
  endif()
  message(STATUS "Building fetched host dependencies into ${PROTEUS_HOST_PREFIX}")
  execute_process(
    COMMAND "${CMAKE_COMMAND}" -S "${PROTEUS_REPO_DIR}/host-deps" -B "${PROTEUS_HOST_DEPS_BUILD}"
      -G "${generator}"
      -DCMAKE_BUILD_TYPE=Release
      -DCMAKE_INSTALL_PREFIX=${PROTEUS_HOST_PREFIX}
      -DCMAKE_C_COMPILER=${CMAKE_C_COMPILER}
      -DCMAKE_CXX_COMPILER=${CMAKE_CXX_COMPILER}
    RESULT_VARIABLE configure_rc)
  if(configure_rc)
    message(FATAL_ERROR "Host dependency configure failed (${configure_rc})")
  endif()
  execute_process(
    COMMAND "${CMAKE_COMMAND}" --build "${PROTEUS_HOST_DEPS_BUILD}" --parallel 2
    RESULT_VARIABLE build_rc)
  if(build_rc)
    message(FATAL_ERROR "Host dependency build failed (${build_rc})")
  endif()
  file(WRITE "${stamp}" "${PROTEUS_HOST_DEPS_ID}\n")
  set(PROTEUS_HOST_PREFIX "${PROTEUS_HOST_PREFIX}" PARENT_SCOPE)
endfunction()
