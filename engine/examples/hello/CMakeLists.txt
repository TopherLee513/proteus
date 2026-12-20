add_executable(proteus_hello main.c)
target_link_libraries(proteus_hello PRIVATE proteus-engine)

# The upstream XSDK toolchain provides the retail-kernel XEX packager. Keep
# Xbox 360 packaging attached to this sample target and separate from the
# LibXenon ELF/XELL workflow.
if(PROTEUS_PLATFORM STREQUAL "xbox360-xsdk")
  if(NOT COMMAND xsdk_add_xex)
    message(FATAL_ERROR
      "The xbox360-xsdk profile requires the XSDK CMake toolchain's xsdk_add_xex() function")
  endif()
  xsdk_add_xex(proteus_hello
    TITLE_ID 0x50524F54
    NAME "Proteus Hello")
endif()
