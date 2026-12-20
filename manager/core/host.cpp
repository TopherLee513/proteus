#include "host.hpp"
#include "project.hpp"
#include <nlohmann/json.hpp>
#include "export.hpp"
#include <json/json.h>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <stdexcept>
#include <cstdlib>
#include <cerrno>
#include <cstring>
#include <unistd.h>
#include <sys/wait.h>
#include <spawn.h>
#include <algorithm>
#include <chrono>
#include <iterator>
#include <utility>
extern char **environ;
namespace proteus::host {
fs::path proteus_data_dir(){
 auto usable=[](const fs::path& path){return fs::is_regular_file(path/"recipes/sdk_manifest.json")&&fs::is_regular_file(path/"recipes/tool_manifest.json")&&fs::is_directory(path/"engine")&&fs::is_directory(path/"proteus-toolchain");};
 if(const char* override_path=std::getenv("PROTEUS_DATA_DIR");override_path&&*override_path){auto path=fs::absolute(expand_path(override_path));if(!usable(path))throw std::runtime_error("PROTEUS_DATA_DIR does not contain Proteus resources: "+path.string());return path;}
 std::error_code error;const auto executable=fs::read_symlink("/proc/self/exe",error);
 if(!error){auto installed=executable.parent_path().parent_path()/"share/proteus";if(usable(installed))return fs::canonical(installed);}
 if(usable(PROTEUS_INSTALL_DATA_DIR))return fs::path(PROTEUS_INSTALL_DATA_DIR);
 if(usable(PROTEUS_SOURCE_DIR))return fs::path(PROTEUS_SOURCE_DIR);
 throw std::runtime_error("Proteus resource files were not found. Set PROTEUS_DATA_DIR to the installed share/proteus directory.");
}
const std::vector<SDKRecipe>& sdk_catalog(){static const std::vector<SDKRecipe> entries=[](){std::vector<SDKRecipe> out;Json::Value root;std::ifstream in(proteus_data_dir()/"recipes/sdk_manifest.json");if(!in||!(in>>root)||!root["sdks"].isArray())throw std::runtime_error("Could not load recipes/sdk_manifest.json");for(const auto& e:root["sdks"]){SDKRecipe r;r.platform=e["id"].asString();r.name=e["name"].asString();r.url=e.get("install_url","").asString();r.group=e.get("package_group","").asString();r.install_method=e.get("install_method","").asString();r.update_method=e.get("update_method","").asString();r.community_url=e.get("community_url","").asString();r.website_url=e.get("website_url",r.url).asString();out.push_back(std::move(r));}return out;}();return entries;}
static void id(const std::string& s){if(s.empty()||s=="."||s==".."||s.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_-. ")!=std::string::npos) throw std::runtime_error("Invalid identifier: "+s);}
static nlohmann::json portlib_plan_json(const std::vector<PortlibPlanItem>& plan){
 nlohmann::json packages=nlohmann::json::array();
 for(const auto& item:plan){
  nlohmann::json source={{"url",item.source.url}};
  if(!item.source.role.empty())source["role"]=item.source.role;
  if(!item.source.kind.empty())source["kind"]=item.source.kind;
  if(!item.source.provider.empty())source["provider"]=item.source.provider;
  if(!item.source.revision.empty())source["revision"]=item.source.revision;
  if(!item.source.path.empty())source["path"]=item.source.path;
  if(!item.source.package.empty())source["package"]=item.source.package;
  if(!item.source.sha256.empty())source["sha256"]=item.source.sha256;
  if(!item.source.compatibility.empty())source["compatibility"]=item.source.compatibility;
  if(!item.source.patches.empty())source["patches"]=item.source.patches;
  packages.push_back({{"id",item.id},{"scope",item.scope},{"platform",item.platform},
      {"mode",item.mode},{"cache_key",item.cache_key},{"source",std::move(source)}});
 }
 return packages;
}
static std::map<std::string,std::string> envs(const std::string& text){std::map<std::string,std::string> r;std::istringstream in(text);std::string l;while(std::getline(in,l)){if(l.empty())continue;auto n=l.find('=');if(n==0||n==std::string::npos)throw std::runtime_error("Expected NAME=value");r[l.substr(0,n)]=l.substr(n+1);}return r;}
static std::string env_value(const std::map<std::string,std::string>& overrides,const char* key){auto it=overrides.find(key);if(it!=overrides.end())return it->second;auto value=std::getenv(key);return value?value:"";}
static fs::path executable_in_path(const std::string& path,const char* name){
 std::size_t begin=0;
 while(begin<=path.size()){
  const auto end=path.find(':',begin);const auto entry=path.substr(begin,end==std::string::npos?std::string::npos:end-begin);
  const auto candidate=(entry.empty()?fs::path("."):fs::path(entry))/name;
  if(fs::is_regular_file(candidate)&&access(candidate.c_str(),X_OK)==0)return fs::absolute(candidate);
  if(end==std::string::npos)break;begin=end+1;
 }
 return {};
}
static void prepare_nxdk_linker_env(const Profile& profile,std::map<std::string,std::string>& env,const Log& log){
 if(profile.platform!="xbox")return;
 const auto path=env_value(env,"PATH");
 if(const auto linker=executable_in_path(path,"lld");!linker.empty()){log("NXDK host LLD on PATH: "+linker.string()+"\n");return;}
 for(const char* name:{"ANDROID_NDK_ROOT","ANDROID_NDK_HOME","ANDROID_NDK","NDK_ROOT","NDK_HOME"}){
  const auto value=env_value(env,name);if(value.empty())continue;
  const auto prebuilt=expand_path(value)/"toolchains/llvm/prebuilt";
  if(!fs::is_directory(prebuilt))continue;
  for(const auto& entry:fs::directory_iterator(prebuilt)){
   if(!entry.is_directory())continue;
   const auto bin=entry.path()/"bin";const auto linker=bin/"lld";
   if(!fs::is_regular_file(linker)||access(linker.c_str(),X_OK)!=0)continue;
   env["PATH"]=bin.string()+(path.empty()?std::string{}:":"+path);
   log(std::string("NXDK host LLD discovered from ")+name+": "+linker.string()+"\n");
   return;
  }
 }
 log("NXDK host LLD was not found on PATH or under Android NDK environment roots; NXDK linking may fail.\n");
}
fs::path expand_path(const std::string& text){
 if(text.empty())return {};
 if(text=="~"||text.rfind("~/",0)==0){auto h=std::getenv("HOME");if(!h)throw std::runtime_error("HOME missing");return fs::path(h)/(text.size()>1?text.substr(2):"");}
 return fs::path(text);
}
fs::path project_source(const std::string& text){
 if(text.empty())throw std::runtime_error("Select a project directory");
 auto path=fs::absolute(expand_path(text));
 if(path.filename()=="CMakeLists.txt"&&fs::is_regular_file(path))path=path.parent_path();
 if(!fs::is_directory(path)||!fs::is_regular_file(path/"CMakeLists.txt"))throw std::runtime_error("No CMakeLists.txt in selected directory: "+path.string());
 return fs::canonical(path);
}
Profile Workspace::discover(Profile p)const{
 auto overrides=envs(p.environment);
 auto get=[&](const char* key){auto it=overrides.find(key);if(it!=overrides.end())return it->second;auto v=std::getenv(key);return std::string(v?v:"");};
 auto env_path_any=[&](std::initializer_list<const char*> keys){for(const auto* key:keys){auto value=get(key);if(!value.empty())return expand_path(value);}return fs::path{};};
 std::vector<fs::path> roots; std::vector<std::string> candidates, c_compiler_candidates, cxx_compiler_candidates;
 auto add=[&](fs::path x){if(!x.empty()&&fs::is_directory(x))roots.push_back(fs::absolute(x));};
 auto envroot=[&](const char* key){add(expand_path(get(key)));};
 if(!p.sdk.empty())add(expand_path(p.sdk));
 if(p.platform=="wiiu"||p.platform=="wii"||p.platform=="gamecube"||p.platform=="switch"||p.platform=="3ds"){
  envroot("DEVKITPRO");envroot("DEVKITPRO_ROOT");auto ppc=expand_path(get("DEVKITPPC"));if(!ppc.empty())add(ppc.parent_path());add("/opt/devkitpro");
  auto arm=expand_path(get("DEVKITARM"));if(!arm.empty())add(arm.parent_path());auto a64=expand_path(get("DEVKITA64"));if(!a64.empty())add(a64.parent_path());
  if(p.platform=="wiiu")candidates={"cmake/WiiU.cmake","wut/share/wut.toolchain.cmake"};
  else if(p.platform=="wii")candidates={"cmake/Wii.cmake","cmake/Platform/Wii.cmake"};
  else if(p.platform=="switch")candidates={"cmake/Switch.cmake"};
  else if(p.platform=="3ds")candidates={"cmake/3DS.cmake"};
  else candidates={"cmake/GameCube.cmake","cmake/Platform/GameCube.cmake"};
 }else if(p.platform=="ps3"){envroot("PS3DEV");envroot("PS3DEV_ROOT");envroot("PSL1GHT");envroot("PSL1GHT_ROOT");candidates={"ppu/share/ps3dev/ppu.cmake","ppu/share/ps3dev/ps3.toolchain.cmake","ps3.toolchain.cmake","share/psl1ght/toolchain.cmake","cmake/PS3.cmake","ppu/share/ps3dev.cmake","psl1ght/share/psl1ght/toolchain.cmake"};}
 else if(p.platform=="ps4"){envroot("OO_PS4_TOOLCHAIN");envroot("OO_PS4_TOOLCHAIN_ROOT");candidates={"cmake/PS4.cmake","toolchain.cmake"};}
 else if(p.platform=="psp"){envroot("PSPDEV");envroot("PSPDEV_ROOT");candidates={"psp/share/pspdev.cmake","share/pspdev.cmake","psp/share/psp.toolchain.cmake","share/psp.toolchain.cmake"};c_compiler_candidates={"bin/psp-gcc","bin/mipsel-sony-psp-gcc"};cxx_compiler_candidates={"bin/psp-g++","bin/mipsel-sony-psp-g++"};}
 else if(p.platform=="vita"){envroot("VITASDK");envroot("VITA_SDK");candidates={"share/vita.toolchain.cmake"};}
 else if(p.platform=="android"){for(const char* key:{"ANDROID_NDK_ROOT","ANDROID_NDK_HOME","ANDROID_NDK","NDK_ROOT","NDK_HOME"})envroot(key);candidates={"build/cmake/android.toolchain.cmake"};}
 else if(p.platform=="xbox"){envroot("NXDK_DIR");envroot("NXDK");envroot("NXDK_ROOT");candidates={"share/toolchain-nxdk.cmake","cmake/toolchain-nxdk.cmake"};}
 else if(p.platform=="xbox360-libxenon"){envroot("DEVKITXENON");envroot("DEVKITXENON_ROOT");envroot("XENON_ROOT");add("/opt/xenon");for(auto r:roots)if(fs::is_regular_file(r/"bin/xenon-gcc")||fs::is_regular_file(r/"usr/bin/xenon-gcc")){if(p.sdk.empty())p.sdk=r.string();break;}}
 else if(p.platform=="xbox360-xsdk"){envroot("XSDK_ROOT");envroot("XSDK_TOOLCHAIN");add("/opt/xsdk");add("/opt/xsdk-gcc");candidates={"cmake/xsdk.cmake"};c_compiler_candidates={"bin/powerpc-xsdk-elf-gcc"};cxx_compiler_candidates={"bin/powerpc-xsdk-elf-g++"};}
 else if(p.platform=="ps2"){envroot("PS2DEV");envroot("PS2SDK");candidates={"ps2sdk/ps2dev.cmake","share/ps2dev.cmake"};}
 else if(p.platform=="dreamcast"){envroot("KOS_BASE");candidates={"utils/cmake/dreamcast.toolchain.cmake"};}
 else if(p.platform=="windows"){envroot("PROTEUS_WINDOWS_SDK");candidates={"toolchain.cmake"};}
 // The manifest carries the maintained environment names and vendor toolchain
 // locations. Platform-specific ordering above remains explicit where SDKs
 // have multiple roots (notably PS3).
 try{Json::Value manifest;std::ifstream input(proteus_data_dir()/"recipes/sdk_manifest.json");if(input&&input>>manifest&&manifest["sdks"].isArray())for(const auto& entry:manifest["sdks"]){if(entry["id"].asString()!=p.platform)continue;for(const auto& key:entry["environment"])envroot(key.asCString());std::vector<std::string> listed;for(const auto& item:entry["toolchains"])listed.push_back(item.asString());for(const auto& item:candidates)listed.push_back(item);candidates=std::move(listed);for(const auto& item:entry["c_compilers"])c_compiler_candidates.push_back(item.asString());for(const auto& item:entry["cxx_compilers"])cxx_compiler_candidates.push_back(item.asString());break;}}catch(const std::exception&){}
 add(sdk_dir(p));
 if(!p.sdk.empty()){auto explicit_root=fs::absolute(expand_path(p.sdk));roots={explicit_root};p.sdk=explicit_root.string();}
 if(!p.toolchain.empty())p.toolchain=fs::absolute(expand_path(p.toolchain)).string();
 if(p.toolchain.empty())for(const auto& r:roots){for(const auto& c:candidates)if(fs::is_regular_file(r/c)){p.toolchain=(r/c).string();if(p.sdk.empty())p.sdk=r.string();break;}if(!p.toolchain.empty())break;}
 if(p.sdk.empty()&&!roots.empty())p.sdk=roots.front().string();
 p.detected=false;p.toolchain_valid=false;p.c_compiler.clear();p.cxx_compiler.clear();
 if(!p.toolchain.empty()&&fs::is_regular_file(p.toolchain))p.toolchain_valid=true;
 auto sdk=expand_path(p.sdk);
 auto find_exec=[&](std::initializer_list<fs::path> paths){for(const auto& path:paths)if(fs::is_regular_file(path))return fs::absolute(path).string();return std::string{};};
 auto find_from_roots=[&](const std::vector<std::string>& names){for(const auto& root:roots)for(const auto& name:names){auto path=root/name;if(fs::is_regular_file(path))return fs::absolute(path).string();}for(const auto& name:names){auto path=sdk/name;if(fs::is_regular_file(path))return fs::absolute(path).string();}return std::string{};};
 auto env_path=[&](const char* key){auto value=get(key);return value.empty()?fs::path{}:expand_path(value);};
 p.c_compiler=find_from_roots(c_compiler_candidates);p.cxx_compiler=find_from_roots(cxx_compiler_candidates);
 if(p.platform=="linux"){p.detected=true;p.discovery_status="Native Linux toolchain";}
 if(p.platform=="ps3"){
  auto root=env_path("PS3DEV");if(root.empty())root=sdk;if(root.filename()=="psl1ght")root=root.parent_path();auto psl=env_path("PSL1GHT");
  p.c_compiler=find_exec({root/"ppu/bin/ppu-gcc",root/"ppu/bin/powerpc64-ps3-elf-gcc",root/"bin/ppu-gcc",psl/"bin/ppu-gcc"});
  p.cxx_compiler=find_exec({root/"ppu/bin/ppu-g++",root/"ppu/bin/powerpc64-ps3-elf-g++",root/"bin/ppu-g++",psl/"bin/ppu-g++"});
 } else if(p.platform=="xbox"){
  auto root=env_path_any({"NXDK_DIR","NXDK","NXDK_ROOT"});if(root.empty())root=sdk;
  p.c_compiler=find_exec({root/"bin/nxdk-cc",root/"bin/clang",root/"bin/i686-w64-mingw32-clang"});
  p.cxx_compiler=find_exec({root/"bin/nxdk-cxx",root/"bin/clang++",root/"bin/i686-w64-mingw32-clang++"});
 } else if(p.platform=="xbox360-libxenon"){
  auto root=env_path_any({"DEVKITXENON","DEVKITXENON_ROOT","XENON_ROOT"});if(root.empty())root=sdk;p.c_compiler=find_exec({root/"bin/xenon-gcc",root/"usr/bin/xenon-gcc"});p.cxx_compiler=find_exec({root/"bin/xenon-g++",root/"usr/bin/xenon-g++"});
 } else if(p.platform=="xbox360-xsdk"){
  auto toolchain_root=env_path("XSDK_TOOLCHAIN");
  if(toolchain_root.empty()){
   const auto bundled=sdk/"toolchain";
   if(fs::is_regular_file(bundled/"bin/powerpc-xsdk-elf-gcc")&&
      fs::is_regular_file(bundled/"bin/powerpc-xsdk-elf-g++"))toolchain_root=bundled;
  }
  if(toolchain_root.empty())toolchain_root=fs::path(std::getenv("HOME")?std::getenv("HOME"):"")/"xsdk-gcc";
  if(!fs::is_directory(toolchain_root))toolchain_root=env_path("XSDK_ROOT");
  if(toolchain_root.empty())toolchain_root=sdk;
  p.c_compiler=find_exec({toolchain_root/"bin/powerpc-xsdk-elf-gcc"});
  p.cxx_compiler=find_exec({toolchain_root/"bin/powerpc-xsdk-elf-g++"});
 } else if(p.platform=="android"){
  auto root=expand_path(p.sdk);if(root.empty())root=env_path_any({"ANDROID_NDK_ROOT","ANDROID_NDK_HOME","ANDROID_NDK","NDK_ROOT","NDK_HOME"});
  p.c_compiler=(p.toolchain_valid?"NDK CMake toolchain selects compiler":"");p.cxx_compiler=p.c_compiler;
  if(p.toolchain.empty())for(const auto& c:{root/"build/cmake/android.toolchain.cmake"})if(fs::is_regular_file(c)){p.toolchain=fs::absolute(c).string();p.toolchain_valid=true;break;}
 }
 if(p.platform=="linux"){p.detected=true;p.discovery_status="Native Linux toolchain";}
 else if(p.platform=="ps3"||p.platform.rfind("xbox",0)==0)p.detected=p.toolchain_valid&&!p.c_compiler.empty()&&!p.cxx_compiler.empty();
 else if(p.platform=="android")p.detected=p.toolchain_valid;
 else p.detected=p.toolchain_valid;
 if(p.platform=="linux")p.discovery_status="Native Linux toolchain";
 else if(p.detected)p.discovery_status=p.toolchain_valid?"SDK and CMake toolchain detected":"SDK detected; no CMake toolchain";
 else if(p.sdk.empty())p.discovery_status="SDK not found";
 else p.discovery_status=p.toolchain_valid?"Toolchain found; compiler validation pending":"SDK path found; toolchain unavailable";
 return p;
}
int run(const Args& a,Log log,const std::map<std::string,std::string>& overrides){
 if(a.empty())throw std::runtime_error("Empty command");
 std::ostringstream desc;for(const auto& x:a){std::string shown=x;auto scheme=shown.find("://");if(scheme!=std::string::npos){auto at=shown.find('@',scheme+3);if(at!=std::string::npos)shown.replace(scheme+3,at-(scheme+3),"<redacted>");}desc<<std::quoted(shown)<<' ';}log(desc.str()+"\n");
 std::map<std::string,std::string> env;for(char** e=environ;*e;++e){std::string s=*e;auto n=s.find('=');if(n!=std::string::npos)env[s.substr(0,n)]=s.substr(n+1);}for(auto& e:overrides)env[e.first]=e.second;
 std::vector<std::string> es;for(auto& e:env)es.push_back(e.first+"="+e.second);std::vector<char*> ep,ap;for(auto& e:es)ep.push_back(e.data());ep.push_back(nullptr);for(auto& x:a)ap.push_back(const_cast<char*>(x.c_str()));ap.push_back(nullptr);
 int f[2];if(pipe(f))throw std::runtime_error("pipe failed");posix_spawn_file_actions_t actions;posix_spawn_file_actions_init(&actions);posix_spawn_file_actions_adddup2(&actions,f[1],1);posix_spawn_file_actions_adddup2(&actions,f[1],2);posix_spawn_file_actions_addclose(&actions,f[0]);posix_spawn_file_actions_addclose(&actions,f[1]);pid_t pid;int err=posix_spawnp(&pid,ap[0],&actions,nullptr,ap.data(),ep.data());posix_spawn_file_actions_destroy(&actions);close(f[1]);if(err){close(f[0]);log("Could not launch command: "+std::string(std::strerror(err))+"\n");return 127;}char buf[4096];for(;;){auto n=read(f[0],buf,sizeof buf);if(n>0)log(std::string(buf,n));else if(n<0&&errno==EINTR)continue;else break;}close(f[0]);int status=0;while(waitpid(pid,&status,0)<0){if(errno!=EINTR)return 125;}return WIFEXITED(status)?WEXITSTATUS(status):128+WTERMSIG(status);
}
Workspace::Workspace(fs::path p){if(p.empty()){auto h=std::getenv("PROTEUS_WORKSPACE");if(h&&*h)p=h;else {h=std::getenv("HOME");if(!h)throw std::runtime_error("HOME missing");p=fs::path(h)/".local/proteus";}}root=fs::absolute(p);for(auto d:{"config","_build","platforms","sdks","sources","logs","cache"})fs::create_directories(root/d);}
Profile Workspace::load(const std::string& p)const{id(p);Profile v;v.platform=p;std::ifstream f(root/"config"/(p+".profile"));if(f)f>>std::quoted(v.sdk)>>std::quoted(v.toolchain)>>std::quoted(v.url)>>std::quoted(v.revision)>>std::quoted(v.kind)>>std::quoted(v.sha256)>>std::quoted(v.environment);return discover(v);}
void Workspace::save(const Profile& p)const{id(p.platform);auto path=root/"config"/(p.platform+".profile");std::ofstream f(path.string()+".tmp");f<<std::quoted(p.sdk)<<' '<<std::quoted(p.toolchain)<<' '<<std::quoted(std::string{})<<' '<<std::quoted(p.revision)<<' '<<std::quoted(p.kind)<<' '<<std::quoted(p.sha256)<<' '<<std::quoted(p.environment);f.close();if(!f)throw std::runtime_error("Profile write failed");fs::rename(path.string()+".tmp",path);}
fs::path Workspace::sysroot_root() const {
 if (auto target = std::getenv("PROTEUS_TARGET_ROOT"); target && *target) return fs::absolute(target);
 return root;
}
static fs::path platform_dir(const std::string& platform) {
 id(platform);
 if (platform.rfind("xbox360-", 0) == 0) return fs::path("xbox360") / platform.substr(8);
 return platform;
}
static void validate_android_abi(const std::string& abi) {
 if (abi.empty()) return;
 if (abi != "arm64-v8a" && abi != "armeabi-v7a" && abi != "x86" && abi != "x86_64")
  throw std::runtime_error("Unsupported Android ABI: " + abi);
}
fs::path Workspace::prefix(const Profile& p, const std::string& variant) const {
 auto path = sysroot_root() / "platforms" / platform_dir(p.platform);
 if (p.platform == "android" && !variant.empty()) {
  validate_android_abi(variant);
  path /= variant;
 }
 return path;
}
fs::path Workspace::ensure_sysroot(const Profile& p, const std::string& variant) const {
 auto path = prefix(p, variant);
 fs::create_directories(path / "include");
 fs::create_directories(path / "lib" / "pkgconfig");
 fs::create_directories(path / "share" / "pkgconfig");
 fs::create_directories(path / "manifests");
 auto marker = path / ".proteus-sysroot";
 if (!fs::exists(marker)) {
  std::ofstream out(marker);
  out << p.platform << "\ninternal\n";
  out.close();
  if (!out) throw std::runtime_error("Could not write " + marker.string());
 }
 Json::Value record(Json::objectValue);
 record["platform"] = p.platform;
 record["role"] = "internal";
 Json::Value dependencies(Json::arrayValue);
 auto add_dependency = [&](const char* id, const char* version) {
  Json::Value dependency(Json::objectValue);
  dependency["id"] = id;
  dependency["version"] = version;
  dependencies.append(std::move(dependency));
 };
 add_dependency("jsoncpp", PROTEUS_JSONCPP_VERSION);
 add_dependency("nlohmann-json", PROTEUS_NLOHMANN_JSON_VERSION);
 record["dependencies"] = dependencies;
 Json::StreamWriterBuilder writer;
 writer["indentation"] = "  ";
 auto record_path = path / "manifests" / "dependencies.json";
 std::ofstream record_out(record_path);
 record_out << Json::writeString(writer, record);
 record_out.close();
 if (!record_out) throw std::runtime_error("Could not write " + record_path.string());
 return path;
}
std::vector<std::string> Workspace::sysroots() const {
 std::vector<std::string> names;
 auto base = sysroot_root() / "platforms";
 if (!fs::is_directory(base)) return names;
 for (const auto& entry : fs::recursive_directory_iterator(base)) {
  if (entry.path().filename() != ".proteus-sysroot") continue;
  std::ifstream in(entry.path());
  std::string platform;
  std::getline(in, platform);
  if (platform.empty()) continue;
  try { id(platform); } catch (const std::exception&) { continue; }
  names.push_back(platform);
 }
 std::sort(names.begin(), names.end());
 names.erase(std::unique(names.begin(), names.end()), names.end());
 return names;
}
fs::path Workspace::build(const Profile& p,const Project& j)const{id(p.platform);id(j.name);id(j.config);auto path=root/"_build"/p.platform;if(p.platform=="android"){validate_android_abi(j.android_abi);path/=j.android_abi;}return path/j.name/j.config;}
fs::path Workspace::sdk_dir(const Profile& p)const{id(p.platform);return root/"sdks"/p.platform;}
fs::path Workspace::toolchain_file() const { return root/"toolchain"/"Proteus.cmake"; }
static void copy_dir(const fs::path& from, const fs::path& to) {
  if (!fs::is_directory(from)) throw std::runtime_error("Missing toolchain directory: " + from.string());
  fs::create_directories(to);
  for (const auto& entry : fs::recursive_directory_iterator(from)) {
    const auto dest = to / entry.path().lexically_relative(from);
    if (entry.is_directory()) fs::create_directories(dest);
    else if (entry.is_regular_file()) {
      fs::create_directories(dest.parent_path());
      fs::copy_file(entry.path(), dest, fs::copy_options::overwrite_existing);
    }
  }
}
void Workspace::install_toolchain(Log log) const {
  const fs::path downloaded = root / "sources" / "proteus" / "proteus-toolchain";
  const fs::path source = fs::is_directory(downloaded) ? downloaded : proteus_data_dir() / "proteus-toolchain";
  copy_dir(source/"toolchains", root/"toolchain"/"toolchains");
  copy_dir(source/"modules", root/"toolchain"/"modules");
  const auto registry = source / "platform-registry.json";
  if (!fs::is_regular_file(registry))
    throw std::runtime_error("Missing Proteus platform registry: " + registry.string());
  fs::copy_file(registry, root/"toolchain"/"platform-registry.json", fs::copy_options::overwrite_existing);
  std::ofstream shim(toolchain_file());
  shim << "include(\"${CMAKE_CURRENT_LIST_DIR}/toolchains/Proteus.cmake\")\n";
  shim.close();
  if (!shim) throw std::runtime_error("Could not write " + toolchain_file().string());
  log("Installed Proteus.cmake for the project manager: " + toolchain_file().string() + "\n");
}
static fs::path compiler_for(const Profile& p) {
  auto env = envs(p.environment);
  auto get = [&](const char* key) -> std::string {
    auto it = env.find(key);
    if (it != env.end() && !it->second.empty()) return it->second;
    if (auto value = std::getenv(key)) return value;
    return {};
  };
  fs::path bin;
  if (p.platform == "wii" || p.platform == "gamecube" || p.platform == "wiiu") {
    auto ppc = get("DEVKITPPC");
    if (ppc.empty()) ppc = "/opt/devkitpro/devkitPPC";
    bin = fs::path(ppc)/"bin"/"powerpc-eabi-gcc";
  } else if (p.platform == "ps3") {
    auto root = get("PS3DEV");
    if (!root.empty()) bin = fs::path(root)/"ppu"/"bin"/"ppu-gcc";
  } else if (p.platform == "switch") {
    auto a64 = get("DEVKITA64");
    if (a64.empty()) a64 = "/opt/devkitpro/devkitA64";
    bin = fs::path(a64)/"bin"/"aarch64-none-elf-gcc";
  } else if (p.platform == "3ds") {
    auto arm = get("DEVKITARM");
    if (arm.empty()) arm = "/opt/devkitpro/devkitARM";
    bin = fs::path(arm)/"bin"/"arm-none-eabi-gcc";
  } else if (p.platform == "psp") {
    auto root = get("PSPDEV");
    if (!root.empty()) bin = fs::path(root)/"bin"/"psp-gcc";
  } else if (p.platform == "vita") {
    auto root = get("VITASDK");
    if (!root.empty()) bin = fs::path(root)/"bin"/"arm-vita-eabi-gcc";
  }
  return fs::is_regular_file(bin) ? bin : fs::path{};
}
static bool compiler_runs(const Profile& p, Log log) {
  auto compiler = compiler_for(p);
  if (compiler.empty()) return true;
  std::string output;
  int rc = run({compiler.string(), "--version"}, [&](const std::string& chunk){ output += chunk; log(chunk); }, envs(p.environment));
  if (!rc) return true;
  if (output.find("GLIBC_") != std::string::npos)
    log("Compiler cannot start on this host because it needs a newer glibc. The compile was not run.\n");
  else
    log("Compiler cannot start on this host. The compile was not run.\n");
  return false;
}
std::vector<InstalledPort> Workspace::installed(const Profile& p) const {
 std::vector<InstalledPort> out;
 std::vector<std::pair<fs::path,std::string>> prefixes;
 const auto base=prefix(p);
 if(p.platform=="android"&&fs::is_directory(base)) {
  for(const auto& entry:fs::directory_iterator(base))
   if(entry.is_directory())prefixes.emplace_back(entry.path(),entry.path().filename().string());
 }
 if(prefixes.empty())prefixes.emplace_back(base,std::string{});
 for(const auto& item:prefixes) {
  const auto dir=item.first/"manifests";
  if(!fs::is_directory(dir))continue;
  for(const auto& e:fs::directory_iterator(dir)) {
   if(e.path().extension()!=".port")continue;
   std::ifstream f(e.path());InstalledPort x;
   if(!(f>>std::quoted(x.name)>>std::quoted(x.config)))continue;
   if(!item.second.empty())x.config+=" ["+item.second+"]";
   std::string path;while(f>>std::quoted(path)){++x.files;if(!fs::exists(item.first/path))++x.missing;}
   out.push_back(x);
  }
 }
 std::sort(out.begin(),out.end(),[](const auto& a,const auto& b){return a.name<b.name;});return out;
}
int Workspace::execute(const std::string& action,const Profile& input,const Project& j,Log log)const{
 auto p=discover(input);
 auto process_env=envs(p.environment);prepare_nxdk_linker_env(p,process_env,log);

 if(action=="sdk-auto-plan"||action=="sdk-auto-install"){
  auto script=proteus_data_dir()/"recipes"/"sdk_engine.py";
  std::string output;int rc=run({"python3",script.string(),p.platform},[&](const std::string& chunk){output+=chunk;});
  // run logs the command first; parse only the two final resolver lines.
  std::istringstream lines(output);std::string line,url,hash;while(std::getline(lines,line)){if(line.rfind("https://github.com/",0)==0)url=line;else if(line.size()==64&&line.find_first_not_of("0123456789abcdefABCDEF")==std::string::npos)hash=line;}
  log(output);if(rc)return rc;if(url.empty()||hash.empty())throw std::runtime_error("Invalid release resolver output");
  if(action=="sdk-auto-plan")return 0;
  // Require the exact previewed asset to prevent release changes between approval and install.
  if(p.url!=url||p.sha256!=hash)throw std::runtime_error("Copy preview URL and SHA256 into SDK fields before confirming automatic installation");
  p.kind="archive";return execute("sdk-catalog-install",p,j,log);
 }
 if(action=="sdk-list"){for(auto& r:sdk_catalog())log(r.platform+" | "+r.name+" | "+r.url+" | "+r.group+"\n");return 0;}
 if(action=="proteus-source-install"){
  const auto sources=root/"sources";
  const auto destination=sources/"proteus";
  const auto stage=sources/"proteus.partial";
  if(fs::exists(destination)||fs::exists(stage))throw std::runtime_error("Proteus source destination already exists; inspect it before retrying: "+destination.string());
  fs::create_directories(sources);
  const std::string repository="https://github.com/" PROTEUS_GITHUB_REPOSITORY ".git";
  log("Downloading Proteus source only; CMake and build scripts will not be run.\nRepository: "+repository+"\nDestination: "+destination.string()+"\n");
  int rc=run({"git","clone","--depth","1","--",repository,stage.string()},log);
  if(rc)return rc;
  if(!fs::is_regular_file(stage/"engine/CMakeLists.txt")||!fs::is_regular_file(stage/"proteus-toolchain/toolchains/Proteus.cmake"))
    throw std::runtime_error("Downloaded repository is missing the Proteus Engine or toolchain source; partial checkout retained at "+stage.string());
  std::string commit;
  rc=run({"git","-C",stage.string(),"rev-parse","HEAD"},[&](const std::string& chunk){commit+=chunk;});
  if(rc)return rc;
  fs::rename(stage,destination);
  log("Proteus source installed at "+destination.string()+"\nResolved commit: "+commit);
  return 0;
 }
 if(action=="proteus-release-check"){
  const std::string endpoint="https://api.github.com/repos/" PROTEUS_GITHUB_REPOSITORY "/releases?per_page=100";
  std::string body;
  const int rc=run({"curl","--fail","--silent","--show-error","--proto","=https","--header","Accept: application/vnd.github+json",endpoint},[&](const std::string& chunk){body+=chunk;});
  if(rc)return rc;
  Json::Value releases;std::istringstream input(body);input>>releases;
  if(!releases.isArray())throw std::runtime_error("GitHub did not return a release list for "+endpoint);
  const std::vector<std::pair<std::string,std::string>> channels{{"editor-v","Editor"},{"toolchain-v","Toolchain"},{"engine-v","Engine"}};
  auto version_key=[](std::string value){std::vector<unsigned long long> parts;std::size_t pos=0;while(pos<value.size()){while(pos<value.size()&&(value[pos]<'0'||value[pos]>'9'))++pos;if(pos==value.size())break;unsigned long long number=0;while(pos<value.size()&&value[pos]>='0'&&value[pos]<='9'){number=number*10+static_cast<unsigned>(value[pos]-'0');++pos;}parts.push_back(number);}return parts;};
  auto newer=[&](const std::string& candidate){const auto lhs=version_key(candidate),rhs=version_key(PROTEUS_RELEASE_VERSION);return std::lexicographical_compare(rhs.begin(),rhs.end(),lhs.begin(),lhs.end());};
  for(const auto& channel:channels){bool found=false;for(const auto& release:releases){if(!release.isObject())continue;const auto tag=release.get("tag_name","").asString();if(tag.rfind(channel.first,0)!=0)continue;found=true;const auto version=tag.substr(channel.first.size());const auto url=release.get("html_url","").asString();log(channel.second+" release "+tag+(newer(version)?" — update available":" — current or older")+"\n  "+url+"\n");break;}if(!found)log("No "+channel.second+" release found (expected tag prefix "+channel.first+").\n");}
  return 0;
 }
 if(action=="engine-deps-plan"||action=="engine-deps-install"){
  const auto source=proteus_data_dir()/"dependencies"/"host";
  if(!fs::is_regular_file(source/"CMakeLists.txt"))throw std::runtime_error("Native Engine dependency recipe is missing: "+source.string());
  const auto prefix=root/"cache"/"dependencies"/"native";
  const auto build=root/"cache"/"_build"/"dependencies"/"native";
  log("Native Workbench + Engine development dependencies\nSource: "+source.string()+"\nInstall prefix: "+prefix.string()+"\nBuild tree: "+build.string()+"\nPinned bundle: SDL2, SDL2_image, SDL2_mixer, SDL2_ttf, SDL2_net, raylib, Dear ImGui, jsoncpp, nlohmann-json.\nCompiler: host compiler only; selected console SDK is not used.\n");
  if(action=="engine-deps-plan")return 0;
  log("This operation fetches and builds the pinned upstream dependencies. It does not install or modify a console SDK.\n");
  fs::create_directories(prefix.parent_path());
  const auto id=std::string(PROTEUS_NATIVE_DEPS_ID);
  const auto stamp=prefix/".proteus-native-deps-stamp";
  if(fs::is_regular_file(stamp)&&fs::is_regular_file(prefix/"lib/cmake/SDL2/SDL2Config.cmake")){
   std::ifstream in(stamp);std::string installed;std::getline(in,installed);
   if(installed==id){log("Matching dependency prefix is already installed for this compiler fingerprint.\n");return 0;}
   throw std::runtime_error("Dependency prefix exists with a different compiler or dependency fingerprint; choose a new workspace or inspect "+prefix.string());
  }
  if(fs::exists(prefix)&&!fs::is_empty(prefix))throw std::runtime_error("Dependency prefix is nonempty but has no matching ownership stamp; refusing to overwrite: "+prefix.string());
  fs::create_directories(build.parent_path());
  int rc=run({"cmake","-S",source.string(),"-B",build.string(),"-DCMAKE_BUILD_TYPE=Release","-DCMAKE_INSTALL_PREFIX="+prefix.string(),"-DCMAKE_C_COMPILER=" PROTEUS_NATIVE_C_COMPILER,"-DCMAKE_CXX_COMPILER=" PROTEUS_NATIVE_CXX_COMPILER},log);
  if(rc)return rc;
  rc=run({"cmake","--build",build.string(),"--parallel","2"},log);if(rc)return rc;
  if(!fs::is_regular_file(prefix/"lib/cmake/SDL2/SDL2Config.cmake"))throw std::runtime_error("Dependency build returned success but SDL2 package config is missing; inspect build log and prefix");
  const auto temp=fs::path(stamp.string()+".partial");{std::ofstream out(temp,std::ios::trunc);out<<id<<"\n";if(!out)throw std::runtime_error("Could not write dependency fingerprint");}fs::rename(temp,stamp);
  log("Native dependency bundle compiled and installed. The Manager, native Engine, and GUI can share this prefix.\n");return 0;
 }
 if(action=="repos"){
  auto repos=load_portlib_repos(portlib_manifest_path());
  log("Portlib manifest: "+portlib_manifest_path().string()+"\n");
  for(const auto& repo:repos){
   if(!j.name.empty()&&j.name!="sample"&&repo.id!=j.name&&repo.name!=j.name)continue;
   log(repo.id+" | "+repo.name+" | "+repo.license+"\n");
   if(!repo.summary.empty())log("  "+repo.summary+"\n");
   log("  upstream "+repo.upstream.kind+" "+repo.upstream.url);
   if(!repo.upstream.revision.empty())log(" revision "+repo.upstream.revision);
   if(!repo.upstream.path.empty())log(" path "+repo.upstream.path);
   log("\n");
   bool saw=false;
   for(const auto& port:repo.ports){
    if(!p.platform.empty()&&port.platform!=p.platform)continue;
    saw=true;
    const auto& source=port.source;
    log("  port "+port.platform+" "+source.role+" "+source.provider+" "+source.url);
    if(!source.path.empty())log(" path "+source.path);
    if(!source.revision.empty())log(" revision "+source.revision);
    if(!source.package.empty())log(" package "+source.package);
   if(!source.sha256.empty())log(" sha256 "+source.sha256);
   for(const auto& patch:source.patches)log(" patch "+patch);
   for(const auto& option:source.cmake_options)log(" cmake-option "+option);
   if(!source.compatibility.empty())log("\n    "+source.compatibility);
    log("\n");
   }
   if(!saw&&!p.platform.empty()&&p.platform!="linux")log("  no "+p.platform+" port recorded\n");
  }
  log("Manifest lookup does not clone or run recipe scripts.\n");
  return 0;
 }
 if(action=="port-build-cmake"){
  return build_local_cmake_port(*this,p,j,log);
 }
 if(action=="port-prepare"){
  return prepare_manifest_port_source(*this,p,j,log);
 }
 if(action=="port-promote"){
  return promote_staged_cmake_port(*this,p,j,log);
 }
 if(action=="port-uninstall"){
  return uninstall_managed_port(*this,p,j,log);
 }
 if(action=="port-check"){
  if(j.name.empty()||j.name=="sample")throw std::runtime_error("Select a portlib with --name <id>");
  if(j.port_mode!="preferred"&&j.port_mode!="sdk-package")throw std::runtime_error("port-check only checks sdk-package entries");
  const Profile selected=discover(p);
  const auto repos=load_portlib_repos(portlib_manifest_path());
  const auto repo=std::find_if(repos.begin(),repos.end(),[&](const PortlibRepo& item){return item.id==j.name;});
  if(repo==repos.end())throw std::runtime_error("Unknown portlib: "+j.name);
  const PortlibPort* package=nullptr;
  for(const auto& port:repo->ports)if(port.platform==selected.platform&&port.mode=="sdk-package"){
   if(package)throw std::runtime_error("Ambiguous SDK package entries for "+j.name+" on "+selected.platform);
   package=&port;
  }
  if(!package)throw std::runtime_error("No SDK package entry for "+j.name+" on "+selected.platform);
  if(package->probe_root.empty()||package->required_files.empty()){
   log("SDK package presence: unknown (catalog has no local file probe); no SDK files were changed.\n");
   return 2;
  }
  if(selected.sdk.empty())throw std::runtime_error("No SDK root selected for package check");
  const fs::path prefix=expand_path(selected.sdk)/package->probe_root;
  std::vector<std::string> missing;
  for(const auto& relative:package->required_files)if(!fs::is_regular_file(prefix/relative))missing.push_back(relative);
  if(!missing.empty()){
   std::string details;for(const auto& file:missing)details+="\n  missing "+(prefix/file).string();
   throw std::runtime_error("SDK package presence: missing required files for "+j.name+details);
  }
  log("SDK package presence: required files found under "+prefix.string()+". Compile/link status is separate.\n");
  return 0;
 }
 if(action=="port-lock-check"){
  if(j.lockfile.empty())throw std::runtime_error("Specify --lockfile PATH");
  std::ifstream input(expand_path(j.lockfile));if(!input)throw std::runtime_error("Cannot read portlib lockfile: "+j.lockfile);
  nlohmann::json lock;try{input>>lock;}catch(const nlohmann::json::exception& error){throw std::runtime_error("Invalid portlib lockfile: "+std::string(error.what()));}
  if(!lock.is_object()||lock.value("schema_version",0)!=1||!lock.contains("requested")||!lock.at("requested").is_array())
   throw std::runtime_error("Portlib lockfile is missing schema version or requested package ids");
  std::vector<std::string> requested;for(const auto& item:lock.at("requested")){if(!item.is_string())throw std::runtime_error("Portlib lock requested ids must be strings");requested.push_back(item.get<std::string>());}
  const std::string mode=lock.value("mode",std::string("preferred"));
  const std::string abi=p.platform=="android"?j.android_abi:(p.platform=="linux"?"native":"default");
  const std::string toolchain=!p.toolchain.empty()?p.toolchain:(!p.cxx_compiler.empty()?p.cxx_compiler:"native-system-cxx");
  std::string normalized_profile=j.config;std::transform(normalized_profile.begin(),normalized_profile.end(),normalized_profile.begin(),[](unsigned char value){return static_cast<char>(std::tolower(value));});
  if(lock.value("platform",std::string{})!=p.platform||lock.value("abi",std::string{})!=abi||
     lock.value("toolchain",std::string{})!=toolchain||lock.value("profile",std::string{})!=normalized_profile)
   throw std::runtime_error("Portlib lock target, ABI, toolchain, or profile differs from the selected build");
  const auto plan=resolve_portlib_plan(load_portlib_repos(portlib_manifest_path()),requested,p.platform,abi,toolchain,j.config,mode);
  if(!lock.contains("packages")||lock.at("packages")!=portlib_plan_json(plan))
   throw std::runtime_error("Portlib lock inputs differ from the current catalog; regenerate the lock before building");
  log("Portlib lock matches current catalog and selected target inputs. No source was fetched and no recipe command ran.\n");return 0;
 }
 if(action=="port-plan"||action=="port-lock"){
  if(j.name.empty()||j.name=="sample")throw std::runtime_error("Select a portlib with --name <id>");
  const std::string abi=p.platform=="android"?j.android_abi:(p.platform=="linux"?"native":"default");
  const std::string toolchain=!p.toolchain.empty()?p.toolchain:(!p.cxx_compiler.empty()?p.cxx_compiler:"native-system-cxx");
  const auto plan=resolve_portlib_plan(load_portlib_repos(portlib_manifest_path()),{j.name},p.platform,abi,toolchain,j.config,j.port_mode);
  if(action=="port-lock"){
   std::string normalized_profile=j.config;std::transform(normalized_profile.begin(),normalized_profile.end(),normalized_profile.begin(),
       [](unsigned char value){return static_cast<char>(std::tolower(value));});
   nlohmann::json lock={{"schema_version",1},{"platform",p.platform},{"abi",abi},{"toolchain",toolchain},
       {"profile",normalized_profile},{"mode",j.port_mode},{"requested",nlohmann::json::array({j.name})},
       {"packages",portlib_plan_json(plan)}};
   const std::string serialized=lock.dump(2)+"\n";
   if(j.lockfile.empty()){log(serialized);return 0;}
   const fs::path destination=fs::absolute(expand_path(j.lockfile));
   if(fs::exists(destination))throw std::runtime_error("Refusing to overwrite existing portlib lockfile: "+destination.string());
   if(!fs::is_directory(destination.parent_path()))throw std::runtime_error("Portlib lockfile parent directory does not exist: "+destination.parent_path().string());
   const fs::path temporary=destination.string()+".partial";
   if(fs::exists(temporary))throw std::runtime_error("Portlib lockfile temporary path already exists: "+temporary.string());
   {std::ofstream output(temporary,std::ios::binary|std::ios::out|std::ios::trunc);output<<serialized;output.close();if(!output){std::error_code ignored;fs::remove(temporary,ignored);throw std::runtime_error("Could not write portlib lockfile: "+temporary.string());}}
   std::error_code move_error;fs::create_hard_link(temporary,destination,move_error);
   std::error_code cleanup_error;fs::remove(temporary,cleanup_error);
   if(move_error)throw std::runtime_error("Could not publish portlib lockfile without overwriting an existing file: "+move_error.message());
   if(cleanup_error)throw std::runtime_error("Lockfile was written but temporary file cleanup failed: "+temporary.string());
   log("Wrote portlib lockfile: "+destination.string()+"\n");return 0;
  }
  log("Portlib build plan (planning only; no sources fetched and no recipe commands run)\n");
  for(std::size_t index=0;index<plan.size();++index){
   const auto& item=plan[index];
   log(std::to_string(index+1)+". "+item.id+" scope="+item.scope+" platform="+item.platform+" mode="+item.mode+
       (item.package.empty()?std::string{}:" package="+item.package)+"\n  cache-key="+item.cache_key);
  }
  return 0;
 }
 if(action=="sdk-catalog-install"||action=="sdk-plan"){
  for(const auto& r:sdk_catalog())if(r.platform==p.platform){
   log("Provider: "+r.name+"\nSource: "+r.url+"\n");
   if(p.platform=="ps3"&&p.kind!="archive"){
    log("PS3DEV source bootstrap spans multiple repositories and is not automated by this recipe. Use a reviewed prebuilt release with an exact HTTPS URL and SHA256, or follow the documented multi-repository source build manually.\n");
    if(action=="sdk-catalog-install")throw std::runtime_error("Select archive acquisition and provide the reviewed PS3DEV release URL and SHA256");
    return 0;
   }
   if(p.platform=="psp"&&action=="sdk-catalog-install"&&p.kind!="archive")
    throw std::runtime_error("PSPDEV is an aggregate release; select a reviewed host-specific release archive with --kind archive --url URL --sha256 HASH. Its source bootstrap is not a single-repository recipe.");
   if(!r.group.empty()){log("Install official package group: "+r.group+"\n");if(action=="sdk-plan")return 0;int available=run({"dkp-pacman","--version"},log);if(available)throw std::runtime_error("Install official devkitPro pacman first: https://github.com/devkitPro/pacman/releases");Project request=j;request.name=r.group;int rc=execute("dkp-install",p,request,log);if(rc)return rc;Profile fresh=p;fresh.sdk.clear();fresh.toolchain.clear();fresh=discover(fresh);rc=execute("sdk-verify",fresh,j,log);if(!rc)save(fresh);return rc;}
   if(p.kind=="archive") {log("Install checksum-verified archive to "+sdk_dir(p).string()+"\n");if(action=="sdk-plan")return 0;int rc=execute("sdk-install",p,j,log);if(rc)return rc;}
   else {
    auto script=proteus_data_dir()/"recipes"/"source_engine.py";
    auto src=root/"sources"/(p.platform+"-sdk");
    int rc=run({"python3",script.string(),action=="sdk-plan"?"plan":"install",p.platform,p.revision,sdk_dir(p).string(),src.string()},log);if(rc||action=="sdk-plan")return rc;
   }
   p.sdk=sdk_dir(p).string();p.toolchain.clear();p=discover(p);
   if(p.kind=="archive"&&p.toolchain.empty()){auto dest=sdk_dir(p);for(const auto& entry:fs::directory_iterator(dest)){if(!entry.is_directory()||entry.is_symlink())continue;auto candidate=p;candidate.sdk=entry.path().string();candidate=discover(candidate);if(!candidate.toolchain.empty()){p=candidate;break;}}}
   int rc=execute("sdk-verify",p,j,log);if(!rc)save(p);else log("SDK files retained for inspection; profile not saved.\n");return rc;
  }throw std::runtime_error("No catalog entry");
 }

 if(action=="sdk-releases"){
  for(const auto& r:sdk_catalog())if(r.platform==p.platform){
   auto repo=r.community_url.empty()?r.url:r.community_url;const std::string base="https://github.com/";
   if(repo.rfind(base,0)!=0||repo.find('/',base.size())==std::string::npos)throw std::runtime_error("Provider has no GitHub release repository; consult "+repo);
   repo=repo.substr(base.size());if(repo.size()>4&&repo.substr(repo.size()-4)==".git")repo.resize(repo.size()-4);
   log("Release metadata (choose a host-compatible asset and independently verify its SHA256):\n");
   return run({"curl","--fail","--silent","--show-error","--proto","=https","--header","Accept: application/vnd.github+json","https://api.github.com/repos/"+repo+"/releases?per_page=5"},log);
  }throw std::runtime_error("No catalog entry");
 }
 if(action=="sdk-download-latest"){
  if(p.platform!="psp")throw std::runtime_error("A host-aware verified release downloader is currently available for PSPDEV only.");
  std::string resolved;
  const auto resolver=proteus_data_dir()/"recipes/sdk_engine.py";
  const int resolve_status=run({"python3",resolver.string(),"psp"},[&](const std::string& chunk){resolved+=chunk;},process_env);
  if(resolve_status)throw std::runtime_error("Could not resolve one host-compatible PSPDEV release archive with a published SHA256.");
  std::istringstream fields(resolved);std::string url,digest,extra;std::getline(fields,url);std::getline(fields,digest);
  if(url.rfind("https://github.com/",0)!=0||digest.size()!=64||digest.find_first_not_of("0123456789abcdef")!=std::string::npos||std::getline(fields,extra))
   throw std::runtime_error("PSPDEV release resolver returned invalid download metadata");
  const auto filename=url.substr(url.find_last_of('/')+1);
  if(filename.empty()||filename.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789._-")!=std::string::npos)
   throw std::runtime_error("PSPDEV release has an unsafe asset filename");
  const auto cache=root/"cache"/"sdk-releases";fs::create_directories(cache);
  const auto archive=cache/("psp-"+digest.substr(0,16)+"-"+filename);
  if(!fs::is_regular_file(archive)){
   const auto temporary=fs::path(archive.string()+".partial");
   if(fs::exists(temporary))throw std::runtime_error("Partial PSPDEV archive exists; inspect/remove it before retrying: "+temporary.string());
   int download=run({"curl","--fail","--location","--proto","=https","--output",temporary.string(),url},log,process_env);if(download)return download;
   std::string hash;download=run({"sha256sum",temporary.string()},[&](const std::string& chunk){hash+=chunk;},process_env);
   if(download||hash.rfind(digest+" ",0)!=0){fs::remove(temporary);throw std::runtime_error("Downloaded PSPDEV release did not match the published SHA256");}
   fs::rename(temporary,archive);
  }
  Json::Value metadata(Json::objectValue);metadata["url"]=url;metadata["sha256"]=digest;metadata["archive"]=archive.string();
  Json::StreamWriterBuilder writer;writer["indentation"]="  ";const auto tmp=cache/"psp-latest.json.tmp";std::ofstream output(tmp);output<<Json::writeString(writer,metadata);output.close();if(!output)throw std::runtime_error("Could not save PSPDEV release metadata");fs::rename(tmp,cache/"psp-latest.json");
  log("Verified PSPDEV archive downloaded to "+archive.string()+". Choose Install selected SDK to extract it into the Proteus workspace.\n");return 0;
 }
 if(action=="sysroot"){auto path=ensure_sysroot(p,j.android_abi);log("Sysroot: "+path.string()+"\nInstall prefix for libraries this manager compiles. Later configures search this prefix. Vendor SDK sysroots stay separate.\n");log("JSON dependencies: jsoncpp "+std::string(PROTEUS_JSONCPP_VERSION)+" and nlohmann-json "+std::string(PROTEUS_NLOHMANN_JSON_VERSION)+"\n");return 0;}
 if(action=="deps"){
  auto path=ensure_sysroot(p,j.android_abi);
  std::ifstream input(path/"manifests"/"dependencies.json");
  if(!input)throw std::runtime_error("Missing sysroot dependency record");
  std::string text((std::istreambuf_iterator<char>(input)),{});
  Json::CharReaderBuilder reader;std::string errors;Json::Value root;
  std::istringstream stream(text);
  if(!Json::parseFromStream(reader,stream,&root,&errors))throw std::runtime_error("jsoncpp could not read the sysroot record: "+errors);
  if(!root.isMember("dependencies")||!root["dependencies"].isArray())throw std::runtime_error("sysroot record has no dependencies");
  log("nlohmann-json reads the portlib manifest. jsoncpp reads this sysroot record.\n");
  for(const auto& item:root["dependencies"])log(item["id"].asString()+" "+item["version"].asString()+"\n");
  log("deps-install builds these upstream releases into the platform sysroot. It does not run community package scripts.\n");
  return 0;
 }
 if(action=="deps-install"){
 auto sys=ensure_sysroot(p,j.android_abi);
  if(p.platform!="linux"&&!compiler_runs(p,log))return 1;
 auto build_dir=root/"_build"/p.platform;
 if(p.platform=="android")build_dir/=j.android_abi;
 build_dir/="json-deps";
 build_dir/="Release";
  Args args={"cmake","-S",(proteus_data_dir()/"cmake"/"json-release").string(),"-B",build_dir.string(),"-DCMAKE_BUILD_TYPE=Release","-DCMAKE_INSTALL_PREFIX="+sys.string()};
  if(p.platform!="linux"){
   install_toolchain(log);
   auto tc=toolchain_file();
   log("JSON release uses the installed Proteus toolchain: "+tc.string()+"\n");
   args.push_back("-DCMAKE_TOOLCHAIN_FILE="+tc.string());
   args.push_back("-DPROTEUS_PLATFORM="+p.platform);
   args.push_back("-DPROTEUS_PROFILE="+j.config);
   args.push_back("-DPROTEUS_WORKSPACE="+sysroot_root().string());
   if(!p.sdk.empty())args.push_back("-DPROTEUS_SDK_ROOT="+p.sdk);
   if(!p.toolchain.empty())args.push_back("-DPROTEUS_SDK_TOOLCHAIN="+p.toolchain);
  }
  int rc=run(args,log,process_env);
  if(!rc)rc=run({"cmake","--build",build_dir.string(),"--parallel",std::to_string(std::max(1,j.jobs))},log,process_env);
  if(rc)return rc;
  if(!fs::is_regular_file(sys/"include"/"nlohmann"/"json.hpp")||!fs::is_regular_file(sys/"lib"/"libjsoncpp.a")){
   log("JSON release finished without both installed artifacts.\n");
   return 1;
  }
  log("Installed jsoncpp and nlohmann-json into "+sys.string()+"\n");
  return 0;
 }
 if(action=="sysroots"){for(const auto& name:sysroots()){Profile item;item.platform=name;log(name+" "+prefix(item).string()+"\n");}return 0;}
 if(action=="toolchain-install"){install_toolchain(log);return 0;}
 if(action=="sdl2-report"){return run({"cmake","-P",(proteus_data_dir()/"tests"/"sdl2_sdk_report.cmake").string()},log);}
 if(action=="sdk-verify"){
  if(p.platform!="linux"&&p.platform!="xbox360-libxenon"&&!fs::is_regular_file(p.toolchain))throw std::runtime_error("SDK toolchain missing");
  install_toolchain(log);
  auto tc=toolchain_file();
  if(!fs::is_regular_file(tc))throw std::runtime_error("Proteus toolchain is not installed for the project manager");
  if(p.platform!="linux"&&!compiler_runs(p,log))return 1;
  auto pattern=(root/"cache"/"sdk-probe-XXXXXX").string();std::vector<char> buf(pattern.begin(),pattern.end());buf.push_back(0);
  if(!mkdtemp(buf.data()))throw std::runtime_error("Cannot create SDK probe directory");
  fs::path probe(buf.data());log("SDK probe: "+probe.string()+"\n");
  std::ofstream(probe/"CMakeLists.txt") << R"cmake(cmake_minimum_required(VERSION 3.21)
project(ProteusSDKProbe LANGUAGES C CXX)
add_executable(probe main.cpp helper.c)
file(GENERATE OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/probe-artifact-$<CONFIG>.txt"
     CONTENT "$<TARGET_FILE:probe>\n")
)cmake";
  std::ofstream(probe/"main.cpp")<<"extern \"C\" int helper(void);\nint main(){return helper();}\n";
  std::ofstream(probe/"helper.c")<<"int helper(void){return 0;}\n";
  auto env=process_env;
  Args args={"cmake","-S",probe.string(),"-B",(probe/"build").string(),"-DCMAKE_TOOLCHAIN_FILE="+tc.string(),"-DPROTEUS_PLATFORM="+p.platform,"-DPROTEUS_WORKSPACE="+(probe/"overlay").string(),"-DCMAKE_BUILD_TYPE=Release"};
  if(!p.sdk.empty())args.push_back("-DPROTEUS_SDK_ROOT="+p.sdk);
  if(!p.toolchain.empty())args.push_back("-DPROTEUS_SDK_TOOLCHAIN="+p.toolchain);
  if(p.platform=="android"){args.push_back("-DANDROID_ABI="+j.android_abi);args.push_back("-DANDROID_PLATFORM=android-"+std::to_string(j.android_api));}
  int rc=run(args,log,env);if(!rc)rc=run({"cmake","--build",(probe/"build").string(),"--config","Release","--parallel",std::to_string(std::max(1,j.jobs))},log,env);
  if(!rc){
   std::ifstream artifact(probe / "build" / "probe-artifact-Release.txt");
   std::string binary;
   std::getline(artifact, binary);
   if(!fs::is_regular_file(binary)) throw std::runtime_error("SDK probe did not produce the expected executable");
   std::string description;
    rc=run({"file","-b",binary},[&](const std::string& chunk){description+=chunk;});
   if(!rc){
    const std::map<std::string,std::vector<std::string>> architectures={
     {"wiiu",{"PowerPC"}}, {"wii",{"PowerPC"}}, {"gamecube",{"PowerPC"}},
     {"ps3",{"PowerPC"}}, {"psp",{"MIPS"}}, {"ps2",{"MIPS"}},
     {"vita",{"ARM"}}, {"android",{"ARM","aarch64","Intel 80386","x86-64"}},
     {"xbox360-libxenon",{"PowerPC"}}, {"xbox360-xsdk",{"PowerPC"}},
     {"linux",{p.sdk.empty()?"x86-64":""}}, {"windows",{"Intel 80386","x86-64"}},
     {"ps4",{"x86-64"}}, {"xbox",{"Intel 80386","x86-64"}}, {"switch",{"aarch64"}},
     {"3ds",{"ARM"}}, {"dreamcast",{"SH"}}
    };
    auto expected=architectures.find(p.platform);
    if(expected==architectures.end() || expected->second.front().empty()){
     log("Cannot validate artifact architecture for this platform; probe rejected.\n");rc=1;
    } else {
     bool matches=false;for(const auto& architecture:expected->second) if(description.find(architecture)!=std::string::npos) matches=true;
     if(!matches){log("SDK probe artifact does not match selected target: "+description);rc=1;}
    }
   }
  }
  log(rc?"SDK compile/link/target probe failed; files retained.\n":"SDK C/C++ compile/link and target probe passed (not packaging or hardware execution).\n");return rc;
 }

 if(action=="discover"){log("Platform: "+p.platform+"\nSDK: "+p.sdk+"\nToolchain: "+p.toolchain+"\n");return p.platform=="linux"||fs::is_regular_file(p.toolchain)||(p.platform=="xbox360-libxenon"&&!p.sdk.empty()&&(fs::is_regular_file(fs::path(p.sdk)/"bin/xenon-gcc")||fs::is_regular_file(fs::path(p.sdk)/"usr/bin/xenon-gcc")))?0:1;}
 if(action=="dkp-bootstrap"){
  auto file=fs::absolute(expand_path(j.source));if(file.extension()!=".deb"||!fs::is_regular_file(file))throw std::runtime_error("Select a reviewed official devkitPro pacman .deb file");
  if(p.sha256.size()!=64||p.sha256.find_first_not_of("0123456789abcdefABCDEF")!=std::string::npos)throw std::runtime_error("Supply independently verified SHA256");
  std::string output;int rc=run({"sha256sum",file.string()},[&](const std::string& chunk){output+=chunk;log(chunk);});auto expected=p.sha256;std::transform(expected.begin(),expected.end(),expected.begin(),::tolower);if(rc||output.find("\n"+expected+" ")==std::string::npos)throw std::runtime_error("Bootstrap checksum mismatch");
  return run({"pkexec","/usr/bin/apt-get","install","-y",file.string()},log);
 }
 if(action.rfind("dkp-",0)==0){
  Args a={"dkp-pacman"}; bool privileged=false;
  if(action=="dkp-installed")a.push_back("-Q");
  else if(action=="dkp-available")a.push_back("-Sl");
  else if(action=="dkp-updates")a.push_back("-Qu");
  else if(action=="dkp-groups")a.push_back("-Sg");
  else if(action=="dkp-search")a.push_back("-Ss");
  else if(action=="dkp-files")a.push_back("-Ql");
  else if(action=="dkp-integrity")a.push_back("-Qk");
  else if(action=="dkp-info")a.push_back("-Si");
  else if(action=="dkp-install"){a.push_back("-S");privileged=true;}
  else if(action=="dkp-remove"){a.push_back("-R");privileged=true;}
  else if(action=="dkp-update"){a.push_back("-Syu");privileged=true;}
  else throw std::runtime_error("Unknown dkp action");
  if(action=="dkp-install"||action=="dkp-remove"||action=="dkp-info"||action=="dkp-search"||action=="dkp-files"||action=="dkp-integrity"){
   std::istringstream names(j.name);std::string name;a.push_back("--");while(names>>name){id(name);if(name.front()=='-')throw std::runtime_error("Invalid package name");a.push_back(name);}if(a.back()=="--")throw std::runtime_error("Package name required");}
  if(privileged){a.insert(a.begin(),"pkexec");a.insert(a.begin()+2,"--noconfirm");}
  return run(a,log);
 }
 auto env=process_env;auto call=[&](Args a){return run(a,log,env);};auto dest=sdk_dir(p);auto b=build(p,j);
 if(action=="clear-cache"){
  if(!fs::exists(b)){log("No CMake build directory exists for "+j.name+" on "+p.platform+".\n");return 0;}
  const auto removed=fs::remove_all(b);
  log("Removed "+std::to_string(removed)+" generated build files and the CMake cache for "+j.name+" on "+p.platform+".\n");
  return 0;
 }
 if(action=="export-homebrew")return export_homebrew(*this,p,j,log);
 if(action=="export-ps3-pkg")return export_ps3_package(*this,p,j,log);
 if(action=="export-android-apk")return export_android_apk(*this,p,j,log);
 if(action=="export-desktop")return export_desktop_folder(*this,p,j,log);
 if(action=="sdk-install"||action=="sdk-update"||action=="source-download"){
  bool source=action=="source-download";if(source){id(j.name);dest=root/"sources"/j.name;}
  if(action=="sdk-update"){
   for(auto& r:sdk_catalog())if(r.platform==p.platform&&!r.group.empty())return execute("dkp-update",p,j,log);
   if(p.platform=="xbox360-xsdk"||p.platform=="xbox360-libxenon")
    throw std::runtime_error("Xbox 360 source-built SDKs cannot be updated with git pull: the compiler and target libraries must be rebuilt together. Install a reviewed revision into a new SDK/workspace prefix, validate it, then select it.");
   if(p.platform=="vita"){
    const auto sdk_root=fs::absolute(expand_path(p.sdk.empty()?dest.string():p.sdk));
    const auto vdpm=sdk_root/"bin"/"vdpm";
    if(!fs::is_regular_file(vdpm))throw std::runtime_error("VitaSDK update requires vdpm in the selected SDK's bin directory; install or select a current VitaSDK release first");
    const auto pacman=sdk_root/"libexec"/"vdpm"/"pacman";
    const auto windows_pacman=sdk_root/"share"/"vdpm"/"msys"/"usr"/"bin"/"pacman.exe";
    if(!fs::is_regular_file(pacman)&&!fs::is_regular_file(windows_pacman))
     throw std::runtime_error("The selected VitaSDK uses the legacy archive-only vdpm and cannot be updated safely in place. Install the current signed-channel VitaSDK into a new directory, validate it, then select that SDK.");
    env["VITASDK"]=sdk_root.string();
    const auto sdk_bin=(sdk_root/"bin").string();
    const auto path=env.find("PATH");
    env["PATH"]=sdk_bin+(path==env.end()||path->second.empty()?std::string{}:":"+path->second);
    log("Updating packages in the selected VitaSDK with vdpm upgrade: "+sdk_root.string()+"\n");
    return run({vdpm.string(),"upgrade"},log,env);
   }
   if(p.platform=="psp"){
    const auto sdk_root=fs::absolute(expand_path(p.sdk.empty()?dest.string():p.sdk));
    const auto pacman=sdk_root/"bin"/"psp-pacman";
    if(!fs::is_regular_file(pacman))throw std::runtime_error("PSPDEV package update requires psp-pacman in the selected SDK's bin directory; install or select a current PSPDEV release first");
    env["PSPDEV"]=sdk_root.string();
    const auto sdk_bin=(sdk_root/"bin").string();
    const auto path=env.find("PATH");
    env["PATH"]=sdk_bin+(path==env.end()||path->second.empty()?std::string{}:":"+path->second);
    log("Updating packages in the selected PSPDEV with psp-pacman -Syu: "+sdk_root.string()+"\n");
    return run({pacman.string(),"-Syu","--noconfirm"},log,env);
   }
   if(p.kind!="git"||!fs::is_directory(dest/".git"))throw std::runtime_error("Only SDK-specific package managers or managed Git checkouts support in-place update; archives require a new installation");int rc=call({"git","-C",dest.string(),"pull","--ff-only"});return rc;
  }
  if(fs::exists(dest))throw std::runtime_error("Destination exists; refusing overwrite");if(p.kind=="git"&&(p.url.empty()||p.url[0]=='-'))throw std::runtime_error("Source URL required");auto stage=fs::path(dest.string()+".partial");if(fs::exists(stage))throw std::runtime_error("Partial download exists; inspect/remove it first");int rc;
  if(p.kind=="git"){rc=call({"git","clone","--",p.url,stage.string()});if(!rc&&!p.revision.empty())rc=call({"git","-C",stage.string(),"checkout","--detach",p.revision});}
  else if(p.kind=="archive"){
   fs::path archive;std::string url=p.url,expected=p.sha256;
   if(p.platform=="psp"&&url.empty()){
    Json::Value metadata;std::ifstream input(root/"cache/sdk-releases/psp-latest.json");
    if(!input||!(input>>metadata))throw std::runtime_error("Download the latest PSPDEV release first");
    archive=metadata["archive"].asString();url=metadata["url"].asString();expected=metadata["sha256"].asString();
   }
   if(url.rfind("https://",0)!=0||expected.size()!=64||expected.find_first_not_of("0123456789abcdefABCDEF")!=std::string::npos)throw std::runtime_error("Archives require HTTPS and SHA256");
   if(archive.empty())archive=root/"cache"/(p.platform+"-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count())+".download");
   if(!fs::is_regular_file(archive))rc=call({"curl","--fail","--location","--proto","=https","--output",archive.string(),url});else rc=0;
   if(!rc){std::string hash;rc=run({"sha256sum",archive.string()},[&](const std::string& s){hash+=s;log(s);},env);std::transform(expected.begin(),expected.end(),expected.begin(),::tolower);if(rc||hash.find(expected+" ")==std::string::npos)throw std::runtime_error("Archive checksum mismatch");fs::create_directories(stage);rc=call({"bsdtar","-xf",archive.string(),"-C",stage.string(),"--no-same-owner","--no-same-permissions"});}
  }
  else throw std::runtime_error("Unknown source kind");if(!rc)fs::rename(stage,dest);return rc;
 }
 if(action=="engine-build"||action=="engine-sample-build"||action=="engine-project-build"){
  install_toolchain(log);
  const auto downloadedEngine=root/"sources"/"proteus"/"engine";
  const auto engineSource=fs::is_regular_file(downloadedEngine/"CMakeLists.txt")?downloadedEngine:proteus_data_dir()/"engine";
  Project eng=j;eng.name="proteus-engine";eng.source=engineSource.string();eng.options=j.engine_options;
  if(p.platform!="linux"&&!compiler_runs(p,log))return 1;
  int rc=execute("configure",p,eng,log);if(rc)return rc;
  rc=execute("build",p,eng,log);if(rc)return rc;
  rc=execute("install",p,eng,log);if(rc||action=="engine-build")return rc;
  Project application=j;
  if(action=="engine-sample-build"){
   application.name="proteus-game-testbed";
   application.source=(proteus_data_dir()/"templates"/"proteus-game-testbed").string();
  }else{
   application.source=project_source(j.source).string();
   log("Proteus Engine installed; configuring the selected Proteus project.\n");
  }
  rc=execute("configure",p,application,log);if(rc)return rc;
  rc=execute("build",p,application,log);if(rc)return rc;
  return execute("install",p,application,log);
 }
 if(action=="configure"){
  auto source=project_source(j.source);
  if(p.platform!="linux"&&p.platform!="xbox360-libxenon"&&!fs::is_regular_file(p.toolchain))
   throw std::runtime_error("No usable SDK CMake toolchain detected for "+p.platform+"; set SDK/toolchain paths");
  auto sys=ensure_sysroot(p,j.android_abi);
  auto pc=(sys/"lib"/"pkgconfig").string()+":"+(sys/"share"/"pkgconfig").string();
  auto previous=env.find("PKG_CONFIG_PATH");
  env["PKG_CONFIG_PATH"]=previous==env.end()||previous->second.empty()?pc:pc+":"+previous->second;
  log("Platform sysroot: "+sys.string()+"\n");
  Args a={"cmake","-S",source.string(),"-B",b.string(),"-DCMAKE_BUILD_TYPE="+j.config,"-DCMAKE_INSTALL_PREFIX="+sys.string(),"-DCMAKE_PREFIX_PATH="+sys.string()};
  if(j.name=="proteus-engine"&&fs::is_regular_file(source/"CMakeLists.txt")&&fs::is_regular_file(source.parent_path()/"cmake/EnsureNativeDependencies.cmake")){
   a.push_back("-DPROTEUS_NATIVE_DEPS_PREFIX="+(root/"cache/dependencies/native").string());
   a.push_back("-DPROTEUS_NATIVE_DEPS_BUILD="+(root/"cache/_deps/dependencies/native").string());
  }
  if(p.platform=="linux") log("Linux project build uses the native compiler.\n");
  else {
   if(!compiler_runs(p,log))return 1;
   install_toolchain(log);
   auto tc=toolchain_file();
   log("Project build uses the installed Proteus toolchain: "+tc.string()+"\n");
   a.push_back("-DCMAKE_TOOLCHAIN_FILE="+tc.string());
   a.push_back("-DPROTEUS_PLATFORM="+p.platform);
   a.push_back("-DPROTEUS_PROFILE="+j.config);
   a.push_back("-DPROTEUS_WORKSPACE="+sysroot_root().string());
   if(!p.sdk.empty())a.push_back("-DPROTEUS_SDK_ROOT="+p.sdk);
   if(!p.toolchain.empty())a.push_back("-DPROTEUS_SDK_TOOLCHAIN="+p.toolchain);
   if(p.platform=="android"){a.push_back("-DANDROID_ABI="+j.android_abi);a.push_back("-DANDROID_PLATFORM=android-"+std::to_string(j.android_api));}
  }
  std::istringstream opts(j.options);
  std::string l;
  while(std::getline(opts,l)){
   if(l.empty())continue;
   bool engine_feature=j.name=="proteus-engine"&&
    (l.rfind("-DPROTEUS_ENGINE_ENABLE_FFMPEG_VIDEO=",0)==0||
     l.rfind("-DPROTEUS_ENGINE_BUILD_SDL2_TESTS=",0)==0||
     l.rfind("-DPROTEUS_ENGINE_BUILD_NATIVE_CLEAR=",0)==0||
     l.rfind("-DPROTEUS_ENGINE_IMGUI_SOURCE=",0)==0||
     l.rfind("-DPROTEUS_ENGINE_ENABLE_LUA=",0)==0||
     l.rfind("-DPROTEUS_ENGINE_ENABLE_BOX2D=",0)==0||
     l.rfind("-DPROTEUS_ENGINE_ENABLE_BULLET=",0)==0||
     l.rfind("-DPROTEUS_CGLTF_SOURCE_DIR=",0)==0||
     l.rfind("-DPROTEUS_ENGINE_ENABLE_GLTF=",0)==0);
   if(l.rfind("-D",0)!=0||l.find("=")==std::string::npos||
      (l.rfind("-DPROTEUS_",0)==0&&!engine_feature)||l.rfind("-DCMAKE_",0)==0)
    throw std::runtime_error("Options must be project -DNAME=value entries; only the listed Proteus Engine feature switches are accepted for proteus-engine");
   a.push_back(l);
  }
  return call(a);
 }
 if(action=="run"){
  if(p.platform!="linux")throw std::runtime_error("Run Project is available only for the native Linux target; build and export console applications for their launcher.");
  int rc=execute("configure",p,j,log);if(rc)return rc;
  rc=execute("build",p,j,log);if(rc)return rc;
  auto executable=b/"proteus_app";
  if(!fs::is_regular_file(executable))executable=b/j.config/"proteus_app";
  if(!fs::is_regular_file(executable))executable=b/"proteus_game_testbed";
  if(!fs::is_regular_file(executable))executable=b/j.config/"proteus_game_testbed";
  if(!fs::is_regular_file(executable))throw std::runtime_error("Build succeeded, but the Proteus application target 'proteus_app' was not found. Set the project CMake target to proteus_app.");
  log("Launching native Linux application: "+executable.string()+"\n");
  return run({executable.string()},log,env);
 }
 if(action=="build")return call({"cmake","--build",b.string(),"--parallel",std::to_string(std::max(1,j.jobs))});
 if(action=="list-installed"){for(const auto& x:installed(p))log(x.name+" ["+x.config+"] "+std::to_string(x.files)+" files, "+std::to_string(x.missing)+" missing\n");return 0;}
 if(action=="install"){
  auto sys=ensure_sysroot(p,j.android_abi);int rc=call({"cmake","--install",b.string(),"--prefix",sys.string()});if(rc)return rc;
  std::ifstream in(b/"install_manifest.txt");if(!in)throw std::runtime_error("Install succeeded but CMake manifest missing; not registered");
  auto base=fs::weakly_canonical(prefix(p,j.android_abi));std::vector<fs::path> files;std::string line;
  while(std::getline(in,line)){if(line.empty())continue;auto rel=fs::weakly_canonical(line).lexically_relative(base);if(rel.empty()||rel.is_absolute()||*rel.begin()=="..")throw std::runtime_error("Install wrote outside prefix; not registered");files.push_back(rel);}
  if(files.empty())throw std::runtime_error("No installed files to register");
  auto dir=base/"manifests";fs::create_directories(dir);auto dest=dir/(j.name+".port");auto tmp=dest.string()+".tmp";std::ofstream f(tmp);f<<std::quoted(j.name)<<' '<<std::quoted(j.config)<<'\n';for(auto& path:files)f<<std::quoted(path.generic_string())<<'\n';f.close();if(!f)throw std::runtime_error("Registry write failed");fs::rename(tmp,dest);return 0;
 }
 if(action=="clean")return call({"cmake","--build",b.string(),"--target","clean"});
 throw std::runtime_error("Unknown action: "+action);
}
}
