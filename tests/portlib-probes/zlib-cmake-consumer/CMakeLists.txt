cmake_minimum_required(VERSION 3.21)
project(ProteusZlibConsumer LANGUAGES C)

find_package(ZLIB REQUIRED)
add_executable(proteus-zlib-consumer main.c)
target_link_libraries(proteus-zlib-consumer PRIVATE ZLIB::ZLIB)

if(NOT CMAKE_CROSSCOMPILING)
  enable_testing()
  add_test(NAME zlib_roundtrip COMMAND proteus-zlib-consumer)
endif()
