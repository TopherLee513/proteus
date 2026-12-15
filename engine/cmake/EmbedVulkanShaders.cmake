if(NOT EXISTS "${VULKAN_VERTEX_SPV}" OR NOT EXISTS "${VULKAN_FRAGMENT_SPV}" OR
   NOT IS_ABSOLUTE "${VULKAN_HEADER_OUTPUT}")
  message(FATAL_ERROR "Vulkan shader embedding requires both SPIR-V files and an absolute output path")
endif()

file(READ "${VULKAN_VERTEX_SPV}" vertex_hex HEX)
file(READ "${VULKAN_FRAGMENT_SPV}" fragment_hex HEX)
string(LENGTH "${vertex_hex}" vertex_hex_length)
string(LENGTH "${fragment_hex}" fragment_hex_length)
math(EXPR vertex_remainder "${vertex_hex_length} % 8")
math(EXPR fragment_remainder "${fragment_hex_length} % 8")
if(vertex_hex_length EQUAL 0 OR fragment_hex_length EQUAL 0 OR
   NOT vertex_remainder EQUAL 0 OR NOT fragment_remainder EQUAL 0)
  message(FATAL_ERROR "Vulkan SPIR-V shader input is empty or not word aligned")
endif()
string(REGEX REPLACE "([0-9a-fA-F][0-9a-fA-F])" "0x\\1," vertex_bytes "${vertex_hex}")
string(REGEX REPLACE "([0-9a-fA-F][0-9a-fA-F])" "0x\\1," fragment_bytes "${fragment_hex}")
file(WRITE "${VULKAN_HEADER_OUTPUT}"
  "#pragma once\n#include <cstddef>\n#include <cstdint>\nnamespace proteus_vulkan_shaders {\n"
  "alignas(4) inline constexpr uint8_t color_vert[] = {${vertex_bytes}};\n"
  "inline constexpr size_t color_vert_size = sizeof(color_vert);\n"
  "alignas(4) inline constexpr uint8_t color_frag[] = {${fragment_bytes}};\n"
  "inline constexpr size_t color_frag_size = sizeof(color_frag);\n}\n")
