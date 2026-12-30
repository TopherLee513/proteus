if(NOT TEST_ROOT OR NOT TOOLCHAIN_FILE OR NOT C_COMPILER OR NOT CXX_COMPILER)
  message(FATAL_ERROR "TEST_ROOT, TOOLCHAIN_FILE, C_COMPILER, and CXX_COMPILER are required")
endif()

file(REMOVE_RECURSE "${TEST_ROOT}")
file(MAKE_DIRECTORY "${TEST_ROOT}/src")
file(WRITE "${TEST_ROOT}/src/CMakeLists.txt" [=[
cmake_minimum_required(VERSION 3.21)
project(PortlibOrderFixture C CXX)
if(NOT PROTEUS_SDK_PORTLIB_ROOTS)
  message(FATAL_ERROR "SDK portlib roots were not discovered")
endif()
list(GET PROTEUS_SDK_PORTLIB_ROOTS 0 _vendor_root)
if(NOT _vendor_root STREQUAL "${EXPECTED_VENDOR_ROOT}")
  message(FATAL_ERROR "Wrong first SDK portlib root: '${_vendor_root}', expected '${EXPECTED_VENDOR_ROOT}'")
endif()
list(FIND CMAKE_PREFIX_PATH "${EXPECTED_VENDOR_ROOT}" _vendor_prefix_index)
list(FIND CMAKE_PREFIX_PATH "${PROTEUS_PREFIX}" _overlay_prefix_index)
if(_vendor_prefix_index LESS 0 OR _overlay_prefix_index LESS 0 OR _vendor_prefix_index GREATER_EQUAL _overlay_prefix_index)
  message(FATAL_ERROR "CMAKE_PREFIX_PATH must search SDK ports before the Proteus prefix: ${CMAKE_PREFIX_PATH}")
endif()
list(FIND CMAKE_FIND_ROOT_PATH "${EXPECTED_VENDOR_ROOT}" _vendor_root_index)
list(FIND CMAKE_FIND_ROOT_PATH "${PROTEUS_SYSROOT}" _overlay_root_index)
if(_vendor_root_index LESS 0 OR _overlay_root_index LESS 0 OR _vendor_root_index GREATER_EQUAL _overlay_root_index)
  message(FATAL_ERROR "CMAKE_FIND_ROOT_PATH must search SDK ports before the Proteus sysroot: ${CMAKE_FIND_ROOT_PATH}")
endif()
string(FIND "$ENV{PKG_CONFIG_LIBDIR}" "${EXPECTED_VENDOR_PC_DIR}" _vendor_pc_index)
string(FIND "$ENV{PKG_CONFIG_LIBDIR}" "${PROTEUS_PREFIX}/lib/pkgconfig" _managed_pc_index)
if(_vendor_pc_index LESS 0 OR _managed_pc_index LESS 0 OR _vendor_pc_index GREATER_EQUAL _managed_pc_index)
  message(FATAL_ERROR "pkg-config roots must prefer SDK ports and append Proteus: $ENV{PKG_CONFIG_LIBDIR}")
endif()
file(WRITE "${CMAKE_BINARY_DIR}/portlib-order.txt" "${PROTEUS_SDK_PORTLIB_ROOTS}\n${CMAKE_PREFIX_PATH}\n${CMAKE_FIND_ROOT_PATH}\n$ENV{PKG_CONFIG_LIBDIR}\n")
]=])

function(run_fixture platform sdk env_name portlib_relative)
  set(_sdk "${TEST_ROOT}/${platform}-sdk")
  set(_vendor "${_sdk}/${portlib_relative}")
  if(platform STREQUAL "wiiu")
    set(_toolchain "${_sdk}/cmake/WiiU.cmake")
  elseif(platform STREQUAL "ps3")
    set(_toolchain "${_sdk}/ps3.toolchain.cmake")
  else()
    set(_toolchain "${_sdk}/share/toolchain-nxdk.cmake")
  endif()
  get_filename_component(_toolchain_dir "${_toolchain}" DIRECTORY)
  file(MAKE_DIRECTORY "${_toolchain_dir}" "${_vendor}" "${_sdk}/bin")
  file(WRITE "${_toolchain}" "set(CMAKE_SYSTEM_NAME Generic)\nset(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)\n")
  set(_build "${TEST_ROOT}/${platform}-build")
  set(_workspace "${TEST_ROOT}/${platform}-workspace")
  set(_pc "${_vendor}/lib/pkgconfig")
  execute_process(COMMAND "${CMAKE_COMMAND}" -E env "${env_name}=${_sdk}"
    "${CMAKE_COMMAND}" -S "${TEST_ROOT}/src" -B "${_build}"
      "-DCMAKE_TOOLCHAIN_FILE=${TOOLCHAIN_FILE}"
      "-DPROTEUS_PLATFORM=${platform}"
      "-DPROTEUS_SDK_ROOT=${_sdk}"
      "-DPROTEUS_WORKSPACE=${_workspace}"
      "-DPROTEUS_SDK_TOOLCHAIN=${_toolchain}"
      "-DCMAKE_C_COMPILER=${C_COMPILER}"
      "-DCMAKE_CXX_COMPILER=${CXX_COMPILER}"
      "-DEXPECTED_VENDOR_ROOT=${_vendor}"
      "-DEXPECTED_VENDOR_PC_DIR=${_pc}"
    RESULT_VARIABLE _result OUTPUT_VARIABLE _stdout ERROR_VARIABLE _stderr)
  if(NOT _result EQUAL 0)
    message(FATAL_ERROR "${platform} portlib-order fixture failed\n${_stdout}\n${_stderr}")
  endif()
endfunction()

run_fixture(wiiu "${TEST_ROOT}/wiiu-sdk" DEVKITPRO "portlibs/wiiu")
run_fixture(ps3 "${TEST_ROOT}/ps3-sdk" PS3DEV "portlibs/ppu")
run_fixture(xbox "${TEST_ROOT}/xbox-sdk" NXDK "portlibs")
