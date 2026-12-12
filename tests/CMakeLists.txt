add_executable(portlib_repos_test portlib_repos_test.cpp)
target_link_libraries(portlib_repos_test PRIVATE proteus-core)
add_test(NAME portlib_repos COMMAND portlib_repos_test)
add_executable(sysroot_test sysroot_test.cpp)
target_link_libraries(sysroot_test PRIVATE proteus-core)
add_test(NAME sysroot COMMAND sysroot_test)
add_executable(json_both_test json_both_test.cpp)
target_link_libraries(json_both_test PRIVATE proteus-core)
add_test(NAME json_both COMMAND json_both_test)
add_test(NAME find_sdl2_target_prefix
  COMMAND ${CMAKE_COMMAND}
    -DTEST_ROOT=${CMAKE_CURRENT_BINARY_DIR}/sdl2-fixture
    -DMODULE_DIR=${PROJECT_SOURCE_DIR}/proteus-toolchain/modules
    -DTOOLCHAIN_FILE=${PROJECT_SOURCE_DIR}/cmake/toolchains/Proteus.cmake
    -DCMAKE_C_COMPILER=${CMAKE_C_COMPILER}
    -DCMAKE_CXX_COMPILER=${CMAKE_CXX_COMPILER}
    -DBRIDGE_SOURCE=${PROJECT_SOURCE_DIR}/engine/src/sdl2/backend.cpp
    -DBRIDGE_INCLUDE_DIR=${PROJECT_SOURCE_DIR}/engine/include
    -P ${CMAKE_CURRENT_SOURCE_DIR}/find_sdl2_test.cmake)
add_test(NAME sdl2_sdk_report
  COMMAND ${CMAKE_COMMAND} -P ${CMAKE_CURRENT_SOURCE_DIR}/sdl2_sdk_report.cmake)
set(engine_build ${CMAKE_BINARY_DIR}/engine-native)
add_test(NAME engine-native-configure
  COMMAND ${CMAKE_COMMAND} -S ${PROJECT_SOURCE_DIR}/engine -B ${engine_build}
    -DPROTEUS_ENGINE_BUILD_TESTS=ON -DPROTEUS_ENGINE_BUILD_EXAMPLES=ON
    -DCMAKE_BUILD_TYPE=Release)
add_test(NAME engine-native-build
  COMMAND ${CMAKE_COMMAND} --build ${engine_build} --parallel 2)
set_tests_properties(engine-native-build PROPERTIES DEPENDS engine-native-configure)
add_test(NAME engine-native-test
  COMMAND ${CMAKE_CTEST_COMMAND} --test-dir ${engine_build} --output-on-failure)
set_tests_properties(engine-native-test PROPERTIES DEPENDS engine-native-build)
