cmake_minimum_required(VERSION 3.21)

if(NOT IS_ABSOLUTE "${PROTEUS_DEST}")
  message(FATAL_ERROR "Set PROTEUS_DEST to an absolute toolchain installation directory")
endif()
file(INSTALL "${CMAKE_CURRENT_LIST_DIR}/../cmake/Proteus.cmake"
  DESTINATION "${PROTEUS_DEST}")
file(INSTALL "${CMAKE_CURRENT_LIST_DIR}/platform-registry.json"
  DESTINATION "${PROTEUS_DEST}")
file(INSTALL "${CMAKE_CURRENT_LIST_DIR}/toolchains" "${CMAKE_CURRENT_LIST_DIR}/modules"
  DESTINATION "${PROTEUS_DEST}")
file(INSTALL "${CMAKE_CURRENT_LIST_DIR}/../recipes" DESTINATION "${PROTEUS_DEST}"
  PATTERN "__pycache__" EXCLUDE)
