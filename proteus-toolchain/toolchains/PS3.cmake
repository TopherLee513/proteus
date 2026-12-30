# Seed the variable consumed by PS3Dev's vendor file from the manager-selected
# SDK root before inclusion. The vendor file's own fallback walks up from its
# location, which is wrong when CMake is invoked without PS3DEV in its process
# environment or when the toolchain file is nested below the SDK root.
if(PROTEUS_SDK_ROOT)
  set(PS3DEV "${PROTEUS_SDK_ROOT}")
elseif(DEFINED PS3DEV AND NOT "${PS3DEV}" STREQUAL "")
  # Keep an explicit cache/command-line SDK root.
elseif(DEFINED ENV{PS3DEV} AND NOT "$ENV{PS3DEV}" STREQUAL "")
  set(PS3DEV "$ENV{PS3DEV}")
elseif(DEFINED ENV{PS3DEV_ROOT} AND NOT "$ENV{PS3DEV_ROOT}" STREQUAL "")
  set(PS3DEV "$ENV{PS3DEV_ROOT}")
elseif(DEFINED ENV{PSL1GHT} AND NOT "$ENV{PSL1GHT}" STREQUAL "")
  set(PS3DEV "$ENV{PSL1GHT}")
  if(PS3DEV MATCHES "/psl1ght/?$")
    get_filename_component(PS3DEV "${PS3DEV}" DIRECTORY)
  endif()
endif()
if(PS3DEV)
  get_filename_component(PS3DEV "${PS3DEV}" ABSOLUTE)
  set(PS3DEV "${PS3DEV}" CACHE PATH "PS3DEV SDK root" FORCE)
  set(ENV{PS3DEV} "${PS3DEV}")
  if(NOT PROTEUS_SDK_ROOT)
    set(PROTEUS_SDK_ROOT "${PS3DEV}")
  endif()
endif()

proteus_sdk("PS3DEV;PS3DEV_ROOT;PSL1GHT;PSL1GHT_ROOT" "ppu/share/ps3dev/ppu.cmake;ppu/share/ps3dev/ps3.toolchain.cmake;ps3.toolchain.cmake;share/psl1ght/toolchain.cmake;cmake/PS3.cmake;ppu/share/ps3dev.cmake;psl1ght/share/psl1ght/toolchain.cmake")
set(_default_abi powerpc64-ppu)

# Some vendor files derive PS3DEV from their own directory and cache that
# value. When the toolchain file lives below the SDK root this can produce a
# sibling path such as /sdk-parent/ppu/bin/... . Resolve compilers from the
# selected SDK/environment root after including the vendor file, and replace
# only missing or mismatched vendor defaults.
set(_ps3_roots)
if(PROTEUS_SDK_ROOT)
  list(APPEND _ps3_roots "${PROTEUS_SDK_ROOT}")
endif()
if(DEFINED ENV{PS3DEV} AND NOT "$ENV{PS3DEV}" STREQUAL "")
  list(APPEND _ps3_roots "$ENV{PS3DEV}")
endif()
if(DEFINED PS3DEV AND NOT "${PS3DEV}" STREQUAL "")
  list(APPEND _ps3_roots "${PS3DEV}")
endif()
list(REMOVE_DUPLICATES _ps3_roots)

# PS3Dev keeps its C library headers beside the PPU compiler rather than in a
# conventional sysroot. Expose these SDK-owned target include roots to CMake's
# feature checks and every C/C++ target without replacing vendor flags.
foreach(_root IN LISTS _ps3_roots)
  if(IS_DIRECTORY "${_root}/ppu/include")
    list(APPEND CMAKE_C_STANDARD_INCLUDE_DIRECTORIES "${_root}/ppu/include")
    list(APPEND CMAKE_CXX_STANDARD_INCLUDE_DIRECTORIES "${_root}/ppu/include")
    if(IS_DIRECTORY "${_root}/portlibs/ppu/include")
      list(APPEND CMAKE_C_STANDARD_INCLUDE_DIRECTORIES "${_root}/portlibs/ppu/include")
      list(APPEND CMAKE_CXX_STANDARD_INCLUDE_DIRECTORIES "${_root}/portlibs/ppu/include")
    endif()
    break()
  endif()
endforeach()

set(_ps3_c)
set(_ps3_cxx)
foreach(_root IN LISTS _ps3_roots)
  foreach(_candidate "${_root}/ppu/bin/ppu-gcc"
                     "${_root}/ppu/bin/powerpc64-ps3-elf-gcc"
                     "${_root}/bin/ppu-gcc"
                     "${_root}/bin/powerpc64-ps3-elf-gcc")
    if(EXISTS "${_candidate}")
      set(_ps3_c "${_candidate}")
      break()
    endif()
  endforeach()
  foreach(_candidate "${_root}/ppu/bin/ppu-g++"
                     "${_root}/ppu/bin/powerpc64-ps3-elf-g++"
                     "${_root}/bin/ppu-g++"
                     "${_root}/bin/powerpc64-ps3-elf-g++")
    if(EXISTS "${_candidate}")
      set(_ps3_cxx "${_candidate}")
      break()
    endif()
  endforeach()
  if(_ps3_c AND _ps3_cxx)
    break()
  endif()
endforeach()

if(_ps3_c AND (NOT CMAKE_C_COMPILER OR NOT EXISTS "${CMAKE_C_COMPILER}"))
  set(CMAKE_C_COMPILER "${_ps3_c}" CACHE FILEPATH "PS3 PPU C compiler" FORCE)
  set(CMAKE_ASM_COMPILER "${_ps3_c}" CACHE FILEPATH "PS3 PPU assembler" FORCE)
endif()

# Several PSL1GHT toolchain files expose the C compiler but leave C++ compiler
# discovery to CMake, or incorrectly alias C++ to ppu-gcc.
if(_ps3_cxx AND (NOT CMAKE_CXX_COMPILER OR NOT EXISTS "${CMAKE_CXX_COMPILER}" OR
   CMAKE_CXX_COMPILER STREQUAL CMAKE_C_COMPILER OR
   CMAKE_CXX_COMPILER MATCHES "ppu-gcc$|powerpc64-ps3-elf-gcc$"))
  set(CMAKE_CXX_COMPILER "${_ps3_cxx}" CACHE FILEPATH "PS3 PPU C++ compiler" FORCE)
endif()
