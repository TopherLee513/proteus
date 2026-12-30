add_executable(portlib_repos_test portlib_repos_test.cpp)
target_link_libraries(portlib_repos_test PRIVATE proteus-core)
add_test(NAME portlib_repos COMMAND portlib_repos_test)
add_executable(content_hash_test content_hash_test.cpp)
target_link_libraries(content_hash_test PRIVATE proteus-core)
add_test(NAME content_hash COMMAND content_hash_test)
if(UNIX)
  add_executable(sdk_archive_install_test sdk_archive_install_test.cpp)
  target_link_libraries(sdk_archive_install_test PRIVATE proteus-core)
  add_test(NAME sdk_archive_install COMMAND sdk_archive_install_test)
endif()
add_test(NAME portlib_plan_cli
  COMMAND ${CMAKE_COMMAND} -E env
    "PROTEUS_WORKSPACE=${CMAKE_CURRENT_BINARY_DIR}/portlib-plan-workspace"
    "PROTEUS_PORTLIB_MANIFEST=${PROJECT_SOURCE_DIR}/recipes/portlibs.json"
    $<TARGET_FILE:proteus> port-plan wiiu --name libpng)
add_test(NAME portlib_lock_cli
  COMMAND ${CMAKE_COMMAND}
    "-DPROTEUS_EXE=$<TARGET_FILE:proteus>"
    "-DPORTLIB_MANIFEST=${PROJECT_SOURCE_DIR}/recipes/portlibs.json"
    "-DWORKSPACE=${CMAKE_CURRENT_BINARY_DIR}/portlib-lock-workspace"
    "-DLOCKFILE=${CMAKE_CURRENT_BINARY_DIR}/portlib-lock-workspace/libpng-wiiu.lock.json"
    -P "${CMAKE_CURRENT_SOURCE_DIR}/portlib_lock_cli_test.cmake")
add_test(NAME portlib_sdk_package_probe
  COMMAND ${CMAKE_COMMAND}
    "-DPROTEUS_EXE=$<TARGET_FILE:proteus>"
    "-DPORTLIB_MANIFEST=${PROJECT_SOURCE_DIR}/recipes/portlibs.json"
    "-DSDK_ROOT=${CMAKE_CURRENT_BINARY_DIR}/portlib-sdk-package-fixture"
    -P "${CMAKE_CURRENT_SOURCE_DIR}/portlib_sdk_package_probe_test.cmake")
add_test(NAME portlib_cmake_staging
  COMMAND ${CMAKE_COMMAND}
    "-DPROTEUS_EXE=$<TARGET_FILE:proteus>"
    "-DTEST_WORKSPACE=${CMAKE_CURRENT_BINARY_DIR}/portlib-cmake-stage-workspace"
    "-DFIXTURE_SOURCE=${CMAKE_CURRENT_SOURCE_DIR}/fixtures/portlib-cmake-project"
    -P "${CMAKE_CURRENT_SOURCE_DIR}/portlib_cmake_stage_test.cmake")
add_test(NAME portlib_manifest_patch_prepare
  COMMAND ${CMAKE_COMMAND}
    "-DPROTEUS_EXE=$<TARGET_FILE:proteus>"
    "-DTEST_WORKSPACE=${CMAKE_CURRENT_BINARY_DIR}/portlib-patch-workspace"
    "-DTEST_MANIFEST=${CMAKE_CURRENT_SOURCE_DIR}/fixtures/portlib-patch-manifest.json"
    "-DFIXTURE_SOURCE=${CMAKE_CURRENT_SOURCE_DIR}/fixtures/portlib-patch-project"
    -P "${CMAKE_CURRENT_SOURCE_DIR}/portlib_prepare_test.cmake")
set_tests_properties(portlib_repos PROPERTIES
  ENVIRONMENT "PROTEUS_PORTLIB_MANIFEST=${CMAKE_SOURCE_DIR}/recipes/portlibs.json")
add_executable(tool_catalog_test tool_catalog_test.cpp)
target_link_libraries(tool_catalog_test PRIVATE proteus-core)
add_test(NAME tool_catalog COMMAND tool_catalog_test)
set_tests_properties(tool_catalog PROPERTIES
  ENVIRONMENT "PROTEUS_TOOL_MANIFEST=${CMAKE_SOURCE_DIR}/recipes/tool_manifest.json")
if(TARGET proteus)
  add_test(NAME tool_catalog_cli_json
    COMMAND $<TARGET_FILE:proteus> tool-list wiiu --json)
  set_tests_properties(tool_catalog_cli_json PROPERTIES
    ENVIRONMENT "PROTEUS_TOOL_MANIFEST=${CMAKE_SOURCE_DIR}/recipes/tool_manifest.json")
  add_test(NAME project_features_cli_json
    COMMAND ${CMAKE_COMMAND}
      "-DPROTEUS_EXE=$<TARGET_FILE:proteus>"
      "-DPROJECT_ROOT=${CMAKE_SOURCE_DIR}/projects/project-manager"
      -P "${CMAKE_CURRENT_SOURCE_DIR}/project_features_cli_test.cmake")
  add_test(NAME scene_validate_cli_json
    COMMAND ${CMAKE_COMMAND}
      "-DPROTEUS_EXE=$<TARGET_FILE:proteus>"
      "-DPROJECT_ROOT=${CMAKE_SOURCE_DIR}/projects/project-manager"
      "-DTEST_ROOT=${CMAKE_CURRENT_BINARY_DIR}/scene-validation-cli"
      -P "${CMAKE_CURRENT_SOURCE_DIR}/scene_validate_cli_test.cmake")
  add_test(NAME project_inspect_cli_json
    COMMAND ${CMAKE_COMMAND}
      "-DPROTEUS_EXE=$<TARGET_FILE:proteus>"
      "-DPROJECT_ROOT=${CMAKE_SOURCE_DIR}/projects/project-manager"
      "-DTEST_ROOT=${CMAKE_CURRENT_BINARY_DIR}/project-inspect-cli"
      -P "${CMAKE_CURRENT_SOURCE_DIR}/project_inspect_cli_test.cmake")
endif()
add_executable(sysroot_test sysroot_test.cpp)
target_link_libraries(sysroot_test PRIVATE proteus-core)
add_test(NAME sysroot COMMAND sysroot_test)
add_executable(json_both_test json_both_test.cpp)
target_link_libraries(json_both_test PRIVATE proteus-core)
add_test(NAME json_both COMMAND json_both_test)
add_executable(sdk_discovery_test sdk_discovery_test.cpp)
target_link_libraries(sdk_discovery_test PRIVATE proteus-core)
add_test(NAME sdk_discovery COMMAND sdk_discovery_test)
if(UNIX)
  add_executable(xbox_lld_env_test xbox_lld_env_test.cpp)
  target_link_libraries(xbox_lld_env_test PRIVATE proteus-core)
  add_test(NAME xbox_lld_environment COMMAND xbox_lld_env_test)
endif()
if(UNIX)
  add_executable(sdk_update_test sdk_update_test.cpp)
  target_link_libraries(sdk_update_test PRIVATE proteus-core)
  add_test(NAME sdk_update COMMAND sdk_update_test)
endif()
add_test(NAME sdk_acquisition_plans
  COMMAND ${CMAKE_COMMAND}
    "-DPROTEUS_EXE=$<TARGET_FILE:proteus>"
    "-DTEST_WORKSPACE=${CMAKE_CURRENT_BINARY_DIR}/sdk-acquisition-plan-workspace"
    -P "${CMAKE_CURRENT_SOURCE_DIR}/sdk_acquisition_plan_test.cmake")
find_package(Python3 3.9 COMPONENTS Interpreter QUIET)
if(Python3_Interpreter_FOUND)
  add_test(NAME psp_release_resolver
    COMMAND ${CMAKE_COMMAND}
      "-DPYTHON=${Python3_EXECUTABLE}"
      "-DSCRIPT=${PROJECT_SOURCE_DIR}/recipes/sdk_engine.py"
      "-DFIXTURE=${CMAKE_CURRENT_SOURCE_DIR}/fixtures/pspdev-releases.json"
      -P "${CMAKE_CURRENT_SOURCE_DIR}/sdk_release_resolver_test.cmake")
  add_test(NAME psp_release_host_matching
    COMMAND "${Python3_EXECUTABLE}"
      "${CMAKE_CURRENT_SOURCE_DIR}/sdk_release_host_test.py"
      "${PROJECT_SOURCE_DIR}/recipes/sdk_engine.py"
      "${CMAKE_CURRENT_SOURCE_DIR}/fixtures/pspdev-releases.json")
endif()
add_executable(project_pipeline_test project_pipeline_test.cpp)
target_link_libraries(project_pipeline_test PRIVATE proteus-core)
add_test(NAME external_cmake_pipeline COMMAND project_pipeline_test)
add_executable(project_manifest_test project_manifest_test.cpp)
target_link_libraries(project_manifest_test PRIVATE proteus-core Proteus::project-library)
add_test(NAME project_manifest COMMAND project_manifest_test)
set_tests_properties(project_manifest PROPERTIES
  ENVIRONMENT "PROTEUS_DATA_DIR=${PROJECT_SOURCE_DIR}")
add_test(NAME ps3_cxx_compiler_override
  COMMAND ${CMAKE_COMMAND}
    "-DTEST_ROOT=${CMAKE_CURRENT_BINARY_DIR}/ps3-cxx-fixture"
    "-DPROTEUS_TOOLCHAIN=${PROJECT_SOURCE_DIR}/cmake/toolchains/Proteus.cmake"
    -P "${CMAKE_CURRENT_SOURCE_DIR}/ps3_cxx_compiler_test.cmake")
add_test(NAME xbox_nxdk_compiler_override
  COMMAND ${CMAKE_COMMAND}
    "-DTEST_ROOT=${CMAKE_CURRENT_BINARY_DIR}/xbox-nxdk-fixture"
    "-DPROTEUS_TOOLCHAIN=${PROJECT_SOURCE_DIR}/cmake/toolchains/Proteus.cmake"
    -P "${CMAKE_CURRENT_SOURCE_DIR}/xbox_toolchain_test.cmake")
add_test(NAME xbox360_xsdk_environment_dispatch
  COMMAND ${CMAKE_COMMAND}
    "-DTEST_ROOT=${CMAKE_CURRENT_BINARY_DIR}/xbox360-xsdk-fixture"
    "-DPROTEUS_TOOLCHAIN=${PROJECT_SOURCE_DIR}/cmake/toolchains/Proteus.cmake"
    -P "${CMAKE_CURRENT_SOURCE_DIR}/xbox360_xsdk_toolchain_test.cmake")
add_test(NAME toolchain_paths_and_idempotence
  COMMAND ${CMAKE_COMMAND}
    "-DTEST_ROOT=${CMAKE_CURRENT_BINARY_DIR}/toolchain-paths-fixture"
    "-DPROTEUS_TOOLCHAIN=${PROJECT_SOURCE_DIR}/cmake/toolchains/Proteus.cmake"
    "-DC_COMPILER=${CMAKE_C_COMPILER}"
    "-DCXX_COMPILER=${CMAKE_CXX_COMPILER}"
    -P "${CMAKE_CURRENT_SOURCE_DIR}/toolchain_paths_test.cmake")
add_test(NAME sdk_portlib_root_order
  COMMAND ${CMAKE_COMMAND}
    "-DTEST_ROOT=${CMAKE_CURRENT_BINARY_DIR}/portlib-roots-fixture"
    "-DTOOLCHAIN_FILE=${PROJECT_SOURCE_DIR}/cmake/toolchains/Proteus.cmake"
    "-DC_COMPILER=${CMAKE_C_COMPILER}"
    "-DCXX_COMPILER=${CMAKE_CXX_COMPILER}"
    -P "${CMAKE_CURRENT_SOURCE_DIR}/portlib_roots_test.cmake")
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
add_test(NAME ps3_sdl2_ps3dev_relocation
  COMMAND ${CMAKE_COMMAND}
    -DTEST_ROOT=${CMAKE_CURRENT_BINARY_DIR}/ps3-sdl2-reloc-fixture
    -DMODULE_DIR=${PROJECT_SOURCE_DIR}/proteus-toolchain/modules
    -DTOOLCHAIN_FILE=${PROJECT_SOURCE_DIR}/cmake/toolchains/Proteus.cmake
    -DCMAKE_C_COMPILER=${CMAKE_C_COMPILER}
    -DCMAKE_CXX_COMPILER=${CMAKE_CXX_COMPILER}
    -P ${CMAKE_CURRENT_SOURCE_DIR}/ps3_sdl2_reloc_test.cmake)
add_test(NAME ps3_sdl2_provider_selection
  COMMAND ${CMAKE_COMMAND}
    -DTEST_ROOT=${CMAKE_CURRENT_BINARY_DIR}/ps3-sdl2-provider-fixture
    -DMODULE_DIR=${PROJECT_SOURCE_DIR}/proteus-toolchain/modules
    -DTOOLCHAIN_FILE=${PROJECT_SOURCE_DIR}/cmake/toolchains/Proteus.cmake
    -DCMAKE_C_COMPILER=${CMAKE_C_COMPILER}
    -DCMAKE_CXX_COMPILER=${CMAKE_CXX_COMPILER}
    -P ${CMAKE_CURRENT_SOURCE_DIR}/ps3_sdl2_provider_test.cmake)
add_test(NAME sdl2_sdk_report
  COMMAND ${CMAKE_COMMAND} -P ${CMAKE_CURRENT_SOURCE_DIR}/sdl2_sdk_report.cmake)

if(PROTEUS_ENABLE_GODOT_CPP_SMOKE_TESTS)
  if(NOT IS_DIRECTORY "${PROTEUS_GODOT_CPP_SOURCE}" OR NOT EXISTS "${PROTEUS_GODOT_CPP_SOURCE}/SConstruct")
    message(FATAL_ERROR "Set PROTEUS_GODOT_CPP_SOURCE to a reviewed, pinned godot-cpp checkout before enabling smoke tests")
  endif()
  string(LENGTH "${PROTEUS_GODOT_CPP_REVISION}" _godot_revision_length)
  if((NOT _godot_revision_length EQUAL 40 AND NOT _godot_revision_length EQUAL 64) OR
     NOT PROTEUS_GODOT_CPP_REVISION MATCHES "^[0-9a-fA-F]+$")
    message(FATAL_ERROR "Set PROTEUS_GODOT_CPP_REVISION to the full reviewed commit hash")
  endif()
  find_package(Git REQUIRED)
  execute_process(COMMAND "${GIT_EXECUTABLE}" -C "${PROTEUS_GODOT_CPP_SOURCE}" rev-parse HEAD
    RESULT_VARIABLE _godot_git_result OUTPUT_VARIABLE _godot_head OUTPUT_STRIP_TRAILING_WHITESPACE ERROR_QUIET)
  if(NOT _godot_git_result EQUAL 0 OR NOT _godot_head STREQUAL PROTEUS_GODOT_CPP_REVISION)
    message(FATAL_ERROR "godot-cpp checkout HEAD does not match PROTEUS_GODOT_CPP_REVISION")
  endif()
  find_program(PROTEUS_SCONS_EXECUTABLE NAMES scons REQUIRED)
  function(proteus_add_godot_cpp_probe platform sdk_root cxx_name ar_name arch)
    if(NOT sdk_root)
      message(STATUS "godot-cpp ${platform} compile probe unavailable: SDK root not found")
      return()
    endif()
    string(TOUPPER "${platform}" _key)
    find_program(_godot_cxx_${_key} NAMES "${cxx_name}" PATHS "${sdk_root}/bin" "${sdk_root}/ppu/bin" "${sdk_root}/usr/bin" NO_DEFAULT_PATH)
    if(NOT _godot_cxx_${_key})
      message(STATUS "godot-cpp ${platform} compile probe unavailable: ${cxx_name} not found under ${sdk_root}")
      return()
    endif()
    get_filename_component(_godot_bin "${_godot_cxx_${_key}}" DIRECTORY)
    find_program(_godot_ar_${_key} NAMES "${ar_name}" PATHS "${_godot_bin}" NO_DEFAULT_PATH)
    if(NOT _godot_ar_${_key})
      find_program(_godot_ar_${_key} NAMES ar)
    endif()
    find_program(_godot_ranlib_${_key} NAMES ranlib PATHS "${_godot_bin}" NO_DEFAULT_PATH)
    if(NOT _godot_ranlib_${_key})
      find_program(_godot_ranlib_${_key} NAMES ranlib)
    endif()
    add_test(NAME "godot_cpp_${platform}_compile"
      COMMAND ${CMAKE_COMMAND}
        "-DSOURCE=${PROTEUS_GODOT_CPP_SOURCE}"
        "-DREVISION=${PROTEUS_GODOT_CPP_REVISION}"
        "-DSTAGING=${CMAKE_CURRENT_BINARY_DIR}/godot-cpp/${platform}"
        "-DSCONS=${PROTEUS_SCONS_EXECUTABLE}"
        "-DCXX=${_godot_cxx_${_key}}"
        "-DAR=${_godot_ar_${_key}}"
        "-DRANLIB=${_godot_ranlib_${_key}}"
        "-DPLATFORM=${platform}"
        "-DARCH=${arch}"
        "-DJOBS=2"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/godot_cpp_compile.cmake")
    set_tests_properties("godot_cpp_${platform}_compile" PROPERTIES LABELS "godot-cpp;cross-compile;opt-in")
  endfunction()

  if(DEFINED ENV{DEVKITPPC})
    proteus_add_godot_cpp_probe(wii "$ENV{DEVKITPPC}" powerpc-eabi-g++ powerpc-eabi-ar ppc32)
    proteus_add_godot_cpp_probe(wiiu "$ENV{DEVKITPPC}" powerpc-eabi-g++ powerpc-eabi-ar ppc32)
    proteus_add_godot_cpp_probe(gamecube "$ENV{DEVKITPPC}" powerpc-eabi-g++ powerpc-eabi-ar ppc32)
  endif()
  if(DEFINED ENV{PS3DEV})
    proteus_add_godot_cpp_probe(ps3 "$ENV{PS3DEV}" powerpc64-ps3-elf-g++ powerpc64-ps3-elf-ar ppc64)
    if(NOT EXISTS "$ENV{PS3DEV}/ppu/bin/powerpc64-ps3-elf-g++")
      proteus_add_godot_cpp_probe(ps3 "$ENV{PS3DEV}" ppu-g++ ppu-ar ppc64)
    endif()
  endif()
  if(DEFINED ENV{DEVKITXENON})
    proteus_add_godot_cpp_probe(xbox360_libxenon "$ENV{DEVKITXENON}" xenon-g++ xenon-ar ppc32)
  endif()
else()
  message(STATUS "godot-cpp console compile checks are disabled; set PROTEUS_ENABLE_GODOT_CPP_SMOKE_TESTS=ON and PROTEUS_GODOT_CPP_SOURCE to register available SDK probes")
endif()

set(engine_build ${CMAKE_BINARY_DIR}/engine-native)
# Keep this generic configure/build smoke test offline-safe; optional importer
# dependency acquisition is covered by its own pinned-source workflow.
add_test(NAME engine-native-configure
  COMMAND ${CMAKE_COMMAND} -S ${PROJECT_SOURCE_DIR}/engine -B ${engine_build}
    -DPROTEUS_PLATFORM=linux
    -DPROTEUS_ENGINE_BUILD_TESTS=ON -DPROTEUS_ENGINE_BUILD_EXAMPLES=ON
    -DPROTEUS_ENGINE_ENABLE_GLTF=OFF
    -DCMAKE_BUILD_TYPE=Release)
add_test(NAME engine-native-build
  COMMAND ${CMAKE_COMMAND} --build ${engine_build} --parallel 2)
set_tests_properties(engine-native-build PROPERTIES DEPENDS engine-native-configure)
add_test(NAME engine-native-test
  COMMAND ${CMAKE_CTEST_COMMAND} --test-dir ${engine_build} --output-on-failure)
set_tests_properties(engine-native-test PROPERTIES DEPENDS engine-native-build)
