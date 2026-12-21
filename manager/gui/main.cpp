#include "host.hpp"
#include "project.hpp"
#include "backend.hpp"
#include "scene_preview.hpp"
#include "imgui.h"
#include "imgui_internal.h"

#include <algorithm>
#include <array>
#include <cctype>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <future>
#include <iterator>
#include <mutex>
#include <sstream>

using namespace proteus::host;

namespace {
bool edit(const char* label, std::string& value, bool multi = false) {
    ImGui::PushID(&value);
    std::array<char, 16384> buffer{};
    std::strncpy(buffer.data(), value.c_str(), buffer.size() - 1);
    const bool changed = multi
        ? ImGui::InputTextMultiline(label, buffer.data(), buffer.size(), ImVec2(-1, 78))
        : ImGui::InputText(label, buffer.data(), buffer.size());
    if (changed) value = buffer.data();
    ImGui::PopID();
    return changed;
}

bool edit_vec2(const char* label, std::string& serialized) {
    float values[2]{};
    std::sscanf(serialized.c_str(), "%f,%f", &values[0], &values[1]);
    if (!ImGui::InputFloat2(label, values, "%.1f")) return false;
    char buffer[96];
    std::snprintf(buffer, sizeof(buffer), "%.3f,%.3f", values[0], values[1]);
    serialized = buffer;
    return true;
}

bool edit_vec3(const char* label, std::string& serialized) {
    float values[3]{};
    std::sscanf(serialized.c_str(), "%f,%f,%f", &values[0], &values[1], &values[2]);
    if (!ImGui::InputFloat3(label, values, "%.2f")) return false;
    char buffer[128];
    std::snprintf(buffer, sizeof(buffer), "%.3f,%.3f,%.3f", values[0], values[1], values[2]);
    serialized = buffer;
    return true;
}

bool edit_vec4(const char* label, std::string& serialized) {
    float values[4]{};
    std::sscanf(serialized.c_str(), "%f,%f,%f,%f", &values[0], &values[1], &values[2], &values[3]);
    if (!ImGui::InputFloat4(label, values, "%.2f")) return false;
    char buffer[160];
    std::snprintf(buffer, sizeof(buffer), "%.3f,%.3f,%.3f,%.3f", values[0], values[1], values[2], values[3]);
    serialized = buffer;
    return true;
}

void red_theme() {
    ImGui::StyleColorsDark();
    auto& style = ImGui::GetStyle();
    auto& colors = style.Colors;
    colors[ImGuiCol_WindowBg] = ImVec4(.075f, .078f, .086f, 1.f);
    colors[ImGuiCol_ChildBg] = ImVec4(.060f, .063f, .070f, 1.f);
    colors[ImGuiCol_PopupBg] = ImVec4(.095f, .080f, .085f, .98f);
    colors[ImGuiCol_Border] = ImVec4(.55f, .13f, .16f, .72f);
    colors[ImGuiCol_BorderShadow] = ImVec4(.08f, .02f, .02f, .25f);
    colors[ImGuiCol_CheckMark] = ImVec4(1.f, .30f, .24f, 1.f);
    colors[ImGuiCol_SliderGrab] = ImVec4(.78f, .19f, .19f, 1.f);
    colors[ImGuiCol_SliderGrabActive] = ImVec4(1.f, .32f, .24f, 1.f);
    colors[ImGuiCol_Button] = ImVec4(.30f, .08f, .09f, 1.f);
    colors[ImGuiCol_ButtonHovered] = ImVec4(.55f, .12f, .13f, 1.f);
    colors[ImGuiCol_ButtonActive] = ImVec4(.72f, .17f, .16f, 1.f);
    colors[ImGuiCol_Header] = ImVec4(.36f, .09f, .11f, 1.f);
    colors[ImGuiCol_HeaderHovered] = ImVec4(.57f, .14f, .15f, 1.f);
    colors[ImGuiCol_HeaderActive] = ImVec4(.72f, .17f, .16f, 1.f);
    colors[ImGuiCol_Separator] = ImVec4(.34f, .12f, .14f, .8f);
    colors[ImGuiCol_SeparatorHovered] = ImVec4(.72f, .20f, .19f, 1.f);
    colors[ImGuiCol_SeparatorActive] = ImVec4(.92f, .26f, .22f, 1.f);
    colors[ImGuiCol_Tab] = ImVec4(.26f, .07f, .08f, 1.f);
    colors[ImGuiCol_TabHovered] = ImVec4(.68f, .15f, .16f, 1.f);
    colors[ImGuiCol_TabActive] = ImVec4(.45f, .11f, .12f, 1.f);
    colors[ImGuiCol_TabUnfocused] = ImVec4(.17f, .06f, .07f, 1.f);
    colors[ImGuiCol_TabUnfocusedActive] = ImVec4(.31f, .09f, .10f, 1.f);
    colors[ImGuiCol_TitleBgActive] = ImVec4(.32f, .07f, .08f, 1.f);
    style.WindowPadding = ImVec2(10.f, 9.f);
    style.FramePadding = ImVec2(7.f, 5.f);
    style.ItemSpacing = ImVec2(8.f, 7.f);
    style.WindowRounding = 5.f;
    style.FrameRounding = 3.f;
    style.ScrollbarRounding = 4.f;
}

std::string profile_key(const Profile& profile) {
    return profile.platform + "\n" + profile.sdk + "\n" + profile.toolchain + "\n" +
        profile.c_compiler + "\n" + profile.cxx_compiler + "\n" + profile.environment;
}

std::string project_build_name(const fs::path& root) {
    std::string name;
    for (const unsigned char c : root.filename().string()) {
        if (std::isalnum(c)) name.push_back(static_cast<char>(std::tolower(c)));
        else if (!name.empty() && name.back() != '-') name.push_back('-');
    }
    while (!name.empty() && name.back() == '-') name.pop_back();
    return name.empty() ? "proteus-project" : name;
}

std::string folded_name(const fs::path& path) {
    auto name = path.filename().string();
    std::transform(name.begin(), name.end(), name.begin(), [](unsigned char c) {
        return static_cast<char>(std::tolower(c));
    });
    return name;
}

const std::array<const char*, 5>& editor_targets() {
    static const std::array<const char*, 5> targets{{"linux", "android", "wii", "wiiu", "ps3"}};
    return targets;
}

bool engine_installed(const Workspace& workspace, const Profile& profile,
                      const std::string& android_abi = {}) {
    const auto prefix = workspace.prefix(profile, android_abi);
    return fs::is_regular_file(prefix / "include/proteus/core.h") &&
        fs::is_regular_file(prefix / "lib/libproteus-engine.a") &&
        fs::is_regular_file(prefix / "lib/cmake/ProteusEngine/ProteusEngineConfig.cmake");
}

SceneNode* scene_node_at(SceneDocument& scene, const std::vector<std::size_t>& path) {
    SceneNode* node = &scene.root;
    for (const auto index : path) {
        if (index >= node->children.size()) return nullptr;
        node = &node->children[index];
    }
    return node;
}

std::string scene_node_reference(const SceneDocument& scene,
                                 const std::vector<std::size_t>& path) {
    if (path.empty()) return ".";
    const SceneNode* node = &scene.root;
    std::string reference;
    for (const auto index : path) {
        if (index >= node->children.size()) return {};
        node = &node->children[index];
        if (!reference.empty()) reference.push_back('/');
        reference += node->name;
    }
    return reference;
}

struct SceneNodeChoice {
    std::string reference;
    std::string label;
};

void collect_scene_node_choices(const SceneNode& node, const std::string& parentReference,
                                std::vector<SceneNodeChoice>& choices) {
    const std::string reference = parentReference.empty() ? node.name :
        parentReference == "." ? node.name : parentReference + "/" + node.name;
    choices.push_back({parentReference.empty() ? "." : reference,
                       node.name + "  [" + node.type + "]"});
    for (const auto& child : node.children)
        collect_scene_node_choices(child, parentReference.empty() ? "." : reference, choices);
}

std::string default_connection_method(const std::string& nodeName,
                                      const std::string& signal) {
    std::string method = "on_";
    for (const unsigned char value : nodeName) {
        if (std::isalnum(value) || value == '_') method.push_back(static_cast<char>(value));
        else if (method.back() != '_') method.push_back('_');
    }
    if (method.back() != '_') method.push_back('_');
    method += signal;
    return method;
}


}

int main() {
    Workspace workspace;
    fs::path projectLibraryRoot = load_project_library_root(workspace.root);
    std::string projectLibraryFolder = projectLibraryRoot.string();
    std::vector<ProjectLibraryEntry> projectLibraryEntries;
    std::string projectLibraryError;
    Profile profile = workspace.load("linux");
    Project project;
    fs::path projectRoot = fs::current_path();
    std::string projectFolder = projectRoot.string();
    ProjectMetadata metadata = default_project_metadata(projectRoot);
    SceneDocument activeScene;
    SceneDocument savedScene;
    SceneDocument recoveryCandidate;
    SceneHistory sceneHistory;
    fs::path sceneRecoveryFile;
    std::vector<std::size_t> selectedNodePath;
    std::string newConnectionTargetPath = ".";
    std::string newConnectionSignal;
    std::vector<std::size_t> viewportDragPath;
    ImVec2 viewportDragOrigin{};
    bool viewportDragging = false;
    bool viewportDragMoved = false;
    bool manifestExists = false;
    bool projectLoaded = false;
    bool sceneHistoryPending = false;
    bool sceneEditedThisFrame = false;
    bool sceneRecoveryPending = false;
    bool sceneRecoveryPromptPending = false;
    std::string sceneRecoveryError;
    auto lastSceneRecoveryWrite = std::chrono::steady_clock::time_point{};
    std::string projectError;
    std::string sceneError;

    std::string mainTab = "Editor";
    std::string selectedTab = "Select SDK";
    std::string pending, log, debugLog, status = "Idle", browse, package;
    std::string selectedFile;
    std::string verifiedProfile, runningAction, requestedTab = "Select SDK";
    std::string requestedMainTab = "Editor";
    std::string* browseTarget = nullptr;
    bool browseStoreProjectRelative = false;
    bool folder = true;
    bool browsePopupRequested = false;
    bool browsePopupOpen = false;
    bool selectTabOnce = true;
    bool selectMainTabOnce = true;
    bool showDebug = false;
    bool showProjectFiles = true;
    bool showSceneTree = true;
    bool showInspector = true;
    bool showOutput = true;
    bool showProjectSettings = false;
    bool showProjectLibrary = false;
    bool showBuildSettings = false;
    bool showBuildExportPopup = false;
    bool includeLuaRuntime = false;
    bool includeBox2DPhysics = false;
    bool includeBulletPhysics = false;
    bool requestCacheConfirmation = false;
    bool restoreDefaultLayout = false;
    bool showNewScene = false;
    bool sceneDirty = false;
    bool sceneRequiresMigrationSave = false;
    std::string newSceneName = "Main Scene";
    std::string newScenePath = "scenes/main.scene.json";
    std::string newSceneRootType = "Node2D";
    std::string exportMode = "Homebrew / launcher folder";
    std::string exportTarget = "linux";
    std::string cacheProjectName, cacheTargetLabel, cacheTargetPlatform = "linux";
    std::vector<PortlibRepo> portlibCatalog;
    std::string portlibCatalogError;
    std::mutex logMutex;
    std::future<int> task;

    auto append = [&](const std::string& text) {
        std::lock_guard<std::mutex> lock(logMutex);
        log += text;
        if (log.size() > 250000) log.erase(0, log.size() - 250000);
    };
    auto appendDebug = [&](const std::string& text) {
        std::lock_guard<std::mutex> lock(logMutex);
        debugLog += text;
        if (debugLog.size() > 100000) debugLog.erase(0, debugLog.size() - 100000);
    };
    auto requestTab = [&](const char* tab) {
        requestedTab = tab;
        selectTabOnce = true;
    };
    auto requestMainTab = [&](const char* tab) {
        mainTab = tab;
        requestedMainTab = tab;
        selectMainTabOnce = true;
    };
    auto openProject = [&](const fs::path& root) {
        projectRoot = fs::absolute(root).lexically_normal();
        projectFolder = projectRoot.string();
        manifestExists = fs::is_regular_file(projectRoot / "proteus.project");
        projectLoaded = false;
        projectError.clear();
        sceneError.clear();
        metadata = default_project_metadata(projectRoot);
        project.name = project_build_name(projectRoot);
        project.source = projectRoot.string();
        activeScene = SceneDocument{};
        activeScene.root.name = metadata.title;
        sceneRecoveryFile.clear();
        sceneRecoveryPromptPending = false;
        sceneRecoveryError.clear();
        sceneRecoveryPending = false;
        lastSceneRecoveryWrite = std::chrono::steady_clock::time_point{};
        selectedNodePath.clear();
        sceneDirty = false;
        sceneRequiresMigrationSave = false;
        sceneHistoryPending = false;
        if (!manifestExists) {
            sceneHistory.reset(activeScene);
            savedScene = activeScene;
            return;
        }
        try {
            metadata = load_project_metadata(projectRoot);
            projectLoaded = true;
            try {
                activeScene = load_scene_document(projectRoot, metadata.main_scene);
            } catch (const std::exception& error) {
                sceneError = error.what();
                activeScene = SceneDocument{};
                activeScene.root.name = metadata.title;
            }
            sceneRequiresMigrationSave = activeScene.requires_save;
            activeScene.requires_save = false;
            sceneHistory.reset(activeScene);
            savedScene = activeScene;
            sceneDirty = sceneRequiresMigrationSave;
            if (sceneError.empty()) {
                sceneRecoveryFile = scene_recovery_file(workspace.root, projectRoot, metadata.main_scene);
                try {
                    auto recovered = load_scene_recovery(sceneRecoveryFile);
                    if (recovered && !scene_documents_equal(*recovered, savedScene)) {
                        recoveryCandidate = std::move(*recovered);
                        sceneRecoveryPromptPending = true;
                    } else if (recovered) {
                        clear_scene_recovery(sceneRecoveryFile);
                    }
                } catch (const std::exception& error) {
                    sceneRecoveryError = error.what();
                }
            }
        } catch (const std::exception& error) {
            projectError = error.what();
        }
    };
    auto refreshProjectLibrary = [&]() {
        try {
            projectLibraryRoot = fs::absolute(projectLibraryFolder).lexically_normal();
            projectLibraryEntries = scan_project_library(projectLibraryRoot);
            projectLibraryError.clear();
            save_project_library_root(workspace.root, projectLibraryRoot);
        } catch (const std::exception& error) {
            projectLibraryError = error.what();
        }
    };
    openProject(projectRoot);
    showProjectLibrary = !manifestExists;
    refreshProjectLibrary();
    try { portlibCatalog = load_portlib_repos(portlib_manifest_path()); }
    catch (const std::exception& error) { portlibCatalogError = error.what(); }
    auto undoScene = [&]() {
        if (!sceneHistory.undo(activeScene)) return;
        sceneHistoryPending = false;
        selectedNodePath.clear();
        sceneDirty = sceneRequiresMigrationSave || !scene_documents_equal(activeScene, savedScene);
        sceneRecoveryPending = true;
        status = sceneDirty ? "Scene edit undone" : "Scene restored to saved state";
    };
    auto redoScene = [&]() {
        if (!sceneHistory.redo(activeScene)) return;
        sceneHistoryPending = false;
        selectedNodePath.clear();
        sceneDirty = sceneRequiresMigrationSave || !scene_documents_equal(activeScene, savedScene);
        sceneRecoveryPending = true;
        status = sceneDirty ? "Scene edit redone" : "Scene restored to saved state";
    };
    auto markSceneChanged = [&]() {
        sceneDirty = true;
        sceneEditedThisFrame = true;
        sceneRecoveryPending = true;
    };
    auto launch = [&](std::string action, std::string targetPlatform = {}, std::string buildName = {}) {
        if (task.valid()) return;
        Profile operationProfile = targetPlatform.empty() || targetPlatform == profile.platform
            ? profile : workspace.load(targetPlatform);
        Project operationProject = project;
        if (!buildName.empty()) operationProject.name = buildName;
        if (action == "engine-build" || action == "engine-sample-build" || action == "engine-project-build") {
            operationProject.engine_options =
                std::string("-DPROTEUS_ENGINE_ENABLE_LUA=") + (includeLuaRuntime ? "ON" : "OFF") + "\n" +
                "-DPROTEUS_ENGINE_ENABLE_BOX2D=" + (includeBox2DPhysics ? "ON" : "OFF") + "\n" +
                "-DPROTEUS_ENGINE_ENABLE_BULLET=" + (includeBulletPhysics ? "ON" : "OFF");
        }
        runningAction = action;
        const auto verifyKey = profile_key(operationProfile);
        status = action;
        appendDebug("Starting action: " + action + "\nTarget: " + operationProfile.platform + "\n");
        task = std::async(std::launch::async, [&, action, selectedProfile = std::move(operationProfile),
                                               selectedProject = std::move(operationProject), selectedPackage = package] {
            try {
                auto request = selectedProject;
                if (action.rfind("dkp-", 0) == 0) request.name = selectedPackage;
                const int result = workspace.execute(action, selectedProfile, request,
                    [&](const std::string& chunk) { append(chunk); });
                append("Exit code: " + std::to_string(result) + "\n");
                return result;
            } catch (const std::exception& error) {
                append(std::string(error.what()) + "\n");
                return 1;
            }
        });
        if (action == "sdk-verify") verifiedProfile = "pending:" + verifyKey;
    };

    GuiBackend backend;
    if (!backend.init()) {
        std::fprintf(stderr, "GUI initialization failed: %s\n", SDL_GetError());
        return 1;
    }
    fs::path userConfigRoot;
    if (const char* xdg = std::getenv("XDG_CONFIG_HOME"); xdg && *xdg && fs::path(xdg).is_absolute())
        userConfigRoot = xdg;
    else if (const char* home = std::getenv("HOME"); home && *home)
        userConfigRoot = fs::path(home) / ".config";
    else
        userConfigRoot = workspace.root / "config";
    const fs::path layoutPath = userConfigRoot / "proteus" / "editor.ini";
    const fs::path legacyLayoutPath = workspace.root / "config" / "editor-layout.ini";
    const fs::path legacyLayoutMarker = workspace.root / "config" / "editor-layout-v1";
    std::error_code layoutError;
    fs::create_directories(layoutPath.parent_path(), layoutError);
    if (!layoutError && !fs::exists(layoutPath) && fs::is_regular_file(legacyLayoutPath))
        fs::copy_file(legacyLayoutPath, layoutPath, fs::copy_options::none, layoutError);
    if (!layoutError && fs::is_regular_file(legacyLayoutMarker)) {
        std::ifstream marker(legacyLayoutMarker);
        const std::string contents((std::istreambuf_iterator<char>(marker)), std::istreambuf_iterator<char>());
        if (contents == "default dock layout created\n") fs::remove(legacyLayoutMarker, layoutError);
    }
    const std::string layoutFilename = layoutPath.string();
    ImGui::GetIO().IniFilename = layoutError ? nullptr : layoutFilename.c_str();
    red_theme();

    while (backend.frame()) {
        sceneEditedThisFrame = false;
        if (task.valid() && task.wait_for(std::chrono::seconds(0)) == std::future_status::ready) {
            const int result = task.get();
            status = "Exit code: " + std::to_string(result);
            if (runningAction == "sdk-verify") {
                verifiedProfile = result == 0 ? profile_key(profile) : std::string{};
                appendDebug(result == 0
                    ? "SDK C/C++ compile, link, and target architecture probe passed.\n"
                    : "SDK compile/link probe failed. See Build & SDK Output.\n");
            }
            appendDebug("Finished action: " + runningAction + " (" + std::to_string(result) + ")\n");
            runningAction.clear();
        }

        if (projectLoaded && sceneError.empty() && ImGui::GetIO().KeyCtrl &&
            !ImGui::GetIO().WantTextInput) {
            if (ImGui::IsKeyPressed(ImGuiKey_Z, false)) undoScene();
            else if (ImGui::IsKeyPressed(ImGuiKey_Y, false)) redoScene();
        }

        const bool compilerVerified = verifiedProfile == profile_key(profile) && !verifiedProfile.empty();
        const bool taskBusy = task.valid();
        const bool hasConfiguredRoot = profile.detected || !profile.sdk.empty() || !profile.toolchain.empty();
        const bool engineInstalled = engine_installed(workspace, profile, project.android_abi);
        if (selectedTab == "DevkitPro" && profile.platform != "wiiu" && profile.platform != "wii" &&
            profile.platform != "gamecube" && profile.platform != "switch" && profile.platform != "3ds") {
            requestTab("Select SDK");
            selectedTab = "Select SDK";
        }

        if (ImGui::BeginMainMenuBar()) {
            if (ImGui::BeginMenu("File")) {
                if (ImGui::MenuItem("Open Project Folder…")) {
                    browseTarget = &projectFolder;
                    folder = true;
                    browse = projectRoot.string();
                    browsePopupRequested = true;
                    browsePopupOpen = true;
                }
                if (ImGui::MenuItem("Save Project Metadata") && projectLoaded) {
                    try { save_project_metadata(projectRoot, metadata); status = "Project metadata saved"; }
                    catch (const std::exception& error) { status = error.what(); }
                }
                if (ImGui::MenuItem("Reload Project") && manifestExists) openProject(projectRoot);
                ImGui::EndMenu();
            }
            if (ImGui::BeginMenu("Managers")) {
                if (ImGui::MenuItem("SDK Manager")) requestMainTab("SDK Manager");
                if (ImGui::MenuItem("Portlibs")) requestMainTab("Portlibs");
                ImGui::Separator();
                if (ImGui::MenuItem("Select SDK")) { requestMainTab("SDK Manager"); requestTab("Select SDK"); }
                if (ImGui::MenuItem("SDK Install / Updates")) { requestMainTab("SDK Manager"); requestTab("SDK Install / Updates"); }
                if (profile.platform == "wiiu" || profile.platform == "wii" ||
                    profile.platform == "gamecube" || profile.platform == "switch" ||
                    profile.platform == "3ds") {
                    if (ImGui::MenuItem("DevkitPro packages")) { requestMainTab("SDK Manager"); requestTab("DevkitPro"); }
                }
                ImGui::EndMenu();
            }
            if (ImGui::BeginMenu("Project")) {
                if (ImGui::MenuItem("Project Library…", nullptr, showProjectLibrary)) {
                    showProjectLibrary = true;
                    refreshProjectLibrary();
                }
                ImGui::Separator();
                if (ImGui::MenuItem("Project Editor")) requestMainTab("Editor");
                if (ImGui::MenuItem("Project Settings…", nullptr, showProjectSettings, projectLoaded)) showProjectSettings = true;
                if (ImGui::MenuItem("Build Settings…", nullptr, showBuildSettings, projectLoaded)) showBuildSettings = true;
                ImGui::Separator();
                if (ImGui::MenuItem("Configure Project", nullptr, false, !taskBusy && projectLoaded && engineInstalled)) launch("configure");
                if (ImGui::MenuItem("Build Engine", nullptr, false, !taskBusy)) launch("engine-build");
                if (ImGui::MenuItem("Clear Engine CMake Cache…", nullptr, false, !taskBusy)) {
                    cacheProjectName = "proteus-engine";
                    cacheTargetLabel = "Proteus Engine";
                    cacheTargetPlatform = profile.platform;
                    requestCacheConfirmation = true;
                }
                if (ImGui::MenuItem("Build Project", nullptr, false, !taskBusy && projectLoaded && engineInstalled)) launch("build");
                if (ImGui::MenuItem("Clear Project CMake Cache…", nullptr, false, !taskBusy && projectLoaded)) {
                    cacheProjectName = project.name;
                    cacheTargetLabel = metadata.title;
                    cacheTargetPlatform = profile.platform;
                    requestCacheConfirmation = true;
                }
                if (ImGui::MenuItem("Build and Run (Linux)", nullptr, false, !taskBusy && projectLoaded && engineInstalled && profile.platform == "linux")) launch("run");
                if (ImGui::MenuItem("Stage Project to Proteus Prefix…", nullptr, false, !taskBusy && projectLoaded && engineInstalled)) launch("install");
                if (ImGui::IsItemHovered()) ImGui::SetTooltip("Stages project install files into this target's Proteus workspace prefix; it does not install a console package.");
                if (ImGui::MenuItem("Build and Export…", nullptr, showBuildExportPopup, !taskBusy && projectLoaded)) {
                    exportTarget = profile.platform;
                    showBuildExportPopup = true;
                }
                if (ImGui::MenuItem("Clean Project Build", nullptr, false, !taskBusy && projectLoaded)) launch("clean");
                if (ImGui::MenuItem("Build Engine + Project", nullptr, false, !taskBusy && projectLoaded)) launch("engine-project-build");
                ImGui::EndMenu();
            }
            if (mainTab == "Editor" && ImGui::BeginMenu("Scene", projectLoaded)) {
                if (ImGui::MenuItem("Undo", "Ctrl+Z", false, sceneHistory.can_undo())) undoScene();
                if (ImGui::MenuItem("Redo", "Ctrl+Y", false, sceneHistory.can_redo())) redoScene();
                ImGui::Separator();
                if (ImGui::MenuItem("New Scene…")) {
                    newSceneName = "New Scene";
                    newScenePath = "scenes/new.scene.json";
                    newSceneRootType = "Node2D";
                    showNewScene = true;
                }
                if (ImGui::MenuItem("Save Scene", nullptr, false, projectLoaded && sceneDirty)) {
                    try {
                        save_scene_document(projectRoot, metadata.main_scene, activeScene);
                        clear_scene_recovery(sceneRecoveryFile);
                        sceneRecoveryError.clear();
                        sceneRequiresMigrationSave = false;
                        savedScene = activeScene;
                        sceneDirty = false;
                        sceneRecoveryPending = false;
                        status = "Scene saved: " + metadata.main_scene;
                    } catch (const std::exception& error) { status = error.what(); }
                }
                if (!sceneRecoveryError.empty() &&
                    ImGui::MenuItem("Delete Unreadable Recovery Snapshot")) {
                    try {
                        clear_scene_recovery(sceneRecoveryFile);
                        sceneRecoveryError.clear();
                        status = "Deleted unreadable scene recovery snapshot";
                    } catch (const std::exception& error) { status = error.what(); }
                }
                if (ImGui::MenuItem("Add Child Node", nullptr, false, projectLoaded)) {
                    auto* parent = scene_node_at(activeScene, selectedNodePath);
                    if (parent) {
                        const auto type = parent->type == "Control" ? "Control" :
                            (parent->type == "Node3D" || parent->type == "Camera3D" ? "Node3D" : "Node2D");
                        parent->children.push_back(SceneNode{type, type, {}});
                        ensure_scene_node_ids(activeScene);
                        activeScene.requires_save = false;
                        selectedNodePath.push_back(parent->children.size() - 1);
                        markSceneChanged();
                    }
                }
                ImGui::EndMenu();
            }
            if (mainTab == "Editor" && ImGui::BeginMenu("Window")) {
                ImGui::MenuItem("Project Files", nullptr, &showProjectFiles);
                ImGui::MenuItem("Scene Tree", nullptr, &showSceneTree);
                ImGui::MenuItem("Node Inspector", nullptr, &showInspector);
                ImGui::MenuItem("Output", nullptr, &showOutput);
                ImGui::Separator();
                if (ImGui::MenuItem("Restore Default Layout", nullptr, false, projectLoaded && !taskBusy))
                    restoreDefaultLayout = true;
                ImGui::EndMenu();
            }
            if (ImGui::BeginMenu("Debug")) {
                if (ImGui::MenuItem("Show debug options and output", nullptr, showDebug)) showDebug = !showDebug;
                if (ImGui::MenuItem("Record SDK diagnostics")) {
                    std::ostringstream details;
                    details << "SDK diagnostics\nPlatform: " << profile.platform
                            << "\nSDK root: " << (profile.sdk.empty() ? "(unset)" : profile.sdk)
                            << "\nToolchain: " << (profile.toolchain.empty() ? "(unset)" : profile.toolchain)
                            << "\nC compiler: " << (profile.c_compiler.empty() ? "(toolchain-defined)" : profile.c_compiler)
                            << "\nC++ compiler: " << (profile.cxx_compiler.empty() ? "(toolchain-defined)" : profile.cxx_compiler)
                            << "\nDiscovery: " << profile.discovery_status
                            << "\nCompiler probe: " << (compilerVerified ? "passed for this profile" : "not passed for this profile")
                            << "\n";
                    appendDebug(details.str());
                    showDebug = true;
                }
                if (ImGui::MenuItem("Clear debug output")) {
                    std::lock_guard<std::mutex> lock(logMutex);
                    debugLog.clear();
                }
                ImGui::EndMenu();
            }
            ImGui::SameLine(ImGui::GetWindowWidth() - 300);
            ImGui::TextDisabled("%s | %s", projectLoaded ? metadata.title.c_str() : "New Project", status.c_str());
            ImGui::EndMainMenuBar();
        }

        if (showProjectLibrary) {
            ImGui::SetNextWindowSize(ImVec2(720, 520), ImGuiCond_FirstUseEver);
            if (ImGui::Begin("Project Library", &showProjectLibrary)) {
                ImGui::Text("Proteus Projects");
                ImGui::TextDisabled("Project folders are direct children of this library and contain proteus.project.");
                if (edit("Projects folder", projectLibraryFolder)) {
                    projectLibraryError.clear();
                }
                if (ImGui::Button("Choose Folder…")) {
                    browseTarget = &projectLibraryFolder;
                    folder = true;
                    browse = projectLibraryFolder;
                    browsePopupRequested = true;
                    browsePopupOpen = true;
                }
                ImGui::SameLine();
                if (ImGui::Button("Scan Projects")) refreshProjectLibrary();
                if (!projectLibraryError.empty())
                    ImGui::TextColored(ImVec4(1.0f, 0.55f, 0.42f, 1.0f), "%s", projectLibraryError.c_str());
                ImGui::Separator();
                if (ImGui::BeginChild("project-library-list", ImVec2(0, 0), true)) {
                    if (projectLibraryEntries.empty()) {
                        ImGui::TextDisabled("No Proteus Projects found. Create one in the selected folder or choose another library.");
                    }
                    for (const auto& entry : projectLibraryEntries) {
                        ImGui::PushID(entry.root.string().c_str());
                        ImGui::BeginGroup();
                        if (entry.valid()) {
                            ImGui::Text("%s", entry.metadata.title.c_str());
                            ImGui::TextDisabled("%s · v%s · %s", entry.root.filename().string().c_str(),
                                entry.metadata.version.c_str(), entry.root.string().c_str());
                        } else {
                            ImGui::TextColored(ImVec4(1.0f, 0.55f, 0.42f, 1.0f), "%s · invalid project",
                                entry.root.filename().string().c_str());
                            ImGui::TextWrapped("%s", entry.error.c_str());
                        }
                        ImGui::EndGroup();
                        ImGui::SameLine(ImGui::GetContentRegionAvail().x - 64.0f);
                        ImGui::BeginDisabled(!entry.valid() || taskBusy);
                        if (ImGui::Button("Open")) {
                            openProject(entry.root);
                            showProjectLibrary = false;
                            status = "Opened " + metadata.title;
                        }
                        ImGui::EndDisabled();
                        ImGui::Separator();
                        ImGui::PopID();
                    }
                }
                ImGui::EndChild();
            }
            ImGui::End();
        }

        if (sceneRecoveryPromptPending) {
            ImGui::OpenPopup("Recover Unsaved Scene");
            sceneRecoveryPromptPending = false;
        }
        if (ImGui::BeginPopupModal("Recover Unsaved Scene", nullptr,
                                   ImGuiWindowFlags_AlwaysAutoResize)) {
            ImGui::TextWrapped("An unsaved scene snapshot from the previous Proteus Workbench session was found for %s.",
                metadata.main_scene.c_str());
            ImGui::Separator();
            if (ImGui::Button("Restore Recovered Scene", ImVec2(-1, 0))) {
                activeScene = recoveryCandidate;
                sceneHistory.reset(activeScene);
                sceneHistoryPending = false;
                selectedNodePath.clear();
                sceneRequiresMigrationSave = false;
                sceneDirty = !scene_documents_equal(activeScene, savedScene);
                sceneRecoveryPending = false;
                status = "Recovered unsaved scene changes";
                ImGui::CloseCurrentPopup();
            }
            if (ImGui::Button("Discard Recovery Snapshot", ImVec2(-1, 0))) {
                try {
                    clear_scene_recovery(sceneRecoveryFile);
                    status = "Discarded scene recovery snapshot";
                } catch (const std::exception& error) { status = error.what(); }
                ImGui::CloseCurrentPopup();
            }
            ImGui::EndPopup();
        }

        if (requestCacheConfirmation) {
            ImGui::OpenPopup("Clear CMake Cache?");
            requestCacheConfirmation = false;
        }
        if (ImGui::BeginPopupModal("Clear CMake Cache?", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
            ImGui::TextWrapped("Clear the CMake cache and generated build files for %s on %s? The next build will configure and compile it again.",
                cacheTargetLabel.c_str(), cacheTargetPlatform.c_str());
            ImGui::TextDisabled("Project source, installed Engine files, and SDK files are preserved.");
            ImGui::Separator();
            ImGui::BeginDisabled(taskBusy);
            if (ImGui::Button("Clear Cache and Build Files", ImVec2(-1, 0))) {
                launch("clear-cache", cacheTargetPlatform, cacheProjectName);
                ImGui::CloseCurrentPopup();
            }
            ImGui::EndDisabled();
            if (ImGui::Button("Cancel", ImVec2(-1, 0))) ImGui::CloseCurrentPopup();
            ImGui::EndPopup();
        }

        if (showBuildExportPopup) {
            ImGui::OpenPopup("Build and Export");
            showBuildExportPopup = false;
        }

        if (showNewScene) {
            ImGui::OpenPopup("Create Scene");
            showNewScene = false;
        }
        ImGui::SetNextWindowSize(ImVec2(520, 330), ImGuiCond_Appearing);
        if (ImGui::BeginPopupModal("Create Scene", nullptr, ImGuiWindowFlags_None)) {
            ImGui::TextWrapped("Create a Proteus scene document. Root types define the initial 2D, 3D, UI, or empty scene context.");
            edit("Scene Name", newSceneName);
            edit("Project-relative scene file", newScenePath);
            if (ImGui::BeginCombo("Root Node", newSceneRootType.c_str())) {
                for (const char* type : {"Node", "Node2D", "Node3D", "Control"})
                    if (ImGui::Selectable(type, newSceneRootType == type)) newSceneRootType = type;
                ImGui::EndCombo();
            }
            ImGui::Separator();
            if (ImGui::Button("Create Scene", ImVec2(-1, 0))) {
                try {
                    SceneDocument created;
                    created.root.type = newSceneRootType;
                    created.root.name = newSceneName.empty() ? newSceneRootType : newSceneName;
                    ensure_scene_node_ids(created);
                    const auto destination = projectRoot / fs::path(newScenePath);
                    if (fs::exists(destination)) throw std::runtime_error("Scene file already exists: " + newScenePath);
                    save_scene_document(projectRoot, newScenePath, created);
                    created.requires_save = false;
                    metadata.main_scene = newScenePath;
                    save_project_metadata(projectRoot, metadata);
                    activeScene = std::move(created);
                    sceneRecoveryFile = scene_recovery_file(workspace.root, projectRoot, metadata.main_scene);
                    clear_scene_recovery(sceneRecoveryFile);
                    sceneRecoveryError.clear();
                    sceneRecoveryPromptPending = false;
                    sceneRequiresMigrationSave = false;
                    sceneHistory.reset(activeScene);
                    sceneHistoryPending = false;
                    savedScene = activeScene;
                    sceneError.clear();
                    selectedNodePath.clear();
                    sceneDirty = false;
                    sceneRecoveryPending = false;
                    status = "Created scene: " + metadata.main_scene;
                    append("Created scene " + metadata.main_scene + " with root " + newSceneRootType + "\n");
                    ImGui::CloseCurrentPopup();
                } catch (const std::exception& error) { status = error.what(); }
            }
            if (ImGui::Button("Cancel", ImVec2(-1, 0))) ImGui::CloseCurrentPopup();
            ImGui::EndPopup();
        }
        const ImGuiViewport* exportViewport = ImGui::GetMainViewport();
        ImGui::SetNextWindowSize(ImVec2(std::min(720.f, exportViewport->WorkSize.x * .92f),
                                        std::min(620.f, exportViewport->WorkSize.y * .92f)),
                                 ImGuiCond_Appearing);
        if (ImGui::BeginPopupModal("Build and Export", nullptr, ImGuiWindowFlags_None)) {
            ImGui::Text("%s", metadata.title.c_str());
            ImGui::TextDisabled("Project: %s", projectRoot.string().c_str());
            ImGui::SetNextItemWidth(-1);
            if (ImGui::BeginCombo("Target SDK", exportTarget.c_str())) {
                for (const auto* id : editor_targets()) {
                    auto candidate = profile.platform == id ? profile : workspace.load(id);
                    const bool ready = candidate.platform == "linux" || candidate.detected;
                    const std::string label = std::string(id) + (ready ? "  · ready" : "  · SDK unavailable");
                    ImGui::PushStyleColor(ImGuiCol_Text, ready ? ImVec4(.55f, .90f, .60f, 1.f)
                                                               : ImVec4(.72f, .68f, .67f, 1.f));
                    if (ImGui::Selectable(label.c_str(), exportTarget == id)) exportTarget = id;
                    ImGui::PopStyleColor();
                    if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", candidate.discovery_status.c_str());
                }
                ImGui::EndCombo();
            }
            const Profile exportProfile = exportTarget == profile.platform ? profile : workspace.load(exportTarget);
            const bool exportSdkReady = exportProfile.platform == "linux" || exportProfile.detected;
            const bool exportEngineInstalled = engine_installed(workspace, exportProfile, project.android_abi);
            ImGui::TextDisabled("Engine: %s", exportEngineInstalled ? "installed for this target" : "not installed for this target");
            ImGui::Separator();
            ImGui::BeginChild("build-export-content", ImVec2(0, -ImGui::GetFrameHeightWithSpacing() * 2.f), false);

            ImGui::TextUnformatted("Build");
            ImGui::BeginDisabled(taskBusy || !exportSdkReady);
            if (ImGui::Button("Build Engine", ImVec2(-1, 0))) launch("engine-build", exportTarget);
            if (ImGui::Button("Clear Engine CMake Cache…", ImVec2(-1, 0))) {
                cacheProjectName = "proteus-engine";
                cacheTargetLabel = "Proteus Engine";
                cacheTargetPlatform = exportTarget;
                requestCacheConfirmation = true;
                ImGui::CloseCurrentPopup();
            }
            ImGui::BeginDisabled(!projectLoaded || !exportEngineInstalled);
            if (ImGui::Button("Build Project", ImVec2(-1, 0))) launch("build", exportTarget);
            ImGui::EndDisabled();
            if (ImGui::Button("Clear Project CMake Cache…", ImVec2(-1, 0))) {
                cacheProjectName = project.name;
                cacheTargetLabel = metadata.title;
                cacheTargetPlatform = exportTarget;
                requestCacheConfirmation = true;
                ImGui::CloseCurrentPopup();
            }
            ImGui::BeginDisabled(!projectLoaded);
            if (ImGui::Button("Build Engine + Project", ImVec2(-1, 0))) launch("engine-project-build", exportTarget);
            ImGui::EndDisabled();
            if (exportProfile.platform == "linux" && projectLoaded && exportEngineInstalled && !taskBusy) {
                if (ImGui::Button("Build and Run", ImVec2(-1, 0))) launch("run", exportTarget);
            }
            ImGui::EndDisabled();

            ImGui::Separator();
            ImGui::TextUnformatted("Export");
            ImGui::SetNextItemWidth(-1);
            if (ImGui::BeginCombo("Export format", exportMode.c_str())) {
                for (const char* mode : {"Homebrew / launcher folder", "Installable package", "Desktop folder"})
                    if (ImGui::Selectable(mode, exportMode == mode)) exportMode = mode;
                ImGui::EndCombo();
            }
            if (exportProfile.platform == "android" && exportMode == "Installable package") {
                static const char* androidAbis[] = {"arm64-v8a", "armeabi-v7a", "x86_64"};
                if (ImGui::BeginCombo("Android ABI", project.android_abi.c_str())) {
                    for (const auto* abi : androidAbis)
                        if (ImGui::Selectable(abi, project.android_abi == abi)) project.android_abi = abi;
                    ImGui::EndCombo();
                }
                ImGui::SetNextItemWidth(-1);
                ImGui::InputInt("Android API level", &project.android_api);
                project.android_api = std::max(21, std::min(project.android_api, 35));
            }
            if (exportMode == "Homebrew / launcher folder") {
                const bool supported = exportProfile.platform == "wii" || exportProfile.platform == "gamecube" ||
                    exportProfile.platform == "wiiu" || exportProfile.platform == "ps3";
                if (exportProfile.platform == "wii" || exportProfile.platform == "gamecube")
                    ImGui::TextWrapped("Creates a Homebrew Launcher folder with boot.dol, metadata, icon, and project assets.");
                else if (exportProfile.platform == "wiiu")
                    ImGui::TextWrapped("Creates a Homebrew Launcher folder and WUHB bundle when WUT RPX output is available.");
                else if (exportProfile.platform == "ps3")
                    ImGui::TextWrapped("Creates a PS3 SELF homebrew folder. Use Installable package for a homebrew PKG.");
                else
                    ImGui::TextWrapped("Homebrew folder export is available for Wii, GameCube, Wii U, and PS3.");
                const bool enabled = supported && projectLoaded && exportEngineInstalled && exportSdkReady && !taskBusy;
                ImGui::BeginDisabled(!enabled);
                if (ImGui::Button("Build and Export Homebrew", ImVec2(-1, 0))) {
                    try {
                        save_project_metadata(projectRoot, metadata);
                        project.export_format = "homebrew";
                        launch("export-homebrew", exportTarget);
                        ImGui::CloseCurrentPopup();
                    } catch (const std::exception& error) { status = error.what(); }
                }
                ImGui::EndDisabled();
            } else if (exportMode == "Installable package" && exportProfile.platform == "ps3") {
                ImGui::TextWrapped("Builds an EBOOT.BIN, PARAM.SFO, and homebrew PKG. Retail signing keys are not used.");
                ImGui::SetNextItemWidth(-1);
                edit("PS3 application ID", metadata.application_id);
                const bool enabled = projectLoaded && exportEngineInstalled && exportSdkReady && !taskBusy;
                ImGui::BeginDisabled(!enabled);
                if (ImGui::Button("Build and Export PS3 PKG", ImVec2(-1, 0))) {
                    try {
                        save_project_metadata(projectRoot, metadata);
                        launch("export-ps3-pkg", exportTarget);
                        ImGui::CloseCurrentPopup();
                    } catch (const std::exception& error) { status = error.what(); }
                }
                ImGui::EndDisabled();
                ImGui::TextDisabled("Requires make_self_npdrm, pkg.py, sfo.py, package_finalize, and Python 2 in PS3DEV.");
            } else if (exportMode == "Installable package" && exportProfile.platform == "android") {
                ImGui::TextWrapped("Builds the bundled Proteus Engine sample as a debug APK for the selected Android ABI. Requires a matching Android Engine/SDL2 install, Gradle, Android SDK, and SDL2 Android Java sources.");
                ImGui::TextDisabled("ABI: %s | API: %d", project.android_abi.c_str(), project.android_api);
                ImGui::BeginDisabled(!projectLoaded || !exportSdkReady || taskBusy);
                if (ImGui::Button("Build and Export Sample APK", ImVec2(-1, 0))) {
                    try {
                        save_project_metadata(projectRoot, metadata);
                        launch("export-android-apk", exportTarget);
                        ImGui::CloseCurrentPopup();
                    } catch (const std::exception& error) { status = error.what(); }
                }
                ImGui::EndDisabled();
            } else if (exportMode == "Installable package" && exportProfile.platform == "wii") {
                ImGui::TextWrapped("Wii WAD packaging is unavailable. Homebrew DOL folder export is supported.");
            } else if (exportMode == "Installable package" && exportProfile.platform == "wiiu") {
                ImGui::TextWrapped("Wii U WUP packaging is unavailable. Homebrew WUHB export is supported when WUT produces an RPX.");
            } else if (exportMode == "Installable package") {
                ImGui::TextWrapped("No installable package adapter is available for this SDK.");
            }
            if (exportMode == "Desktop folder") {
                if (exportProfile.platform == "linux") {
                    ImGui::TextWrapped("Builds the selected Linux project and stages its executable, assets, scenes, and project manifest together.");
                    ImGui::BeginDisabled(!projectLoaded || !exportEngineInstalled || !exportSdkReady || taskBusy);
                    if (ImGui::Button("Build and Export Linux Folder", ImVec2(-1, 0))) {
                        try {
                            save_project_metadata(projectRoot, metadata);
                            launch("export-desktop", exportTarget);
                            ImGui::CloseCurrentPopup();
                        } catch (const std::exception& error) { status = error.what(); }
                    }
                    ImGui::EndDisabled();
                } else {
                    ImGui::TextWrapped("Desktop folder export is currently available for Linux. Android uses the APK package option.");
                }
            }
            ImGui::TextWrapped("Output: %s/exports/<project>/<target>", workspace.root.string().c_str());
            ImGui::EndChild();
            if (ImGui::Button("Close", ImVec2(-1, 0))) ImGui::CloseCurrentPopup();
            ImGui::EndPopup();
        }

        if (mainTab == "Editor") {
            if (projectLoaded) {
                const ImGuiID dockspaceId = ImHashStr("ProteusEditorDockspaceV2");
                const bool buildDefaultLayout = restoreDefaultLayout || ImGui::DockBuilderGetNode(dockspaceId) == nullptr;
                if (buildDefaultLayout) {
                    ImGui::DockBuilderRemoveNode(dockspaceId);
                    ImGui::DockBuilderAddNode(dockspaceId, ImGuiDockNodeFlags_DockSpace);
                    const ImVec2 workSize = ImGui::GetMainViewport()->WorkSize;
                    ImGui::DockBuilderSetNodeSize(dockspaceId, workSize);
                    ImGuiID leftId = 0, centerAndRightId = 0;
                    ImGui::DockBuilderSplitNode(dockspaceId, ImGuiDir_Left, .21f, &leftId, &centerAndRightId);
                    ImGuiID rightId = 0, centerId = 0;
                    ImGui::DockBuilderSplitNode(centerAndRightId, ImGuiDir_Right, .23f, &rightId, &centerId);
                    ImGuiID outputId = 0, viewportId = 0;
                    ImGui::DockBuilderSplitNode(centerId, ImGuiDir_Down, .24f, &outputId, &viewportId);
                    ImGuiID sceneTreeId = 0, projectFilesId = 0;
                    ImGui::DockBuilderSplitNode(leftId, ImGuiDir_Down, .34f, &sceneTreeId, &projectFilesId);
                    ImGui::DockBuilderDockWindow("Project Files", projectFilesId);
                    ImGui::DockBuilderDockWindow("Scene Tree", sceneTreeId);
                    ImGui::DockBuilderDockWindow("Viewport", viewportId);
                    ImGui::DockBuilderDockWindow("Node Inspector", rightId);
                    ImGui::DockBuilderDockWindow("Output", outputId);
                    ImGui::DockBuilderFinish(dockspaceId);
                    restoreDefaultLayout = false;
                }
                ImGui::DockSpaceOverViewport(dockspaceId, ImGui::GetMainViewport());
            }
            const auto placeWindow = [](const char* name, ImVec2 position, ImVec2 size) {
                ImGui::SetNextWindowPos(position, ImGuiCond_FirstUseEver);
                ImGui::SetNextWindowSize(size, ImGuiCond_FirstUseEver);
            };

            if (!projectLoaded) {
                const ImGuiViewport* viewport = ImGui::GetMainViewport();
                ImGui::SetNextWindowPos(viewport->WorkPos, ImGuiCond_Always);
                ImGui::SetNextWindowSize(viewport->WorkSize, ImGuiCond_Always);
                const auto setupFlags = ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize |
                    ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoDocking;
                if (ImGui::Begin("Project Setup", nullptr, setupFlags)) {
                    const ImVec2 contentSize = ImGui::GetContentRegionAvail();
                    const float panelWidth = std::max(1.f, std::min(760.f, contentSize.x - 32.f));
                    ImGui::SetCursorPosX(std::max(0.f, (contentSize.x - panelWidth) * .5f));
                    ImGui::BeginChild("project-setup-form", ImVec2(panelWidth, contentSize.y), true);
                    ImGui::TextUnformatted("Create or repair a Proteus project");
                    ImGui::TextWrapped("ProteusSDK opens the current folder when it contains proteus.project.");
                    ImGui::TextWrapped("Project folder: %s", projectRoot.string().c_str());
                    if (!projectError.empty()) ImGui::TextColored(ImVec4(1.f, .45f, .35f, 1.f), "%s", projectError.c_str());
                    else if (!manifestExists) {
                        std::error_code error;
                        const bool empty = fs::is_empty(projectRoot, error) && !error;
                        ImGui::TextColored(empty ? ImVec4(.36f, .85f, .48f, 1.f) : ImVec4(1.f, .68f, .24f, 1.f),
                            empty ? "Empty directory ready for initialization" : "Directory is not empty; initialization will not overwrite it");
                    }
                    edit("Project Title", metadata.title);
                    edit("Description", metadata.description, true);
                    edit("Version", metadata.version);
                    edit("Author", metadata.author);
                    edit("License", metadata.license);
                    if (ImGui::BeginCombo("Project Type", metadata.project_type.c_str())) {
                        for (const char* type : {"game", "application", "library"})
                            if (ImGui::Selectable(type, metadata.project_type == type)) metadata.project_type = type;
                        ImGui::EndCombo();
                    }
                    ImGui::TextWrapped("Engine: %s %s · C++17 · CMake", metadata.engine.c_str(), metadata.engine_version.c_str());
                    std::error_code directoryError;
                    const bool directoryEmpty = fs::is_empty(projectRoot, directoryError) && !directoryError;
                    ImGui::BeginDisabled(!manifestExists && !directoryEmpty);
                    if (ImGui::Button(manifestExists ? "Repair and Save Manifest" : "Create Proteus Project", ImVec2(-1, 0))) {
                        try {
                            if (manifestExists) save_project_metadata(projectRoot, metadata);
                            else initialize_project(projectRoot, metadata);
                            openProject(projectRoot);
                            append("Proteus project ready: " + (projectRoot / "proteus.project").string() + "\n");
                            status = "Project ready";
                        } catch (const std::exception& error) {
                            projectError = error.what();
                            append(std::string("Project creation failed: ") + error.what() + "\n");
                        }
                    }
                    ImGui::EndDisabled();
                    if (ImGui::Button("Choose Project Folder…", ImVec2(-1, 0))) {
                        browseTarget = &projectFolder;
                        folder = true;
                        browse = projectRoot.string();
                        browsePopupRequested = true;
                        browsePopupOpen = true;
                    }
                    ImGui::EndChild();
                }
                ImGui::End();
            } else {
                placeWindow("Project Files", ImVec2(0, 34), ImVec2(245, 390));
                if (showProjectFiles) {
                    if (ImGui::Begin("Project Files", &showProjectFiles)) {
                        const auto rootName = projectRoot.filename().string();
                        ImGui::TextDisabled("%s", rootName.empty() ? projectRoot.string().c_str() : rootName.c_str());
                        if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", projectRoot.string().c_str());
                        ImGui::Separator();
                        std::vector<fs::directory_entry> entries;
                        std::error_code error;
                        for (fs::directory_iterator it(projectRoot, error), end; !error && it != end; it.increment(error)) {
                            const auto name = it->path().filename().string();
                            if (name.empty() || name.front() == '.') continue;
                            entries.push_back(*it);
                        }
                        std::sort(entries.begin(), entries.end(), [](const auto& left, const auto& right) {
                            const auto leftName = folded_name(left.path());
                            const auto rightName = folded_name(right.path());
                            return leftName == rightName
                                ? left.path().filename().string() < right.path().filename().string()
                                : leftName < rightName;
                        });
                        for (const auto& entry : entries) {
                            const auto name = entry.path().filename().string();
                            std::error_code entryError;
                            const auto label = name + (entry.is_directory(entryError) ? "/" : "");
                            if (ImGui::Selectable(label.c_str(), selectedFile == name)) selectedFile = name;
                        }
                    }
                    ImGui::End();
                }

                placeWindow("Scene Tree", ImVec2(0, 430), ImVec2(245, 220));
                if (showSceneTree) {
                    if (ImGui::Begin("Scene Tree", &showSceneTree)) {
                        ImGui::TextWrapped("Main scene: %s%s", metadata.main_scene.c_str(), sceneDirty ? "  • unsaved" : "");
                        if (!sceneError.empty())
                            ImGui::TextColored(ImVec4(1.f, .55f, .35f, 1.f), "Scene load failed: %s", sceneError.c_str());
                        if (!sceneRecoveryError.empty())
                            ImGui::TextColored(ImVec4(1.f, .65f, .25f, 1.f),
                                "Scene recovery could not be read: %s", sceneRecoveryError.c_str());
                        ImGui::BeginDisabled(!sceneError.empty());
                        if (ImGui::SmallButton("Add Child")) {
                            auto* parent = scene_node_at(activeScene, selectedNodePath);
                            if (parent) {
                                const char* type = parent->type == "Control" ? "Control" :
                                    (parent->type == "Node3D" ? "Node3D" : "Node2D");
                                parent->children.push_back(SceneNode{type, type, {}});
                                ensure_scene_node_ids(activeScene);
                                activeScene.requires_save = false;
                                selectedNodePath.push_back(parent->children.size() - 1);
                                markSceneChanged();
                            }
                        }
                        ImGui::SameLine();
                        if (ImGui::SmallButton("Save") && sceneDirty) {
                            try {
                                save_scene_document(projectRoot, metadata.main_scene, activeScene);
                                clear_scene_recovery(sceneRecoveryFile);
                                sceneRecoveryError.clear();
                                sceneRequiresMigrationSave = false;
                                savedScene = activeScene;
                                sceneDirty = false;
                                sceneRecoveryPending = false;
                                status = "Scene saved";
                            } catch (const std::exception& error) { status = error.what(); }
                        }
                        ImGui::Separator();
                        std::vector<std::size_t> nodePath;
                        auto drawNode = [&](auto&& self, SceneNode& node, std::vector<std::size_t>& path) -> void {
                            ImGui::PushID(path.empty() ? 0 : static_cast<int>(path.back() + 1));
                            const bool leaf = node.children.empty();
                            const ImGuiTreeNodeFlags flags = ImGuiTreeNodeFlags_OpenOnArrow |
                                ImGuiTreeNodeFlags_SpanAvailWidth | (leaf ? ImGuiTreeNodeFlags_Leaf : 0) |
                                (path == selectedNodePath ? ImGuiTreeNodeFlags_Selected : 0);
                            const std::string label = node.name + "  [" + node.type + "]";
                            const bool open = ImGui::TreeNodeEx(label.c_str(), flags);
                            if (ImGui::IsItemClicked()) selectedNodePath = path;
                            if (open) {
                                for (std::size_t i = 0; i < node.children.size(); ++i) {
                                    path.push_back(i);
                                    self(self, node.children[i], path);
                                    path.pop_back();
                                }
                                // TreeNodeEx pushes an ID scope whenever it returns true,
                                // including nodes marked with ImGuiTreeNodeFlags_Leaf.
                                ImGui::TreePop();
                            }
                            ImGui::PopID();
                        };
                        if (sceneError.empty()) drawNode(drawNode, activeScene.root, nodePath);
                        else ImGui::TextDisabled("Create a new scene to replace the invalid or missing main scene.");
                        ImGui::EndDisabled();
                    }
                    ImGui::End();
                }

                placeWindow("Viewport", ImVec2(255, 34), ImVec2(600, 510));
                if (ImGui::Begin("Viewport")) {
                    ImGui::TextWrapped("%s · v%s · %s", metadata.title.c_str(), metadata.version.c_str(), metadata.project_type.c_str());
                    ImGui::SameLine();
                    const ImVec4 healthColor = compilerVerified ? ImVec4(.30f, .88f, .46f, 1.f)
                        : (hasConfiguredRoot ? ImVec4(1.f, .68f, .24f, 1.f) : ImVec4(.88f, .40f, .34f, 1.f));
                    ImGui::TextColored(healthColor, "%s: %s", profile.platform.c_str(), compilerVerified ? "Compiler verified" : (hasConfiguredRoot ? "SDK set · verify compiler" : "SDK not configured"));
                    ImGui::SameLine();
                    ImGui::BeginDisabled(taskBusy);
                    if (ImGui::BeginCombo("Target SDK", profile.platform.c_str())) {
                        for (const auto* id : editor_targets()) {
                            auto candidate = profile.platform == id ? profile : workspace.load(id);
                            const char* statusText = candidate.platform == "linux" ? "native" :
                                (candidate.detected ? "SDK detected" : "SDK unavailable");
                            const std::string label = std::string(id) + " · " + statusText;
                            ImGui::PushStyleColor(ImGuiCol_Text, candidate.platform == "linux" || candidate.detected
                                ? ImVec4(.55f, .90f, .60f, 1.f) : ImVec4(.78f, .65f, .58f, 1.f));
                            if (ImGui::Selectable(label.c_str(), profile.platform == id) && profile.platform != id) {
                                profile = std::move(candidate);
                                verifiedProfile.clear();
                            }
                            ImGui::PopStyleColor();
                            if (ImGui::IsItemHovered()) ImGui::SetTooltip("Previously compile/link verified target; local status: %s", candidate.discovery_status.c_str());
                        }
                        ImGui::EndCombo();
                    }
                    ImGui::EndDisabled();
                    ImGui::SameLine();
                    if (engineInstalled) ImGui::TextColored(ImVec4(.48f, .88f, .56f, 1.f), "Engine installed");
                    else {
                        ImGui::BeginDisabled(taskBusy);
                        if (ImGui::Button("Build Engine")) launch("engine-build");
                        ImGui::EndDisabled();
                    }
                    ImGui::Separator();
                    if (taskBusy) {
                        ImGui::TextColored(ImVec4(1.f, .72f, .30f, 1.f), "Working: %s", runningAction.c_str());
                        ImGui::SameLine();
                        ImGui::TextDisabled("Use Output below for progress and diagnostics.");
                    }
                    ImGui::BeginDisabled(taskBusy || !projectLoaded || !engineInstalled);
                    if (ImGui::Button("Build Project")) launch("build");
                    if (profile.platform == "linux") {
                        ImGui::SameLine();
                        if (ImGui::Button("Build & Run")) launch("run");
                    }
                    ImGui::SameLine();
                    if (ImGui::Button("Build & Export…")) {
                        exportTarget = profile.platform;
                        showBuildExportPopup = true;
                    }
                    ImGui::EndDisabled();
                    if (profile.platform != "linux") ImGui::TextDisabled("Console builds are exported for launch on the target device.");
                    ImGui::Separator();
                    ImGui::BeginChild("scene-preview", ImVec2(0, 0), true);
                    ImGui::TextDisabled("Scene 2D · click a control to inspect it · preview 640 × 360");
                    const ImVec2 available = ImGui::GetContentRegionAvail();
                    const float scale = std::min(available.x / 640.0f, std::max(1.0f, available.y - 12.0f) / 360.0f);
                    const ImVec2 canvasSize(640.0f * scale, 360.0f * scale);
                    const float left = std::max(0.0f, (available.x - canvasSize.x) * 0.5f);
                    ImGui::SetCursorPosX(ImGui::GetCursorPosX() + left);
                    const ImVec2 canvasMin = ImGui::GetCursorScreenPos();
                    ImGui::InvisibleButton("scene-canvas", canvasSize);
                    const bool canvasClicked = ImGui::IsItemClicked();
                    const bool canvasHovered = ImGui::IsItemHovered();
                    ImDrawList* canvas = ImGui::GetWindowDrawList();
                    const ImVec2 canvasMax(canvasMin.x + canvasSize.x, canvasMin.y + canvasSize.y);
                    canvas->AddRectFilled(canvasMin, canvasMax, IM_COL32(20, 23, 28, 255), 4.0f);
                    canvas->PushClipRect(canvasMin, canvasMax, true);
                    for (int x = 0; x <= 640; x += 32)
                        canvas->AddLine(ImVec2(canvasMin.x + x * scale, canvasMin.y), ImVec2(canvasMin.x + x * scale, canvasMax.y), IM_COL32(45, 49, 56, 125));
                    for (int y = 0; y <= 360; y += 32)
                        canvas->AddLine(ImVec2(canvasMin.x, canvasMin.y + y * scale), ImVec2(canvasMax.x, canvasMin.y + y * scale), IM_COL32(45, 49, 56, 125));
                    std::vector<std::size_t> clickedPath;
                    if (projectLoaded && sceneError.empty())
                        proteus::gui::draw_scene_preview(activeScene, selectedNodePath, canvasMin, scale, canvas, clickedPath);
                    else
                        canvas->AddText(ImVec2(canvasMin.x + 16, canvasMin.y + 16), IM_COL32(190, 195, 204, 255), "Open or create a scene to start building UI.");
                    canvas->PopClipRect();
                    if (canvasClicked && !clickedPath.empty()) selectedNodePath = std::move(clickedPath);
                    if (canvasHovered && ImGui::IsMouseDown(ImGuiMouseButton_Left) &&
                        ImGui::IsMouseDragging(ImGuiMouseButton_Left, 3.0f) && !selectedNodePath.empty()) {
                        if (!viewportDragging) {
                            viewportDragPath = selectedNodePath;
                            if (auto* selected = scene_node_at(activeScene, viewportDragPath))
                                viewportDragOrigin = proteus::gui::scene_vec2(*selected, "position", ImVec2(0, 0));
                            viewportDragging = true;
                            viewportDragMoved = false;
                        }
                        if (auto* selected = scene_node_at(activeScene, viewportDragPath)) {
                            const ImVec2 delta = ImGui::GetMouseDragDelta(ImGuiMouseButton_Left, 3.0f);
                            const float safeScale = std::max(scale, 0.001f);
                            const float x = viewportDragOrigin.x + delta.x / safeScale;
                            const float y = viewportDragOrigin.y + delta.y / safeScale;
                            char position[96];
                            std::snprintf(position, sizeof(position), "%.3f,%.3f", x, y);
                            selected->properties["position"] = position;
                            viewportDragMoved = true;
                        }
                    }
                    if (viewportDragging && ImGui::IsMouseReleased(ImGuiMouseButton_Left)) {
                        if (viewportDragMoved) markSceneChanged();
                        viewportDragging = false;
                        viewportDragMoved = false;
                        viewportDragPath.clear();
                    }
                    if (canvasHovered) ImGui::SetTooltip("Click a control to inspect it. Drag a selected control to reposition it.");
                    ImGui::TextDisabled("2D control preview · drag to move · 3D mesh and lighting view in progress.");
                    ImGui::EndChild();
                }
                ImGui::End();

                placeWindow("Node Inspector", ImVec2(865, 34), ImVec2(230, 510));
                if (showInspector) {
                    if (ImGui::Begin("Node Inspector", &showInspector)) {
                        auto* node = scene_node_at(activeScene, selectedNodePath);
                        if (node) {
                            ImGui::TextUnformatted("Node Properties");
                            ImGui::BeginDisabled(selectedNodePath.empty());
                            auto moveSelectedNode = [&](SceneNodeMove operation) {
                                const std::string oldReference = scene_node_reference(activeScene, selectedNodePath);
                                if (!move_scene_node(activeScene, selectedNodePath, operation)) return false;
                                markSceneChanged();
                                return true;
                            };
                            if (ImGui::SmallButton("Up")) moveSelectedNode(SceneNodeMove::Up);
                            ImGui::SameLine();
                            if (ImGui::SmallButton("Down")) moveSelectedNode(SceneNodeMove::Down);
                            ImGui::SameLine();
                            if (ImGui::SmallButton("Indent")) moveSelectedNode(SceneNodeMove::IntoPreviousSibling);
                            ImGui::SameLine();
                            if (ImGui::SmallButton("Outdent")) moveSelectedNode(SceneNodeMove::OutToGrandparent);
                            ImGui::EndDisabled();
                            node = scene_node_at(activeScene, selectedNodePath);
                            const std::string oldNodeReference = scene_node_reference(activeScene, selectedNodePath);
                            if (edit("Name", node->name)) {
                                rewrite_scene_node_path_prefix(activeScene, oldNodeReference,
                                    scene_node_reference(activeScene, selectedNodePath));
                                markSceneChanged();
                            }
                            const bool rootNode = selectedNodePath.empty();
                            const char* rootTypes[] = {"Node", "Node2D", "Node3D", "Control"};
            const char* childTypes[] = {"Node", "Node2D", "Node3D", "Control", "Panel", "TabContainer", "ScrollBox", "TextureRect", "MeshInstance3D", "AudioStreamPlayer", "VideoStreamPlayer", "Label", "Button", "CheckBox", "LineEdit", "Camera3D", "DirectionalLight3D", "WiiUGamePadViewport"};
                            const char* preview = node->type.c_str();
                            if (ImGui::BeginCombo("Type", preview)) {
                                const auto count = rootNode ? 4 : static_cast<int>(std::size(childTypes));
                                for (int i = 0; i < count; ++i) {
                                    const char* type = rootNode ? rootTypes[i] : childTypes[i];
                                    if (ImGui::Selectable(type, node->type == type)) {
                                        node->type = type;
                                        markSceneChanged();
                                    }
                                }
                                ImGui::EndCombo();
                            }
                            auto editSceneProperty = [&](const char* label, const char* key) {
                                std::string& value = node->properties[key];
                                if (edit(label, value)) markSceneChanged();
                            };
                            auto editSceneFlag = [&](const char* label, const char* key) {
                                const auto found = node->properties.find(key);
                                const bool defaultValue = std::string(key) == "visible" ||
                                    std::string(key) == "enabled" ||
                                    std::string(key) == "editable" ||
                                    std::string(key) == "vertical_scrolling" ||
                                    std::string(key) == "show_scrollbar";
                                bool value = found == node->properties.end()
                                    ? defaultValue : found->second == "true";
                                if (ImGui::Checkbox(label, &value)) {
                                    node->properties[key] = value ? "true" : "false";
                                    markSceneChanged();
                                }
                            };
                            editSceneFlag("Visible", "visible");
                            if (node->type == "Control" || node->type == "Panel" ||
                                node->type == "TabContainer" || node->type == "ScrollBox" ||
                                node->type == "TextureRect" || node->type == "Button" ||
                                node->type == "CheckBox" || node->type == "LineEdit" ||
                                node->type == "WiiUGamePadViewport")
                                editSceneFlag("Enabled", "enabled");
                            auto editSceneFloat = [&](const char* label, const char* key, float fallback) {
                                float value = fallback;
                                const auto found = node->properties.find(key);
                                if (found != node->properties.end())
                                    std::sscanf(found->second.c_str(), "%f", &value);
                                if (ImGui::InputFloat(label, &value, 1.0f, 10.0f, "%.3f")) {
                                    char serialized[64];
                                    std::snprintf(serialized, sizeof(serialized), "%.6g", value);
                                    node->properties[key] = serialized;
                                    markSceneChanged();
                                }
                            };
                            auto editSceneFloatRange = [&](const char* label, const char* key,
                                                           float fallback, float minimum,
                                                           float maximum) {
                                float value = fallback;
                                const auto found = node->properties.find(key);
                                if (found != node->properties.end())
                                    std::sscanf(found->second.c_str(), "%f", &value);
                                if (ImGui::InputFloat(label, &value, 0.1f, 1.0f, "%.3f")) {
                                    value = std::clamp(value, minimum, maximum);
                                    char serialized[64];
                                    std::snprintf(serialized, sizeof(serialized), "%.6g", value);
                                    node->properties[key] = serialized;
                                    markSceneChanged();
                                }
                            };
                            auto editSceneBitfield = [&](const char* label, const char* key,
                                                         int fallback, int minimum) {
                                int value = fallback;
                                const auto found = node->properties.find(key);
                                if (found != node->properties.end())
                                    std::sscanf(found->second.c_str(), "%d", &value);
                                if (ImGui::InputInt(label, &value)) {
                                    value = std::clamp(value, minimum, 65535);
                                    char serialized[16];
                                    std::snprintf(serialized, sizeof(serialized), "%d", value);
                                    node->properties[key] = serialized;
                                    markSceneChanged();
                                }
                            };
                            if (node->type == "Control" || node->type == "Panel" || node->type == "TabContainer" || node->type == "ScrollBox" || node->type == "TextureRect" || node->type == "Button" || node->type == "CheckBox" || node->type == "LineEdit" || node->type == "Label" || node->type == "WiiUGamePadViewport") {
                                if (edit_vec2("Position (x, y)", node->properties["position"])) markSceneChanged();
                                if (edit_vec2("Size (width, height)", node->properties["size"])) markSceneChanged();
                                if (ImGui::TreeNode("Anchors and offsets")) {
                                    if (edit_vec4("Anchors (L,T,R,B)", node->properties["anchors"])) markSceneChanged();
                                    if (edit_vec4("Offsets (L,T,R,B)", node->properties["offsets"])) markSceneChanged();
                                    if (edit_vec2("Custom minimum size", node->properties["custom_minimum_size"])) markSceneChanged();
                                    ImGui::TextDisabled("Anchors are normalized to the parent control; offsets use pixels.");
                                    ImGui::TreePop();
                                }
                            }
                            if (node->type == "TabContainer") {
                                editSceneBitfield("Current tab", "current_tab", 0, 0);
                                editSceneFloatRange("Tab bar height", "tab_bar_height", 28.0f, 0.0f, 256.0f);
                                ImGui::TextDisabled("Each direct child is a page; click a tab in the viewport to switch pages.");
                            }
                            if (node->type == "ScrollBox") {
                                editSceneFlag("Vertical scrolling", "vertical_scrolling");
                                editSceneFlag("Horizontal scrolling", "horizontal_scrolling");
                                editSceneFlag("Show scrollbars", "show_scrollbar");
                                editSceneFloatRange("Wheel step", "wheel_step", 42.0f, 1.0f, 1000.0f);
                                ImGui::TextDisabled("ScrollBox clips its children and creates scrollbars when content exceeds its viewport.");
                            }
                            if (node->type == "Node2D") {
                                if (edit_vec2("Position", node->properties["position"])) markSceneChanged();
                                if (edit_vec2("Scale", node->properties["scale"])) markSceneChanged();
                                editSceneFloat("Rotation (radians)", "rotation", 0.0f);
                                auto& shape = node->properties["physics2d_shape"];
                                const char* shape_names[] = {"None", "Box"};
                                const char* shape_values[] = {"", "box"};
                                int shape_index = shape == "box" ? 1 : 0;
                                if (ImGui::Combo("2D physics collider", &shape_index,
                                                 shape_names, 2)) {
                                    shape = shape_values[shape_index];
                                    if (shape_index != 0 && node->properties["physics2d_dimensions"].empty())
                                        node->properties["physics2d_dimensions"] = "0.5,0.5";
                                    if (shape_index != 0 && node->properties["physics2d_density"].empty())
                                        node->properties["physics2d_density"] = "1";
                                    markSceneChanged();
                                }
                                if (shape_index != 0) {
                                    auto& dimensions = node->properties["physics2d_dimensions"];
                                    if (dimensions.empty()) dimensions = "0.5,0.5";
                                    if (edit_vec2("Box half extents", dimensions)) markSceneChanged();
                                    editSceneFloatRange("Density", "physics2d_density", 1.0f,
                                        0.001f, 1000000.0f);
                                    if (node->properties["physics2d_dynamic"].empty())
                                        node->properties["physics2d_dynamic"] = "true";
                                    editSceneFlag("Dynamic body", "physics2d_dynamic");
                                    bool enabled = node->properties["physics2d_enabled"] != "false";
                                    if (ImGui::Checkbox("2D physics enabled", &enabled)) {
                                        node->properties["physics2d_enabled"] = enabled ? "true" : "false";
                                        markSceneChanged();
                                    }
                                    ImGui::TextDisabled("Box2D scene physics requires the optional Box2D Engine build; transforms must have unit scale.");
                                }
                            }
                            if (node->type == "Node3D" || node->type == "MeshInstance3D" ||
                                node->type == "Camera3D" || node->type == "DirectionalLight3D") {
                                if (edit_vec3("Position", node->properties["position"])) markSceneChanged();
                                if (edit_vec3("Scale", node->properties["scale"])) markSceneChanged();
                                if (edit_vec4("Rotation quaternion (x,y,z,w)", node->properties["rotation_quaternion"])) markSceneChanged();
                                ImGui::TextDisabled("Rotation is stored as a quaternion; the default is identity.");
                            }
                            if (node->type == "Node3D" || node->type == "MeshInstance3D") {
                                auto& physicsShape = node->properties["physics_shape"];
                                const char* physicsShapes[] = {"None", "Box", "Sphere", "Capsule"};
                                const char* physicsValues[] = {"", "box", "sphere", "capsule"};
                                int physicsShapeIndex = 0;
                                for (int i = 1; i < 4; ++i)
                                    if (physicsShape == physicsValues[i]) physicsShapeIndex = i;
                                if (ImGui::Combo("Physics collider", &physicsShapeIndex, physicsShapes, 4)) {
                                    physicsShape = physicsValues[physicsShapeIndex];
                                    if (physicsShapeIndex == 0) {
                                        for (const char* key : {"physics_joint_type",
                                                "physics_joint_body", "physics_joint_pivot_a",
                                                "physics_joint_pivot_b", "physics_joint_axis_a",
                                                "physics_joint_axis_b", "physics_joint_enabled"})
                                            node->properties.erase(key);
                                    }
                                    if (physicsShapeIndex != 0 && node->properties["physics_dimensions"].empty())
                                        node->properties["physics_dimensions"] = "0.5,0.5,0.5";
                                    if (physicsShapeIndex != 0 && node->properties["physics_mass"].empty())
                                        node->properties["physics_mass"] = "1";
                                    if (physicsShapeIndex != 0 && node->properties["physics_friction"].empty())
                                        node->properties["physics_friction"] = "0.5";
                                    if (physicsShapeIndex != 0 && node->properties["physics_restitution"].empty())
                                        node->properties["physics_restitution"] = "0";
                                    if (physicsShapeIndex != 0 && node->properties["physics_collision_layer"].empty())
                                        node->properties["physics_collision_layer"] = "1";
                                    if (physicsShapeIndex != 0 && node->properties["physics_collision_mask"].empty())
                                        node->properties["physics_collision_mask"] = "65535";
                                    markSceneChanged();
                                }
                                if (physicsShapeIndex != 0) {
                                    auto& dimensions = node->properties["physics_dimensions"];
                                    if (dimensions.empty()) dimensions = "0.5,0.5,0.5";
                                    if (edit_vec3("Collider dimensions", dimensions)) markSceneChanged();
                                    editSceneFloatRange("Mass (0 = static)", "physics_mass",
                                        1.0f, 0.0f, 10000000.0f);
                                    editSceneFloatRange("Friction", "physics_friction",
                                        0.5f, 0.0f, 10000.0f);
                                    editSceneFloatRange("Restitution (0–1)",
                                        "physics_restitution", 0.0f, 0.0f, 1.0f);
                                    editSceneBitfield("Collision layer (bitfield)",
                                        "physics_collision_layer", 1, 1);
                                    editSceneBitfield("Collision mask (bitfield)",
                                        "physics_collision_mask", 65535, 0);
                                    bool physicsEnabled = node->properties["physics_enabled"] != "false";
                                    if (ImGui::Checkbox("Physics enabled", &physicsEnabled)) {
                                        node->properties["physics_enabled"] = physicsEnabled ? "true" : "false";
                                        markSceneChanged();
                                    }
                                    ImGui::TextDisabled("Box uses half extents; sphere uses X radius; capsule uses X radius and Y cylinder height. Collision uses Bullet's reciprocal group/mask filtering. Requires a Bullet-enabled runtime.");

                                    auto& jointType = node->properties["physics_joint_type"];
                                    const char* jointModes[] = {"None", "Hinge"};
                                    int jointMode = jointType == "hinge" ? 1 : 0;
                                    if (ImGui::Combo("3D joint", &jointMode, jointModes, 2)) {
                                        if (jointMode == 0) {
                                            for (const char* key : {"physics_joint_type",
                                                    "physics_joint_body", "physics_joint_pivot_a",
                                                    "physics_joint_pivot_b", "physics_joint_axis_a",
                                                    "physics_joint_axis_b", "physics_joint_enabled"})
                                                node->properties.erase(key);
                                        } else {
                                            node->properties["physics_joint_type"] = "hinge";
                                            node->properties.try_emplace("physics_joint_pivot_a", "0,0,0");
                                            node->properties.try_emplace("physics_joint_pivot_b", "0,0,0");
                                            node->properties.try_emplace("physics_joint_axis_a", "0,0,1");
                                            node->properties.try_emplace("physics_joint_axis_b", "0,0,1");
                                            node->properties.try_emplace("physics_joint_enabled", "true");
                                        }
                                        markSceneChanged();
                                    }
                                    if (jointMode == 1) {
                                        std::vector<SceneNode*> bodyCandidates;
                                        auto collectBodies = [&](auto&& self, SceneNode& candidate) -> void {
                                            const bool spatial = candidate.type == "Node3D" ||
                                                candidate.type == "MeshInstance3D" ||
                                                candidate.type == "Camera3D" ||
                                                candidate.type == "DirectionalLight3D";
                                            const auto shape = candidate.properties.find("physics_shape");
                                            if (&candidate != node && spatial && !candidate.id.empty() &&
                                                shape != candidate.properties.end() && !shape->second.empty())
                                                bodyCandidates.push_back(&candidate);
                                            for (auto& child : candidate.children) self(self, child);
                                        };
                                        collectBodies(collectBodies, activeScene.root);
                                        auto& targetId = node->properties["physics_joint_body"];
                                        std::string targetLabel = "Select a body";
                                        for (const auto* candidate : bodyCandidates)
                                            if (candidate->id == targetId)
                                                targetLabel = candidate->name + " [" + candidate->id.substr(0, 8) + "]";
                                        if (ImGui::BeginCombo("Hinge body B", targetLabel.c_str())) {
                                            for (const auto* candidate : bodyCandidates) {
                                                const std::string label = candidate->name + " [" + candidate->id.substr(0, 8) + "]";
                                                if (ImGui::Selectable(label.c_str(), candidate->id == targetId)) {
                                                    targetId = candidate->id;
                                                    markSceneChanged();
                                                }
                                            }
                                            ImGui::EndCombo();
                                        }
                                        if (edit_vec3("Pivot A (local)", node->properties["physics_joint_pivot_a"])) markSceneChanged();
                                        if (edit_vec3("Pivot B (local)", node->properties["physics_joint_pivot_b"])) markSceneChanged();
                                        if (edit_vec3("Axis A (local)", node->properties["physics_joint_axis_a"])) markSceneChanged();
                                        if (edit_vec3("Axis B (local)", node->properties["physics_joint_axis_b"])) markSceneChanged();
                                        editSceneFlag("Hinge enabled", "physics_joint_enabled");
                                        ImGui::TextDisabled("Body A is this node. Local pivots and axes are resolved by the optional Bullet scene driver.");
                                    }
                                }
                            }
                            if (node->type == "Camera3D") {
                                auto& projection = node->properties["projection"];
                                if (projection.empty()) projection = "perspective";
                                const char* projectionModes[] = {"perspective", "orthographic"};
                                int projectionMode = projection == "orthographic" ? 1 : 0;
                                if (ImGui::Combo("Projection", &projectionMode,
                                        projectionModes, 2)) {
                                    projection = projectionModes[projectionMode];
                                    markSceneChanged();
                                }
                                if (projectionMode == 0)
                                    editSceneFloat("Field of view (degrees)",
                                        "field_of_view_degrees", 75.0f);
                                else
                                    editSceneFloat("Orthographic size", "orthographic_size", 10.0f);
                                editSceneFloat("Near plane", "near_plane", 0.05f);
                                editSceneFloat("Far plane", "far_plane", 4000.0f);
                                ImGui::TextDisabled("Camera looks along local -Z. First visible Camera3D drives scene rendering.");
                            }
                            if (node->type == "DirectionalLight3D") {
                                auto& color = node->properties["color"];
                                if (color.empty()) color = "1,1,1,1";
                                if (edit_vec4("Light color (r,g,b,a)", color)) markSceneChanged();
                                editSceneFloat("Energy", "energy", 1.0f);
                                ImGui::TextDisabled("Diffuse light points along local -Z; static glTF meshes use vertex normals and a small ambient floor.");
                            }
                            if (node->type == "WiiUGamePadViewport") {
                                ImGui::TextDisabled("Wii U only: this subtree is omitted from non-Wii U exports.");
                                ImGui::TextDisabled("Runtime DRC rendering and GamePad audio routing are not implemented yet.");
                            }
                            if (node->type == "TextureRect") {
                                editSceneProperty("Texture resource", "texture");
                                ImGui::SameLine();
                                if (ImGui::Button("Choose image…")) {
                                    browseTarget = &node->properties["texture"];
                                    browseStoreProjectRelative = true;
                                    folder = false;
                                    const auto current = projectRoot / node->properties["texture"];
                                    browse = fs::is_directory(current.parent_path()) ? current.parent_path().string() : (projectRoot / "assets").string();
                                    browsePopupRequested = true;
                                    browsePopupOpen = true;
                                }
                                const char* aspectModes[] = {"Ignore aspect", "Keep aspect", "Keep aspect centered", "Keep aspect covered"};
                                int aspectMode = 0;
                                const auto& aspect = node->properties["aspect_mode"];
                                if (aspect == "keep") aspectMode = 1;
                                else if (aspect == "centered") aspectMode = 2;
                                else if (aspect == "covered") aspectMode = 3;
                                if (ImGui::Combo("Stretch mode", &aspectMode, aspectModes, 4)) {
                                    node->properties["aspect_mode"] = aspectMode == 1 ? "keep" : aspectMode == 2 ? "centered" : aspectMode == 3 ? "covered" : "ignore";
                                    markSceneChanged();
                                }
                                const char* filters[] = {"Linear", "Nearest"};
                                int filter = node->properties["filter"] == "nearest" ? 1 : 0;
                                if (ImGui::Combo("Texture filter", &filter, filters, 2)) {
                                    node->properties["filter"] = filter == 1 ? "nearest" : "linear";
                                    markSceneChanged();
                                }
                                ImGui::TextDisabled("Image resources are project-relative and loaded by the Engine image module.");
                            }
                            if (node->type == "MeshInstance3D") {
                                editSceneProperty("Mesh resource", "mesh");
                                ImGui::SameLine();
                                if (ImGui::Button("Choose mesh…")) {
                                    browseTarget = &node->properties["mesh"];
                                    browseStoreProjectRelative = true;
                                    folder = false;
                                    const auto current = projectRoot / node->properties["mesh"];
                                    browse = fs::is_directory(current.parent_path()) ? current.parent_path().string() : (projectRoot / "assets").string();
                                    browsePopupRequested = true;
                                    browsePopupOpen = true;
                                }
                                ImGui::TextDisabled("Mesh resources accept supported glTF/GLB models.");
                            }
                            if (node->type == "AudioStreamPlayer") {
                                editSceneProperty("Audio path", "stream");
                                editSceneFlag("Autoplay", "autoplay");
                                editSceneFlag("Looping", "looping");
                                const char* outputLabels[] = {"Main output", "Controller speaker", "Wii Remote speaker", "Wii U GamePad speakers"};
                                const char* outputValues[] = {"main", "controller", "wiimote", "wiiu_gamepad"};
                                int output = 0;
                                for (int i = 1; i < 4; ++i)
                                    if (node->properties["output_route"] == outputValues[i]) output = i;
                                if (ImGui::Combo("Output route", &output, outputLabels, 4)) {
                                    node->properties["output_route"] = outputValues[output];
                                    markSceneChanged();
                                }
                                if (output == 1) editSceneProperty("Controller device ID", "output_device_id");
                                if (output != 0) ImGui::TextDisabled("Route metadata only; no controller-speaker audio backend is available yet.");
                            }
                            if (node->type == "VideoStreamPlayer") {
                                editSceneProperty("Video path", "stream");
                                editSceneFlag("Autoplay", "autoplay");
                            }
                            if (node->type == "Button" || node->type == "CheckBox")
                                editSceneProperty(node->type == "CheckBox" ? "CheckBox text" : "Button text", "text");
                            if (node->type == "CheckBox") editSceneFlag("Checked", "checked");
                            if (node->type == "LineEdit") {
                                editSceneProperty("Initial text", "text");
                                editSceneProperty("Placeholder", "placeholder");
                                editSceneProperty("Maximum characters (0 = unlimited)", "max_length");
                                editSceneFlag("Editable", "editable");
                                ImGui::TextDisabled("Runtime text entry uses SDL text input; controller keyboards are platform-specific.");
                            }
                            if (node->type == "Label") {
                                editSceneProperty("Text", "text");
                                editSceneFlag("Wrap text", "autowrap");
                            }
                            if (node->type == "Button" || node->type == "CheckBox" || node->type == "LineEdit" || node->type == "TabContainer" || node->type == "ScrollBox") {
                                if (ImGui::TreeNode("Signals")) {
                                    const std::string sourceReference =
                                        scene_node_reference(activeScene, selectedNodePath);
                                    std::vector<const char*> signalChoices;
                                    if (node->type == "Button") signalChoices = {"pressed"};
                                    else if (node->type == "CheckBox") signalChoices = {"pressed", "toggled"};
                                    else if (node->type == "LineEdit") signalChoices = {"text_changed", "text_submitted"};
                                    else if (node->type == "TabContainer") signalChoices = {"tab_changed"};
                                    else if (node->type == "ScrollBox") signalChoices = {"scrolled"};
                                    if (std::find_if(signalChoices.begin(), signalChoices.end(), [&](const char* choice) {
                                            return newConnectionSignal == choice;
                                        }) == signalChoices.end())
                                        newConnectionSignal = signalChoices.front();
                                    if (signalChoices.size() == 1) {
                                        ImGui::Text("Signal: %s", signalChoices.front());
                                    } else if (ImGui::BeginCombo("Signal", newConnectionSignal.c_str())) {
                                        for (const char* choice : signalChoices) {
                                            if (ImGui::Selectable(choice, newConnectionSignal == choice))
                                                newConnectionSignal = choice;
                                        }
                                        ImGui::EndCombo();
                                    }

                                    std::vector<SceneNodeChoice> choices;
                                    collect_scene_node_choices(activeScene.root, "", choices);
                                    const auto selectedTarget = std::find_if(choices.begin(), choices.end(),
                                        [&](const SceneNodeChoice& choice) {
                                            return choice.reference == newConnectionTargetPath;
                                        });
                                    if (selectedTarget == choices.end()) newConnectionTargetPath = ".";
                                    const auto targetChoice = std::find_if(choices.begin(), choices.end(),
                                        [&](const SceneNodeChoice& choice) {
                                            return choice.reference == newConnectionTargetPath;
                                        });
                                    const std::string targetLabel = targetChoice == choices.end()
                                        ? "Choose target node" : targetChoice->label + "  (" + targetChoice->reference + ")";
                                    if (ImGui::BeginCombo("Target node", targetLabel.c_str())) {
                                        for (const auto& choice : choices) {
                                            const std::string label = choice.label + "  (" + choice.reference + ")";
                                            if (ImGui::Selectable(label.c_str(),
                                                    choice.reference == newConnectionTargetPath))
                                                newConnectionTargetPath = choice.reference;
                                        }
                                        ImGui::EndCombo();
                                    }
                                    const std::string defaultMethod = default_connection_method(
                                        node->name, newConnectionSignal);
                                    if (ImGui::Button("Connect signal", ImVec2(-1, 0))) {
                                        const auto duplicate = std::find_if(activeScene.connections.begin(),
                                            activeScene.connections.end(), [&](const SceneSignalConnection& item) {
                                                return item.source_path == sourceReference &&
                                                    item.signal == newConnectionSignal &&
                                                    item.target_path == newConnectionTargetPath &&
                                                    item.method == defaultMethod;
                                            });
                                        if (duplicate != activeScene.connections.end()) {
                                            status = "That signal connection already exists";
                                        } else {
                                            activeScene.connections.push_back({sourceReference,
                                                newConnectionSignal, newConnectionTargetPath, defaultMethod});
                                            markSceneChanged();
                                        }
                                    }
                                    ImGui::TextDisabled("Connections call an explicitly bound C++ method at runtime.");

                                    bool removeConnection = false;
                                    std::size_t connectionIndex = 0;
                                    for (auto& connection : activeScene.connections) {
                                        if (connection.source_path == sourceReference) {
                                            ImGui::PushID(static_cast<int>(connectionIndex));
                                            ImGui::Separator();
                                            ImGui::Text("%s → %s", connection.signal.c_str(),
                                                connection.target_path.c_str());
                                            std::string previousMethod = connection.method;
                                            if (edit("Method", connection.method)) {
                                                bool valid = !connection.method.empty();
                                                for (std::size_t i = 0; valid && i < connection.method.size(); ++i) {
                                                    const auto value = static_cast<unsigned char>(connection.method[i]);
                                                    valid = std::isalpha(value) || value == '_' ||
                                                        (i > 0 && std::isdigit(value));
                                                }
                                                if (!valid) {
                                                    connection.method = std::move(previousMethod);
                                                    status = "Method must be a valid C++ identifier";
                                                } else {
                                                    markSceneChanged();
                                                }
                                            }
                                            if (ImGui::SmallButton("Remove connection")) removeConnection = true;
                                            ImGui::PopID();
                                            if (removeConnection) break;
                                        }
                                        ++connectionIndex;
                                    }
                                    if (removeConnection && connectionIndex < activeScene.connections.size()) {
                                        activeScene.connections.erase(activeScene.connections.begin() +
                                            static_cast<std::ptrdiff_t>(connectionIndex));
                                        markSceneChanged();
                                    }
                                    ImGui::TreePop();
                                }
                            }
                            if (ImGui::Button("Remove Node", ImVec2(-1, 0))) {
                                if (selectedNodePath.empty()) status = "The scene root cannot be removed";
                                else {
                                    const std::string removedReference =
                                        scene_node_reference(activeScene, selectedNodePath);
                                    auto parentPath = selectedNodePath;
                                    const auto childIndex = parentPath.back();
                                    parentPath.pop_back();
                                    if (auto* parent = scene_node_at(activeScene, parentPath); parent && childIndex < parent->children.size()) {
                                        parent->children.erase(parent->children.begin() + static_cast<std::ptrdiff_t>(childIndex));
                                        const auto underRemoved = [&](const std::string& reference) {
                                            return reference == removedReference ||
                                                (reference.size() > removedReference.size() &&
                                                 reference.compare(0, removedReference.size(), removedReference) == 0 &&
                                                 reference[removedReference.size()] == '/');
                                        };
                                        activeScene.connections.erase(std::remove_if(
                                            activeScene.connections.begin(), activeScene.connections.end(),
                                            [&](const SceneSignalConnection& connection) {
                                                return underRemoved(connection.source_path) ||
                                                    underRemoved(connection.target_path);
                                            }), activeScene.connections.end());
                                        selectedNodePath = std::move(parentPath);
                                        markSceneChanged();
                                    }
                                }
                            }
                        } else {
                            ImGui::TextDisabled("No scene node selected");
                        }
                        ImGui::Separator();
                        ImGui::TextWrapped("Project: %s", metadata.title.c_str());
                        if (!selectedFile.empty()) ImGui::TextWrapped("Selected: %s", selectedFile.c_str());
                        if (ImGui::Button("Project Settings…")) showProjectSettings = true;
                    }
                    ImGui::End();
                }

                placeWindow("Output", ImVec2(255, 555), ImVec2(600, 180));
                if (showOutput) {
                    if (ImGui::Begin("Output", &showOutput)) {
                        ImGui::TextUnformatted(showDebug ? "Debug options and output" : "Build output");
                        ImGui::SameLine();
                        ImGui::TextDisabled("%s · %s", status.c_str(), profile.platform.c_str());
                        ImGui::Separator();
                        ImGui::BeginChild("editor-output-log", ImVec2(0, 0), false, ImGuiWindowFlags_HorizontalScrollbar);
                        std::lock_guard<std::mutex> lock(logMutex);
                        ImGui::TextUnformatted(showDebug ? debugLog.c_str() : log.c_str());
                        if (ImGui::GetScrollY() >= ImGui::GetScrollMaxY() - 20) ImGui::SetScrollHereY(1.f);
                        ImGui::EndChild();
                    }
                    ImGui::End();
                }

                if (showProjectSettings) {
                    ImGui::SetNextWindowSize(ImVec2(560, 430), ImGuiCond_FirstUseEver);
                    if (ImGui::Begin("Project Settings", &showProjectSettings)) {
                        edit("Title", metadata.title);
                        edit("Description", metadata.description, true);
                        edit("Version", metadata.version);
                        edit("Author", metadata.author);
                        edit("Console application ID (9 uppercase letters/digits)", metadata.application_id);
                        edit("License", metadata.license);
                        if (ImGui::BeginCombo("Project Type", metadata.project_type.c_str())) {
                            for (const char* type : {"game", "application", "library"})
                                if (ImGui::Selectable(type, metadata.project_type == type)) metadata.project_type = type;
                            ImGui::EndCombo();
                        }
                        if (ImGui::Button("Save Settings")) {
                            try { save_project_metadata(projectRoot, metadata); status = "Project settings saved"; showProjectSettings = false; }
                            catch (const std::exception& error) { projectError = error.what(); status = error.what(); }
                        }
                        ImGui::SameLine(); if (ImGui::Button("Close")) showProjectSettings = false;
                    }
                    ImGui::End();
                }
                if (showBuildSettings) {
                    ImGui::SetNextWindowSize(ImVec2(600, 500), ImGuiCond_FirstUseEver);
                    if (ImGui::Begin("Build Settings", &showBuildSettings)) {
                        ImGui::TextWrapped("These settings apply to the current editor session. Project-local target profiles and persistence are planned.");
                        if (ImGui::BeginCombo("Configuration", project.config.c_str())) {
                            for (const char* config : {"Debug", "Release", "RelWithDebInfo", "MinSizeRel"})
                                if (ImGui::Selectable(config, project.config == config)) project.config = config;
                            ImGui::EndCombo();
                        }
                        ImGui::InputInt("Parallel jobs", &project.jobs);
                        project.jobs = std::max(1, project.jobs);
                        if (ImGui::Checkbox("Build optional Lua 5.4.9 runtime with Engine", &includeLuaRuntime) && includeLuaRuntime)
                            status = "Lua source will be fetched into the Engine build's _deps directory when Build Engine runs.";
                        ImGui::TextDisabled("Lua support adds the Proteus::proteus-lua target; it does not enable OpenMW script compatibility.");
                        if (ImGui::Checkbox("Build optional Box2D 2.4.1 2D physics adapter", &includeBox2DPhysics) && includeBox2DPhysics)
                            status = "Box2D source will be fetched into the Engine build's _deps directory when Build Engine runs.";
                        ImGui::TextDisabled("Enables the optional Proteus::proteus-physics2d-box2d target.");
                        if (ImGui::Checkbox("Build optional Bullet 2.88 3D physics adapter", &includeBulletPhysics) && includeBulletPhysics)
                            status = "Bullet source will be fetched into the Engine build's _deps directory when Build Engine runs.";
                        ImGui::TextDisabled("Enables the optional Proteus::proteus-physics3d-bullet target.");
                        edit("CMake options (-DNAME=value per line)", project.options, true);
                        ImGui::TextWrapped("Target SDK: %s", profile.platform.c_str());
                        if (ImGui::Button("Close Build Settings")) showBuildSettings = false;
                    }
                    ImGui::End();
                }

            }
        } else {
        ImGui::SetNextWindowPos(ImVec2(0, ImGui::GetFrameHeight()));
        ImGui::SetNextWindowSize(ImVec2(ImGui::GetIO().DisplaySize.x,
            ImGui::GetIO().DisplaySize.y - ImGui::GetFrameHeight()));
        ImGui::Begin("Proteus Workbench", nullptr,
            ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoCollapse);

        auto pathField = [&](const char* label, std::string& value, bool directory) {
            edit(label, value);
            ImGui::SameLine();
            const std::string button = std::string("Browse##") + label;
            if (ImGui::Button(button.c_str())) {
                browseTarget = &value;
                folder = directory;
                const auto path = expand_path(value);
                std::error_code error;
                browse = fs::is_directory(path, error) ? path.string() : workspace.root.string();
                browsePopupRequested = true;
                browsePopupOpen = true;
            }
        };

        const float settingsHeight = ImGui::GetContentRegionAvail().y * .70f;
        ImGui::BeginChild("settings-pane", ImVec2(0, settingsHeight), true);
        ImGui::BeginDisabled(task.valid());
        const ImVec4 healthColor = compilerVerified ? ImVec4(.30f, .88f, .46f, 1.f)
            : (hasConfiguredRoot ? ImVec4(1.f, .68f, .24f, 1.f) : ImVec4(.88f, .40f, .34f, 1.f));
        const char* healthText = compilerVerified ? "Compiler verified" :
            (hasConfiguredRoot ? "SDK set · verify compiler" : "SDK not configured");

        if (ImGui::BeginTabBar("proteus-main-tabs")) {
            const auto mainFlags = [&](const char* tab) {
                return selectMainTabOnce && requestedMainTab == tab
                    ? ImGuiTabItemFlags_SetSelected : ImGuiTabItemFlags_None;
            };
            if (ImGui::BeginTabItem("SDK Manager", nullptr, mainFlags("SDK Manager"))) {
                mainTab = "SDK Manager";
                ImGui::TextUnformatted("SDK Manager");
                ImGui::SameLine();
                ImGui::TextColored(healthColor, "%s", healthText);

        if (ImGui::BeginTabBar("sdk-manager-tabs")) {
            const auto flagsFor = [&](const char* tab) {
                return selectTabOnce && requestedTab == tab ? ImGuiTabItemFlags_SetSelected : ImGuiTabItemFlags_None;
            };
            if (ImGui::BeginTabItem("Select SDK", nullptr, flagsFor("Select SDK"))) {
                selectedTab = "Select SDK";
                static const auto ids = [] {
                    std::vector<std::string> values;
                    for (const auto& item : sdk_catalog()) values.push_back(item.platform);
                    return values;
                }();
                ImGui::BeginDisabled(taskBusy);
                if (ImGui::BeginCombo("Target SDK", profile.platform.c_str())) {
                    for (const auto& id : ids) {
                        auto candidate = workspace.load(id);
                        const std::string key = profile_key(candidate);
                        const bool verified = !key.empty() && key == verifiedProfile;
                        const bool found = candidate.detected || !candidate.sdk.empty() || !candidate.toolchain.empty();
                        const char* marker = verified ? "● verified  " : (found ? "◐ configured  " : "○ unavailable  ");
                        const std::string label = std::string(marker) + id;
                        ImGui::PushStyleColor(ImGuiCol_Text, verified ? ImVec4(.30f, .88f, .46f, 1.f)
                            : (found ? ImVec4(1.f, .68f, .24f, 1.f) : ImVec4(.70f, .71f, .74f, 1.f)));
                        if (ImGui::Selectable(label.c_str(), profile.platform == id)) {
                            profile = std::move(candidate);
                            verifiedProfile.clear();
                        }
                        ImGui::PopStyleColor();
                        if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", candidate.discovery_status.c_str());
                    }
                    ImGui::EndCombo();
                }
                ImGui::EndDisabled();

                const std::string oldSdk = profile.sdk;
                pathField("SDK root", profile.sdk, true);
                if (oldSdk != profile.sdk) { profile.toolchain.clear(); verifiedProfile.clear(); }
                pathField("Vendor CMake toolchain", profile.toolchain, false);
                if (ImGui::IsItemDeactivatedAfterEdit()) verifiedProfile.clear();
                edit("SDK environment overrides (NAME=value per line)", profile.environment, true);
                if (ImGui::Button("Detect SDK")) {
                    try {
                        profile = workspace.discover(profile);
                        verifiedProfile.clear();
                        append("SDK status: " + profile.discovery_status + "\nToolchain: " + profile.toolchain + "\n");
                    } catch (const std::exception& error) { append(std::string(error.what()) + "\n"); }
                }
                ImGui::SameLine();
                if (ImGui::Button("Save SDK profile")) {
                    try { profile = workspace.discover(profile); workspace.save(profile); status = "Profile saved"; }
                    catch (const std::exception& error) { status = error.what(); }
                }
                ImGui::SameLine();
                if (ImGui::Button("Verify compiler")) launch("sdk-verify");

                ImGui::Separator();
                ImGui::TextColored(healthColor, "%s", healthText);
                ImGui::TextWrapped("%s", profile.discovery_status.c_str());
                ImGui::TextWrapped("C compiler: %s", profile.c_compiler.empty() ? "provided by toolchain or not detected" : profile.c_compiler.c_str());
                ImGui::TextWrapped("C++ compiler: %s", profile.cxx_compiler.empty() ? "provided by toolchain or not detected" : profile.cxx_compiler.c_str());
                ImGui::TextWrapped("CMake toolchain: %s", profile.toolchain.empty() ? "not found" : profile.toolchain.c_str());
                if (profile.platform == "android") ImGui::TextWrapped("Android NDK toolchain: %s",
                    profile.toolchain.empty() ? "not found under the selected NDK root" : "resolved from the selected NDK root");
                if (profile.platform.rfind("xbox", 0) == 0)
                    ImGui::TextWrapped("Xbox, Xbox 360 LibXenon, and XSDK are separate SDKs. Select the matching profile and environment variable.");
                ImGui::SameLine();
                if (ImGui::SmallButton("Install Proteus toolchain")) launch("toolchain-install");
                ImGui::SameLine();
                if (ImGui::SmallButton("SDL2 port report")) launch("sdl2-report");
                ImGui::EndTabItem();
            }

            const auto catalog = sdk_catalog();
            const SDKRecipe* recipe = nullptr;
            for (const auto& item : catalog) if (item.platform == profile.platform) { recipe = &item; break; }
            const bool hasDevkitPro = recipe && !recipe->group.empty();
            if (ImGui::BeginTabItem("SDK Install / Updates", nullptr, flagsFor("SDK Install / Updates"))) {
                selectedTab = "SDK Install / Updates";
                const auto proteusSource = workspace.root / "sources" / "proteus";
                ImGui::SeparatorText("Native Engine Development Environment");
                ImGui::TextWrapped("Prepare the pinned host bundle used by the Workbench and native Proteus Engine: SDL2 and media modules, raylib, Dear ImGui, and JSON libraries. This always uses the host compiler, independent of the selected console SDK.");
                if (ImGui::Button("Plan native dependencies")) launch("engine-deps-plan");
                ImGui::SameLine();
                if (ImGui::Button("Prepare Engine environment…")) pending = "engine-deps-install";
                if (pending == "engine-deps-install") {
                    ImGui::TextWrapped("This fetches pinned upstream sources and builds them into %s. It does not install or modify a console SDK.", (workspace.root / "cache/dependencies/native").string().c_str());
                    if (ImGui::Button("Confirm dependency build")) { launch(pending); pending.clear(); }
                    ImGui::SameLine(); if (ImGui::Button("Cancel dependency build")) pending.clear();
                }
                ImGui::Separator();
                ImGui::SeparatorText("Proteus Components");
                if (fs::is_directory(proteusSource)) {
                    ImGui::TextColored(ImVec4(.48f, .88f, .56f, 1.f), "Proteus source checkout available");
                    ImGui::TextWrapped("Engine and toolchain source: %s", proteusSource.string().c_str());
                    if (ImGui::SmallButton("Install Proteus Toolchain from Sources")) launch("toolchain-install");
                } else {
                    ImGui::TextWrapped("Download the Proteus repository to this workspace. The Editor will not run downloaded scripts until you explicitly build the Engine.");
                    if (ImGui::SmallButton("Download Proteus Sources…")) pending = "proteus-source-install";
                    ImGui::SameLine();
                    if (ImGui::SmallButton("Install Bundled Toolchain")) launch("toolchain-install");
                }
                ImGui::SameLine();
                if (ImGui::SmallButton("Check GitHub Releases")) launch("proteus-release-check");
                ImGui::TextDisabled("Release channels: editor-v*, toolchain-v*, engine-v* tags on GitHub.");
                if (pending == "proteus-source-install") {
                    ImGui::Separator();
                    ImGui::TextWrapped("Clone https://github.com/TopherLee513/proteus.git into %s? This downloads source only; it does not execute it.", proteusSource.string().c_str());
                    if (ImGui::Button("Confirm source download")) { launch(pending); pending.clear(); }
                    ImGui::SameLine(); if (ImGui::Button("Cancel source download")) pending.clear();
                }
                ImGui::Separator();
                if (recipe) {
                    ImGui::Text("%s", recipe->name.c_str());
                    ImGui::TextWrapped("Install: %s", recipe->install_method.c_str());
                    ImGui::TextWrapped("Update: %s", recipe->update_method.c_str());
                    if (!recipe->website_url.empty() && ImGui::Button("Website")) SDL_OpenURL(recipe->website_url.c_str());
                    if (profile.platform == "psp") {
                        ImGui::SameLine();
                        if (ImGui::Button("Download latest verified release")) {
                            profile.kind = "archive";
                            launch("sdk-download-latest");
                        }
                    }
                    if (!recipe->community_url.empty() && recipe->community_url.rfind("https://github.com/", 0) == 0) {
                        ImGui::SameLine();
                        if (ImGui::Button("Check releases")) launch("sdk-releases");
                    }
                    ImGui::TextWrapped("Managed SDK install location: %s", workspace.sdk_dir(profile).string().c_str());
                    ImGui::TextDisabled("SDK archives are kept in the workspace cache. Proteus installs into its user-owned workspace; it does not use /usr/local or replace an existing SDK.");
                }
                ImGui::Separator();
                if (ImGui::BeginCombo("Acquisition method", profile.kind.c_str())) {
                    for (const char* kind : {"git", "archive"}) if (ImGui::Selectable(kind, profile.kind == kind)) profile.kind = kind;
                    ImGui::EndCombo();
                }
                if (profile.kind == "git") edit("Pinned source commit (40 hex characters)", profile.revision);
                else { edit("HTTPS archive URL", profile.url); edit("Archive SHA256", profile.sha256); }
                ImGui::TextWrapped("Git recipes require a full reviewed commit. Archive installs require HTTPS and SHA256. Package-managed SDKs use the DevkitPro tab.");
                if (ImGui::Button("Plan SDK install")) launch("sdk-plan");
                ImGui::SameLine(); if (ImGui::Button("Install selected SDK")) pending = "sdk-install";
                ImGui::SameLine(); if (ImGui::Button("Update selected SDK")) pending = "sdk-update";
                if (!pending.empty() && pending != "proteus-source-install" && pending != "engine-deps-install") {
                    ImGui::Separator();
                    ImGui::TextWrapped("Review the selected SDK and operation before continuing. External installers may download and compile source.");
                    if (ImGui::Button("Confirm operation")) { launch(pending); pending.clear(); }
                    ImGui::SameLine(); if (ImGui::Button("Cancel")) pending.clear();
                }
                ImGui::EndTabItem();
            }

            if (hasDevkitPro && ImGui::BeginTabItem("DevkitPro", nullptr, flagsFor("DevkitPro"))) {
                selectedTab = "DevkitPro";
                ImGui::Text("Package group: %s", recipe->group.c_str());
                ImGui::TextWrapped("Use the selected DevkitPro installation for packages and target portlibs.");
                edit("Package name(s)", package);
                if (ImGui::Button("Installed")) launch("dkp-installed");
                ImGui::SameLine(); if (ImGui::Button("Available")) launch("dkp-available");
                ImGui::SameLine(); if (ImGui::Button("Updates")) launch("dkp-updates");
                ImGui::SameLine(); if (ImGui::Button("Groups")) launch("dkp-groups");
                ImGui::SameLine(); if (ImGui::Button("Search")) launch("dkp-search");
                if (ImGui::Button("Install package(s)")) pending = "dkp-install";
                if (!pending.empty()) {
                    ImGui::Separator(); ImGui::TextWrapped("Review this DevkitPro package transaction before continuing.");
                    if (ImGui::Button("Confirm package operation")) { launch(pending); pending.clear(); }
                    ImGui::SameLine(); if (ImGui::Button("Cancel package operation")) pending.clear();
                }
                ImGui::EndTabItem();
            }

            ImGui::EndTabBar();
            selectTabOnce = false;
        }
                ImGui::EndTabItem();
            }
            if (ImGui::BeginTabItem("Portlibs", nullptr, mainFlags("Portlibs"))) {
                mainTab = "Portlibs";
                ImGui::TextUnformatted("Portlibs for Proteus Engine");
                ImGui::SameLine();
                ImGui::TextColored(healthColor, "%s · %s", profile.platform.c_str(), healthText);
                ImGui::TextWrapped("SDK portlibs are discovered as read-only dependencies. Proteus-managed builds use the separate platform prefix.");
                ImGui::TextWrapped("SDK root: %s", profile.sdk.empty() ? "(not detected)" : profile.sdk.c_str());
                ImGui::TextWrapped("Proteus prefix: %s", workspace.prefix(profile, project.android_abi).string().c_str());

                const auto sdkRoot = expand_path(profile.sdk);
                fs::path vendorPortlibs;
                if (profile.platform == "wii" || profile.platform == "wiiu")
                    vendorPortlibs = sdkRoot / "portlibs" / profile.platform;
                else if (profile.platform == "ps3") vendorPortlibs = sdkRoot / "portlibs/ppu";
                if (!vendorPortlibs.empty() && fs::is_directory(vendorPortlibs))
                    ImGui::TextWrapped("SDK portlibs (read-only): %s", vendorPortlibs.string().c_str());

                ImGui::Separator();
                ImGui::TextUnformatted("Installed Proteus packages");
                const auto installed = workspace.installed(profile);
                if (installed.empty()) ImGui::TextDisabled("No Proteus-managed packages are registered for this target.");
                else {
                    if (ImGui::BeginTable("installed-portlibs", 4, ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg | ImGuiTableFlags_Resizable)) {
                        ImGui::TableSetupColumn("Package");
                        ImGui::TableSetupColumn("Configuration");
                        ImGui::TableSetupColumn("Files");
                        ImGui::TableSetupColumn("Missing");
                        ImGui::TableHeadersRow();
                        for (const auto& item : installed) {
                            ImGui::TableNextRow();
                            ImGui::TableSetColumnIndex(0); ImGui::TextUnformatted(item.name.c_str());
                            ImGui::TableSetColumnIndex(1); ImGui::TextUnformatted(item.config.c_str());
                            ImGui::TableSetColumnIndex(2); ImGui::Text("%zu", item.files);
                            ImGui::TableSetColumnIndex(3); ImGui::TextColored(item.missing ? ImVec4(1.f, .45f, .35f, 1.f) : ImVec4(.55f, .90f, .60f, 1.f), "%zu", item.missing);
                        }
                        ImGui::EndTable();
                    }
                }
                if (ImGui::Button("Refresh Installed Packages")) launch("list-installed");
                ImGui::SameLine();
                if (ImGui::Button("Show Recipe Catalog")) launch("repos");

                ImGui::Separator();
                ImGui::TextUnformatted("Portlib recipe catalog");
                if (!portlibCatalogError.empty()) ImGui::TextColored(ImVec4(1.f, .45f, .35f, 1.f), "%s", portlibCatalogError.c_str());
                for (const auto& repo : portlibCatalog) {
                    bool supportsTarget = repo.ports.empty();
                    for (const auto& port : repo.ports) supportsTarget = supportsTarget || port.platform == profile.platform;
                    if (!supportsTarget) continue;
                    ImGui::BulletText("%s · %s", repo.name.c_str(), repo.license.c_str());
                    if (!repo.summary.empty()) ImGui::SameLine(), ImGui::TextDisabled("%s", repo.summary.c_str());
                    for (const auto& port : repo.ports) {
                        if (port.platform != profile.platform) continue;
                        const auto& source = port.source;
                        ImGui::TextDisabled("  %s recipe · %s · %s", port.platform.c_str(), source.provider.c_str(), source.package.c_str());
                        if (!source.revision.empty()) ImGui::TextDisabled("    Revision: %s", source.revision.c_str());
                        if (!source.sha256.empty()) ImGui::TextDisabled("    SHA256: %s", source.sha256.c_str());
                        for (const auto& patch : source.patches) ImGui::TextWrapped("    Patch: %s", patch.c_str());
                        if (!source.compatibility.empty()) ImGui::TextWrapped("    %s", source.compatibility.c_str());
                    }
                }
                ImGui::BeginDisabled();
                ImGui::Button("Build Selected Portlib");
                ImGui::EndDisabled();
                ImGui::SameLine();
                ImGui::TextDisabled("Recipe build/staging is not implemented yet.");

                const auto sdkRecipe = std::find_if(sdk_catalog().begin(), sdk_catalog().end(), [&](const SDKRecipe& item) {
                    return item.platform == profile.platform && !item.group.empty();
                });
                if (sdkRecipe != sdk_catalog().end()) {
                    ImGui::Separator();
                    ImGui::Text("DevkitPro group: %s", sdkRecipe->group.c_str());
                    edit("DevkitPro portlib package names", package);
                    if (ImGui::Button("Install DevkitPro Portlibs")) pending = "dkp-install";
                    ImGui::SameLine();
                    if (ImGui::Button("Update DevkitPro Portlibs")) pending = "dkp-update";
                    if (!pending.empty()) {
                        ImGui::TextWrapped("Review the selected package transaction before continuing.");
                        if (ImGui::Button("Confirm Portlibs operation")) { launch(pending); pending.clear(); }
                        ImGui::SameLine(); if (ImGui::Button("Cancel Portlibs operation")) pending.clear();
                    }
                }
                ImGui::EndTabItem();
            }
            ImGui::EndTabBar();
            selectMainTabOnce = false;
        }
        ImGui::EndDisabled();
        ImGui::EndChild();

        ImGui::Separator();
        ImGui::TextUnformatted(showDebug ? "Debug options and output" : "Build and SDK output");
        ImGui::BeginChild("log", ImVec2(0, 0), true, ImGuiWindowFlags_HorizontalScrollbar);
        {
            std::lock_guard<std::mutex> lock(logMutex);
            if (showDebug) {
                ImGui::Text("Platform: %s", profile.platform.c_str());
                ImGui::Text("SDK profile: %s", hasConfiguredRoot ? "set" : "not set");
                ImGui::Text("Compiler probe: %s", compilerVerified ? "passed" : "not passed");
                ImGui::TextWrapped("SDK root: %s", profile.sdk.empty() ? "(unset)" : profile.sdk.c_str());
                ImGui::TextWrapped("CMake toolchain: %s", profile.toolchain.empty() ? "(unset)" : profile.toolchain.c_str());
                ImGui::TextUnformatted("Debug log");
                ImGui::Separator();
                ImGui::TextUnformatted(debugLog.c_str());
            } else ImGui::TextUnformatted(log.c_str());
            if (ImGui::GetScrollY() >= ImGui::GetScrollMaxY() - 20) ImGui::SetScrollHereY(1.f);
        }
        ImGui::EndChild();
        ImGui::End();
        }

        // Keep the shared path picker in the frame-level UI path so requests from
        // Project Setup, the editor menu, and SDK settings are handled immediately.
        if (browsePopupRequested || browsePopupOpen) {
            const ImGuiViewport* viewport = ImGui::GetMainViewport();
            ImGui::SetNextWindowPos(viewport->WorkPos, ImGuiCond_Always);
            ImGui::SetNextWindowSize(ImVec2(1.f, 1.f), ImGuiCond_Always);
            ImGui::Begin("##ProteusPathPickerHost", nullptr,
                ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize |
                ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoDocking | ImGuiWindowFlags_NoBackground |
                ImGuiWindowFlags_NoInputs | ImGuiWindowFlags_NoNavFocus | ImGuiWindowFlags_NoBringToFrontOnFocus);
            if (browsePopupRequested) {
                ImGui::OpenPopup("Browse path");
                browsePopupRequested = false;
            }
            const ImVec2 maxPickerSize(std::max(1.f, viewport->WorkSize.x - 32.f),
                std::max(1.f, viewport->WorkSize.y - 48.f));
            ImGui::SetNextWindowPos(ImVec2(viewport->WorkPos.x + viewport->WorkSize.x * 0.5f,
                viewport->WorkPos.y + viewport->WorkSize.y * 0.5f), ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));
            ImGui::SetNextWindowSize(ImVec2(std::min(760.f, maxPickerSize.x), std::min(540.f, maxPickerSize.y)), ImGuiCond_Appearing);
            ImGui::SetNextWindowSizeConstraints(ImVec2(std::min(360.f, maxPickerSize.x),
                std::min(240.f, maxPickerSize.y)), maxPickerSize);
            if (ImGui::BeginPopupModal("Browse path")) {
                edit("Directory", browse);
                if (ImGui::Button("Parent")) browse = fs::path(browse).parent_path().string();
                ImGui::SameLine();
                ImGui::TextDisabled(folder ? "Choose a folder" : "Choose a file");
                const ImVec2 pickerSize = ImGui::GetContentRegionAvail();
                ImGui::BeginChild("entries", ImVec2(0, std::max(100.f, pickerSize.y - ImGui::GetFrameHeightWithSpacing() * 2.f)), true);
                std::error_code error;
                std::vector<fs::directory_entry> entries;
                const auto directory = expand_path(browse);
                if (fs::is_directory(directory, error)) {
                    for (fs::directory_iterator it(directory, error), end; !error && it != end; it.increment(error)) {
                        const auto name = it->path().filename().string();
                        if (name.empty() || name.front() == '.') continue;
                        entries.push_back(*it);
                    }
                }
                std::sort(entries.begin(), entries.end(), [](const auto& left, const auto& right) {
                    auto a = left.path().filename().string(), b = right.path().filename().string();
                    std::transform(a.begin(), a.end(), a.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
                    std::transform(b.begin(), b.end(), b.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
                    return a == b ? left.path().filename().string() < right.path().filename().string() : a < b;
                });
                for (const auto& entry : entries) {
                    const auto path = entry.path();
                    std::error_code entryError;
                    const bool directoryEntry = entry.is_directory(entryError);
                    if (!directoryEntry && folder) continue;
                    const auto label = path.filename().string() + (directoryEntry ? "/" : "");
                    if (ImGui::Selectable(label.c_str())) {
                        if (directoryEntry) browse = path.string();
                        else {
                            if (browseStoreProjectRelative) {
                                std::error_code relativeError;
                                const auto relative = fs::relative(fs::absolute(path).lexically_normal(), projectRoot, relativeError);
                                *browseTarget = relativeError ? path.string() : relative.generic_string();
                                browseStoreProjectRelative = false;
                            } else *browseTarget = path.string();
                            browseTarget = nullptr;
                            browsePopupOpen = false;
                            ImGui::CloseCurrentPopup();
                            break;
                        }
                    }
                }
                ImGui::EndChild();
                if (folder && ImGui::Button("Select directory")) {
                    try {
                        if (browseTarget == &profile.sdk) { profile.toolchain.clear(); verifiedProfile.clear(); }
                        if (browseTarget == &projectFolder) {
                            const auto selected = fs::absolute(expand_path(browse)).lexically_normal();
                            openProject(selected);
                            requestMainTab("Editor");
                        } else if (browseTarget == &project.source) {
                            project.source = project_source(browse).string();
                            project.name = fs::path(project.source).filename().string();
                            append("Project: " + project.source + "\n");
                        } else *browseTarget = fs::absolute(expand_path(browse)).string();
                        browseTarget = nullptr;
                        browsePopupOpen = false;
                        ImGui::CloseCurrentPopup();
                    } catch (const std::exception& error) { append(std::string(error.what()) + "\n"); }
                }
                ImGui::SameLine();
                if (ImGui::Button("Cancel")) {
                    browseTarget = nullptr;
                    browseStoreProjectRelative = false;
                    browsePopupOpen = false;
                    ImGui::CloseCurrentPopup();
                }
                ImGui::EndPopup();
            } else if (!ImGui::IsPopupOpen("Browse path")) {
                // Escape and popup shutdown must not leave a stale target to reopen.
                browseTarget = nullptr;
                browsePopupOpen = false;
            }
            ImGui::End();
        }
        if (projectLoaded && sceneError.empty() && sceneEditedThisFrame) {
            sceneHistoryPending = true;
            sceneRecoveryPending = true;
        }
        // Keep a text/vector edit as one undo step while its ImGui item remains
        // active, then record the completed edit after focus leaves that item.
        if (sceneHistoryPending && !ImGui::IsAnyItemActive()) {
            sceneHistory.record(activeScene);
            sceneHistoryPending = false;
            sceneDirty = !scene_documents_equal(activeScene, savedScene);
        }
        const auto recoveryNow = std::chrono::steady_clock::now();
        if (sceneRecoveryPending && projectLoaded && sceneError.empty() &&
            (lastSceneRecoveryWrite == std::chrono::steady_clock::time_point{} ||
             recoveryNow - lastSceneRecoveryWrite >= std::chrono::milliseconds(500))) {
            try {
                if (sceneDirty) save_scene_recovery(sceneRecoveryFile, activeScene);
                else clear_scene_recovery(sceneRecoveryFile);
                sceneRecoveryPending = false;
                sceneRecoveryError.clear();
            } catch (const std::exception& error) {
                status = std::string("Scene recovery write failed: ") + error.what();
            }
            lastSceneRecoveryWrite = recoveryNow;
        }
        backend.present();
    }
    if (projectLoaded && sceneDirty && !sceneRecoveryFile.empty()) {
        try { save_scene_recovery(sceneRecoveryFile, activeScene); }
        catch (const std::exception& error) { appendDebug(std::string("Final scene recovery write failed: ") + error.what() + "\n"); }
    }
    if (task.valid()) task.wait();
    return 0;
}
