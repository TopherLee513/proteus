# Find the SDL2 port for the selected Proteus target.
#
# Resolution order: explicit portlib root, Proteus overlay, SDK root and known
# SDK portlib locations. Native builds may then use normal CMake/pkg-config
# discovery. Cross builds never fall back to host package discovery.
include(FindPackageHandleStandardArgs)

set(_proteus_sdl2_platform "${PROTEUS_PLATFORM}")
string(TOLOWER "${_proteus_sdl2_platform}" _proteus_sdl2_platform)
if(_proteus_sdl2_platform STREQUAL "psvita")
  set(_proteus_sdl2_platform vita)
endif()

set(_proteus_sdl2_roots)
if(PROTEUS_PORTLIB_ROOT)
  list(APPEND _proteus_sdl2_roots "${PROTEUS_PORTLIB_ROOT}")
endif()
if(PROTEUS_PREFIX)
  list(APPEND _proteus_sdl2_roots "${PROTEUS_PREFIX}")
endif()
if(PROTEUS_SDK_ROOT)
  list(APPEND _proteus_sdl2_roots "${PROTEUS_SDK_ROOT}")
endif()

if(_proteus_sdl2_platform MATCHES "^(wii|gamecube)$" AND DEFINED ENV{DEVKITPRO})
  list(APPEND _proteus_sdl2_roots "$ENV{DEVKITPRO}/portlibs/${_proteus_sdl2_platform}")
elseif(_proteus_sdl2_platform STREQUAL "wiiu" AND DEFINED ENV{DEVKITPRO})
  list(APPEND _proteus_sdl2_roots "$ENV{DEVKITPRO}/portlibs/wiiu")
elseif(_proteus_sdl2_platform STREQUAL "ps3")
  foreach(_root_var PS3DEV PSL1GHT)
    if(DEFINED ENV{${_root_var}})
      list(APPEND _proteus_sdl2_roots "$ENV{${_root_var}}/portlibs/ppu")
    endif()
  endforeach()
elseif(_proteus_sdl2_platform STREQUAL "xbox" AND DEFINED ENV{NXDK})
  # nxdk does not define a universal SDL2 install layout. Check common local
  # port locations while allowing PROTEUS_PORTLIB_ROOT to take precedence.
  list(APPEND _proteus_sdl2_roots "$ENV{NXDK}/ports/SDL2" "$ENV{NXDK}/ports/sdl2")
endif()
list(REMOVE_DUPLICATES _proteus_sdl2_roots)

set(_proteus_sdl2_config_paths)
foreach(_root IN LISTS _proteus_sdl2_roots)
  list(APPEND _proteus_sdl2_config_paths
    "${_root}/lib/cmake/SDL2" "${_root}/lib64/cmake/SDL2"
    "${_root}/share/SDL2/cmake" "${_root}/cmake")
endforeach()

if(_proteus_sdl2_roots)
  find_package(SDL2 CONFIG QUIET NO_MODULE PATHS ${_proteus_sdl2_config_paths} NO_DEFAULT_PATH)
endif()

if(TARGET SDL2::SDL2-static AND NOT TARGET SDL2::SDL2)
  add_library(SDL2::SDL2 INTERFACE IMPORTED)
  set_property(TARGET SDL2::SDL2 PROPERTY INTERFACE_LINK_LIBRARIES SDL2::SDL2-static)
endif()
if(TARGET SDL2::SDL2 OR TARGET SDL2::SDL2-static)
  get_property(_proteus_sdl2_shared_supported GLOBAL PROPERTY TARGET_SUPPORTS_SHARED_LIBS)
  if(NOT _proteus_sdl2_shared_supported AND TARGET SDL2::SDL2-static)
    set(SDL2_TARGET SDL2::SDL2-static)
  else()
    set(SDL2_TARGET SDL2::SDL2)
  endif()
  set(SDL2_FOUND TRUE)
  return()
endif()

# Host package discovery is intentional only for native profiles. Do not let a
# console build accidentally consume the host's SDL headers or libraries.
if(NOT CMAKE_CROSSCOMPILING)
  find_package(SDL2 CONFIG QUIET NO_MODULE)
  if(TARGET SDL2::SDL2-static AND NOT TARGET SDL2::SDL2)
    add_library(SDL2::SDL2 INTERFACE IMPORTED)
    set_property(TARGET SDL2::SDL2 PROPERTY INTERFACE_LINK_LIBRARIES SDL2::SDL2-static)
  endif()
  if(TARGET SDL2::SDL2 OR TARGET SDL2::SDL2-static)
    set(SDL2_TARGET SDL2::SDL2)
    set(SDL2_FOUND TRUE)
    return()
  endif()
  find_package(PkgConfig QUIET)
  if(PkgConfig_FOUND)
    pkg_check_modules(ProteusSDL2 QUIET IMPORTED_TARGET sdl2)
  endif()
  if(TARGET PkgConfig::ProteusSDL2)
    add_library(SDL2::SDL2 INTERFACE IMPORTED)
    set_property(TARGET SDL2::SDL2 PROPERTY INTERFACE_LINK_LIBRARIES PkgConfig::ProteusSDL2)
    set(SDL2_TARGET SDL2::SDL2)
    set(SDL2_FOUND TRUE)
    set(SDL2_VERSION "${ProteusSDL2_VERSION}")
    return()
  endif()
endif()

# Raw SDK/overlay lookup supports ports that ship headers and archives without
# a CMake config package. CMAKE_FIND_ROOT_PATH remains active for cross builds.
set(_proteus_sdl2_include_paths)
set(_proteus_sdl2_library_paths)
foreach(_root IN LISTS _proteus_sdl2_roots)
  list(APPEND _proteus_sdl2_include_paths
    "${_root}/include/SDL2" "${_root}/include" "${_root}/SDL2")
  list(APPEND _proteus_sdl2_library_paths "${_root}/lib" "${_root}/lib64")
endforeach()
if(NOT CMAKE_CROSSCOMPILING)
  find_path(SDL2_INCLUDE_DIR NAMES SDL.h PATHS ${_proteus_sdl2_include_paths} PATH_SUFFIXES SDL2)
  find_library(SDL2_LIBRARY NAMES SDL2 SDL2-static PATHS ${_proteus_sdl2_library_paths})
else()
  find_path(SDL2_INCLUDE_DIR NAMES SDL.h PATHS ${_proteus_sdl2_include_paths} PATH_SUFFIXES SDL2 NO_DEFAULT_PATH)
  find_library(SDL2_LIBRARY NAMES SDL2 SDL2-static PATHS ${_proteus_sdl2_library_paths} NO_DEFAULT_PATH)
endif()

find_package_handle_standard_args(SDL2 REQUIRED_VARS SDL2_LIBRARY SDL2_INCLUDE_DIR)
if(SDL2_FOUND AND NOT TARGET SDL2::SDL2)
  add_library(SDL2::SDL2 UNKNOWN IMPORTED)
  set_target_properties(SDL2::SDL2 PROPERTIES
    IMPORTED_LOCATION "${SDL2_LIBRARY}"
    INTERFACE_INCLUDE_DIRECTORIES "${SDL2_INCLUDE_DIR}")
  if(CMAKE_CROSSCOMPILING)
    message(WARNING "SDL2 resolved as a raw library; verify SDK-specific static transitive link dependencies")
  endif()
endif()
if(SDL2_FOUND AND TARGET SDL2::SDL2)
  set(SDL2_TARGET SDL2::SDL2)
endif()
mark_as_advanced(SDL2_INCLUDE_DIR SDL2_LIBRARY)
