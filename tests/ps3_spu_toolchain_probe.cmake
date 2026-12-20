if(NOT PS3DEV OR NOT TEST_ROOT)
  message(FATAL_ERROR "PS3DEV and TEST_ROOT are required")
endif()

set(_spu_gcc "${PS3DEV}/spu/bin/spu-gcc")
set(_spu_objdump "${PS3DEV}/spu/bin/spu-objdump")
set(_ppu_gcc "${PS3DEV}/ppu/bin/powerpc64-ps3-elf-gcc")
set(_embedspu "${PS3DEV}/ppu/bin/powerpc64-ps3-elf-embedspu")
foreach(_tool IN ITEMS _spu_gcc _spu_objdump _ppu_gcc _embedspu)
  if(NOT EXISTS "${${_tool}}")
    message(FATAL_ERROR "Missing PS3 SPU probe tool: ${${_tool}}")
  endif()
endforeach()

file(REMOVE_RECURSE "${TEST_ROOT}")
file(MAKE_DIRECTORY "${TEST_ROOT}")
set(_source "${TEST_ROOT}/worker.c")
set(_elf "${TEST_ROOT}/worker.elf")
set(_embedded "${TEST_ROOT}/worker-embedded.o")
set(_combined "${TEST_ROOT}/worker-ppu-relocatable.o")
file(WRITE "${_source}"
  "#include <spu_intrinsics.h>\n"
  "__attribute__((aligned(16))) static vector unsigned int bias = {1, 1, 1, 1};\n"
  "int main(void) {\n"
  "  vector unsigned int input = {1, 2, 3, 4};\n"
  "  vector unsigned int output = spu_add(input, bias);\n"
  "  return (int)spu_extract(output, 0) == 2 ? 0 : 1;\n}\n")

execute_process(COMMAND "${_spu_gcc}" -O2 "${_source}" -o "${_elf}"
  RESULT_VARIABLE _result OUTPUT_VARIABLE _out ERROR_VARIABLE _err)
if(NOT _result EQUAL 0 OR NOT EXISTS "${_elf}")
  message(FATAL_ERROR "SPU compile/link failed (${_result})\n${_out}\n${_err}")
endif()

execute_process(COMMAND "${_embedspu}" -m64 proteus_spu_worker "${_elf}" "${_embedded}"
  RESULT_VARIABLE _result OUTPUT_VARIABLE _out ERROR_VARIABLE _err)
if(NOT _result EQUAL 0 OR NOT EXISTS "${_embedded}")
  message(FATAL_ERROR "PPU embedspu failed (${_result})\n${_out}\n${_err}")
endif()

execute_process(COMMAND "${_ppu_gcc}" -r "${_embedded}" -o "${_combined}"
  RESULT_VARIABLE _result OUTPUT_VARIABLE _out ERROR_VARIABLE _err)
if(NOT _result EQUAL 0 OR NOT EXISTS "${_combined}")
  message(FATAL_ERROR "PPU relocatable link failed (${_result})\n${_out}\n${_err}")
endif()
message(STATUS "PS3 SPU ELF compile/link and PPU embedding/relocatable link passed")
