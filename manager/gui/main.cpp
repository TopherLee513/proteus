#include "host.hpp"
#include "backend.hpp"
#include <cstdio>
#include "imgui.h"

#include <future>
#include <mutex>
#include <array>
#include <cstring>
#include <algorithm>
#include <chrono>
#include <sstream>
#include <set>
using namespace proteus::host;
static void edit(const char* label,std::string& value,bool multi=false){ImGui::PushID(&value);std::array<char,16384> b{};std::strncpy(b.data(),value.c_str(),b.size()-1);bool changed=multi?ImGui::InputTextMultiline(label,b.data(),b.size(),ImVec2(-1,80)):ImGui::InputText(label,b.data(),b.size());if(changed)value=b.data();ImGui::PopID();}
int main(){Workspace w;Profile p=w.load("linux");Project j;std::string package,filter,bootstrap,repoFilter,selectedRepo;bool reposForPlatform=true;std::vector<PortlibRepo> repos;std::string repoError;try{repos=load_portlib_repos(portlib_manifest_path());}catch(const std::exception& e){repoError=e.what();}std::vector<std::string> packageRows;std::set<std::string> selected;std::string pending;std::string log,status="Idle",browse;std::string* target=nullptr;bool folder=true;std::mutex m;std::future<int> task;auto append=[&](const std::string& s){std::lock_guard<std::mutex> lock(m);log+=s;if(log.size()>250000)log.erase(0,log.size()-250000);};auto launch=[&](std::string action){if(task.valid())return;status=action;task=std::async(std::launch::async,[&,action,p,j,package,bootstrap]{try{auto request=j;if(action.rfind("dkp-",0)==0)request.name=package;if(action=="dkp-bootstrap")request.source=bootstrap;std::string captured;int rc=w.execute(action,p,request,[&](const std::string& chunk){append(chunk);if(action=="dkp-available")captured+=chunk;});if(action=="dkp-available"&&!rc){std::istringstream in(captured);std::string line;std::vector<std::string> rows;while(std::getline(in,line)){std::istringstream row(line);std::string repo,name,version;if(row>>repo>>name>>version&&repo.front()!='"')rows.push_back(line);}std::lock_guard<std::mutex> lock(m);packageRows=std::move(rows);}append("Exit code: "+std::to_string(rc)+"\n");return rc;}catch(const std::exception& e){append(std::string(e.what())+"\n");return 1;}});};
 GuiBackend backend; if(!backend.init()){std::fprintf(stderr,"GUI initialization failed: %s\n",SDL_GetError());return 1;}
 while(backend.frame()){if(task.valid()&&task.wait_for(std::chrono::seconds(0))==std::future_status::ready)status="Exit code: "+std::to_string(task.get());ImGui::SetNextWindowPos(ImVec2(0,0));ImGui::SetNextWindowSize(ImGui::GetIO().DisplaySize);ImGui::Begin("Proteus",nullptr,ImGuiWindowFlags_NoResize|ImGuiWindowFlags_NoMove|ImGuiWindowFlags_NoCollapse);ImGui::TextWrapped("Workspace: %s | %s",w.root.c_str(),status.c_str());ImGui::TextWrapped("Toolchain: %s",w.toolchain_file().c_str());ImGui::BeginDisabled(task.valid());
 // The browser popup is opened in a stable ID scope below.
 auto pathfield=[&](const char* label,std::string& v,bool dir){edit(label,v);ImGui::SameLine();std::string button=std::string("Browse##")+label;if(ImGui::Button(button.c_str())){target=&v;folder=dir;auto path=expand_path(v);std::error_code ec;browse=fs::is_directory(path,ec)?path.string():w.root.string();}};
 if(ImGui::BeginTabBar("tabs")){if(ImGui::BeginTabItem("SDKs")){const char* ids[]={"linux","wiiu","ps3","gamecube","wii","ps4","psp","vita","android","windows","xbox","xbox360-libxenon","xbox360-xsdk","switch","3ds","ps2","dreamcast"};if(ImGui::BeginCombo("Platform",p.platform.c_str())){for(auto x:ids)if(ImGui::Selectable(x,p.platform==x)){p=w.load(x);pending.clear();}ImGui::EndCombo();}auto oldSdk=p.sdk;pathfield("SDK root",p.sdk,true);if(oldSdk!=p.sdk)p.toolchain.clear();pathfield("Toolchain file",p.toolchain,false);edit("Environment (NAME=value per line)",p.environment,true);if(ImGui::Button("Detect SDK")){try{auto candidate=p;candidate.sdk.clear();candidate.toolchain.clear();p=w.discover(candidate);append("SDK: "+p.sdk+"\nToolchain: "+p.toolchain+"\n");}catch(const std::exception& e){append(std::string(e.what())+"\n");}}ImGui::SameLine();if(ImGui::Button("Save profile")){try{p=w.discover(p);w.save(p);status="Saved";}catch(const std::exception& e){status=e.what();}}ImGui::SameLine();if(ImGui::Button("Use managed SDK path")){p.sdk=w.sdk_dir(p).string();p.toolchain.clear();}for(const auto& r:sdk_catalog())if(r.platform==p.platform){ImGui::TextWrapped("%s: %s",r.name.c_str(),r.url.c_str());if(ImGui::Button("Use catalog source")){p.url=r.url;p.kind="git";}if(ImGui::Button("Preview SDK installation"))launch("sdk-plan");if(ImGui::Button("Install catalog SDK"))pending="sdk-catalog-install";}if(pending=="sdk-catalog-install"){if(ImGui::Button("Confirm SDK installation")){launch(pending);pending.clear();}ImGui::SameLine();if(ImGui::Button("Cancel SDK installation"))pending.clear();}if(ImGui::Button("Verify SDK"))launch("sdk-verify");ImGui::SameLine();if(ImGui::Button("Install toolchain"))launch("toolchain-install");ImGui::SameLine();if(ImGui::Button("SDL2 ports"))launch("sdl2-report");ImGui::SameLine();if(ImGui::Button("List upstream releases"))launch("sdk-releases");if(ImGui::Button("Resolve host release"))launch("sdk-auto-plan");if(ImGui::Button("Install resolved release"))pending="sdk-auto-install";if(pending=="sdk-auto-install"){if(ImGui::Button("Confirm resolved release")){launch(pending);pending.clear();}ImGui::SameLine();if(ImGui::Button("Cancel resolved release"))pending.clear();}ImGui::Separator();edit("Repository or archive URL",p.url);if(ImGui::BeginCombo("Source kind",p.kind.c_str())){for(auto x:{"git","archive"})if(ImGui::Selectable(x,p.kind==x))p.kind=x;ImGui::EndCombo();}edit("Git revision (optional)",p.revision);edit("Archive SHA256",p.sha256);ImGui::TextWrapped("Only install trusted sources. SDK setup may require additional manual steps.");if(ImGui::Button("Download / Install SDK"))launch("sdk-install");ImGui::SameLine();if(ImGui::Button("Update Git SDK"))launch("sdk-update");ImGui::EndTabItem();}
 if(ImGui::BeginTabItem("Projects / Portlibs")){edit("Project ID",j.name);pathfield("Source directory",j.source,true);if(ImGui::Button("Validate project")){try{j.source=project_source(j.source).string();j.name=fs::path(j.source).filename().string();append("Project: "+j.source+"\n");}catch(const std::exception& e){append(std::string(e.what())+"\n");}} if(ImGui::BeginCombo("Configuration",j.config.c_str())){for(auto c:{"Debug","Release","RelWithDebInfo","MinSizeRel"})if(ImGui::Selectable(c,j.config==c))j.config=c;ImGui::EndCombo();}edit("CMake options (-DNAME=value per line)",j.options,true);ImGui::InputInt("Jobs",&j.jobs);ImGui::TextWrapped("Linux builds use the native compiler. Console builds use the installed Proteus.cmake. Build engine compiles the Proteus Engine test project for the selected platform.");if(ImGui::Button("Build engine"))launch("engine-build");try{ImGui::TextWrapped("Build: %s",w.build(p,j).c_str());ImGui::TextWrapped("Install: %s",w.prefix(p).c_str());}catch(const std::exception& e){ImGui::TextWrapped("%s",e.what());}for(auto a:{"configure","build","install","clean"}){if(ImGui::Button(a))launch(a);ImGui::SameLine();}ImGui::NewLine();ImGui::Separator();ImGui::TextWrapped("Download community port source (uses URL, revision and kind from SDK tab)");if(ImGui::Button("Download project source"))launch("source-download");ImGui::SameLine();if(ImGui::Button("Use downloaded source"))j.source=(w.root/"sources"/j.name).string();ImGui::EndTabItem();}if(ImGui::BeginTabItem("devkitPro packages")){pathfield("Official pacman .deb",bootstrap,false);edit("Bootstrap SHA256",p.sha256);if(ImGui::Button("Install reviewed pacman package"))pending="dkp-bootstrap";edit("Package name(s)",package);edit("Filter packages",filter);if(ImGui::Button("Refresh package browser"))launch("dkp-available");{std::lock_guard<std::mutex> lock(m);ImGui::BeginChild("package-list",ImVec2(0,180),true);for(const auto& line:packageRows){if(line.find(filter)==std::string::npos)continue;std::istringstream row(line);std::string repo,name;row>>repo>>name;ImGui::PushID(line.c_str());bool checked=selected.count(name)>0;if(ImGui::Checkbox(line.c_str(),&checked)){if(checked)selected.insert(name);else selected.erase(name);package.clear();for(const auto& item:selected){if(!package.empty())package+=' ';package+=item;}}ImGui::PopID();}ImGui::EndChild();}if(ImGui::Button("Clear selection")){selected.clear();package.clear();}for(auto a:{"dkp-installed","dkp-available","dkp-updates","dkp-info","dkp-search","dkp-groups","dkp-files","dkp-integrity"}){if(ImGui::Button(a))launch(a);ImGui::SameLine();}ImGui::NewLine();for(auto a:{"dkp-install","dkp-remove","dkp-update"}){if(ImGui::Button(a))pending=a;ImGui::SameLine();}ImGui::NewLine();if(pending.rfind("dkp-",0)==0){ImGui::TextWrapped("Confirm %s (%s). Uses system authorization; package manager prompts are disabled.",pending.c_str(),package.c_str());if(ImGui::Button("Confirm transaction")){launch(pending);pending.clear();}ImGui::SameLine();if(ImGui::Button("Cancel transaction"))pending.clear();}ImGui::EndTabItem();}if(ImGui::BeginTabItem("Repos")){
 ImGui::TextWrapped("Manifest: %s", repoError.empty()?portlib_manifest_path().c_str():repoError.c_str());
 ImGui::TextWrapped("These entries name upstream sources and console forks or package recipes. Choosing one fills the download fields. It does not clone or run a recipe.");
 edit("Filter", repoFilter); ImGui::SameLine(); ImGui::Checkbox("This platform only", &reposForPlatform);
 if(ImGui::Button("Reload manifest")){try{repos=load_portlib_repos(portlib_manifest_path());repoError.clear();}catch(const std::exception& e){repoError=e.what();}}
 const PortlibRepo* current=nullptr;
 ImGui::BeginChild("repo-list", ImVec2(0, 220), true);
 for(const auto& repo:repos){
  bool platformMatch=false; for(const auto& port:repo.ports) if(port.platform==p.platform) platformMatch=true;
  if(reposForPlatform && p.platform!="linux" && !platformMatch) continue;
  std::string hay=repo.id+" "+repo.name+" "+repo.license+" "+repo.upstream.url+" "+repo.summary;
  for(const auto& port:repo.ports) hay+=" "+port.platform+" "+port.source.package+" "+port.source.path+" "+port.source.url;
  if(!repoFilter.empty() && hay.find(repoFilter)==std::string::npos) continue;
  if(ImGui::Selectable(repo.id.c_str(), selectedRepo==repo.id)) selectedRepo=repo.id;
  ImGui::SameLine(); ImGui::TextUnformatted(repo.name.c_str());
  if(selectedRepo==repo.id) current=&repo;
 }
 ImGui::EndChild();
 if(current){
  ImGui::TextWrapped("%s", current->summary.c_str());
  ImGui::TextWrapped("Upstream %s %s", current->upstream.kind.c_str(), current->upstream.url.c_str());
  if(!current->upstream.revision.empty()) ImGui::TextWrapped("Revision %s", current->upstream.revision.c_str());
  if(!current->upstream.path.empty()) ImGui::TextWrapped("Local path %s", current->upstream.path.c_str());
  if(ImGui::Button("Use upstream as download")){p.url=current->upstream.url;p.kind=current->upstream.kind.empty()?"git":current->upstream.kind;p.revision=current->upstream.revision;j.name=current->id;append("Repo "+current->id+" upstream selected. Download it from Projects / Portlibs.\n");}
  ImGui::Separator();
  bool sawPort=false;
  for(const auto& port:current->ports){
   if(reposForPlatform && p.platform!="linux" && port.platform!=p.platform) continue;
   sawPort=true;
   ImGui::PushID(port.platform.c_str());
   ImGui::TextWrapped("%s %s %s", port.platform.c_str(), port.source.role.c_str(), port.source.provider.c_str());
   ImGui::TextWrapped("%s", port.source.url.c_str());
   if(!port.source.path.empty()) ImGui::TextWrapped("Path %s", port.source.path.c_str());
   if(!port.source.revision.empty()) ImGui::TextWrapped("Revision %s", port.source.revision.c_str());
   if(!port.source.package.empty()) ImGui::TextWrapped("Package %s", port.source.package.c_str());
   if(ImGui::Button("Use this port as download")){p.url=port.source.url;p.kind=port.source.kind.empty()?"git":port.source.kind;p.revision=port.source.revision;j.name=current->id;append("Repo "+current->id+" port "+port.platform+" selected. Path inside the checkout: "+port.source.path+"\n");}
   if(!port.source.package.empty()){ImGui::SameLine(); if(ImGui::Button("Stage package name")){package=port.source.package;append("devkitPro package name staged: "+package+"\n");}}
   ImGui::PopID();
  }
  if(!sawPort) ImGui::TextWrapped("No console port is recorded for this library.");
 }
 ImGui::EndTabItem();}
 if(ImGui::BeginTabItem("Sysroots")){
  ImGui::TextWrapped("Each platform has a prefix for libraries this manager compiles. Configure and install use it. Vendor SDK trees stay read-only.");
  try {
   auto path=w.prefix(p);
   ImGui::TextWrapped("Selected: %s", path.c_str());
   if(ImGui::Button("Prepare sysroot")){auto created=w.ensure_sysroot(p);append("Sysroot: "+created.string()+"\n");}
   ImGui::SameLine();
   if(ImGui::Button("Install JSON dependencies"))launch("deps-install");
   ImGui::TextWrapped("jsoncpp %s stores the sysroot record. nlohmann-json %s reads the portlib manifest. Install builds both upstream releases into this prefix.", PROTEUS_JSONCPP_VERSION, PROTEUS_NLOHMANN_JSON_VERSION);
   ImGui::Separator();
   for(const auto& name:w.sysroots()){Profile item;item.platform=name;ImGui::Text("%s  %s", name.c_str(), w.prefix(item).c_str());}
  } catch(const std::exception& e){ImGui::TextWrapped("%s", e.what());}
  ImGui::EndTabItem();}
 if(ImGui::BeginTabItem("Installed portlibs")){try{for(const auto& x:w.installed(p)){ImGui::Text("%s [%s] | %zu files | %zu missing",x.name.c_str(),x.config.c_str(),x.files,x.missing);}}catch(const std::exception& e){ImGui::TextWrapped("%s",e.what());}ImGui::EndTabItem();}ImGui::EndTabBar();}
 if(target){ImGui::OpenPopup("Browse path");if(ImGui::BeginPopupModal("Browse path",nullptr,ImGuiWindowFlags_AlwaysAutoResize)){edit("Directory",browse);if(ImGui::Button("Parent"))browse=fs::path(browse).parent_path().string();ImGui::BeginChild("entries",ImVec2(650,300),true);std::error_code ec;for(fs::directory_iterator it(expand_path(browse),ec),end;!ec&&it!=end;it.increment(ec)){auto path=it->path();std::error_code e;bool dir=it->is_directory(e);if(!dir&&folder)continue;auto name=path.filename().string()+(dir?"/":"");if(ImGui::Selectable(name.c_str())){if(dir)browse=path.string();else{*target=path.string();target=nullptr;ImGui::CloseCurrentPopup();break;}}}ImGui::EndChild();if(folder&&ImGui::Button("Select directory")){try{if(target==&p.sdk)p.toolchain.clear();if(target==&j.source){j.source=project_source(browse).string();j.name=fs::path(j.source).filename().string();append("Project: "+j.source+"\n");}else *target=fs::absolute(expand_path(browse)).string();target=nullptr;ImGui::CloseCurrentPopup();}catch(const std::exception& e){append(std::string(e.what())+"\n");}}ImGui::SameLine();if(ImGui::Button("Cancel")){target=nullptr;ImGui::CloseCurrentPopup();}ImGui::EndPopup();}}
 ImGui::EndDisabled();ImGui::Separator();ImGui::TextUnformatted("Build output");ImGui::BeginChild("log",ImVec2(0,0),true,ImGuiWindowFlags_HorizontalScrollbar);{std::lock_guard<std::mutex> lock(m);ImGui::TextUnformatted(log.c_str());if(ImGui::GetScrollY()>=ImGui::GetScrollMaxY()-20)ImGui::SetScrollHereY(1.0f);}ImGui::EndChild();ImGui::End();backend.present();}
 if(task.valid())task.wait();return 0;}
