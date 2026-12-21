#include "host.hpp"
#include <json/json.h>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <cstdlib>
#include <unistd.h>
#include <algorithm>
#include <utility>

namespace proteus::host {
static std::map<std::string,std::string> envs(const std::string& text){std::map<std::string,std::string> r;std::istringstream in(text);std::string l;while(std::getline(in,l)){if(l.empty())continue;auto n=l.find('=');if(n==0||n==std::string::npos)throw std::runtime_error("Expected NAME=value");r[l.substr(0,n)]=l.substr(n+1);}return r;}
fs::path Workspace::sdk_dir(const Profile& p) const {
 if(p.platform.empty()||p.platform=="."||p.platform==".."||p.platform.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_-. ")!=std::string::npos)
  throw std::runtime_error("Invalid identifier: "+p.platform);
 return root/"sdks"/p.platform;
}
fs::path proteus_data_dir(){
 auto usable=[](const fs::path& path){return fs::is_regular_file(path/"recipes/sdk_manifest.json")&&fs::is_regular_file(path/"recipes/tool_manifest.json")&&fs::is_directory(path/"engine")&&fs::is_regular_file(path/"proteus-toolchain/platform-registry.json")&&fs::is_directory(path/"proteus-toolchain/toolchains")&&fs::is_directory(path/"proteus-toolchain/modules");};
 if(const char* override_path=std::getenv("PROTEUS_DATA_DIR");override_path&&*override_path){auto path=fs::absolute(expand_path(override_path));if(!usable(path))throw std::runtime_error("PROTEUS_DATA_DIR does not contain Proteus resources: "+path.string());return path;}
 std::error_code error;const auto executable=fs::read_symlink("/proc/self/exe",error);
 if(!error){auto installed=executable.parent_path().parent_path()/"share/proteus";if(usable(installed))return fs::canonical(installed);}
 if(usable(PROTEUS_INSTALL_DATA_DIR))return fs::path(PROTEUS_INSTALL_DATA_DIR);
 if(usable(PROTEUS_SOURCE_DIR))return fs::path(PROTEUS_SOURCE_DIR);
 throw std::runtime_error("Proteus resource files were not found. Set PROTEUS_DATA_DIR to the installed share/proteus directory.");
}
const std::vector<SDKRecipe>& sdk_catalog(){static const std::vector<SDKRecipe> entries=[](){std::vector<SDKRecipe> out;Json::Value root;std::ifstream in(proteus_data_dir()/"recipes/sdk_manifest.json");if(!in||!(in>>root)||!root["sdks"].isArray())throw std::runtime_error("Could not load recipes/sdk_manifest.json");for(const auto& e:root["sdks"]){SDKRecipe r;r.platform=e["id"].asString();r.name=e["name"].asString();r.url=e.get("install_url","").asString();r.group=e.get("package_group","").asString();r.install_method=e.get("install_method","").asString();r.update_method=e.get("update_method","").asString();r.community_url=e.get("community_url","").asString();r.website_url=e.get("website_url",r.url).asString();out.push_back(std::move(r));}return out;}();return entries;}
fs::path expand_path(const std::string& text){
 if(text.empty())return {};
 if(text=="~"||text.rfind("~/",0)==0){auto h=std::getenv("HOME");if(!h)throw std::runtime_error("HOME missing");return fs::path(h)/(text.size()>1?text.substr(2):"");}
 return fs::path(text);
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
} // namespace proteus::host
