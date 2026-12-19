# Pinned native development builds shared by Workbench and Engine. Console
# builds use the selected SDK's SDL2 fork and target-specific portlibs.
set(PROTEUS_SDL2_TAG "release-2.32.0")
set(PROTEUS_SDL2_IMAGE_TAG "release-2.8.4")
set(PROTEUS_SDL2_MIXER_TAG "release-2.8.0")
set(PROTEUS_SDL2_TTF_TAG "release-2.24.0")
set(PROTEUS_SDL2_NET_TAG "release-2.2.0")
set(PROTEUS_RAYLIB_TAG "5.5")
set(PROTEUS_IMGUI_TAG "v1.91.9b-docking")
set(PROTEUS_JSONCPP_TAG "1.9.6")
set(PROTEUS_NLOHMANN_JSON_TAG "v3.11.3")
set(PROTEUS_NATIVE_DEPS_PINS
  "sdl2=${PROTEUS_SDL2_TAG};image=${PROTEUS_SDL2_IMAGE_TAG};mixer=${PROTEUS_SDL2_MIXER_TAG};mixer_mp3=minimp3;ttf=${PROTEUS_SDL2_TTF_TAG};net=${PROTEUS_SDL2_NET_TAG};raylib=${PROTEUS_RAYLIB_TAG};imgui=${PROTEUS_IMGUI_TAG};jsoncpp=${PROTEUS_JSONCPP_TAG};nlohmann=${PROTEUS_NLOHMANN_JSON_TAG}")
