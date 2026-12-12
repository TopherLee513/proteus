# The fetched prefix is what native builds link. Upstream package files still
# describe optional system codecs and the GLFW desktop backend.
if(NOT PREFIX)
  message(FATAL_ERROR "PREFIX is required")
endif()

set(pc "${PREFIX}/lib/pkgconfig/raylib.pc")
if(EXISTS "${pc}")
  file(READ "${pc}" text)
  string(REGEX REPLACE "Requires\\.private:[^\n]*" "Requires.private: sdl2" text "${text}")
  file(WRITE "${pc}" "${text}")
endif()

set(image_config "${PREFIX}/lib/cmake/SDL2_image/SDL2_imageConfig.cmake")
if(EXISTS "${image_config}")
  file(READ "${image_config}" text)
  string(REPLACE
    "if(SDL2IMAGE_JPG AND NOT SDL2IMAGE_VENDORED AND NOT TARGET JPEG::JPEG)"
    "if(SDL2IMAGE_JPG AND NOT SDL2IMAGE_VENDORED AND NOT SDL2IMAGE_BACKEND_STB AND NOT TARGET JPEG::JPEG)"
    text "${text}")
  string(REPLACE
    "if(SDL2IMAGE_PNG AND NOT SDL2IMAGE_VENDORED AND NOT TARGET PNG::PNG)"
    "if(SDL2IMAGE_PNG AND NOT SDL2IMAGE_VENDORED AND NOT SDL2IMAGE_BACKEND_STB AND NOT TARGET PNG::PNG)"
    text "${text}")
  file(WRITE "${image_config}" "${text}")
endif()
