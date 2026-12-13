#include "host.hpp"
#include "project.hpp"
#include "backend.hpp"
#include "imgui.h"

#include <algorithm>
#include <array>
#include <cctype>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <future>
#include <mutex>
#include <sstream>

using namespace proteus::host;

namespace {
void edit(const char* label, std::string& value, bool multi = false) {
    ImGui::PushID(&value);
    std::array<char, 16384> buffer{};
    std::strncpy(buffer.data(), value.c_str(), buffer.size() - 1);
    const bool changed = multi
        ? ImGui::InputTextMultiline(label, buffer.data(), buffer.size(), ImVec2(-1, 78))
        : ImGui::InputText(label, buffer.data(), buffer.size());
    if (changed) value = buffer.data();
    ImGui::PopID();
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
}

int main() {
    Workspace workspace;
    Profile profile = workspace.load("linux");
    Project project;
    fs::path projectRoot = fs::current_path();
    std::string projectFolder = projectRoot.string();
    ProjectMetadata metadata = default_project_metadata(projectRoot);
    bool manifestExists = false;
    bool projectLoaded = false;
    std::string projectError;

    std::string mainTab = "Editor";
    std::string selectedTab = "Select SDK";
    std::string pending, log, debugLog, status = "Idle", browse, package;
    std::string selectedFile;
    std::string verifiedProfile, runningAction, requestedTab = "Select SDK";
    std::string requestedMainTab = "Editor";
    std::string* browseTarget = nullptr;
    bool folder = true;
    bool selectTabOnce = true;
    bool selectMainTabOnce = true;
    bool showDebug = false;
    bool showProjectFiles = true;
    bool showSceneTree = true;
    bool showInspector = true;
    bool showOutput = true;
    bool showProjectSettings = false;
    bool showBuildSettings = false;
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
        metadata = default_project_metadata(projectRoot);
        project.name = project_build_name(projectRoot);
        project.source = projectRoot.string();
        if (!manifestExists) return;
        try {
            metadata = load_project_metadata(projectRoot);
            projectLoaded = true;
        } catch (const std::exception& error) {
            projectError = error.what();
        }
    };
    openProject(projectRoot);
    auto launch = [&](std::string action) {
        if (task.valid()) return;
        runningAction = action;
        const auto verifyKey = profile_key(profile);
        status = action;
        appendDebug("Starting action: " + action + "\nTarget: " + profile.platform + "\n");
        task = std::async(std::launch::async, [&, action, selectedProfile = profile,
                                               selectedProject = project, selectedPackage = package] {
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
    const fs::path layoutPath = workspace.root / "config" / "editor-layout.ini";
    std::error_code layoutError;
    fs::create_directories(layoutPath.parent_path(), layoutError);
    const std::string layoutFilename = layoutPath.string();
    ImGui::GetIO().IniFilename = layoutError ? nullptr : layoutFilename.c_str();
    red_theme();

    while (backend.frame()) {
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

        const bool compilerVerified = verifiedProfile == profile_key(profile) && !verifiedProfile.empty();
        const bool hasConfiguredRoot = profile.detected || !profile.sdk.empty() || !profile.toolchain.empty();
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
                if (ImGui::MenuItem("Portlibs Manager")) {
                    requestMainTab("SDK Manager");
                    requestTab("Engine");
                }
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
                if (ImGui::MenuItem("Project Editor")) requestMainTab("Editor");
                if (ImGui::MenuItem("Project Settings…", nullptr, showProjectSettings, projectLoaded)) showProjectSettings = true;
                if (ImGui::MenuItem("Build Settings…", nullptr, showBuildSettings, projectLoaded)) showBuildSettings = true;
                ImGui::Separator();
                if (ImGui::MenuItem("Configure CMake")) launch("configure");
                if (ImGui::MenuItem("Build project")) launch("build");
                if (ImGui::MenuItem("Install project")) launch("install");
                if (ImGui::MenuItem("Clean project build")) launch("clean");
                if (ImGui::MenuItem("Build Proteus Engine")) launch("engine-build");
                if (ImGui::MenuItem("Build Engine + Project")) launch("engine-project-build");
                ImGui::EndMenu();
            }
            if (mainTab == "Editor" && ImGui::BeginMenu("Window")) {
                ImGui::MenuItem("Project Files", nullptr, &showProjectFiles);
                ImGui::MenuItem("Scene Tree", nullptr, &showSceneTree);
                ImGui::MenuItem("Inspector", nullptr, &showInspector);
                ImGui::MenuItem("Output", nullptr, &showOutput);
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

        if (mainTab == "Editor") {
            ImGui::DockSpaceOverViewport(0, ImGui::GetMainViewport());
            const auto placeWindow = [](const char* name, ImVec2 position, ImVec2 size) {
                ImGui::SetNextWindowPos(position, ImGuiCond_FirstUseEver);
                ImGui::SetNextWindowSize(size, ImGuiCond_FirstUseEver);
            };

            if (!projectLoaded) {
                placeWindow("Project Setup", ImVec2(70, 70), ImVec2(640, 520));
                if (ImGui::Begin("Project Setup")) {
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
                    if (ImGui::Button(manifestExists ? "Repair and Save Manifest" : "Create Proteus Project")) {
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
                    ImGui::SameLine();
                    if (ImGui::Button("Choose Project Folder…")) {
                        browseTarget = &projectFolder;
                        folder = true;
                        browse = projectRoot.string();
                    }
                }
                ImGui::End();
            } else {
                placeWindow("Project Files", ImVec2(0, 34), ImVec2(245, 390));
                if (showProjectFiles) {
                    if (ImGui::Begin("Project Files", &showProjectFiles)) {
                        ImGui::TextWrapped("%s", projectRoot.string().c_str());
                        ImGui::Separator();
                        std::vector<fs::directory_entry> entries;
                        std::error_code error;
                        for (fs::directory_iterator it(projectRoot, error), end; !error && it != end; it.increment(error)) {
                            const auto name = it->path().filename().string();
                            if (name.empty() || name.front() == '.') continue;
                            entries.push_back(*it);
                        }
                        std::sort(entries.begin(), entries.end(), [](const auto& left, const auto& right) {
                            return left.path().filename().string() < right.path().filename().string();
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
                        ImGui::TextWrapped("Main scene: %s", metadata.main_scene.c_str());
                        ImGui::Separator();
                        ImGui::BulletText("Root  [%s]", "Node");
                        ImGui::Indent();
                        ImGui::TextDisabled("No child nodes yet");
                        ImGui::Unindent();
                        ImGui::Spacing();
                        ImGui::TextDisabled("Scene editing is not implemented yet.");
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
                    ImGui::Separator();
                    ImGui::BeginChild("scene-preview", ImVec2(0, 0), true);
                    ImGui::SetCursorPos(ImVec2(18, 18));
                    ImGui::TextWrapped("Scene preview will appear here. The starter scene is scaffolding; runtime scene loading and rendering are not implemented yet.");
                    ImGui::EndChild();
                }
                ImGui::End();

                placeWindow("Inspector", ImVec2(865, 34), ImVec2(230, 510));
                if (showInspector) {
                    if (ImGui::Begin("Inspector", &showInspector)) {
                        ImGui::TextUnformatted("Project Properties");
                        edit("Title", metadata.title);
                        edit("Description", metadata.description, true);
                        edit("Version", metadata.version);
                        edit("Author", metadata.author);
                        edit("License", metadata.license);
                        if (ImGui::BeginCombo("Type", metadata.project_type.c_str())) {
                            for (const char* type : {"game", "application", "library"})
                                if (ImGui::Selectable(type, metadata.project_type == type)) metadata.project_type = type;
                            ImGui::EndCombo();
                        }
                        ImGui::Separator();
                        ImGui::Text("Engine: %s %s", metadata.engine.c_str(), metadata.engine_version.c_str());
                        ImGui::Text("Language: %s", metadata.language.c_str());
                        ImGui::TextWrapped("Target SDK: %s", profile.platform.c_str());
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
                    ImGui::SetNextWindowSize(ImVec2(560, 390), ImGuiCond_FirstUseEver);
                    if (ImGui::Begin("Build Settings", &showBuildSettings)) {
                        ImGui::TextWrapped("These settings apply to the current editor session. Project-local target profiles and persistence are planned.");
                        if (ImGui::BeginCombo("Configuration", project.config.c_str())) {
                            for (const char* config : {"Debug", "Release", "RelWithDebInfo", "MinSizeRel"})
                                if (ImGui::Selectable(config, project.config == config)) project.config = config;
                            ImGui::EndCombo();
                        }
                        ImGui::InputInt("Parallel jobs", &project.jobs);
                        project.jobs = std::max(1, project.jobs);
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
            }
        };

        const float settingsHeight = ImGui::GetContentRegionAvail().y * (mainTab == "Editor" ? .62f : .53f);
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
                if (recipe) {
                    ImGui::Text("%s", recipe->name.c_str());
                    ImGui::TextWrapped("Install: %s", recipe->install_method.c_str());
                    ImGui::TextWrapped("Update: %s", recipe->update_method.c_str());
                    if (!recipe->url.empty() && ImGui::Button("Open installation guide")) SDL_OpenURL(recipe->url.c_str());
                    ImGui::SameLine();
                    if (!recipe->community_url.empty() && ImGui::Button("Open upstream project")) SDL_OpenURL(recipe->community_url.c_str());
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
                if (!pending.empty()) {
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
                ImGui::SameLine(); if (ImGui::Button("Install portlibs")) pending = "dkp-install";
                ImGui::SameLine(); if (ImGui::Button("Update portlibs")) pending = "dkp-update";
                if (ImGui::Button("List portlib recipes")) launch("repos");
                if (!pending.empty()) {
                    ImGui::Separator(); ImGui::TextWrapped("Review this DevkitPro package transaction before continuing.");
                    if (ImGui::Button("Confirm package operation")) { launch(pending); pending.clear(); }
                    ImGui::SameLine(); if (ImGui::Button("Cancel package operation")) pending.clear();
                }
                ImGui::EndTabItem();
            }

            if (ImGui::BeginTabItem("Engine", nullptr, flagsFor("Engine"))) {
                selectedTab = "Engine";
                ImGui::TextUnformatted("Proteus Engine and portlib builds");
                ImGui::TextWrapped("The selected SDK is the target for this sample. A green compiler status means the C/C++ compile, link, and architecture probe passed for the current SDK profile.");
                ImGui::TextColored(healthColor, "%s · %s", profile.platform.c_str(), healthText);
                if (ImGui::SmallButton("Select SDK…")) requestTab("Select SDK");
                ImGui::SameLine();
                if (ImGui::SmallButton("Verify compiler")) launch("sdk-verify");
                ImGui::Separator();
                edit("Project ID", project.name);
                pathField("CMake project directory", project.source, true);
                if (ImGui::Button("Use Proteus sample")) {
                    project.name = "proteus-game-testbed";
                    project.source = PROTEUS_TESTBED_SOURCE_DIR;
                    project.options.clear();
                }
                ImGui::SameLine();
                if (ImGui::Button("Validate project")) {
                    try {
                        project.source = project_source(project.source).string();
                        append("Project: " + project.source + "\n");
                    } catch (const std::exception& error) { append(std::string(error.what()) + "\n"); }
                }
                if (ImGui::BeginCombo("Configuration", project.config.c_str())) {
                    for (const char* config : {"Debug", "Release", "RelWithDebInfo", "MinSizeRel"})
                        if (ImGui::Selectable(config, project.config == config)) project.config = config;
                    ImGui::EndCombo();
                }
                if (profile.platform == "android") {
                    if (ImGui::BeginCombo("Android ABI", project.android_abi.c_str())) {
                        for (const char* abi : {"arm64-v8a", "armeabi-v7a", "x86_64", "x86"})
                            if (ImGui::Selectable(abi, project.android_abi == abi)) project.android_abi = abi;
                        ImGui::EndCombo();
                    }
                    ImGui::InputInt("Android API level", &project.android_api);
                    project.android_api = std::max(21, project.android_api);
                }
                edit("CMake options (-DNAME=value per line)", project.options, true);
                ImGui::InputInt("Parallel jobs", &project.jobs);
                project.jobs = std::max(1, project.jobs);
                ImGui::TextWrapped("Build directory: %s", workspace.build(profile, project).c_str());
                ImGui::TextWrapped("Target prefix: %s", workspace.prefix(profile).c_str());
                if (ImGui::Button("Configure sample")) launch("configure");
                ImGui::SameLine(); if (ImGui::Button("Build sample")) launch("build");
                ImGui::SameLine(); if (ImGui::Button("Install sample")) launch("install");
                ImGui::SameLine(); if (ImGui::Button("Clean sample")) launch("clean");
                if (ImGui::Button("Build Proteus Engine")) launch("engine-build");
                ImGui::SameLine();
                if (ImGui::Button("Build Engine + sample")) launch("engine-sample-build");
                ImGui::Separator();
                ImGui::TextUnformatted("Portlib inventory and catalog");
                ImGui::TextWrapped("Existing SDK portlibs are discovered by the toolchain. Generic recipe rebuilding and managed package transactions are still in progress.");
                if (ImGui::Button("List installed portlibs")) launch("list-installed");
                ImGui::SameLine(); if (ImGui::Button("List portlib recipes")) launch("repos");
                ImGui::EndTabItem();
            }
            ImGui::EndTabBar();
            selectTabOnce = false;
        }
                ImGui::EndTabItem();
            }
            ImGui::EndTabBar();
            selectMainTabOnce = false;
        }
        ImGui::EndDisabled();
        ImGui::EndChild();

        if (browseTarget) {
            ImGui::OpenPopup("Browse path");
            if (ImGui::BeginPopupModal("Browse path", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
                edit("Directory", browse);
                if (ImGui::Button("Parent")) browse = fs::path(browse).parent_path().string();
                ImGui::BeginChild("entries", ImVec2(700, 320), true);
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
                    return a < b;
                });
                for (const auto& entry : entries) {
                    const auto path = entry.path();
                    std::error_code entryError;
                    const bool directoryEntry = entry.is_directory(entryError);
                    if (!directoryEntry && folder) continue;
                    const auto label = path.filename().string() + (directoryEntry ? "/" : "");
                    if (ImGui::Selectable(label.c_str())) {
                        if (directoryEntry) browse = path.string();
                        else { *browseTarget = path.string(); browseTarget = nullptr; ImGui::CloseCurrentPopup(); break; }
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
                        ImGui::CloseCurrentPopup();
                    } catch (const std::exception& error) { append(std::string(error.what()) + "\n"); }
                }
                ImGui::SameLine();
                if (ImGui::Button("Cancel")) { browseTarget = nullptr; ImGui::CloseCurrentPopup(); }
                ImGui::EndPopup();
            }
        }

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
        backend.present();
    }
    if (task.valid()) task.wait();
    return 0;
}
