#pragma once
#include <filesystem>
#include <string>
#include <vector>
#include <map>
#include <functional>
namespace proteus::host {
namespace fs=std::filesystem;
using Args=std::vector<std::string>;
using Log=std::function<void(const std::string&)>;
struct Profile { std::string platform="linux", sdk, toolchain, url, revision, kind="git", sha256, environment; std::string c_compiler, cxx_compiler, discovery_status; bool detected=false, toolchain_valid=false; };
struct SDKRecipe { std::string platform, name, url, group, install_method, update_method, community_url, website_url; };
const std::vector<SDKRecipe>& sdk_catalog();
/** Read-only host-tool or auxiliary toolchain entry from recipes/tool_manifest.json. */
struct ToolRecipe {
 std::string id, name, role, platform, version, host, url, sha256, install_method, status, notes;
 bool pre_release=false, not_a_target_sdk=false;
};
/** Resolve the tool manifest under the active Proteus resource directory. */
fs::path tool_manifest_path();
/** Parse and validate tool provenance without downloading or executing recipes. */
std::vector<ToolRecipe> load_tool_catalog(const fs::path& manifest);
struct RepoLocation { std::string role, kind, provider, url, revision, path, package, sha256, compatibility; std::vector<std::string> patches, cmake_options; };
struct PortlibDependency { std::string id, scope; };
struct PortlibPort { std::string platform, mode="source", probe_root; std::vector<std::string> required_files; RepoLocation source; std::vector<PortlibDependency> dependencies; };
struct PortlibRepo { std::string id, name, license, summary; RepoLocation upstream; std::vector<PortlibDependency> dependencies; std::vector<PortlibPort> ports; };
struct PortlibPlanItem { std::string id, platform, scope, mode, package; RepoLocation source; std::string cache_key; };
fs::path portlib_manifest_path();
std::vector<PortlibRepo> load_portlib_repos(const fs::path& manifest);
/** Resolve pinned portlib dependencies in build order without fetching or running recipes. */
std::vector<PortlibPlanItem> resolve_portlib_plan(const std::vector<PortlibRepo>& repos,
 const std::vector<std::string>& requested, const std::string& platform,
 const std::string& abi, const std::string& toolchain, const std::string& profile,
 const std::string& mode="preferred", const std::string& revision={});
struct InstalledPort { std::string name, config; std::size_t files=0, missing=0; };
struct Project { std::string name="sample", source, port_source, port_revision, config="Release", options, engine_options, android_abi="arm64-v8a", export_format, port_mode="preferred", lockfile; int android_api=24, jobs=2; };
class Workspace {
public:
 fs::path root;
 explicit Workspace(fs::path path={});
 Profile load(const std::string& platform) const;
 Profile discover(Profile) const;
 void save(const Profile&) const;
 fs::path sysroot_root() const;
 fs::path prefix(const Profile&, const std::string& variant={}) const;
 fs::path ensure_sysroot(const Profile&, const std::string& variant={}) const;
 std::vector<std::string> sysroots() const;
 fs::path build(const Profile&,const Project&) const;
 std::vector<InstalledPort> installed(const Profile&) const;
 fs::path sdk_dir(const Profile&) const;
 fs::path toolchain_file() const;
 void install_toolchain(Log) const;
 int execute(const std::string&,const Profile&,const Project&,Log) const;
};
/** Build a caller-supplied CMake source tree into a workspace-owned staged prefix. */
int build_local_cmake_port(const Workspace&, const Profile&, const Project&, Log);
/** Copy an immutable local source tree and apply the selected manifest patch series. */
int prepare_manifest_port_source(const Workspace&, const Profile&, const Project&, Log);
/** Promote an isolated staged package into the Proteus-owned target prefix. */
int promote_staged_cmake_port(const Workspace&, const Profile&, const Project&, Log);
/** Remove files owned by one package from the Proteus-managed target prefix. */
int uninstall_managed_port(const Workspace&, const Profile&, const Project&, Log);
fs::path expand_path(const std::string&);
/** Locate installed Proteus resources, honoring PROTEUS_DATA_DIR and source builds. */
fs::path proteus_data_dir();
fs::path project_source(const std::string&);
int run(const Args&,Log,const std::map<std::string,std::string>& env={});
}
