#include "host.hpp"
#include "backend.hpp"
#include "imgui.h"
#include <cstdio>
#include <future>
#include <mutex>
#include <array>
#include <cstring>
#include <algorithm>
#include <chrono>
#include <sstream>
#include <set>
#include <cctype>

using namespace proteus::host;
namespace {
void edit(const char* label,std::string& value,bool multi=false){ImGui::PushID(&value);std::array<char,16384> b{};std::strncpy(b.data(),value.c_str(),b.size()-1);bool changed=multi?ImGui::InputTextMultiline(label,b.data(),b.size(),ImVec2(-1,78)):ImGui::InputText(label,b.data(),b.size());if(changed)value=b.data();ImGui::PopID();}
void red_theme(){auto& s=ImGui::GetStyle();ImGui::StyleColorsDark();auto& c=s.Colors;c[ImGuiCol_Border]=ImVec4(.55f,.13f,.16f,.72f);c[ImGuiCol_BorderShadow]=ImVec4(.08f,.02f,.02f,.25f);c[ImGuiCol_CheckMark]=ImVec4(1.f,.30f,.24f,1.f);c[ImGuiCol_SliderGrab]=ImVec4(.78f,.19f,.19f,1.f);c[ImGuiCol_SliderGrabActive]=ImVec4(1.f,.32f,.24f,1.f);c[ImGuiCol_Button]=ImVec4(.30f,.08f,.09f,1.f);c[ImGuiCol_ButtonHovered]=ImVec4(.55f,.12f,.13f,1.f);c[ImGuiCol_ButtonActive]=ImVec4(.72f,.17f,.16f,1.f);c[ImGuiCol_Header]=ImVec4(.36f,.09f,.11f,1.f);c[ImGuiCol_HeaderHovered]=ImVec4(.57f,.14f,.15f,1.f);c[ImGuiCol_HeaderActive]=ImVec4(.72f,.17f,.16f,1.f);c[ImGuiCol_Tab]=ImVec4(.26f,.07f,.08f,1.f);c[ImGuiCol_TabHovered]=ImVec4(.68f,.15f,.16f,1.f);c[ImGuiCol_TabActive]=ImVec4(.45f,.11f,.12f,1.f);c[ImGuiCol_TitleBgActive]=ImVec4(.32f,.07f,.08f,1.f);s.WindowRounding=5.f;s.FrameRounding=3.f;s.ScrollbarRounding=4.f;}
}

int main(){
 Workspace w;Profile p=w.load("linux");Project j;std::string mode="Projects",sdkTab="Select SDK",pending,log,status="Idle",browse,package;std::string* target=nullptr;bool folder=true;std::mutex m;std::future<int> task;
 auto append=[&](const std::string& s){std::lock_guard<std::mutex> lock(m);log+=s;if(log.size()>250000)log.erase(0,log.size()-250000);};
 auto launch=[&](std::string action){if(task.valid())return;status=action;task=std::async(std::launch::async,[&,action,p,j,package]{try{auto request=j;if(action.rfind("dkp-",0)==0)request.name=package;int rc=w.execute(action,p,request,[&](const std::string& chunk){append(chunk);});append("Exit code: "+std::to_string(rc)+"\n");return rc;}catch(const std::exception& e){append(std::string(e.what())+"\n");return 1;}});};
 GuiBackend backend;if(!backend.init()){std::fprintf(stderr,"GUI initialization failed: %s\n",SDL_GetError());return 1;}red_theme();
 while(backend.frame()){
  if(task.valid()&&task.wait_for(std::chrono::seconds(0))==std::future_status::ready)status="Exit code: "+std::to_string(task.get());
  if(ImGui::BeginMainMenuBar()){
   if(ImGui::BeginMenu("Mode")){if(ImGui::MenuItem("SDKs",nullptr,mode=="SDKs"))mode="SDKs";if(ImGui::MenuItem("Projects",nullptr,mode=="Projects"))mode="Projects";ImGui::EndMenu();}
   if(ImGui::BeginMenu("SDKs")){if(ImGui::MenuItem("SDK Settings",nullptr,mode=="SDKs"))mode="SDKs";ImGui::Separator();if(ImGui::MenuItem("Select SDK")){mode="SDKs";sdkTab="Select SDK";}if(ImGui::MenuItem("SDK Install / Updates")){mode="SDKs";sdkTab="SDK Install / Updates";}if(p.platform=="wiiu"||p.platform=="wii"||p.platform=="gamecube"||p.platform=="switch"||p.platform=="3ds")if(ImGui::MenuItem("DevkitPro packages")){mode="SDKs";sdkTab="DevkitPro";}if(ImGui::MenuItem("Detect selected SDK")){try{p=w.discover(p);append("SDK status: "+p.discovery_status+"\nToolchain: "+p.toolchain+"\n");}catch(const std::exception& e){append(std::string(e.what())+"\n");}}ImGui::EndMenu();}
   if(ImGui::BeginMenu("Project")){if(ImGui::MenuItem("Project settings",nullptr,mode=="Projects"))mode="Projects";if(ImGui::MenuItem("Configure CMake"))launch("configure");if(ImGui::MenuItem("Build"))launch("build");if(ImGui::MenuItem("Install"))launch("install");if(ImGui::MenuItem("Clean build"))launch("clean");if(ImGui::MenuItem("Build Engine test project"))launch("engine-build");ImGui::EndMenu();}
   ImGui::SameLine(ImGui::GetWindowWidth()-190);ImGui::TextDisabled("%s | %s",mode.c_str(),status.c_str());ImGui::EndMainMenuBar();
  }
  ImGui::SetNextWindowPos(ImVec2(0,ImGui::GetFrameHeight()));ImGui::SetNextWindowSize(ImVec2(ImGui::GetIO().DisplaySize.x,ImGui::GetIO().DisplaySize.y-ImGui::GetFrameHeight()));ImGui::Begin("Proteus Workbench",nullptr,ImGuiWindowFlags_NoResize|ImGuiWindowFlags_NoMove|ImGuiWindowFlags_NoCollapse);
  auto pathfield=[&](const char* label,std::string& v,bool dir){edit(label,v);ImGui::SameLine();std::string button=std::string("Browse##")+label;if(ImGui::Button(button.c_str())){target=&v;folder=dir;auto path=expand_path(v);std::error_code ec;browse=fs::is_directory(path,ec)?path.string():w.root.string();}};
  const float settingsHeight=ImGui::GetContentRegionAvail().y*0.50f;
  ImGui::BeginChild("settings-pane",ImVec2(0,settingsHeight),true);
  ImGui::BeginDisabled(task.valid());
  if(mode=="SDKs"){
   ImGui::TextUnformatted("SDK Manager");ImGui::TextWrapped("Configure one SDK area at a time. Output remains visible in the lower pane.");
   static const auto catalog=sdk_catalog();static std::vector<std::string> ids=[](){std::vector<std::string> v;for(const auto& x:sdk_catalog())v.push_back(x.platform);return v;}();
   const SDKRecipe* recipe=nullptr;for(const auto& x:catalog)if(x.platform==p.platform)recipe=&x;
   const bool hasDevkitPro=recipe&&!recipe->group.empty();
   if(sdkTab=="DevkitPro"&&!hasDevkitPro)sdkTab="Select SDK";
   if(ImGui::BeginTabBar("sdk-manager-tabs")){
    if(ImGui::BeginTabItem("Select SDK",nullptr,sdkTab=="Select SDK"?ImGuiTabItemFlags_SetSelected:0)){
     sdkTab="Select SDK";
     if(ImGui::BeginCombo("Target SDK",p.platform.c_str())){for(const auto& x:ids){auto candidate=w.load(x);bool available=candidate.detected;std::string label=(available?"●  ":"○  ")+x;std::string detail=candidate.discovery_status;ImGui::PushStyleColor(ImGuiCol_Text,available?ImVec4(.35f,.9f,.48f,1):ImVec4(.78f,.79f,.82f,1));if(ImGui::Selectable(label.c_str(),p.platform==x)){p=std::move(candidate);sdkTab="Select SDK";}ImGui::PopStyleColor();if(ImGui::IsItemHovered())ImGui::SetTooltip("%s",detail.c_str());}ImGui::EndCombo();}
     auto oldSdk=p.sdk;pathfield("SDK root",p.sdk,true);if(oldSdk!=p.sdk)p.toolchain.clear();pathfield("Vendor CMake toolchain",p.toolchain,false);edit("SDK environment overrides (NAME=value per line)",p.environment,true);
     if(ImGui::Button("Detect SDK")){try{p=w.discover(p);append("SDK status: "+p.discovery_status+"\n");}catch(const std::exception& e){append(std::string(e.what())+"\n");}}ImGui::SameLine();if(ImGui::Button("Save SDK profile")){try{p=w.discover(p);w.save(p);status="Profile saved";}catch(const std::exception& e){status=e.what();}}
     ImGui::Separator();ImGui::TextColored(p.detected?ImVec4(.35f,.9f,.48f,1):ImVec4(1,.65f,.3f,1),"%s",p.discovery_status.c_str());ImGui::TextWrapped("C compiler: %s",p.c_compiler.empty()?"provided by toolchain or not detected":p.c_compiler.c_str());ImGui::TextWrapped("C++ compiler: %s",p.cxx_compiler.empty()?"provided by toolchain or not detected":p.cxx_compiler.c_str());ImGui::TextWrapped("CMake toolchain: %s",p.toolchain.empty()?"not found":p.toolchain.c_str());
     if(p.platform=="android")ImGui::TextWrapped("Android NDK toolchain: %s",p.toolchain.empty()?"not found under the selected NDK root":"resolved from the selected NDK root");
     if(p.platform.rfind("xbox",0)==0)ImGui::TextWrapped("Xbox, Xbox 360 LibXenon, and XSDK are separate SDKs. Select the matching profile and environment variable.");
     ImGui::Separator();if(ImGui::Button("Verify SDK"))launch("sdk-verify");ImGui::SameLine();if(ImGui::Button("Install Proteus toolchain"))launch("toolchain-install");ImGui::SameLine();if(ImGui::Button("SDL2 port report"))launch("sdl2-report");
     ImGui::EndTabItem();
    }
    if(ImGui::BeginTabItem("SDK Install / Updates",nullptr,sdkTab=="SDK Install / Updates"?ImGuiTabItemFlags_SetSelected:0)){
     sdkTab="SDK Install / Updates";
     if(recipe){ImGui::Text("%s",recipe->name.c_str());ImGui::TextWrapped("Install: %s",recipe->install_method.c_str());ImGui::TextWrapped("Update: %s",recipe->update_method.c_str());if(!recipe->url.empty()&&ImGui::Button("Open installation guide"))SDL_OpenURL(recipe->url.c_str());ImGui::SameLine();if(!recipe->community_url.empty()&&ImGui::Button("Open upstream project"))SDL_OpenURL(recipe->community_url.c_str());}
     ImGui::Separator();if(ImGui::BeginCombo("Acquisition method",p.kind.c_str())){for(const char* kind:{"git","archive"})if(ImGui::Selectable(kind,p.kind==kind))p.kind=kind;ImGui::EndCombo();}
     if(p.kind=="git")edit("Pinned source commit (40 hex characters)",p.revision);else{edit("HTTPS archive URL",p.url);edit("Archive SHA256",p.sha256);}
     ImGui::TextWrapped("Git recipes require a full reviewed commit. Archive installs require HTTPS and SHA256. Package-managed SDKs use the DevkitPro tab.");
     if(ImGui::Button("Plan SDK install"))launch("sdk-plan");ImGui::SameLine();if(ImGui::Button("Install selected SDK"))pending="sdk-install";ImGui::SameLine();if(ImGui::Button("Update selected SDK"))pending="sdk-update";
     if(pending.size()){ImGui::Separator();ImGui::TextWrapped("Review the selected SDK and operation before continuing. External installers may download and compile source.");if(ImGui::Button("Confirm operation")){launch(pending);pending.clear();}ImGui::SameLine();if(ImGui::Button("Cancel"))pending.clear();}
     ImGui::EndTabItem();
    }
    if(hasDevkitPro&&ImGui::BeginTabItem("DevkitPro",nullptr,sdkTab=="DevkitPro"?ImGuiTabItemFlags_SetSelected:0)){
     sdkTab="DevkitPro";ImGui::Text("Package group: %s",recipe->group.c_str());ImGui::TextWrapped("Use the selected DevkitPro installation for packages and target portlibs.");edit("Package name(s)",package);
     if(ImGui::Button("Installed"))launch("dkp-installed");ImGui::SameLine();if(ImGui::Button("Available"))launch("dkp-available");ImGui::SameLine();if(ImGui::Button("Updates"))launch("dkp-updates");ImGui::SameLine();if(ImGui::Button("Groups"))launch("dkp-groups");ImGui::SameLine();if(ImGui::Button("Search"))launch("dkp-search");
     if(ImGui::Button("Install package(s)"))pending="dkp-install";ImGui::SameLine();if(ImGui::Button("Install portlibs"))pending="dkp-install";ImGui::SameLine();if(ImGui::Button("Update portlibs"))pending="dkp-update";if(ImGui::Button("List portlib recipes"))launch("repos");
     if(pending.size()){ImGui::Separator();ImGui::TextWrapped("Review this DevkitPro package transaction before continuing.");if(ImGui::Button("Confirm package operation")){launch(pending);pending.clear();}ImGui::SameLine();if(ImGui::Button("Cancel package operation"))pending.clear();}
     ImGui::EndTabItem();
    }
    ImGui::EndTabBar();
   }
  }else{
   ImGui::TextUnformatted("Project Manager");ImGui::TextWrapped("Choose a CMake repository, select a target SDK, set build options, then configure and build.");edit("Project ID",j.name);pathfield("CMake project directory",j.source,true);
   if(ImGui::Button("Validate project")){try{j.source=project_source(j.source).string();j.name=fs::path(j.source).filename().string();append("Project: "+j.source+"\n");}catch(const std::exception& e){append(std::string(e.what())+"\n");}}
   ImGui::SameLine();if(ImGui::Button("Open project directory")&&!j.source.empty())SDL_OpenURL(("file://"+j.source).c_str());
   static const auto ids=[](){std::vector<std::string> v;for(const auto& x:sdk_catalog())v.push_back(x.platform);return v;}();if(ImGui::BeginCombo("Target SDK",p.platform.c_str())){for(const auto& x:ids){auto candidate=w.load(x);bool available=candidate.detected;std::string label=(available?"●  ":"○  ")+x;std::string detail=candidate.discovery_status;ImGui::PushStyleColor(ImGuiCol_Text,available?ImVec4(.35f,.9f,.48f,1):ImVec4(.78f,.79f,.82f,1));if(ImGui::Selectable(label.c_str(),p.platform==x))p=std::move(candidate);ImGui::PopStyleColor();if(ImGui::IsItemHovered())ImGui::SetTooltip("%s",detail.c_str());}ImGui::EndCombo();}
   ImGui::TextColored(p.detected?ImVec4(.35f,.9f,.48f,1):ImVec4(1,.65f,.3f,1),"%s",p.discovery_status.c_str());if(ImGui::SmallButton("SDK settings…"))mode="SDKs";
   if(p.platform=="android"){if(ImGui::BeginCombo("Android ABI",j.android_abi.c_str())){for(auto abi:{"arm64-v8a","armeabi-v7a","x86_64","x86"})if(ImGui::Selectable(abi,j.android_abi==abi))j.android_abi=abi;ImGui::EndCombo();}ImGui::InputInt("Android API level",&j.android_api);j.android_api=std::max(21,j.android_api);}
   if(ImGui::BeginCombo("Configuration",j.config.c_str())){for(auto c:{"Debug","Release","RelWithDebInfo","MinSizeRel"})if(ImGui::Selectable(c,j.config==c))j.config=c;ImGui::EndCombo();}edit("CMake options (-DNAME=value per line)",j.options,true);ImGui::InputInt("Parallel jobs",&j.jobs);j.jobs=std::max(1,j.jobs);
   ImGui::TextWrapped("Build directory: %s",w.build(p,j).c_str());ImGui::TextWrapped("Target prefix: %s",w.prefix(p).c_str());for(auto a:{"configure","build","install","clean"}){if(ImGui::Button(a))launch(a);ImGui::SameLine();}ImGui::NewLine();if(ImGui::Button("Build Proteus Engine sample"))launch("engine-build");
  }
  ImGui::EndDisabled();ImGui::EndChild();
  if(target){ImGui::OpenPopup("Browse path");if(ImGui::BeginPopupModal("Browse path",nullptr,ImGuiWindowFlags_AlwaysAutoResize)){edit("Directory",browse);if(ImGui::Button("Parent"))browse=fs::path(browse).parent_path().string();ImGui::BeginChild("entries",ImVec2(700,320),true);std::error_code ec;std::vector<fs::directory_entry> entries;if(fs::is_directory(expand_path(browse),ec))for(fs::directory_iterator it(expand_path(browse),ec),end;!ec&&it!=end;it.increment(ec)){auto name=it->path().filename().string();if(name.empty()||name.front()=='.')continue;entries.push_back(*it);}std::sort(entries.begin(),entries.end(),[](const auto& a,const auto& b){auto x=a.path().filename().string(),y=b.path().filename().string();std::transform(x.begin(),x.end(),x.begin(),[](unsigned char c){return static_cast<char>(std::tolower(c));});std::transform(y.begin(),y.end(),y.begin(),[](unsigned char c){return static_cast<char>(std::tolower(c));});return x<y;});for(const auto& entry:entries){auto path=entry.path();std::error_code e;bool dir=entry.is_directory(e);if(!dir&&folder)continue;auto name=path.filename().string()+(dir?"/":"");if(ImGui::Selectable(name.c_str())){if(dir)browse=path.string();else{*target=path.string();target=nullptr;ImGui::CloseCurrentPopup();break;}}}ImGui::EndChild();if(folder&&ImGui::Button("Select directory")){try{if(target==&p.sdk)p.toolchain.clear();if(target==&j.source){j.source=project_source(browse).string();j.name=fs::path(j.source).filename().string();append("Project: "+j.source+"\n");}else *target=fs::absolute(expand_path(browse)).string();target=nullptr;ImGui::CloseCurrentPopup();}catch(const std::exception& e){append(std::string(e.what())+"\n");}}ImGui::SameLine();if(ImGui::Button("Cancel")){target=nullptr;ImGui::CloseCurrentPopup();}ImGui::EndPopup();}}
  ImGui::Separator();ImGui::TextUnformatted("Build and SDK output");ImGui::BeginChild("log",ImVec2(0,0),true,ImGuiWindowFlags_HorizontalScrollbar);{std::lock_guard<std::mutex> lock(m);ImGui::TextUnformatted(log.c_str());if(ImGui::GetScrollY()>=ImGui::GetScrollMaxY()-20)ImGui::SetScrollHereY(1.f);}ImGui::EndChild();ImGui::End();backend.present();
 }
 if(task.valid())task.wait();return 0;
}
