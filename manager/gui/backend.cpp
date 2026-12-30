#include "backend.hpp"
#include "proteus_icon.hpp"
#include "imgui.h"
#include "imgui_impl_sdl2.h"
#include <SDL_image.h>
#ifdef PROTEUS_GUI_OPENGL
#include "imgui_impl_opengl3.h"
#include <SDL_opengl.h>
#else
#include "imgui_impl_sdlrenderer2.h"
#endif
#include <cstdio>
#include <cstdint>
#include <vector>
bool GuiBackend::init(){
 if(SDL_Init(SDL_INIT_VIDEO|SDL_INIT_TIMER|SDL_INIT_GAMECONTROLLER)!=0)return false;
 sdl=true;
 image=IMG_Init(IMG_INIT_PNG|IMG_INIT_JPG|IMG_INIT_WEBP)!=0;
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
ImTextureID GuiBackend::preview_texture(const std::filesystem::path& path){
 std::error_code error;
 const auto normalized=std::filesystem::weakly_canonical(path,error);
 if(error)return {};
 const std::string key=normalized.string();
 const auto modified=std::filesystem::last_write_time(normalized,error);
 if(error)return {};
 const auto size=std::filesystem::file_size(normalized,error);
 if(error)return {};
 auto cached=previewTextures.find(key);
 if(cached!=previewTextures.end()&&cached->second.modified==modified&&cached->second.size==size)
  return cached->second.valid?cached->second.id:ImTextureID{};
 if(cached!=previewTextures.end()){
#ifdef PROTEUS_GUI_OPENGL
  const auto old=static_cast<GLuint>(cached->second.id);
  if(old)glDeleteTextures(1,&old);
#else
  if(cached->second.valid)SDL_DestroyTexture(reinterpret_cast<SDL_Texture*>(static_cast<std::uintptr_t>(cached->second.id)));
#endif
  previewTextures.erase(cached);
 }
 PreviewTexture entry;
 entry.modified=modified;
 entry.size=size;
 SDL_Surface* loaded=IMG_Load(key.c_str());
 if(!loaded){previewTextures.emplace(key,entry);return {};}
#ifdef PROTEUS_GUI_OPENGL
 SDL_Surface* rgba=SDL_ConvertSurfaceFormat(loaded,SDL_PIXELFORMAT_RGBA32,0);
 SDL_FreeSurface(loaded);
 if(!rgba){previewTextures.emplace(key,entry);return {};}
 GLuint texture=0;
 glGenTextures(1,&texture);
 glBindTexture(GL_TEXTURE_2D,texture);
 glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);
 glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
 glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);
 glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
 glPixelStorei(GL_UNPACK_ALIGNMENT,1);
 glPixelStorei(GL_UNPACK_ROW_LENGTH,rgba->pitch/4);
 glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA,rgba->w,rgba->h,0,GL_RGBA,GL_UNSIGNED_BYTE,rgba->pixels);
 glPixelStorei(GL_UNPACK_ROW_LENGTH,0);
 glBindTexture(GL_TEXTURE_2D,0);
 SDL_FreeSurface(rgba);
 if(texture)entry.id=static_cast<ImTextureID>(texture);
#else
 SDL_Texture* texture=SDL_CreateTextureFromSurface(renderer,loaded);
 SDL_FreeSurface(loaded);
 if(texture)entry.id=static_cast<ImTextureID>(reinterpret_cast<std::uintptr_t>(texture));
#endif
 entry.valid=entry.id!=ImTextureID{};
 previewTextures.emplace(key,entry);
 return entry.valid?entry.id:ImTextureID{};
}
GuiBackend::~GuiBackend(){
 for(const auto& item:previewTextures){
  if(!item.second.valid)continue;
#ifdef PROTEUS_GUI_OPENGL
  const auto texture=static_cast<GLuint>(item.second.id);
  if(texture)glDeleteTextures(1,&texture);
#else
  SDL_DestroyTexture(reinterpret_cast<SDL_Texture*>(static_cast<std::uintptr_t>(item.second.id)));
#endif
 }
#ifdef PROTEUS_GUI_OPENGL
 if(render)ImGui_ImplOpenGL3_Shutdown();
#else
 if(render)ImGui_ImplSDLRenderer2_Shutdown();
#endif
 if(platform)ImGui_ImplSDL2_Shutdown(); if(imgui)ImGui::DestroyContext();
 if(renderer)SDL_DestroyRenderer(renderer); if(context)SDL_GL_DeleteContext(context); if(window)SDL_DestroyWindow(window); if(image)IMG_Quit(); if(sdl)SDL_Quit();
}
