cmake_minimum_required(VERSION 3.21)
project(ProteusProjectManager VERSION 0.1.0 LANGUAGES CXX)

get_filename_component(PROTEUS_REPOSITORY_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/../.." ABSOLUTE)

find_package(ProteusEngine CONFIG REQUIRED)
if(NOT TARGET Proteus::manager OR NOT TARGET Proteus::project-library)
  find_package(ProteusManager CONFIG REQUIRED)
endif()
if(NOT TARGET SDL2::SDL2 AND NOT TARGET SDL2::SDL2-static)
  find_package(SDL2 CONFIG REQUIRED)
endif()

add_executable(proteus-project-manager
  src/main.cpp
  src/project_manager_app.cpp
  src/project_library_screen.cpp
  src/project_editor_screen.cpp
  src/project_actions.cpp)
target_compile_features(proteus-project-manager PRIVATE cxx_std_17)
target_include_directories(proteus-project-manager PRIVATE src)
target_link_libraries(proteus-project-manager PRIVATE
  Proteus::manager
  Proteus::project-library
  Proteus::proteus-engine
  Proteus::proteus-scene-json
  Proteus::proteus-sdl2
  Proteus::proteus-ui-sdl2)
if(TARGET SDL2::SDL2)
  target_link_libraries(proteus-project-manager PRIVATE SDL2::SDL2)
else()
  target_link_libraries(proteus-project-manager PRIVATE SDL2::SDL2-static)
endif()
target_compile_definitions(proteus-project-manager PRIVATE
  "PROTEUS_PROJECT_MANAGER_SOURCE_DIR=\"${CMAKE_CURRENT_SOURCE_DIR}\"")

install(TARGETS proteus-project-manager RUNTIME DESTINATION bin)
install(DIRECTORY assets/ DESTINATION share/proteus/project-manager/assets)
install(DIRECTORY scenes/ DESTINATION share/proteus/project-manager/scenes)

if(PROTEUS_BUILD_TESTS)
  add_executable(proteus-project-editor-selection-test
    tests/editor_selection_test.cpp
    src/project_editor_screen.cpp)
  target_compile_features(proteus-project-editor-selection-test PRIVATE cxx_std_17)
  target_include_directories(proteus-project-editor-selection-test PRIVATE src)
  target_compile_definitions(proteus-project-editor-selection-test PRIVATE
    "PROTEUS_PROJECT_MANAGER_SOURCE_DIR=\"${CMAKE_CURRENT_SOURCE_DIR}\"")
  target_link_libraries(proteus-project-editor-selection-test PRIVATE
    Proteus::manager Proteus::project-library Proteus::proteus-engine
    Proteus::proteus-scene-json Proteus::proteus-sdl2 Proteus::proteus-ui-sdl2)
  if(TARGET SDL2::SDL2)
    target_link_libraries(proteus-project-editor-selection-test PRIVATE SDL2::SDL2)
  else()
    target_link_libraries(proteus-project-editor-selection-test PRIVATE SDL2::SDL2-static)
  endif()

  add_test(NAME project_manager_ui_smoke
    COMMAND $<TARGET_FILE:proteus-project-manager> --frames 4)
  set_tests_properties(project_manager_ui_smoke PROPERTIES
    ENVIRONMENT "SDL_VIDEODRIVER=dummy;SDL_AUDIODRIVER=dummy")
  add_test(NAME project_manager_engine_editor_handoff
    COMMAND $<TARGET_FILE:proteus-project-manager> --editor
      "${PROTEUS_REPOSITORY_ROOT}/templates/proteus-game-testbed" --frames 4)
  set_tests_properties(project_manager_engine_editor_handoff PROPERTIES
    ENVIRONMENT "SDL_VIDEODRIVER=dummy;SDL_AUDIODRIVER=dummy")
  add_test(NAME project_editor_scene_tree_inspector_save
    COMMAND $<TARGET_FILE:proteus-project-editor-selection-test>
      "${PROTEUS_REPOSITORY_ROOT}/templates/proteus-game-testbed")
  set_tests_properties(project_editor_scene_tree_inspector_save PROPERTIES
    ENVIRONMENT "SDL_VIDEODRIVER=dummy;SDL_AUDIODRIVER=dummy")
endif()
