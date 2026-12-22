# Shared resolver for SDL2 companion libraries. Called by FindSDL2_*.cmake.
function(proteus_find_sdl2_component package target header library)
  set(_platform "${PROTEUS_PLATFORM}")
  string(TOLOWER "${_platform}" _platform)
  if(_platform STREQUAL "psvita")
    set(_platform vita)
  endif()

  include("${CMAKE_CURRENT_LIST_DIR}/ProteusPortlibs.cmake")
  proteus_get_dependency_roots(_roots)

  set(_config_paths)
  foreach(_root IN LISTS _roots)
    list(APPEND _config_paths
      "${_root}/lib/cmake/${package}" "${_root}/lib64/cmake/${package}"
      "${_root}/share/${package}/cmake" "${_root}/lib/cmake/SDL2_${package}")
  endforeach()
  if(_roots)
    if(package STREQUAL "SDL2_ttf")
      # Upstream SDL2_ttf 2.24 exports Freetype::Freetype as a link-only
      # dependency but its package config does not create that imported target.
      # Resolve FreeType first so the SDL_ttf target remains consumable.
      find_package(Freetype QUIET MODULE)
    endif()
    # Some upstream vendored SDL companion configs include helper modules by
    # bare filename without adding their own package directory to the module
    # path. Make the selected target package roots available only while
    # loading the config; do not leak them into the caller's host searches.
    set(_saved_module_path "${CMAKE_MODULE_PATH}")
    list(PREPEND CMAKE_MODULE_PATH ${_config_paths})
    find_package(${package} CONFIG QUIET NO_MODULE PATHS ${_config_paths} NO_DEFAULT_PATH)
    set(CMAKE_MODULE_PATH "${_saved_module_path}")
  endif()
  if(package STREQUAL "SDL2_ttf" AND TARGET ${target}-static)
    get_target_property(_ttf_links ${target}-static INTERFACE_LINK_LIBRARIES)
    if(NOT _ttf_links)
      set(_ttf_links)
    endif()
    if(_platform STREQUAL "gamecube" OR _platform STREQUAL "wii" OR _platform STREQUAL "wiiu")
      # devkitPro's shared PPC FreeType archive uses Brotli, but the
      # GameCube, Wii and Wii U generated SDL2_ttf configs omit these
      # private static dependencies.
      set(_freetype_roots)
      foreach(_portlib_root IN LISTS _roots)
        list(APPEND _freetype_roots "${_portlib_root}/../ppc/lib")
      endforeach()
      find_library(_proteus_brotli_decoder NAMES brotlidec PATHS ${_freetype_roots}
        NO_DEFAULT_PATH NO_CMAKE_FIND_ROOT_PATH)
      find_library(_proteus_brotli_common NAMES brotlicommon PATHS ${_freetype_roots}
        NO_DEFAULT_PATH NO_CMAKE_FIND_ROOT_PATH)
      if(_proteus_brotli_decoder AND _proteus_brotli_common)
        list(APPEND _ttf_links "${_proteus_brotli_decoder}" "${_proteus_brotli_common}")
      endif()
    elseif(_platform STREQUAL "ps3")
      # The PS3 FreeType archive uses zlib, missing from this SDK's TTF config.
      set(_freetype_roots)
      foreach(_portlib_root IN LISTS _roots)
        list(APPEND _freetype_roots "${_portlib_root}/lib")
      endforeach()
      find_library(_proteus_freetype_zlib NAMES z PATHS ${_freetype_roots}
        NO_DEFAULT_PATH NO_CMAKE_FIND_ROOT_PATH)
      if(_proteus_freetype_zlib)
        list(APPEND _ttf_links "${_proteus_freetype_zlib}")
      endif()
    endif()
    set_property(TARGET ${target}-static PROPERTY INTERFACE_LINK_LIBRARIES "${_ttf_links}")
  endif()
  if(NOT CMAKE_CROSSCOMPILING AND NOT TARGET ${target} AND NOT TARGET ${target}-static)
    find_package(${package} CONFIG QUIET NO_MODULE)
  endif()
  get_property(_shared_supported GLOBAL PROPERTY TARGET_SUPPORTS_SHARED_LIBS)
  if(NOT _shared_supported AND TARGET ${target}-static)
    if(_platform STREQUAL "wiiu" AND package STREQUAL "SDL2_mixer")
      # The SDK's generated config strips the plus signs from -lstdc++.
      get_target_property(_links ${target}-static INTERFACE_LINK_LIBRARIES)
      if(_links)
        list(TRANSFORM _links REPLACE "^(-l)?stdc$" "stdc++")
        set_property(TARGET ${target}-static PROPERTY INTERFACE_LINK_LIBRARIES "${_links}")
      endif()
    endif()
    set(${package}_FOUND TRUE PARENT_SCOPE)
    set(${package}_TARGET ${target}-static PARENT_SCOPE)
    return()
  endif()
  if(NOT TARGET ${target} AND TARGET ${target}-static)
    add_library(${target} INTERFACE IMPORTED)
    set_property(TARGET ${target} PROPERTY INTERFACE_LINK_LIBRARIES ${target}-static)
  endif()
  if(TARGET ${target})
    set(${package}_FOUND TRUE PARENT_SCOPE)
    set(${package}_TARGET ${target} PARENT_SCOPE)
    return()
  endif()

  # Companion libraries depend on SDL2. Reuse the same resolver so raw archive
  # fallback cannot silently bind a console extension to host SDL2.
  find_package(SDL2 REQUIRED MODULE)
  set(_include_paths)
  set(_library_paths)
  foreach(_root IN LISTS _roots)
    list(APPEND _include_paths "${_root}/include" "${_root}/include/SDL2" "${_root}/SDL2")
    list(APPEND _library_paths "${_root}/lib" "${_root}/lib64")
  endforeach()
  if(CMAKE_CROSSCOMPILING)
    find_path(${package}_INCLUDE_DIR NAMES "${header}" PATHS ${_include_paths} PATH_SUFFIXES SDL2 NO_DEFAULT_PATH)
    find_library(${package}_LIBRARY NAMES "${library}" PATHS ${_library_paths} NO_DEFAULT_PATH)
  else()
    find_path(${package}_INCLUDE_DIR NAMES "${header}" PATHS ${_include_paths} PATH_SUFFIXES SDL2)
    find_library(${package}_LIBRARY NAMES "${library}" PATHS ${_library_paths})
  endif()
  include(FindPackageHandleStandardArgs)
  find_package_handle_standard_args(${package}
    REQUIRED_VARS ${package}_INCLUDE_DIR ${package}_LIBRARY)
  if(${package}_FOUND AND NOT TARGET ${target})
    add_library(${target} UNKNOWN IMPORTED)
    set_target_properties(${target} PROPERTIES
      IMPORTED_LOCATION "${${package}_LIBRARY}"
      INTERFACE_INCLUDE_DIRECTORIES "${${package}_INCLUDE_DIR}"
      INTERFACE_LINK_LIBRARIES "${SDL2_TARGET}")
    set(_proteus_pkgconfig_static_found FALSE)
    if(CMAKE_CROSSCOMPILING)
      # SDKs often install static companion archives without CMake configs.
      # Their .pc files carry essential codec dependencies in Requires.private,
      # so query with --static using the target-only PKG_CONFIG_LIBDIR set by
      # the Proteus toolchain. Do not fall through to host pkg-config search.
      find_package(PkgConfig QUIET)
      if(PkgConfig_FOUND AND PKG_CONFIG_EXECUTABLE)
        execute_process(
          COMMAND "${PKG_CONFIG_EXECUTABLE}" --static --libs "${package}"
          RESULT_VARIABLE _proteus_pkgconfig_result
          OUTPUT_VARIABLE _proteus_pkgconfig_libs
          ERROR_VARIABLE _proteus_pkgconfig_error
          OUTPUT_STRIP_TRAILING_WHITESPACE)
        if(_proteus_pkgconfig_result EQUAL 0 AND _proteus_pkgconfig_libs)
          if(_roots)
            list(GET _roots 0 _proteus_sdk_portlib_root)
          endif()
          if(_platform STREQUAL "vita")
            # VitaSDK's older .pc files embed their default /usr/local prefix
            # even when the SDK was installed elsewhere. Rewrite that vendor
            # prefix to the discovered SDK portlib root before emitting links.
            string(REPLACE "/usr/local/vitasdk/arm-vita-eabi"
              "${_proteus_sdk_portlib_root}" _proteus_pkgconfig_libs
              "${_proteus_pkgconfig_libs}")
          elseif(_platform STREQUAL "ps3")
            # PS3DEV-generated metadata can retain its CI checkout prefix.
            string(REPLACE
              "/home/runner/work/ps3dev/ps3dev/ps3dev/portlibs/ppu"
              "${_proteus_sdk_portlib_root}" _proteus_pkgconfig_libs
              "${_proteus_pkgconfig_libs}")
          endif()
          separate_arguments(_proteus_pkgconfig_link_items UNIX_COMMAND
            "${_proteus_pkgconfig_libs}")
          set(_proteus_filtered_link_items)
          foreach(_item IN LISTS _proteus_pkgconfig_link_items)
            # The imported target already links these archives by resolved
            # absolute path; discard pkg-config's potentially stale -L form.
            if(_item STREQUAL "-lSDL2" OR _item STREQUAL "-l${library}")
              continue()
            endif()
            list(APPEND _proteus_filtered_link_items "${_item}")
          endforeach()
          set_property(TARGET ${target} APPEND PROPERTY
            INTERFACE_LINK_LIBRARIES "${_proteus_filtered_link_items}")
          set(_proteus_pkgconfig_static_found TRUE)
        endif()
      endif()
    endif()
    if(_platform STREQUAL "ps3" AND package STREQUAL "SDL2_mixer")
      # The PS3DEV SDL2_mixer 2.0.4 archive references these bundled codec
      # libraries, but its pkg-config file omits them from Libs.private.
      set(_mixer_codec_libraries)
      set(_mixer_codec_missing)
      foreach(_codec mikmod vorbisfile vorbis ogg)
        string(TOUPPER "${_codec}" _codec_upper)
        find_library(_proteus_ps3_${_codec_upper}_LIBRARY NAMES ${_codec}
          PATHS ${_library_paths} NO_DEFAULT_PATH NO_CMAKE_FIND_ROOT_PATH)
        if(_proteus_ps3_${_codec_upper}_LIBRARY)
          list(APPEND _mixer_codec_libraries "${_proteus_ps3_${_codec_upper}_LIBRARY}")
        else()
          list(APPEND _mixer_codec_missing "${_codec}")
        endif()
      endforeach()
      if(_mixer_codec_missing)
        message(WARNING "PS3 SDL2_mixer is missing transitive codec archives: ${_mixer_codec_missing}")
      else()
        set_property(TARGET ${target} APPEND PROPERTY
          INTERFACE_LINK_LIBRARIES "${_mixer_codec_libraries}")
      endif()
    endif()
    if(_platform STREQUAL "vita" AND package STREQUAL "SDL2_mixer")
      # VitaSDK's SDL2_mixer.pc omits libmodplug even though its archive's
      # libtool metadata records it. The archive also pulls in C++ symbols, so
      # keep both dependencies on the imported target for C and C++ consumers.
      find_library(_proteus_sdl2_mixer_modplug NAMES modplug
        PATHS ${_library_paths} NO_DEFAULT_PATH NO_CMAKE_FIND_ROOT_PATH)
      if(_proteus_sdl2_mixer_modplug)
        set_property(TARGET ${target} APPEND PROPERTY INTERFACE_LINK_LIBRARIES
          "${_proteus_sdl2_mixer_modplug};stdc++")
      endif()
    endif()
    set(${package}_TARGET ${target} PARENT_SCOPE)
    if(CMAKE_CROSSCOMPILING)
      if(_proteus_pkgconfig_static_found)
        message(STATUS "${package} raw archive linked with target pkg-config static dependencies")
      elseif(_platform STREQUAL "ps3" AND package STREQUAL "SDL2_mixer" AND
         NOT _mixer_codec_missing)
        message(STATUS "PS3 SDL2_mixer raw archive linked with MikMod/Vorbis portlib dependencies")
      else()
        message(WARNING "${package} resolved as a raw library; verify SDK-specific static transitive dependencies")
      endif()
    endif()
  endif()
  set(${package}_FOUND "${${package}_FOUND}" PARENT_SCOPE)
  set(${package}_INCLUDE_DIR "${${package}_INCLUDE_DIR}" PARENT_SCOPE)
  set(${package}_LIBRARY "${${package}_LIBRARY}" PARENT_SCOPE)
endfunction()
