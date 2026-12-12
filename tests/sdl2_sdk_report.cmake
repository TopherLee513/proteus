# Inventory SDL2 ports. Cross compilers that need a newer glibc are reported and not executed.
# A present library is checked with readelf. A machine mismatch fails this report.
if(NOT DEVKITPRO)
  if(DEFINED ENV{DEVKITPRO} AND NOT "$ENV{DEVKITPRO}" STREQUAL "")
    set(DEVKITPRO "$ENV{DEVKITPRO}")
  else()
    set(DEVKITPRO "/opt/devkitpro")
  endif()
endif()
if(NOT PS3DEV AND DEFINED ENV{PS3DEV})
  set(PS3DEV "$ENV{PS3DEV}")
endif()
set_property(GLOBAL PROPERTY PROTEUS_SDL2_FAILURES 0)

function(proteus_fail)
  get_property(count GLOBAL PROPERTY PROTEUS_SDL2_FAILURES)
  math(EXPR count "${count} + 1")
  set_property(GLOBAL PROPERTY PROTEUS_SDL2_FAILURES "${count}")
endfunction()

function(proteus_machine name library shared expect)
  set(machine unread)
  set(rc 1)
  set(hdr "")
  if(shared)
    execute_process(COMMAND readelf -h "${library}" OUTPUT_VARIABLE hdr RESULT_VARIABLE rc)
  else()
    execute_process(COMMAND ar t "${library}" OUTPUT_VARIABLE members RESULT_VARIABLE rc)
    if(rc EQUAL 0)
      set(object "")
      string(REPLACE "\n" ";" member_list "${members}")
      foreach(member IN LISTS member_list)
        string(STRIP "${member}" member)
        if(member MATCHES "\\.o$")
          set(object "${member}")
          break()
        endif()
      endforeach()
      if(object)
        set(blob "/tmp/proteus-sdl2-${name}.o")
        execute_process(COMMAND ar p "${library}" "${object}" OUTPUT_FILE "${blob}" RESULT_VARIABLE rc)
        if(rc EQUAL 0)
          execute_process(COMMAND readelf -h "${blob}" OUTPUT_VARIABLE hdr RESULT_VARIABLE rc)
        endif()
        file(REMOVE "${blob}")
      endif()
    endif()
  endif()
  if(rc EQUAL 0 AND hdr MATCHES "Machine:[ \t]*([^\r\n]+)")
    set(machine "${CMAKE_MATCH_1}")
    string(STRIP "${machine}" machine)
  endif()
  set(match mismatch)
  if(expect STREQUAL "PowerPC")
    if(machine MATCHES "PowerPC" AND NOT machine MATCHES "64")
      set(match ok)
    endif()
  elseif(NOT machine STREQUAL "unread" AND machine MATCHES "${expect}")
    set(match ok)
  endif()
  message(STATUS "sdl2 ${name} object=${machine} expect=${expect} check=${match}")
  if(NOT match STREQUAL "ok")
    proteus_fail()
  endif()
endfunction()

function(proteus_sdl2 name header library shared compiler expect)
  set(files missing)
  if(EXISTS "${header}" AND EXISTS "${library}")
    set(files present)
  elseif(EXISTS "${header}" OR EXISTS "${library}")
    set(files partial)
  endif()
  set(compiler_state absent)
  if(EXISTS "${compiler}")
    execute_process(COMMAND "${compiler}" --version RESULT_VARIABLE rc ERROR_VARIABLE err OUTPUT_VARIABLE out)
    if(rc EQUAL 0)
      set(compiler_state runs)
    elseif(err MATCHES "GLIBC_" OR out MATCHES "GLIBC_")
      set(compiler_state skipped-glibc)
    else()
      set(compiler_state failed)
    endif()
  endif()
  message(STATUS "sdl2 ${name} files=${files} compiler=${compiler_state}")
  if(files STREQUAL "present")
    proteus_machine("${name}" "${library}" "${shared}" "${expect}")
  endif()
endfunction()

proteus_sdl2(linux
  /usr/include/SDL2/SDL.h
  /usr/lib/x86_64-linux-gnu/libSDL2-2.0.so.0
  TRUE /usr/bin/gcc X86-64)
proteus_sdl2(gamecube
  "${DEVKITPRO}/portlibs/gamecube/include/SDL2/SDL.h"
  "${DEVKITPRO}/portlibs/gamecube/lib/libSDL2.a"
  FALSE "${DEVKITPRO}/devkitPPC/bin/powerpc-eabi-gcc" PowerPC)
proteus_sdl2(wii
  "${DEVKITPRO}/portlibs/wii/include/SDL2/SDL.h"
  "${DEVKITPRO}/portlibs/wii/lib/libSDL2.a"
  FALSE "${DEVKITPRO}/devkitPPC/bin/powerpc-eabi-gcc" PowerPC)
proteus_sdl2(wiiu
  "${DEVKITPRO}/portlibs/wiiu/include/SDL2/SDL.h"
  "${DEVKITPRO}/portlibs/wiiu/lib/libSDL2.a"
  FALSE "${DEVKITPRO}/devkitPPC/bin/powerpc-eabi-gcc" PowerPC)
proteus_sdl2(switch
  "${DEVKITPRO}/portlibs/switch/include/SDL2/SDL.h"
  "${DEVKITPRO}/portlibs/switch/lib/libSDL2.a"
  FALSE "${DEVKITPRO}/devkitA64/bin/aarch64-none-elf-gcc" AArch64)
if(PS3DEV)
  proteus_sdl2(ps3
    "${PS3DEV}/portlibs/ppu/include/SDL2/SDL.h"
    "${PS3DEV}/portlibs/ppu/lib/libSDL2.a"
    FALSE "${PS3DEV}/ppu/bin/ppu-gcc" PowerPC64)
else()
  message(STATUS "sdl2 ps3 files=unchecked compiler=absent")
endif()
get_property(failures GLOBAL PROPERTY PROTEUS_SDL2_FAILURES)
if(failures GREATER 0)
  message(FATAL_ERROR "SDL2 machine check failed for ${failures} installed port(s)")
endif()
message(STATUS "sdl2 sdk report done")
