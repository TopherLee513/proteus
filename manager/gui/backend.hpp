#pragma once
#include "imgui.h"
#include <SDL.h>
#include <cstdint>
#include <filesystem>
#include <string>
#include <system_error>
#include <unordered_map>
class GuiBackend {
 SDL_Window* window=nullptr;
 SDL_Renderer* renderer=nullptr;
 SDL_GLContext context=nullptr;
 bool sdl=false, image=false, imgui=false, platform=false, render=false;
 struct PreviewTexture {
  ImTextureID id{};
  std::filesystem::file_time_type modified{};
  std::uintmax_t size=0;
  bool valid=false;
 };
 std::unordered_map<std::string, PreviewTexture> previewTextures;
public:
 GuiBackend()=default;
 GuiBackend(const GuiBackend&)=delete;
 GuiBackend& operator=(const GuiBackend&)=delete;
 ~GuiBackend();
 bool init();
 bool frame();
 void present();
 ImTextureID preview_texture(const std::filesystem::path& path);
};
