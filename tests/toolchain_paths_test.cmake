if(NOT TEST_ROOT OR NOT PROTEUS_TOOLCHAIN OR NOT C_COMPILER OR NOT CXX_COMPILER)
  message(FATAL_ERROR "TEST_ROOT, PROTEUS_TOOLCHAIN, C_COMPILER, and CXX_COMPILER are required")
endif()

file(REMOVE_RECURSE "${TEST_ROOT}")
set(_sdk "${TEST_ROOT}/fake sdk with spaces")
set(_workspace "${TEST_ROOT}/workspace with spaces")
set(_project "${TEST_ROOT}/project with spaces")
set(_host_prefix "${TEST_ROOT}/host sentinel prefix")
set(_vendor_toolchain "${_sdk}/cmake/vendor WiiU toolchain.cmake")
file(MAKE_DIRECTORY "${_sdk}/cmake" "${_sdk}/portlibs/wiiu/lib/cmake/TargetFixture"
  "${_project}" "${_host_prefix}/lib/cmake/HostOnlyFixture")
set(_project_hook "${TEST_ROOT}/existing project hook.cmake")
file(WRITE "${_project_hook}" "file(WRITE \"${TEST_ROOT}/project-hook-was-called\" \"yes\\n\")\n")
file(WRITE "${_sdk}/portlibs/wiiu/lib/libproteus_target_fixture.a" "target sentinel")
file(WRITE "${_host_prefix}/lib/libproteus_host_only.a" "host sentinel")
file(WRITE "${_sdk}/portlibs/wiiu/lib/cmake/TargetFixture/TargetFixtureConfig.cmake"
  "set(TargetFixture_FOUND TRUE)\n")
file(WRITE "${_host_prefix}/lib/cmake/HostOnlyFixture/HostOnlyFixtureConfig.cmake"
  "set(HostOnlyFixture_FOUND TRUE)\n")
file(WRITE "${_vendor_toolchain}"
  "set(CMAKE_SYSTEM_NAME Generic)\n"
  "set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)\n"
  "set(CMAKE_C_COMPILER \"${C_COMPILER}\" CACHE FILEPATH \"\" FORCE)\n"
  "set(CMAKE_CXX_COMPILER \"${CXX_COMPILER}\" CACHE FILEPATH \"\" FORCE)\n")
file(WRITE "${_project}/fixture.cpp" "int proteus_toolchain_path_fixture() { return 7; }\n")
file(WRITE "${_project}/CMakeLists.txt" [=[
cmake_minimum_required(VERSION 3.21)
project(ProteusToolchainPathFixture LANGUAGES C CXX)
if(NOT PROTEUS_SDK_ROOT STREQUAL EXPECTED_SDK)
  message(FATAL_ERROR "SDK root was changed: '${PROTEUS_SDK_ROOT}'")
endif()
if(NOT PROTEUS_SDK_TOOLCHAIN STREQUAL EXPECTED_VENDOR_TOOLCHAIN)
  message(FATAL_ERROR "Vendor toolchain path was changed: '${PROTEUS_SDK_TOOLCHAIN}'")
endif()
if(NOT PROTEUS_WORKSPACE STREQUAL EXPECTED_WORKSPACE)
  message(FATAL_ERROR "Workspace path was changed: '${PROTEUS_WORKSPACE}'")
endif()
if(NOT CMAKE_FIND_ROOT_PATH_MODE_LIBRARY STREQUAL "ONLY")
  message(FATAL_ERROR "Cross build does not isolate target library lookup")
endif()
set(CMAKE_LIBRARY_PATH "${EXPECTED_HOST_PREFIX}/lib")
list(APPEND CMAKE_PREFIX_PATH "${EXPECTED_HOST_PREFIX}")
find_library(_target_fixture NAMES proteus_target_fixture)
if(NOT _target_fixture STREQUAL "${EXPECTED_SDK}/portlibs/wiiu/lib/libproteus_target_fixture.a")
  message(FATAL_ERROR "Target portlib lookup failed or selected the wrong path: '${_target_fixture}'")
endif()
find_library(_host_only NAMES proteus_host_only)
if(_host_only)
  message(FATAL_ERROR "Host sentinel leaked into cross target lookup: '${_host_only}'")
endif()
find_package(TargetFixture REQUIRED CONFIG)
if(NOT TargetFixture_DIR STREQUAL "${EXPECTED_SDK}/portlibs/wiiu/lib/cmake/TargetFixture")
  message(FATAL_ERROR "Target package lookup selected the wrong root: '${TargetFixture_DIR}'")
endif()
find_package(HostOnlyFixture QUIET CONFIG)
if(HostOnlyFixture_FOUND)
  message(FATAL_ERROR "Host-only package sentinel leaked into cross target lookup: '${HostOnlyFixture_DIR}'")
endif()
include("${CMAKE_TOOLCHAIN_FILE}")
add_library(toolchain_path_fixture STATIC fixture.cpp)
]=])

set(_build "${TEST_ROOT}/build with spaces")
execute_process(COMMAND "${CMAKE_COMMAND}"
  -S "${_project}" -B "${_build}"
  "-DCMAKE_TOOLCHAIN_FILE=${PROTEUS_TOOLCHAIN}"
  -DPROTEUS_PLATFORM=wiiu
  "-DPROTEUS_SDK_ROOT=${_sdk}"
  "-DPROTEUS_SDK_TOOLCHAIN=${_vendor_toolchain}"
  "-DPROTEUS_WORKSPACE=${_workspace}"
  "-DEXPECTED_HOST_PREFIX=${_host_prefix}"
  "-DEXPECTED_SDK=${_sdk}"
  "-DEXPECTED_VENDOR_TOOLCHAIN=${_vendor_toolchain}"
  "-DEXPECTED_WORKSPACE=${_workspace}"
  "-DCMAKE_PROJECT_INCLUDE=${_project_hook}"
  RESULT_VARIABLE _result OUTPUT_VARIABLE _stdout ERROR_VARIABLE _stderr)
if(NOT _result EQUAL 0)
  message(FATAL_ERROR "Dispatcher failed with paths containing spaces or repeated inclusion\n${_stdout}\n${_stderr}")
endif()
set(_fingerprint "${_build}/proteus-toolchain-fingerprint.txt")
if(NOT EXISTS "${_fingerprint}" OR NOT EXISTS "${TEST_ROOT}/project-hook-was-called")
  message(FATAL_ERROR "Dispatcher did not write its resolved fingerprint or preserve CMAKE_PROJECT_INCLUDE")
endif()
file(READ "${_fingerprint}" _fingerprint_contents)
foreach(_expected "platform=wiiu" "abi=" "sdk_root=${_sdk}" "sdk_toolchain=${_vendor_toolchain}"
    "sdk_toolchain_sha256=" "c_compiler=${C_COMPILER}" "cxx_compiler=${CXX_COMPILER}"
    "cxx_compiler_id=" "fingerprint_sha256=")
  string(FIND "${_fingerprint_contents}" "${_expected}" _found)
  if(_found LESS 0)
    message(FATAL_ERROR "Toolchain fingerprint lacks '${_expected}'\n${_fingerprint_contents}")
  endif()
endforeach()

# A common CMake build type is title-cased while the managed profile defaults
# to lowercase. Re-running configure must accept the same profile identity.
execute_process(COMMAND "${CMAKE_COMMAND}"
  -S "${_project}" -B "${_build}"
  "-DCMAKE_TOOLCHAIN_FILE=${PROTEUS_TOOLCHAIN}"
  -DPROTEUS_PLATFORM=wiiu
  "-DPROTEUS_SDK_ROOT=${_sdk}"
  "-DPROTEUS_SDK_TOOLCHAIN=${_vendor_toolchain}"
  "-DPROTEUS_WORKSPACE=${_workspace}"
  "-DEXPECTED_HOST_PREFIX=${_host_prefix}"
  "-DEXPECTED_SDK=${_sdk}"
  "-DEXPECTED_VENDOR_TOOLCHAIN=${_vendor_toolchain}"
  "-DEXPECTED_WORKSPACE=${_workspace}"
  "-DCMAKE_PROJECT_INCLUDE=${_project_hook}"
  -DCMAKE_BUILD_TYPE=Release -DPROTEUS_PROFILE=Release
  RESULT_VARIABLE _profile_result OUTPUT_VARIABLE _profile_stdout ERROR_VARIABLE _profile_stderr)
if(NOT _profile_result EQUAL 0)
  message(FATAL_ERROR "CMake Release and Proteus release profiles should be equivalent\n${_profile_stdout}\n${_profile_stderr}")
endif()

# Older prefixes stored the CMake build-type spelling. A case-only profile
# difference must be accepted and rewritten when ABI and toolchain id match.
set(_prefix_marker "${_workspace}/platforms/wiiu/.proteus-abi")
if(NOT EXISTS "${_prefix_marker}")
  message(FATAL_ERROR "Dispatcher did not write the platform prefix identity")
endif()
file(READ "${_prefix_marker}" _prefix_signature)
string(STRIP "${_prefix_signature}" _prefix_signature)
if(NOT _prefix_signature MATCHES "^[^|]+\\|[^|]+\\|release$")
  message(FATAL_ERROR "Prefix identity was not stored with a normalized profile: '${_prefix_signature}'")
endif()
string(REGEX REPLACE "\\|release$" "|Release" _legacy_signature "${_prefix_signature}")
file(WRITE "${_prefix_marker}" "${_legacy_signature}")
execute_process(COMMAND "${CMAKE_COMMAND}"
  -S "${_project}" -B "${_build}"
  "-DCMAKE_TOOLCHAIN_FILE=${PROTEUS_TOOLCHAIN}"
  -DPROTEUS_PLATFORM=wiiu
  "-DPROTEUS_SDK_ROOT=${_sdk}"
  "-DPROTEUS_SDK_TOOLCHAIN=${_vendor_toolchain}"
  "-DPROTEUS_WORKSPACE=${_workspace}"
  "-DEXPECTED_HOST_PREFIX=${_host_prefix}"
  "-DEXPECTED_SDK=${_sdk}"
  "-DEXPECTED_VENDOR_TOOLCHAIN=${_vendor_toolchain}"
  "-DEXPECTED_WORKSPACE=${_workspace}"
  "-DCMAKE_PROJECT_INCLUDE=${_project_hook}"
  -DCMAKE_BUILD_TYPE=Release -DPROTEUS_PROFILE=release
  RESULT_VARIABLE _legacy_result OUTPUT_VARIABLE _legacy_stdout ERROR_VARIABLE _legacy_stderr)
if(NOT _legacy_result EQUAL 0)
  message(FATAL_ERROR "Legacy Release prefix profile should be accepted\n${_legacy_stdout}\n${_legacy_stderr}")
endif()
file(READ "${_prefix_marker}" _rewritten_signature)
string(STRIP "${_rewritten_signature}" _rewritten_signature)
if(NOT _rewritten_signature STREQUAL _prefix_signature)
  message(FATAL_ERROR "Legacy prefix profile was not rewritten to '${_prefix_signature}': '${_rewritten_signature}'")
endif()

file(WRITE "${_prefix_marker}" "powerpc|deadbeefdeadbeef|release")
execute_process(COMMAND "${CMAKE_COMMAND}"
  -S "${_project}" -B "${_build}"
  "-DCMAKE_TOOLCHAIN_FILE=${PROTEUS_TOOLCHAIN}"
  -DPROTEUS_PLATFORM=wiiu
  "-DPROTEUS_SDK_ROOT=${_sdk}"
  "-DPROTEUS_SDK_TOOLCHAIN=${_vendor_toolchain}"
  "-DPROTEUS_WORKSPACE=${_workspace}"
  -DCMAKE_BUILD_TYPE=Release -DPROTEUS_PROFILE=release
  RESULT_VARIABLE _abi_mismatch_result OUTPUT_VARIABLE _abi_mismatch_stdout ERROR_VARIABLE _abi_mismatch_stderr)
if(_abi_mismatch_result EQUAL 0)
  message(FATAL_ERROR "Dispatcher accepted a prefix that belongs to another toolchain identity")
endif()
string(CONCAT _abi_mismatch_output "${_abi_mismatch_stdout}" "${_abi_mismatch_stderr}")
if(NOT _abi_mismatch_output MATCHES "Platform prefix already belongs to another ABI/toolchain/profile")
  message(FATAL_ERROR "Foreign prefix identity was not rejected explicitly\n${_abi_mismatch_output}")
endif()
file(WRITE "${_prefix_marker}" "${_prefix_signature}")

execute_process(COMMAND "${CMAKE_COMMAND}"
  -S "${_project}" -B "${_build}"
  "-DCMAKE_TOOLCHAIN_FILE=${PROTEUS_TOOLCHAIN}"
  -DPROTEUS_PLATFORM=wiiu
  "-DPROTEUS_SDK_ROOT=${_sdk}"
  "-DPROTEUS_SDK_TOOLCHAIN=${_vendor_toolchain}"
  "-DPROTEUS_WORKSPACE=${_workspace}"
  -DCMAKE_BUILD_TYPE=Release -DPROTEUS_PROFILE=debug
  RESULT_VARIABLE _mismatch_result OUTPUT_VARIABLE _mismatch_stdout ERROR_VARIABLE _mismatch_stderr)
if(_mismatch_result EQUAL 0)
  message(FATAL_ERROR "Dispatcher accepted an incompatible debug/Release profile reuse")
endif()
string(CONCAT _mismatch_output "${_mismatch_stdout}" "${_mismatch_stderr}")
if(NOT _mismatch_output MATCHES "PROTEUS_PROFILE must match CMAKE_BUILD_TYPE")
  message(FATAL_ERROR "Profile mismatch was not rejected explicitly\n${_mismatch_output}")
endif()
execute_process(COMMAND "${CMAKE_COMMAND}"
  -S "${_project}" -B "${_build}"
  "-DCMAKE_TOOLCHAIN_FILE=${PROTEUS_TOOLCHAIN}"
  -DPROTEUS_PLATFORM=wiiu
  "-DPROTEUS_SDK_ROOT=${_sdk}"
  "-DPROTEUS_SDK_TOOLCHAIN=${_vendor_toolchain}"
  "-DPROTEUS_WORKSPACE=${_workspace}"
  "-DEXPECTED_HOST_PREFIX=${_host_prefix}"
  "-DEXPECTED_SDK=${_sdk}"
  "-DEXPECTED_VENDOR_TOOLCHAIN=${_vendor_toolchain}"
  "-DEXPECTED_WORKSPACE=${_workspace}"
  "-DCMAKE_PROJECT_INCLUDE=${_project_hook}"
  -DCMAKE_BUILD_TYPE=Release -DPROTEUS_PROFILE=release
  RESULT_VARIABLE _restore_result OUTPUT_VARIABLE _restore_stdout ERROR_VARIABLE _restore_stderr)
if(NOT _restore_result EQUAL 0)
  message(FATAL_ERROR "Could not restore the original profile after negative test\n${_restore_stdout}\n${_restore_stderr}")
endif()

execute_process(COMMAND "${CMAKE_COMMAND}" --build "${_build}" --parallel 2
  RESULT_VARIABLE _build_result OUTPUT_VARIABLE _build_stdout ERROR_VARIABLE _build_stderr)
if(NOT _build_result EQUAL 0)
  message(FATAL_ERROR "Fake SDK consumer failed to build\n${_build_stdout}\n${_build_stderr}")
endif()
if(NOT EXISTS "${_build}/libtoolchain_path_fixture.a")
  message(FATAL_ERROR "Expected static fixture library was not produced under the spaced build path")
endif()

set(_missing_root "${TEST_ROOT}/missing sdk")
execute_process(COMMAND "${CMAKE_COMMAND}"
  -S "${_project}" -B "${TEST_ROOT}/missing-sdk-build"
  "-DCMAKE_TOOLCHAIN_FILE=${PROTEUS_TOOLCHAIN}"
  -DPROTEUS_PLATFORM=wiiu
  "-DPROTEUS_SDK_ROOT=${_missing_root}"
  "-DPROTEUS_WORKSPACE=${_workspace}"
  RESULT_VARIABLE _missing_result OUTPUT_VARIABLE _missing_stdout ERROR_VARIABLE _missing_stderr)
if(_missing_result EQUAL 0)
  message(FATAL_ERROR "Dispatcher accepted an SDK root without a vendor toolchain")
endif()
string(CONCAT _missing_output "${_missing_stdout}" "${_missing_stderr}")
if(NOT _missing_output MATCHES "No SDK toolchain for wiiu")
  message(FATAL_ERROR "Missing SDK failure was not explicit\n${_missing_output}")
endif()

execute_process(COMMAND "${CMAKE_COMMAND}"
  -S "${_project}" -B "${TEST_ROOT}/missing-platform-build"
  "-DCMAKE_TOOLCHAIN_FILE=${PROTEUS_TOOLCHAIN}"
  -DPROTEUS_PLATFORM=
  RESULT_VARIABLE _no_platform_result OUTPUT_VARIABLE _no_platform_stdout ERROR_VARIABLE _no_platform_stderr)
if(_no_platform_result EQUAL 0)
  message(FATAL_ERROR "Dispatcher inferred a target when PROTEUS_PLATFORM was not selected")
endif()
string(CONCAT _no_platform_output "${_no_platform_stdout}" "${_no_platform_stderr}")
if(NOT _no_platform_output MATCHES "Select PROTEUS_PLATFORM explicitly")
  message(FATAL_ERROR "Missing platform did not produce the expected diagnostic\n${_no_platform_output}")
endif()

execute_process(COMMAND "${CMAKE_COMMAND}"
  -S "${_project}" -B "${TEST_ROOT}/unknown-platform-build"
  "-DCMAKE_TOOLCHAIN_FILE=${PROTEUS_TOOLCHAIN}"
  -DPROTEUS_PLATFORM=not-a-proteus-platform
  RESULT_VARIABLE _unknown_result OUTPUT_VARIABLE _unknown_stdout ERROR_VARIABLE _unknown_stderr)
if(_unknown_result EQUAL 0)
  message(FATAL_ERROR "Dispatcher accepted an ID absent from the platform registry")
endif()
string(CONCAT _unknown_output "${_unknown_stdout}" "${_unknown_stderr}")
if(NOT _unknown_output MATCHES "Unknown Proteus platform: not-a-proteus-platform")
  message(FATAL_ERROR "Unknown platform did not produce the expected diagnostic\n${_unknown_output}")
endif()
