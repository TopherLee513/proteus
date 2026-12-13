#include "backend.hpp"
#include "proteus_icon.hpp"
#include "imgui.h"
#include "imgui_impl_sdl2.h"
#ifdef PROTEUS_GUI_OPENGL
#include "imgui_impl_opengl3.h"
#include <SDL_opengl.h>
#else
#include "imgui_impl_sdlrenderer2.h"
#endif
#include <cstdio>
bool GuiBackend::init(){
 if(SDL_Init(SDL_INIT_VIDEO|SDL_INIT_TIMER|SDL_INIT_GAMECONTROLLER)!=0)return false;
 sdl=true;
 Uint32 flags=SDL_WINDOW_RESIZABLE|SDL_WINDOW_ALLOW_HIGHDPI;
#ifdef PROTEUS_GUI_OPENGL
 flags|=SDL_WINDOW_OPENGL;
 SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK,SDL_GL_CONTEXT_PROFILE_CORE);
 SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION,3);
 SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION,3);
 SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER,1);
#endif
 window=SDL_CreateWindow("Proteus Editor",SDL_WINDOWPOS_CENTERED,SDL_WINDOWPOS_CENTERED,1280,820,flags);
 if(!window)return false;
 proteus_set_window_icon(window);
#ifdef PROTEUS_GUI_OPENGL
 context=SDL_GL_CreateContext(window); if(!context)return false;
 if(SDL_GL_MakeCurrent(window,context)!=0)return false;
 SDL_GL_SetSwapInterval(1);
#else
 renderer=SDL_CreateRenderer(window,-1,SDL_RENDERER_ACCELERATED|SDL_RENDERER_PRESENTVSYNC);
 if(!renderer)renderer=SDL_CreateRenderer(window,-1,SDL_RENDERER_SOFTWARE);
 if(!renderer)return false;
#endif
 IMGUI_CHECKVERSION(); ImGui::CreateContext(); imgui=true; ImGui::StyleColorsDark();
 ImGui::GetIO().ConfigFlags |= ImGuiConfigFlags_DockingEnable;
#ifdef PROTEUS_GUI_OPENGL
 platform=ImGui_ImplSDL2_InitForOpenGL(window,context);
 if(platform)render=ImGui_ImplOpenGL3_Init("#version 330");
#else
 platform=ImGui_ImplSDL2_InitForSDLRenderer(window,renderer);
 if(platform)render=ImGui_ImplSDLRenderer2_Init(renderer);
#endif
 return platform&&render;
}
bool GuiBackend::frame(){
 SDL_Event e; while(SDL_PollEvent(&e)){ImGui_ImplSDL2_ProcessEvent(&e);if(e.type==SDL_QUIT||(e.type==SDL_WINDOWEVENT&&e.window.event==SDL_WINDOWEVENT_CLOSE&&e.window.windowID==SDL_GetWindowID(window)))return false;}
#ifdef PROTEUS_GUI_OPENGL
 ImGui_ImplOpenGL3_NewFrame();
#else
 ImGui_ImplSDLRenderer2_NewFrame();
#endif
 ImGui_ImplSDL2_NewFrame(); ImGui::NewFrame(); return true;
}
void GuiBackend::present(){
 ImGui::Render();
#ifdef PROTEUS_GUI_OPENGL
 int w,h; SDL_GL_GetDrawableSize(window,&w,&h); glViewport(0,0,w,h); glClearColor(.12f,.12f,.12f,1); glClear(GL_COLOR_BUFFER_BIT); ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData()); SDL_GL_SwapWindow(window);
#else
 const auto scale=ImGui::GetIO().DisplayFramebufferScale; SDL_RenderSetScale(renderer,scale.x,scale.y); SDL_SetRenderDrawColor(renderer,30,30,30,255); SDL_RenderClear(renderer); ImGui_ImplSDLRenderer2_RenderDrawData(ImGui::GetDrawData(),renderer); SDL_RenderPresent(renderer);
#endif
 SDL_Delay(1);
}
GuiBackend::~GuiBackend(){
#ifdef PROTEUS_GUI_OPENGL
 if(render)ImGui_ImplOpenGL3_Shutdown();
#else
 if(render)ImGui_ImplSDLRenderer2_Shutdown();
#endif
 if(platform)ImGui_ImplSDL2_Shutdown(); if(imgui)ImGui::DestroyContext();
 if(renderer)SDL_DestroyRenderer(renderer); if(context)SDL_GL_DeleteContext(context); if(window)SDL_DestroyWindow(window); if(sdl)SDL_Quit();
}
