cmake_minimum_required(VERSION 3.21)
project(ProteusStagedPortlib LANGUAGES C)

add_library(portlib_fixture STATIC portlib_fixture.c)
target_include_directories(portlib_fixture PUBLIC
  $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
  $<INSTALL_INTERFACE:include>)
install(TARGETS portlib_fixture ARCHIVE DESTINATION lib)
install(FILES include/portlib_fixture.h DESTINATION include)
