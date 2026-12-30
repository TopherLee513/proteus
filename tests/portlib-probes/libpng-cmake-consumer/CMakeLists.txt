cmake_minimum_required(VERSION 3.21)
project(ProteusLibPngConsumer LANGUAGES C)

find_package(PNG REQUIRED)
find_package(ZLIB REQUIRED)
add_executable(proteus-libpng-consumer main.c)
target_link_libraries(proteus-libpng-consumer PRIVATE PNG::PNG ZLIB::ZLIB)
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
  target_link_libraries(proteus-libpng-consumer PRIVATE m)
endif()

if(NOT CMAKE_CROSSCOMPILING)
  get_filename_component(PROTEUS_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/../../.." ABSOLUTE)
  enable_testing()
  add_test(NAME libpng_decode
    COMMAND proteus-libpng-consumer "${PROTEUS_ROOT}/templates/proteus-game-testbed/assets/images/mascot.png")
endif()
