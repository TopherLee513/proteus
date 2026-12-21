# Find the SDL2 port for the selected Proteus target.
#
# Resolution order: explicit and discovered SDK/community portlib roots,
# remaining SDK root, then Proteus-managed overlay. Native builds may then use
# normal CMake/pkg-config discovery. Cross builds never fall back to host
# package discovery.
include(FindPackageHandleStandardArgs)

# NXDK advertises an MSVC-compatible compiler version, so SDL headers enable
# Microsoft SAL annotations even though NXDK does not ship <sal.h>. SDL's
# compatibility switch removes those annotations for all consumers of its
# imported target, matching the flags used to build the NXDK SDL2 port.
function(_proteus_configure_sdl2_platform_target)
  if(NOT _proteus_sdl2_platform STREQUAL "xbox" AND
     NOT _proteus_sdl2_platform STREQUAL "ps3")
    return()
  endif()
  foreach(_target SDL2::SDL2 SDL2::SDL2-static)
    if(TARGET "${_target}")
      get_target_property(_aliased_target "${_target}" ALIASED_TARGET)
      if(_aliased_target)
        set(_property_target "${_aliased_target}")
      else()
        set(_property_target "${_target}")
      endif()
      if(_proteus_sdl2_platform STREQUAL "xbox")
        set_property(TARGET "${_property_target}" APPEND PROPERTY
          INTERFACE_COMPILE_DEFINITIONS SDL_DISABLE_ANALYZE_MACROS)
      elseif(_proteus_sdl2_platform STREQUAL "ps3")
        # Newer PSL1GHT SDL2 builds use pthread mutexes inside SDL_malloc.
        # The SDK package config omits that static dependency, so consumers
        # otherwise fail with unresolved pthread_mutex_* symbols.
        set_property(TARGET "${_property_target}" APPEND PROPERTY
          INTERFACE_LINK_LIBRARIES pthread)
      endif()
    endif()
  endforeach()
endfunction()

# Some community SDK CMake packages are generated in CI and retain that
# builder's absolute prefix. Keep the package's transitive link metadata, but
# relocate its imported files and include roots to the selected SDK portlib.
function(_proteus_relocate_sdl2_config_targets)
  get_property(_targets DIRECTORY PROPERTY IMPORTED_TARGETS)
  foreach(_target IN LISTS _targets)
    if(NOT _target MATCHES "^SDL2::")
      continue()
    endif()

    get_target_property(_includes "${_target}" INTERFACE_INCLUDE_DIRECTORIES)
    if(_includes)
      set(_fixed_includes)
      foreach(_include IN LISTS _includes)
        if(EXISTS "${_include}")
          list(APPEND _fixed_includes "${_include}")
          continue()
        endif()
        get_filename_component(_leaf "${_include}" NAME)
        set(_replacement)
        foreach(_root IN LISTS _proteus_sdl2_roots)
          foreach(_candidate "${_root}/include/${_leaf}" "${_root}/include/SDL2" "${_root}/include")
            if(IS_DIRECTORY "${_candidate}")
              set(_replacement "${_candidate}")
              break()
            endif()
          endforeach()
          if(_replacement)
            break()
          endif()
        endforeach()
        if(_replacement)
          list(APPEND _fixed_includes "${_replacement}")
        else()
          message(FATAL_ERROR
            "SDK SDL2 package target ${_target} references missing include directory '${_include}', "
            "and no replacement exists under: ${_proteus_sdl2_roots}")
        endif()
      endforeach()
      set_property(TARGET "${_target}" PROPERTY INTERFACE_INCLUDE_DIRECTORIES "${_fixed_includes}")
    endif()

    foreach(_location_property IMPORTED_LOCATION IMPORTED_LOCATION_RELEASE IMPORTED_LOCATION_DEBUG
                               IMPORTED_LOCATION_RELWITHDEBINFO IMPORTED_LOCATION_MINSIZEREL)
      get_target_property(_location "${_target}" "${_location_property}")
      if(NOT _location OR EXISTS "${_location}")
        continue()
      endif()
      get_filename_component(_filename "${_location}" NAME)
      foreach(_root IN LISTS _proteus_sdl2_roots)
        foreach(_candidate "${_root}/lib/${_filename}" "${_root}/lib64/${_filename}")
          if(EXISTS "${_candidate}")
            set_property(TARGET "${_target}" PROPERTY "${_location_property}" "${_candidate}")
            break()
          endif()
        endforeach()
        get_target_property(_updated_location "${_target}" "${_location_property}")
        if(_updated_location AND EXISTS "${_updated_location}")
          break()
        endif()
      endforeach()
    endforeach()
  endforeach()
endfunction()

set(_proteus_sdl2_platform "${PROTEUS_PLATFORM}")
string(TOLOWER "${_proteus_sdl2_platform}" _proteus_sdl2_platform)
if(_proteus_sdl2_platform STREQUAL "psvita")
  set(_proteus_sdl2_platform vita)
endif()

include("${CMAKE_CURRENT_LIST_DIR}/ProteusPortlibs.cmake")
proteus_get_dependency_roots(_proteus_sdl2_roots)

set(_proteus_sdl2_config_paths)
foreach(_root IN LISTS _proteus_sdl2_roots)
  list(APPEND _proteus_sdl2_config_paths
    "${_root}/lib/cmake/SDL2" "${_root}/lib64/cmake/SDL2"
    "${_root}/share/SDL2/cmake" "${_root}/cmake")
endforeach()

if(_proteus_sdl2_roots)
  find_package(SDL2 CONFIG QUIET NO_MODULE PATHS ${_proteus_sdl2_config_paths} NO_DEFAULT_PATH)
  if(TARGET SDL2::SDL2 OR TARGET SDL2::SDL2-static)
    _proteus_relocate_sdl2_config_targets()
  endif()
endif()

if(TARGET SDL2::SDL2-static AND NOT TARGET SDL2::SDL2)
  add_library(SDL2::SDL2 INTERFACE IMPORTED)
  set_property(TARGET SDL2::SDL2 PROPERTY INTERFACE_LINK_LIBRARIES SDL2::SDL2-static)
endif()
if(TARGET SDL2::SDL2 OR TARGET SDL2::SDL2-static)
  _proteus_configure_sdl2_platform_target()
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
    _proteus_configure_sdl2_platform_target()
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
  _proteus_configure_sdl2_platform_target()
  set(SDL2_TARGET SDL2::SDL2)
endif()
mark_as_advanced(SDL2_INCLUDE_DIR SDL2_LIBRARY)
