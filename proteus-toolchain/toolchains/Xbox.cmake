if(NOT PROTEUS_SDK_ROOT)
  foreach(_nxdk_env IN ITEMS NXDK_DIR NXDK NXDK_ROOT)
    if(DEFINED ENV{${_nxdk_env}} AND IS_DIRECTORY "$ENV{${_nxdk_env}}")
      set(PROTEUS_SDK_ROOT "$ENV{${_nxdk_env}}")
      break()
    endif()
  endforeach()
endif()
if(NOT PROTEUS_SDK_ROOT)
  message(FATAL_ERROR "Set NXDK_DIR, NXDK, NXDK_ROOT, or PROTEUS_SDK_ROOT")
endif()

# The upstream nxdk toolchain and its compiler wrappers both require NXDK_DIR.
# Keep it set for this CMake configure/build process and its try_compile children;
# this does not modify the user's shell or global environment.
set(ENV{NXDK_DIR} "${PROTEUS_SDK_ROOT}")
proteus_sdk("NXDK_DIR;NXDK;NXDK_ROOT" "share/toolchain-nxdk.cmake;cmake/toolchain-nxdk.cmake")
unset(_nxdk_env)
set(_default_abi x86)
