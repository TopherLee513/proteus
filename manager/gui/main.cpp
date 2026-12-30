#include "host.hpp"
#include "project.hpp"
#include "backend.hpp"
#include "scene_preview.hpp"
#include "scene_inspector.hpp"
#include "gui_helpers.hpp"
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
#include <iostream>
#include <mutex>
#include <sstream>

using namespace proteus::host;
using namespace proteus::gui;

int main(int argc, char** argv) {
    fs::path requestedProject;
    for (int index = 1; index < argc; ++index) {
        const std::string argument = argv[index];
        if (argument == "--help") {
            std::cout << "Usage: proteus-gui [--project PROJECT_DIRECTORY]\n";
            return 0;
        }
        if (argument == "--project" && index + 1 < argc) {
            requestedProject = argv[++index];
            continue;
        }
        std::cerr << "Unknown or incomplete argument: " << argument << '\n';
        return 2;
    }
    Workspace workspace;
    fs::path projectLibraryRoot = load_project_library_root(workspace.root);
    std::string projectLibraryFolder = projectLibraryRoot.string();
    std::vector<ProjectLibraryEntry> projectLibraryEntries;
    std::string projectLibraryError;
    Profile profile = workspace.load("linux");
    Project project;
    fs::path projectRoot = requestedProject.empty() ? fs::current_path() : requestedProject;
    if (requestedProject.empty()) projectRoot = fs::absolute(projectRoot);
    else {
        projectRoot = fs::absolute(projectRoot).lexically_normal();
        if (!fs::is_directory(projectRoot)) {
            std::cerr << "Project directory does not exist: " << projectRoot << '\n';
            return 2;
        }
    }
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
    fs::path projectFilesDirectory;
    std::string projectFilesFilter;
    std::string verifiedProfile, runningAction, requestedTab = "Select SDK";
    std::string verifiedProjectProfile, verifiedProjectRoot;
    std::string runningProjectBuildProfile, runningProjectBuildRoot;
    bool runningProjectBuildSceneDirty = false;
    std::string requestedMainTab = "Editor";
    std::string* browseTarget = nullptr;
    bool browseStoreProjectRelative = false;
    bool browseQuickSelect = false;
    std::string browseFilter = "any";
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
    std::string sdl2Provider = "auto";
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
        projectFilesDirectory.clear();
        projectFilesFilter.clear();
        selectedFile.clear();
        manifestExists = fs::is_regular_file(projectRoot / "proteus.project");
        projectLoaded = false;
        verifiedProjectProfile.clear();
        verifiedProjectRoot.clear();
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
        verifiedProjectProfile.clear();
        verifiedProjectRoot.clear();
        sceneRecoveryPending = true;
        status = sceneDirty ? "Scene edit undone" : "Scene restored to saved state";
    };
    auto redoScene = [&]() {
        if (!sceneHistory.redo(activeScene)) return;
        sceneHistoryPending = false;
        selectedNodePath.clear();
        sceneDirty = sceneRequiresMigrationSave || !scene_documents_equal(activeScene, savedScene);
        verifiedProjectProfile.clear();
        verifiedProjectRoot.clear();
        sceneRecoveryPending = true;
        status = sceneDirty ? "Scene edit redone" : "Scene restored to saved state";
    };
    auto saveScene = [&]() {
        if (!projectLoaded || !sceneError.empty() || !sceneDirty) return;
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
    };
    auto markSceneChanged = [&]() {
        sceneDirty = true;
        sceneEditedThisFrame = true;
        sceneRecoveryPending = true;
        verifiedProjectProfile.clear();
        verifiedProjectRoot.clear();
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
                "-DPROTEUS_ENGINE_ENABLE_BULLET=" + (includeBulletPhysics ? "ON" : "OFF") + "\n" +
                "-DPROTEUS_SDL2_PROVIDER=" + sdl2Provider;
        }
        runningAction = action;
        const auto verifyKey = profile_key(operationProfile);
        const bool verifiesProjectBuild = action == "build" || action == "run" ||
            action == "engine-project-build";
        runningProjectBuildProfile = verifiesProjectBuild ? verifyKey : std::string{};
        runningProjectBuildRoot = verifiesProjectBuild ? projectRoot.string() : std::string{};
        runningProjectBuildSceneDirty = verifiesProjectBuild && sceneDirty;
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
    apply_red_theme();

    while (backend.frame()) {
        sceneEditedThisFrame = false;
        if (task.valid() && task.wait_for(std::chrono::seconds(0)) == std::future_status::ready) {
            const int result = task.get();
            status = "Exit code: " + std::to_string(result);
            if (!runningProjectBuildProfile.empty()) {
                if (result == 0 && !runningProjectBuildSceneDirty) {
                    verifiedProjectProfile = runningProjectBuildProfile;
                    verifiedProjectRoot = runningProjectBuildRoot;
                } else {
                    verifiedProjectProfile.clear();
                    verifiedProjectRoot.clear();
                }
                runningProjectBuildProfile.clear();
                runningProjectBuildRoot.clear();
                runningProjectBuildSceneDirty = false;
            }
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
            else if (ImGui::IsKeyPressed(ImGuiKey_S, false)) saveScene();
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
                    saveScene();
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
                        parent->children.push_back(make_default_scene_node(default_child_node_type(*parent)));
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
                        ImGui::SetNextItemWidth(-1);
                        std::array<char, 512> fileFilterBuffer{};
                        std::strncpy(fileFilterBuffer.data(), projectFilesFilter.c_str(),
                            fileFilterBuffer.size() - 1);
                        if (ImGui::InputTextWithHint("##project-files-filter", "Filter this folder…",
                                fileFilterBuffer.data(), fileFilterBuffer.size()))
                            projectFilesFilter = fileFilterBuffer.data();
                        ImGui::BeginDisabled(projectFilesDirectory.empty());
                        if (ImGui::SmallButton("Up")) projectFilesDirectory = projectFilesDirectory.parent_path();
                        ImGui::EndDisabled();
                        ImGui::SameLine();
                        const auto relativeDirectory = projectFilesDirectory.generic_string();
                        ImGui::TextDisabled("/%s", relativeDirectory.empty() ? "" : relativeDirectory.c_str());
                        ImGui::BeginChild("project-files-entries", ImVec2(0, 0), true);
                        try {
                            for (const auto& entry : list_project_resources(projectRoot,
                                     projectFilesDirectory, ProjectResourceFilter::Any)) {
                                auto folded = entry.name;
                                std::transform(folded.begin(), folded.end(), folded.begin(),
                                    [](unsigned char value) { return static_cast<char>(std::tolower(value)); });
                                auto query = projectFilesFilter;
                                std::transform(query.begin(), query.end(), query.begin(),
                                    [](unsigned char value) { return static_cast<char>(std::tolower(value)); });
                                if (!query.empty() && folded.find(query) == std::string::npos) continue;
                                const std::string label = std::string(entry.directory ? "▸  " : "   ") +
                                    entry.name + (entry.directory ? "/" : "");
                                if (ImGui::Selectable(label.c_str(), selectedFile == entry.relative_path)) {
                                    selectedFile = entry.relative_path;
                                    if (entry.directory) {
                                        projectFilesDirectory = entry.relative_path;
                                        projectFilesFilter.clear();
                                    }
                                }
                                if (!entry.directory && ImGui::IsItemHovered())
                                    ImGui::SetTooltip("%s", entry.relative_path.c_str());
                            }
                        } catch (const std::exception& error) {
                            ImGui::TextWrapped("Cannot list project files: %s", error.what());
                        }
                        ImGui::EndChild();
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
                        if (proteus::gui::toolbar_icon_button("add-child", "Add child node", proteus::gui::ToolbarIcon::Add)) {
                            auto* parent = scene_node_at(activeScene, selectedNodePath);
                            if (parent) {
                                parent->children.push_back(make_default_scene_node(default_child_node_type(*parent)));
                                ensure_scene_node_ids(activeScene);
                                activeScene.requires_save = false;
                                selectedNodePath.push_back(parent->children.size() - 1);
                                markSceneChanged();
                            }
                        }
                        ImGui::SameLine();
                        ImGui::BeginDisabled(!sceneDirty || !sceneError.empty());
                        if (proteus::gui::toolbar_icon_button("save-scene", "Save scene (Ctrl+S)", proteus::gui::ToolbarIcon::Save)) saveScene();
                        ImGui::EndDisabled();
                        ImGui::SameLine();
                        const auto moveNode = [&](proteus::gui::SceneNodeMove move) {
                            if (proteus::gui::move_scene_node(activeScene, selectedNodePath, move)) {
                                activeScene.requires_save = false;
                                markSceneChanged();
                            }
                        };
                        const auto moveButton = [&](const char* id, const char* tooltip,
                                                    proteus::gui::ToolbarIcon icon,
                                                    proteus::gui::SceneNodeMove move) {
                            ImGui::BeginDisabled(!sceneError.empty() ||
                                !proteus::gui::can_move_scene_node(activeScene, selectedNodePath, move));
                            if (proteus::gui::toolbar_icon_button(id, tooltip, icon)) moveNode(move);
                            ImGui::EndDisabled();
                        };
                        moveButton("node-up", "Move node up", proteus::gui::ToolbarIcon::Up,
                                   proteus::gui::SceneNodeMove::Up);
                        ImGui::SameLine();
                        moveButton("node-down", "Move node down", proteus::gui::ToolbarIcon::Down,
                                   proteus::gui::SceneNodeMove::Down);
                        ImGui::SameLine();
                        moveButton("node-indent", "Indent into previous sibling", proteus::gui::ToolbarIcon::Indent,
                                   proteus::gui::SceneNodeMove::Indent);
                        ImGui::SameLine();
                        moveButton("node-outdent", "Move out to parent level", proteus::gui::ToolbarIcon::Outdent,
                                   proteus::gui::SceneNodeMove::Outdent);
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
                        if (proteus::gui::toolbar_icon_button("build-engine", "Build Engine", proteus::gui::ToolbarIcon::Build)) launch("engine-build");
                        ImGui::EndDisabled();
                    }
                    ImGui::Separator();
                    if (taskBusy) {
                        ImGui::TextColored(ImVec4(1.f, .72f, .30f, 1.f), "Working: %s", runningAction.c_str());
                        ImGui::SameLine();
                        ImGui::TextDisabled("Use Output below for progress and diagnostics.");
                    }
                    ImGui::BeginDisabled(taskBusy || !projectLoaded || !engineInstalled);
                    if (proteus::gui::toolbar_icon_button("build-project", "Build Project", proteus::gui::ToolbarIcon::Build)) launch("build");
                    if (profile.platform == "linux") {
                        ImGui::SameLine();
                        if (proteus::gui::toolbar_icon_button("run-project", "Build and run project", proteus::gui::ToolbarIcon::Run)) launch("run");
                    }
                    ImGui::SameLine();
                    if (proteus::gui::toolbar_icon_button("export-project", "Build and export project…", proteus::gui::ToolbarIcon::Export)) {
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
                        proteus::gui::draw_scene_preview(activeScene, selectedNodePath, canvasMin, scale, canvas, clickedPath,
                                                         projectRoot, backend);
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
                {
                    proteus::gui::SceneInspectorContext inspectorContext{
                        showInspector, activeScene, selectedNodePath, markSceneChanged,
                        status, metadata, selectedFile, projectRoot, browseTarget,
                        browseStoreProjectRelative, browseQuickSelect, browseFilter, folder, browse, browsePopupRequested,
                        browsePopupOpen, newConnectionSignal, newConnectionTargetPath,
                        showProjectSettings};
                    proteus::gui::draw_scene_inspector(inspectorContext);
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
                    ImGui::SetNextWindowSize(ImVec2(720, 680), ImGuiCond_FirstUseEver);
                    if (ImGui::Begin("Build Settings", &showBuildSettings)) {
                        ImGui::TextWrapped("These settings apply to the current editor session. Project-local target profiles and persistence are planned.");
                        ImGui::SeparatorText("Project Feature Status");
                        std::string projectCmakeText;
                        {
                            std::ifstream cmakeInput(projectRoot / "CMakeLists.txt");
                            if (cmakeInput)
                                projectCmakeText.assign(std::istreambuf_iterator<char>(cmakeInput),
                                                        std::istreambuf_iterator<char>());
                        }
                        const bool projectBuildVerified = verifiedProjectProfile == profile_key(profile) &&
                            verifiedProjectRoot == projectRoot.string() && !sceneDirty;
                        const auto featureRows = inspect_project_features(activeScene, profile.platform,
                            projectCmakeText, projectBuildVerified);
                        ImGui::TextDisabled("Required follows the open scene. Linked means the root CMake file names its target. Verified means a successful project build for this SDK profile and saved scene; it does not prove runtime behavior.");
                        if (ImGui::BeginTable("project-feature-status", 5,
                                ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg |
                                ImGuiTableFlags_Resizable | ImGuiTableFlags_SizingStretchProp |
                                ImGuiTableFlags_ScrollY, ImVec2(0, 220))) {
                            ImGui::TableSetupColumn("Feature", ImGuiTableColumnFlags_WidthStretch, 1.2f);
                            ImGui::TableSetupColumn("Required", ImGuiTableColumnFlags_WidthFixed, 68.0f);
                            ImGui::TableSetupColumn("Linked", ImGuiTableColumnFlags_WidthFixed, 58.0f);
                            ImGui::TableSetupColumn("Verified", ImGuiTableColumnFlags_WidthFixed, 62.0f);
                            ImGui::TableSetupColumn("Engine target", ImGuiTableColumnFlags_WidthStretch, 1.4f);
                            ImGui::TableHeadersRow();
                            for (const auto& feature : featureRows) {
                                ImGui::TableNextRow();
                                ImGui::TableSetColumnIndex(0); ImGui::TextUnformatted(feature.label.c_str());
                                ImGui::TableSetColumnIndex(1);
                                feature_dot(feature.required, feature.required
                                    ? "A node or resource in the active scene requires this feature."
                                    : "No active scene node currently requires this feature.");
                                ImGui::TableSetColumnIndex(2);
                                feature_dot(feature.linked, feature.target.empty()
                                    ? "No backend target is registered for this platform."
                                    : (feature.linked ? "The root CMakeLists.txt names this Engine target."
                                                      : "The root CMakeLists.txt does not name this Engine target."));
                                ImGui::TableSetColumnIndex(3);
                                feature_dot(feature.verified, feature.verified
                                    ? "The required target was present in a successful project build for the current profile."
                                    : "No successful current-profile project build verifies this required feature yet.");
                                ImGui::TableSetColumnIndex(4);
                                ImGui::TextUnformatted(feature.target.empty() ? "Unavailable" : feature.target.c_str());
                            }
                            ImGui::EndTable();
                        }
                        if (ImGui::BeginCombo("Configuration", project.config.c_str())) {
                            for (const char* config : {"Debug", "Release", "RelWithDebInfo", "MinSizeRel"})
                                if (ImGui::Selectable(config, project.config == config)) project.config = config;
                            ImGui::EndCombo();
                        }
                        ImGui::InputInt("Parallel jobs", &project.jobs);
                        project.jobs = std::max(1, project.jobs);
                        if (ImGui::Checkbox("Build optional Lua 5.4.9 runtime with Engine", &includeLuaRuntime)) {
                            verifiedProjectProfile.clear();
                            verifiedProjectRoot.clear();
                            if (includeLuaRuntime)
                            status = "Lua source will be fetched into the Engine build's _deps directory when Build Engine runs.";
                        }
                        ImGui::TextDisabled("Lua support adds the Proteus::proteus-lua target; it does not enable OpenMW script compatibility.");
                        if (ImGui::Checkbox("Build optional Box2D 2.4.1 2D physics adapter", &includeBox2DPhysics)) {
                            verifiedProjectProfile.clear();
                            verifiedProjectRoot.clear();
                            if (includeBox2DPhysics)
                            status = "Box2D source will be fetched into the Engine build's _deps directory when Build Engine runs.";
                        }
                        ImGui::TextDisabled("Enables the optional Proteus::proteus-physics2d-box2d target.");
                        if (ImGui::Checkbox("Build optional Bullet 2.88 3D physics adapter", &includeBulletPhysics)) {
                            verifiedProjectProfile.clear();
                            verifiedProjectRoot.clear();
                            if (includeBulletPhysics)
                            status = "Bullet source will be fetched into the Engine build's _deps directory when Build Engine runs.";
                        }
                        ImGui::TextDisabled("Enables the optional Proteus::proteus-physics3d-bullet target.");
                        if (ImGui::BeginCombo("SDL2 provider", sdl2Provider.c_str())) {
                            for (const char* provider : {"auto", "sdk", "overlay"})
                                if (ImGui::Selectable(provider, sdl2Provider == provider)) sdl2Provider = provider;
                            ImGui::EndCombo();
                        }
                        ImGui::TextDisabled("Auto uses the SDK SDL2 unless it is older than 2.0.18 and a Proteus overlay SDL2 2.0.18+ is staged. PS3 SDK SDL2 is 2.0.13; overlay 2.32.10 provides SDL_RenderGeometry.");
                        if (edit("CMake options (-DNAME=value per line)", project.options, true)) {
                            verifiedProjectProfile.clear();
                            verifiedProjectRoot.clear();
                        }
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
                fs::path pickerProjectRoot;
                fs::path pickerRelativeDirectory;
                bool atProjectRoot = false;
                std::string pickerError;
                if (browseStoreProjectRelative) {
                    std::error_code pathError;
                    pickerProjectRoot = fs::canonical(projectRoot, pathError);
                    auto current = fs::weakly_canonical(expand_path(browse), pathError);
                    auto relative = current.lexically_relative(pickerProjectRoot);
                    bool escaped = pathError ||
                        (relative.empty() && current != pickerProjectRoot) || relative.is_absolute();
                    for (const auto& component : relative)
                        if (component == "..") escaped = true;
                    if (escaped || !fs::is_directory(current, pathError) || pathError) {
                        current = pickerProjectRoot;
                        relative.clear();
                    }
                    browse = current.string();
                    pickerRelativeDirectory = relative == "." ? fs::path{} : relative;
                    atProjectRoot = pickerRelativeDirectory.empty();
                }
                ImGui::BeginDisabled(browseStoreProjectRelative && atProjectRoot);
                if (ImGui::Button("Parent")) {
                    auto parent = fs::path(browse).parent_path();
                    if (browseStoreProjectRelative && parent.empty()) parent = pickerProjectRoot;
                    browse = parent.string();
                }
                ImGui::EndDisabled();
                ImGui::SameLine();
                if (browseStoreProjectRelative && browseFilter == "image") {
                    if (ImGui::SmallButton(browseQuickSelect ? "Browse folders" : "Quick Select textures")) {
                        browseQuickSelect = !browseQuickSelect;
                        browse = pickerProjectRoot.string();
                    }
                    ImGui::SameLine();
                }
                const std::string pickerHint = folder ? "Choose a folder" : browseStoreProjectRelative
                    ? "Choose " + browseFilter + " resource inside the project"
                    : "Choose a file";
                ImGui::TextDisabled("%s", pickerHint.c_str());
                const ImVec2 pickerSize = ImGui::GetContentRegionAvail();
                ImGui::BeginChild("entries", ImVec2(0, std::max(100.f, pickerSize.y - ImGui::GetFrameHeightWithSpacing() * 2.f)), true);
                std::error_code error;
                struct PickerEntry { fs::path path; std::string name; std::string relative_path; bool directory; };
                std::vector<PickerEntry> entries;
                const auto directory = expand_path(browse);
                if (browseStoreProjectRelative) {
                    ProjectResourceFilter filter = ProjectResourceFilter::Any;
                    if (browseFilter == "image") filter = ProjectResourceFilter::Image;
                    else if (browseFilter == "model") filter = ProjectResourceFilter::Model;
                    else if (browseFilter == "audio") filter = ProjectResourceFilter::Audio;
                    else if (browseFilter == "video") filter = ProjectResourceFilter::Video;
                    try {
                        if (browseQuickSelect && browseFilter == "image") {
                            const auto collect = [&](auto&& self, const fs::path& relative) -> void {
                                for (const auto& item : list_project_resources(pickerProjectRoot, relative, filter)) {
                                    if (item.directory) self(self, item.relative_path);
                                    else entries.push_back({pickerProjectRoot / item.relative_path,
                                        item.relative_path, item.relative_path, false});
                                }
                            };
                            collect(collect, fs::path{});
                        } else {
                            for (const auto& item : list_project_resources(
                                     pickerProjectRoot, pickerRelativeDirectory, filter))
                                entries.push_back({pickerProjectRoot / item.relative_path,
                                    item.name, item.relative_path, item.directory});
                        }
                    } catch (const std::exception& exception) {
                        pickerError = exception.what();
                    }
                } else if (fs::is_directory(directory, error)) {
                    for (fs::directory_iterator it(directory, error), end; !error && it != end; it.increment(error)) {
                        const auto name = it->path().filename().string();
                        if (name.empty() || name.front() == '.') continue;
                        const auto status = it->symlink_status(error);
                        if (error || fs::is_symlink(status)) { error.clear(); continue; }
                        const bool isDirectory = fs::is_directory(status);
                        if (!isDirectory && !fs::is_regular_file(status)) continue;
                        entries.push_back({it->path(), name, {}, isDirectory});
                    }
                }
                std::sort(entries.begin(), entries.end(), [](const PickerEntry& left, const PickerEntry& right) {
                    if (left.directory != right.directory) return left.directory;
                    auto a = left.name, b = right.name;
                    std::transform(a.begin(), a.end(), a.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
                    std::transform(b.begin(), b.end(), b.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
                    return a == b ? left.name < right.name : a < b;
                });
                for (const auto& entry : entries) {
                    const auto& path = entry.path;
                    const bool directoryEntry = entry.directory;
                    if (!directoryEntry && folder) continue;
                    const auto label = entry.name + (directoryEntry ? "/" : "");
                    if (ImGui::Selectable(label.c_str())) {
                        if (directoryEntry) browse = path.string();
                        else {
                            if (browseStoreProjectRelative) {
                                *browseTarget = entry.relative_path;
                                browseStoreProjectRelative = false;
                                browseQuickSelect = false;
                            } else *browseTarget = path.string();
                            browseTarget = nullptr;
                            browsePopupOpen = false;
                            ImGui::CloseCurrentPopup();
                            break;
                        }
                    }
                }
                if (!pickerError.empty()) ImGui::TextWrapped("%s", pickerError.c_str());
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
                    browseQuickSelect = false;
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
