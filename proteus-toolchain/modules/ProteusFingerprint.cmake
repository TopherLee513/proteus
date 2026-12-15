# Included by CMAKE_PROJECT_INCLUDE after project() identifies the compilers.
# Keep this host-side record in the binary directory; it is diagnostic metadata,
# not part of the SDK overlay or installed runtime package.
foreach(_proteus_user_hook IN LISTS PROTEUS_CHAINED_PROJECT_INCLUDE)
  if(_proteus_user_hook AND EXISTS "${_proteus_user_hook}")
    include("${_proteus_user_hook}")
  endif()
endforeach()

if(CMAKE_PROJECT_NAME STREQUAL "CMAKE_TRY_COMPILE")
  return()
endif()

string(CONCAT _proteus_fingerprint_content
  "platform=${PROTEUS_RESOLVED_PLATFORM}\n"
  "abi=${PROTEUS_ABI}\n"
  "profile=${PROTEUS_PROFILE}\n"
  "sdk_root=${PROTEUS_SDK_ROOT}\n"
  "sdk_toolchain=${PROTEUS_SDK_TOOLCHAIN}\n"
  "sdk_toolchain_sha256=${PROTEUS_SDK_TOOLCHAIN_SHA256}\n"
  "sysroot=${CMAKE_SYSROOT}\n"
  "system_name=${CMAKE_SYSTEM_NAME}\n"
  "system_version=${CMAKE_SYSTEM_VERSION}\n"
  "system_processor=${CMAKE_SYSTEM_PROCESSOR}\n"
  "compiler_c_target=${CMAKE_C_COMPILER_TARGET}\n"
  "c_compiler=${CMAKE_C_COMPILER}\n"
  "c_compiler_id=${CMAKE_C_COMPILER_ID}\n"
  "c_compiler_version=${CMAKE_C_COMPILER_VERSION}\n"
  "compiler_cxx_target=${CMAKE_CXX_COMPILER_TARGET}\n"
  "cxx_compiler=${CMAKE_CXX_COMPILER}\n"
  "cxx_compiler_id=${CMAKE_CXX_COMPILER_ID}\n"
  "cxx_compiler_version=${CMAKE_CXX_COMPILER_VERSION}\n"
  "android_abi=${ANDROID_ABI}\n"
  "android_platform=${ANDROID_PLATFORM}\n"
  "android_ndk=${CMAKE_ANDROID_NDK}\n")
string(SHA256 _proteus_fingerprint_hash "${_proteus_fingerprint_content}")
set(_proteus_fingerprint_path "${CMAKE_BINARY_DIR}/proteus-toolchain-fingerprint.txt")
file(WRITE "${_proteus_fingerprint_path}.tmp"
  "fingerprint_sha256=${_proteus_fingerprint_hash}\n${_proteus_fingerprint_content}")
file(RENAME "${_proteus_fingerprint_path}.tmp" "${_proteus_fingerprint_path}")
set(PROTEUS_RESOLVED_TOOLCHAIN_FINGERPRINT "${_proteus_fingerprint_hash}" CACHE INTERNAL
  "Resolved Proteus compiler and SDK fingerprint" FORCE)
set(PROTEUS_RESOLVED_TOOLCHAIN_FINGERPRINT_FILE "${_proteus_fingerprint_path}" CACHE INTERNAL
  "Resolved Proteus compiler and SDK fingerprint file" FORCE)
message(STATUS "Proteus toolchain fingerprint: ${_proteus_fingerprint_hash} (${_proteus_fingerprint_path})")
