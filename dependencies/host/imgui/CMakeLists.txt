cmake_minimum_required(VERSION 3.21)
project(imgui LANGUAGES CXX)
find_package(SDL2 REQUIRED CONFIG)
find_package(OpenGL REQUIRED)
add_library(imgui STATIC
  imgui.cpp imgui_draw.cpp imgui_tables.cpp imgui_widgets.cpp
  backends/imgui_impl_sdl2.cpp
  backends/imgui_impl_opengl3.cpp
  backends/imgui_impl_sdlrenderer2.cpp)
target_include_directories(imgui PUBLIC
  $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}>
  $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/backends>
  $<INSTALL_INTERFACE:include/imgui>)
target_link_libraries(imgui PUBLIC SDL2::SDL2 OpenGL::GL ${CMAKE_DL_LIBS})
target_compile_features(imgui PUBLIC cxx_std_11)
install(TARGETS imgui EXPORT imguiTargets ARCHIVE DESTINATION lib)
install(FILES imgui.h imgui_internal.h imconfig.h DESTINATION include/imgui)
install(FILES
  backends/imgui_impl_sdl2.h
  backends/imgui_impl_opengl3.h
  backends/imgui_impl_sdlrenderer2.h
  DESTINATION include/imgui)
install(EXPORT imguiTargets NAMESPACE imgui:: FILE imguiTargets.cmake DESTINATION lib/cmake/imgui)
file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/imguiConfig.cmake" "include(CMakeFindDependencyMacro)\nfind_dependency(SDL2)\nfind_dependency(OpenGL)\ninclude(\"\${CMAKE_CURRENT_LIST_DIR}/imguiTargets.cmake\")\n")
install(FILES "${CMAKE_CURRENT_BINARY_DIR}/imguiConfig.cmake" DESTINATION lib/cmake/imgui)
