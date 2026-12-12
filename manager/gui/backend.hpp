#pragma once
#include <SDL.h>
class GuiBackend {
 SDL_Window* window=nullptr;
 SDL_Renderer* renderer=nullptr;
 SDL_GLContext context=nullptr;
 bool sdl=false, imgui=false, platform=false, render=false;
public:
 GuiBackend()=default;
 GuiBackend(const GuiBackend&)=delete;
 GuiBackend& operator=(const GuiBackend&)=delete;
 ~GuiBackend();
 bool init();
 bool frame();
 void present();
};
