proteus_sdk("PS3DEV;PSL1GHT" "ppu/share/ps3dev/ppu.cmake;ppu/share/ps3dev/ps3.toolchain.cmake;ps3.toolchain.cmake;share/psl1ght/toolchain.cmake;cmake/PS3.cmake;ppu/share/ps3dev.cmake;psl1ght/share/psl1ght/toolchain.cmake")
set(_default_abi powerpc64-ppu)

# Several PSL1GHT toolchain files expose the C compiler but leave C++ compiler
# discovery to CMake. Ensure C++ points at the PPU C++ driver, never ppu-gcc.
if(NOT CMAKE_CXX_COMPILER OR CMAKE_CXX_COMPILER STREQUAL CMAKE_C_COMPILER OR
   CMAKE_CXX_COMPILER MATCHES "ppu-gcc$|powerpc64-ps3-elf-gcc$")
  set(_ps3_roots "${PROTEUS_SDK_ROOT}" "$ENV{PS3DEV}")
  foreach(_root IN LISTS _ps3_roots)
    foreach(_candidate "${_root}/ppu/bin/ppu-g++" "${_root}/ppu/bin/powerpc64-ps3-elf-g++" "${_root}/bin/ppu-g++")
      if(EXISTS "${_candidate}")
        set(CMAKE_CXX_COMPILER "${_candidate}" CACHE FILEPATH "PS3 PPU C++ compiler" FORCE)
        break()
      endif()
    endforeach()
    if(CMAKE_CXX_COMPILER AND NOT CMAKE_CXX_COMPILER STREQUAL CMAKE_C_COMPILER)
      break()
    endif()
  endforeach()
endif()
