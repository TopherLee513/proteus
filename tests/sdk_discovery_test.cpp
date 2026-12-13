#include "host.hpp"
#include <cassert>
#include <cstdlib>
#include <fstream>
#include <iostream>

using namespace proteus::host;
static void touch(const fs::path& path){fs::create_directories(path.parent_path());std::ofstream(path)<<"fixture\n";}
int main(){
 auto base=fs::temp_directory_path()/"proteus-sdk-discovery-fixture";std::error_code ec;fs::remove_all(base,ec);auto workspace=base/"workspace";Workspace w(workspace);
 auto ps3=base/"ps3dev",psl=base/"psl1ght";touch(ps3/"ppu/share/ps3dev/ppu.cmake");touch(ps3/"ppu/bin/ppu-gcc");touch(ps3/"ppu/bin/ppu-g++");touch(psl/"share/psl1ght/toolchain.cmake");setenv("PS3DEV",ps3.c_str(),1);setenv("PSL1GHT",psl.c_str(),1);
 Profile ps3Profile;ps3Profile.platform="ps3";auto p=w.discover(ps3Profile);assert(p.sdk==fs::absolute(ps3).string());assert(p.toolchain==fs::absolute(ps3/"ppu/share/ps3dev/ppu.cmake").string());assert(p.c_compiler==fs::absolute(ps3/"ppu/bin/ppu-gcc").string());assert(p.cxx_compiler==fs::absolute(ps3/"ppu/bin/ppu-g++").string());assert(p.detected&&p.toolchain_valid);
 auto nxdk=base/"nxdk";touch(nxdk/"share/toolchain-nxdk.cmake");touch(nxdk/"bin/nxdk-cc");touch(nxdk/"bin/nxdk-cxx");touch(nxdk/"bin/clang");touch(nxdk/"bin/clang++");setenv("NXDK",nxdk.c_str(),1);Profile xboxProfile;xboxProfile.platform="xbox";auto xbox=w.discover(xboxProfile);assert(xbox.detected&&xbox.toolchain_valid);assert(xbox.c_compiler==fs::absolute(nxdk/"bin/nxdk-cc").string());assert(xbox.cxx_compiler==fs::absolute(nxdk/"bin/nxdk-cxx").string());assert(xbox.sdk==fs::absolute(nxdk).string());
 auto nxdkAlias=base/"nxdk-root-alias";touch(nxdkAlias/"share/toolchain-nxdk.cmake");touch(nxdkAlias/"bin/clang");touch(nxdkAlias/"bin/clang++");unsetenv("NXDK");setenv("NXDK_ROOT",nxdkAlias.c_str(),1);auto xboxAlias=w.discover(xboxProfile);assert(xboxAlias.detected&&xboxAlias.toolchain_valid);assert(xboxAlias.sdk==fs::absolute(nxdkAlias).string());assert(xboxAlias.c_compiler==fs::absolute(nxdkAlias/"bin/clang").string());
 auto ndk=base/"ndk";touch(ndk/"build/cmake/android.toolchain.cmake");setenv("ANDROID_NDK_HOME",ndk.c_str(),1);Profile androidProfile;androidProfile.platform="android";auto android=w.discover(androidProfile);assert(android.detected&&android.toolchain_valid);assert(android.toolchain==fs::absolute(ndk/"build/cmake/android.toolchain.cmake").string());
 auto ndkRoot=base/"android-ndk-root";touch(ndkRoot/"build/cmake/android.toolchain.cmake");unsetenv("ANDROID_NDK_HOME");unsetenv("ANDROID_NDK");setenv("ANDROID_NDK_ROOT",ndkRoot.c_str(),1);auto androidRoot=w.discover(androidProfile);assert(androidRoot.detected&&androidRoot.toolchain_valid);assert(androidRoot.toolchain==fs::absolute(ndkRoot/"build/cmake/android.toolchain.cmake").string());
 bool foundAndroid=false,foundPs3=false,foundXbox=false;for(const auto& entry:sdk_catalog()){foundAndroid|=entry.platform=="android"&&!entry.url.empty();foundPs3|=entry.platform=="ps3"&&!entry.install_method.empty();foundXbox|=entry.platform=="xbox"&&!entry.community_url.empty();}assert(foundAndroid&&foundPs3&&foundXbox);
 fs::remove_all(base,ec);std::cout<<"SDK discovery fixtures passed\n";
}
