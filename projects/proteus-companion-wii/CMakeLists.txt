cmake_minimum_required(VERSION 3.21)
project(ProteusCompanionWii VERSION 0.1.0 LANGUAGES C CXX)

if(NOT PROTEUS_PLATFORM STREQUAL "wii")
  message(FATAL_ERROR "Proteus Companion Wii requires -DPROTEUS_PLATFORM=wii")
endif()

find_package(ProteusEngine CONFIG REQUIRED)
foreach(required_target IN ITEMS Proteus::proteus-engine Proteus::proteus-net)
  if(NOT TARGET ${required_target})
    message(FATAL_ERROR "The selected Proteus Engine install is missing ${required_target}")
  endif()
endforeach()

add_executable(proteus-companion-wii src/main.cpp)
target_compile_features(proteus-companion-wii PRIVATE cxx_std_17)
target_link_libraries(proteus-companion-wii PRIVATE
  Proteus::proteus-engine
  Proteus::proteus-net)
target_compile_definitions(proteus-companion-wii PRIVATE
  PROTEUS_COMPANION_BUILD_ID="${PROJECT_VERSION}")

find_program(ELF2DOL_EXECUTABLE NAMES elf2dol
  HINTS "$ENV{DEVKITPRO}/tools/bin")
if(NOT ELF2DOL_EXECUTABLE)
  message(FATAL_ERROR "elf2dol is required to package the Wii Companion as a DOL")
endif()

set(companion_dol "${CMAKE_CURRENT_BINARY_DIR}/proteus-companion-wii.dol")
add_custom_command(
  OUTPUT "${companion_dol}"
  COMMAND "${ELF2DOL_EXECUTABLE}" "$<TARGET_FILE:proteus-companion-wii>" "${companion_dol}"
  DEPENDS proteus-companion-wii
  COMMENT "Packaging Proteus Companion Wii DOL"
  VERBATIM)
add_custom_target(proteus-companion-wii-dol ALL DEPENDS "${companion_dol}")

install(TARGETS proteus-companion-wii RUNTIME DESTINATION bin)
install(FILES "${companion_dol}" DESTINATION bin RENAME boot.dol)
