#include "project_library_screen.hpp"

#include <algorithm>
#include <cmath>
#include <cctype>
#include <cstdlib>
#include <exception>
#include <fstream>
#include <iterator>
#include <memory>
#include <set>
#include <stdexcept>

#include <proteus/sdl2.h>
#include <proteus/scene_json.hpp>
#include <SDL.h>

namespace {
using namespace proteus;

std::filesystem::path project_manager_data_dir() {
    if (const char* override_path = std::getenv("PROTEUS_PROJECT_MANAGER_DATA")) {
        if (*override_path != '\0') return override_path;
    }
    const std::filesystem::path source_dir = PROTEUS_PROJECT_MANAGER_SOURCE_DIR;
    if (std::filesystem::is_regular_file(source_dir / "scenes/project-manager.scene.json"))
        return source_dir;
    char* executable_dir = SDL_GetBasePath();
    if (!executable_dir) throw std::runtime_error("Cannot locate Project Manager resources: " + std::string(SDL_GetError()));
    const std::filesystem::path install_data = std::filesystem::path(executable_dir) /
        "../share/proteus/project-manager";
    SDL_free(executable_dir);
    return install_data.lexically_normal();
}

std::unique_ptr<Node> load_project_manager_scene() {
    const auto data_dir = project_manager_data_dir();
    const auto scene_path = data_dir / "scenes/project-manager.scene.json";
    std::string error;
    auto root = proteus::load_scene_json_file(scene_path.string(), error,
        data_dir.string());
    if (!root) throw std::runtime_error("Cannot load Project Manager NodeUI scene: " + error);
    if (auto* control = node_cast<Control>(root.get())) {
        control->size = {1120, 680};
        control->theme = std::make_shared<Theme>();
    }
    return root;
}

Label* add_label(Node& parent, const char* name, std::string text,
                 Vector2 position, Vector2 size) {
    auto label = std::make_unique<Label>(name);
    label->text = std::move(text);
    label->position = position;
    label->size = size;
    return static_cast<Label*>(parent.add_child(std::move(label)));
}

Button* add_button(Node& parent, const char* name, std::string text,
                   Vector2 position, Vector2 size) {
    auto button = std::make_unique<Button>(name);
    button->text = std::move(text);
    button->position = position;
    button->size = size;
    return static_cast<Button*>(parent.add_child(std::move(button)));
}

std::filesystem::path icon_path_for(const proteus::host::ProjectLibraryEntry& project) {
    const auto custom_root_icon = project.root / "icon.png";
    if (std::filesystem::is_regular_file(custom_root_icon)) return custom_root_icon;
    const auto custom_asset_icon = project.root / "assets/icon.png";
    if (std::filesystem::is_regular_file(custom_asset_icon)) return custom_asset_icon;
    return project_manager_data_dir() / "assets/project.png";
}

void collect_project_features(const proteus::host::SceneNode& node,
                              std::set<std::string>& features) {
    const auto& type = node.type;
    if (type == "Control" || type == "Panel" || type == "ColorRect" || type == "TabContainer" ||
        type == "ScrollBox" || type == "WiiUGamePadViewport" ||
        type == "TextureRect" || type == "Button" || type == "CheckBox" ||
        type == "Label" || type == "LineEdit") features.insert("proteus-ui");
    if (type == "Button" || type == "CheckBox" || type == "LineEdit" ||
        type == "Sprite2D") features.insert("proteus-input");
    if (type == "TextureRect" || type == "Sprite2D") features.insert("proteus-image");
    if (type == "AudioStreamPlayer") features.insert("proteus-audio");
    if (type == "VideoStreamPlayer") features.insert("proteus-video");
    if (type == "Node3D" || type == "MeshInstance3D" || type == "Camera3D" ||
        type == "DirectionalLight3D") features.insert("proteus-3d");
    for (const auto& child : node.children) collect_project_features(child, features);
}

bool has_compile_link_record(const std::string& feature, const std::string& platform) {
    static const std::set<std::string> common{
        "linux", "android", "gamecube", "wii", "wiiu", "ps3"};
    static const std::set<std::string> video{"linux"};
    static const std::set<std::string> three_d{"linux", "android", "wiiu", "ps3"};
    if (feature == "proteus-video") return video.count(platform) != 0;
    if (feature == "proteus-3d") return three_d.count(platform) != 0;
    return common.count(platform) != 0;
}

std::string compact_text(std::string value, std::size_t maximum) {
    if (value.size() <= maximum) return value;
    if (maximum <= 3) return value.substr(0, maximum);
    value.resize(maximum - 3);
    value += "...";
    return value;
}

std::string ascii_lower(std::string value) {
    std::transform(value.begin(), value.end(), value.begin(), [](unsigned char character) {
        return static_cast<char>(std::tolower(character));
    });
    return value;
}

} // namespace

ProjectLibraryScreen::ProjectLibraryScreen(proteus::host::Workspace& workspace,
                                           void* sdl_renderer)
    : workspace_(workspace),
      native_renderer_(sdl_renderer),
      library_root_(proteus::host::load_project_library_root(workspace.root)),
      renderer_(sdl_renderer), scene_(load_project_manager_scene()) {
    const auto data_dir = project_manager_data_dir();
    std::filesystem::path font = data_dir / "assets/DejaVuSansMono.ttf";
    if (!std::filesystem::is_regular_file(font))
        font = proteus::host::proteus_data_dir() / "project-manager" / "DejaVuSansMono.ttf";
    std::string font_error;
    if (!renderer_.set_font(font.string(), 16, font_error))
        throw std::runtime_error("Cannot initialize Proteus UI font: " + font_error);
    build_scene();
    load_projects();
}

void ProjectLibraryScreen::build_scene() {
    auto* root = scene_.get_node(".");
    auto* header = scene_.get_node("Header");
    auto* library = scene_.get_node("LibraryPanel");
    project_scroll_box_ = node_cast<ScrollBox>(scene_.get_node("LibraryPanel/ProjectList"));
    auto* details = scene_.get_node("ProjectDetails");
    auto* status = scene_.get_node("StatusBar");
    if (!root || !header || !library || !project_scroll_box_ || !details || !status)
        throw std::runtime_error("Project Manager scene is missing a required panel");
    add_label(*header, "AppTitle", "Proteus Project Manager", {24, 16}, {560, 36});
    add_label(*header, "AppSubtitle", "Engine-powered project workspace",
        {static_cast<float>(width_ - 340), 22}, {280, 24});

    add_label(*library, "LibraryTitle", "PROJECT LIBRARY", {16, 14}, {240, 26});
    refresh_button_ = add_button(*library, "Refresh", "Refresh", {236, 12}, {72, 30});
    refresh_button_->pressed.connect([this] { refresh(); });
    search_ = static_cast<LineEdit*>(library->add_child(std::make_unique<LineEdit>("Search")));
    search_->placeholder = "Filter projects";
    search_->position = {16, 52};
    search_->size = {280, 34};
    search_->text_changed.connect([this](const std::string&) {
        project_scroll_box_->set_scroll_offset({0, 0});
        load_projects();
    });

    selected_icon_ = static_cast<TextureRect*>(details->add_child(
        std::make_unique<TextureRect>("SelectedProjectIcon")));
    selected_icon_->position = {24, 20};
    selected_icon_->size = {76, 76};
    title_label_ = add_label(*details, "ProjectTitle", "Select a project", {116, 22}, {600, 36});
    details_label_ = add_label(*details, "ProjectMetadata", "Choose a project from the library.",
        {116, 62}, {600, 24});
    description_label_ = add_label(*details, "ProjectDescription", "",
        {24, 116}, {static_cast<float>(width_ - 392), 52});
    description_label_->autowrap = true;
    add_label(*details, "TargetTitle", "BUILD TARGET", {24, 194}, {220, 24});
    static const char* platforms[] = {"Linux", "Android", "Wii", "Wii U", "PS3"};
    static const char* platform_ids[] = {"linux", "android", "wii", "wiiu", "ps3"};
    for (std::size_t i = 0; i < std::size(platforms); ++i) {
        auto* button = add_button(*details, (std::string("Target-") + platform_ids[i]).c_str(),
            platforms[i], {24.0f + static_cast<float>(i) * 82.0f, 226}, {74, 32});
        button->pressed.connect([this, platform = std::string(platform_ids[i])] {
            select_platform(platform);
        });
        platform_buttons_.push_back(button);
    }
    target_label_ = add_label(*details, "TargetStatus", "", {24, 266},
        {static_cast<float>(width_ - 392), 30});
    add_label(*details, "FeatureTitle", "PROJECT FEATURES", {24, 314}, {240, 24});
    feature_headers_[0] = add_label(*details, "RequiredHeader", "Required", {210, 337}, {66, 20});
    feature_headers_[1] = add_label(*details, "LinkedHeader", "Linked", {280, 337}, {60, 20});
    feature_headers_[2] = add_label(*details, "VerifiedHeader", "Verified", {344, 337}, {72, 20});
    static const char* feature_names[] = {"proteus-ui", "proteus-input", "proteus-image",
        "proteus-audio", "proteus-video", "proteus-3d"};
    for (std::size_t i = 0; i < std::size(feature_names); ++i) {
        auto* label = add_label(*details, (std::string("Feature-") + std::to_string(i)).c_str(),
            feature_names[i], {24, 358.0f + static_cast<float>(i) * 23.0f}, {170, 20});
        feature_labels_.push_back(label);
        for (std::size_t column = 0; column < 3; ++column) {
            auto icon = std::make_unique<TextureRect>(("FeatureStatus" + std::to_string(i) +
                "-" + std::to_string(column)).c_str());
            icon->size = {18, 18};
            icon->aspect_mode = TextureRect::AspectMode::KeepCentered;
            feature_status_icons_[i][column] = static_cast<TextureRect*>(details->add_child(std::move(icon)));
        }
    }
    open_button_ = add_button(*details, "OpenProject", "Open Project", {24, 500}, {150, 40});
    open_button_->pressed.connect([this] { open_selected(); });
    build_button_ = add_button(*details, "BuildProject", "Build Engine + Project",
        {190, 500}, {214, 40});
    build_button_->pressed.connect([this] { if (build_callback_) build_callback_(); });
    status_label_ = add_label(*status, "Status", "Ready. Simple Sample is selected by default.",
        {12, 3}, {static_cast<float>(width_ - 56), 26});
    relayout(width_, height_);
    update_target_status();
}

void ProjectLibraryScreen::resize(int width, int height) {
    width_ = std::max(800, width);
    height_ = std::max(560, height);
    relayout(width_, height_);
    load_projects();
}

void ProjectLibraryScreen::relayout(int width, int height) {
    auto* root = node_cast<Control>(scene_.get_node("."));
    auto* header = scene_.get_node("Header");
    auto* library = scene_.get_node("LibraryPanel");
    auto* details = scene_.get_node("ProjectDetails");
    auto* status = scene_.get_node("StatusBar");
    if (!root || !header || !library || !details || !status) return;
    root->size = {static_cast<float>(width), static_cast<float>(height)};
    auto* header_ui = node_cast<NodeUI>(header);
    header_ui->anchors = {0, 0, 1, 0};
    header_ui->offsets = {0, 0, 0, 72};
    auto* library_ui = node_cast<NodeUI>(library);
    library_ui->anchors = {0, 0, 0, 1};
    library_ui->offsets = {16, 88, 340, -52};
    auto* detail_ui = node_cast<NodeUI>(details);
    detail_ui->anchors = {0, 0, 1, 1};
    detail_ui->offsets = {356, 88, -16, -52};
    auto* status_ui = node_cast<NodeUI>(status);
    status_ui->anchors = {0, 1, 1, 1};
    status_ui->offsets = {16, -44, -16, -12};
    if (auto* label = node_cast<Label>(scene_.get_node("StatusBar/Status"))) {
        label->position = {12, 3};
        label->size = {static_cast<float>(width - 56), 26};
    }
    if (auto* label = node_cast<Label>(scene_.get_node("Header/AppSubtitle")))
        label->position = {static_cast<float>(width - 340), 22};
    if (description_label_) description_label_->size = {static_cast<float>(width - 392), 52};
    const auto detail_width = static_cast<float>(width - 348);
    const auto feature_status_x = std::max(198.0f, detail_width - 220.0f);
    const float status_columns[] = {feature_status_x, feature_status_x + 72.0f,
        feature_status_x + 144.0f};
    const char* headers[] = {"Required", "Linked", "Verified"};
    for (std::size_t i = 0; i < feature_headers_.size(); ++i) {
        feature_headers_[i]->position = {status_columns[i] - 2.0f, 337};
        feature_headers_[i]->size = {68, 20};
        feature_headers_[i]->text = headers[i];
    }
    for (std::size_t row = 0; row < feature_labels_.size(); ++row) {
        feature_labels_[row]->size = {feature_status_x - 34.0f, 20};
        for (std::size_t column = 0; column < 3; ++column) {
            feature_status_icons_[row][column]->position = {
                status_columns[column] + 22.0f, 359.0f + static_cast<float>(row) * 23.0f};
        }
    }
    project_scroll_box_->position = {16, 96};
    project_scroll_box_->size = {292, static_cast<float>(std::max(64, height - 252))};
    (void)project_scroll_box_->set_scroll_offset(project_scroll_box_->scroll_offset);
}

void ProjectLibraryScreen::load_projects() {
    try {
        projects_ = proteus::host::scan_project_library(library_root_);
        const auto sample_root = proteus::host::proteus_data_dir() / "templates" / "proteus-game-testbed";
        if (std::filesystem::is_regular_file(sample_root / "proteus.project")) {
            const auto canonical_sample = std::filesystem::weakly_canonical(sample_root);
            const auto found = std::find_if(projects_.begin(), projects_.end(), [&canonical_sample](const auto& entry) {
                return std::filesystem::weakly_canonical(entry.root) == canonical_sample;
            });
            if (found == projects_.end()) {
                proteus::host::ProjectLibraryEntry sample;
                sample.root = sample_root;
                sample.metadata = proteus::host::load_project_metadata(sample_root);
                projects_.insert(projects_.begin(), std::move(sample));
            }
        }
        std::stable_sort(projects_.begin(), projects_.end(), [](const auto& left, const auto& right) {
            return ascii_lower(left.root.filename().string()) < ascii_lower(right.root.filename().string());
        });
        const auto query = search_ ? ascii_lower(search_->text) : std::string{};
        filtered_project_indices_.clear();
        for (std::size_t index = 0; index < projects_.size(); ++index) {
            const auto title = ascii_lower(projects_[index].metadata.title);
            const auto folder = ascii_lower(projects_[index].root.filename().string());
            if (query.empty() || title.find(query) != std::string::npos || folder.find(query) != std::string::npos)
                filtered_project_indices_.push_back(index);
        }
        while (project_buttons_.size() < filtered_project_indices_.size()) {
            const std::size_t index = project_buttons_.size();
            auto row = std::make_unique<Button>(("Project" + std::to_string(index)).c_str());
            auto* button = row.get();
            button->position = {4, 4.0f + static_cast<float>(index) * 52.0f};
            button->size = {276, 46};
            auto icon = std::make_unique<TextureRect>(("ProjectIcon" + std::to_string(index)).c_str());
            icon->position = {8, 6};
            icon->size = {34, 34};
            project_icons_.push_back(static_cast<TextureRect*>(button->add_child(std::move(icon))));
            project_names_.push_back(add_label(*button,
                ("ProjectName" + std::to_string(index)).c_str(), "", {52, 4}, {214, 22}));
            project_paths_.push_back(add_label(*button,
                ("ProjectPath" + std::to_string(index)).c_str(), "", {52, 25}, {214, 16}));
            button->pressed.connect([this, index] {
                if (index >= project_button_indices_.size() ||
                    project_button_indices_[index] >= projects_.size()) return;
                selected_project_ = projects_[project_button_indices_[index]].root;
                show_selected_project();
            });
            project_buttons_.push_back(static_cast<Button*>(project_scroll_box_->add_child(std::move(row))));
            project_button_indices_.push_back(static_cast<std::size_t>(-1));
        }
        relayout(width_, height_);
        for (std::size_t i = 0; i < project_buttons_.size(); ++i) {
            auto* button = project_buttons_[i];
            if (i >= filtered_project_indices_.size()) {
                button->visible = false;
                button->text.clear();
                button->enabled = false;
                project_button_indices_[i] = static_cast<std::size_t>(-1);
                continue;
            }
            button->visible = true;
            button->position.y = 4.0f + static_cast<float>(i) * 52.0f;
            const auto project_index = filtered_project_indices_[i];
            project_button_indices_[i] = project_index;
            const auto& project = projects_[project_index];
            button->text.clear();
            button->enabled = project.valid();
            project_icons_[i]->texture_path = icon_path_for(project).string();
            project_names_[i]->text = compact_text(project.metadata.title, 24);
            project_paths_[i]->text = compact_text(project.root.filename().string(), 24);
        }
        (void)project_scroll_box_->set_scroll_offset(project_scroll_box_->scroll_offset);
        const auto sample = std::find_if(projects_.begin(), projects_.end(), [](const auto& entry) {
            return entry.metadata.title == "Proteus Simple Sample" ||
                   entry.root.filename() == "proteus-game-testbed";
        });
        if (selected_project_.empty() && sample != projects_.end()) selected_project_ = sample->root;
        if (!selected_project_.empty()) show_selected_project();
    } catch (const std::exception& error) {
        set_status(std::string("Project scan failed: ") + error.what());
    }
}

void ProjectLibraryScreen::refresh() {
    load_projects();
    set_status("Project library refreshed.");
}

void ProjectLibraryScreen::select_platform(std::string platform) {
    selected_platform_ = std::move(platform);
    update_target_status();
}

void ProjectLibraryScreen::set_status(std::string status) {
    if (status_label_) status_label_->text = std::move(status);
}

void ProjectLibraryScreen::set_open_callback(
    std::function<bool(const std::filesystem::path&)> callback) {
    open_callback_ = std::move(callback);
}

void ProjectLibraryScreen::handle_event(const void* event) {
    if (!event) return;
    const auto size = node_cast<NodeUI>(scene_.get_node("."))->size;
    (void)renderer_.handle_event(event, scene_, size);
}

void ProjectLibraryScreen::render() {
    std::string error;
    auto* renderer = static_cast<SDL_Renderer*>(native_renderer_);
    SDL_SetRenderDrawColor(renderer, 19, 20, 22, 255);
    SDL_RenderClear(renderer);
    if (!renderer_.draw(*scene_.get_node("."), error)) set_status("UI render failed: " + error);
    SDL_RenderPresent(renderer);
}

bool ProjectLibraryScreen::open_project(const std::filesystem::path& project_root) {
    std::error_code error;
    const auto requested = std::filesystem::weakly_canonical(project_root, error);
    if (error) {
        set_status("Cannot resolve requested project path: " + error.message());
        return false;
    }
    const auto found = std::find_if(projects_.begin(), projects_.end(), [&requested](const auto& project) {
        std::error_code project_error;
        return std::filesystem::weakly_canonical(project.root, project_error) == requested && !project_error;
    });
    if (found == projects_.end()) {
        set_status("Project is not present in the selected project library.");
        return false;
    }
    if (!found->valid()) {
        set_status("Cannot open invalid project: " + found->error);
        return false;
    }
    selected_project_ = found->root;
    show_selected_project();
    return open_selected();
}

bool ProjectLibraryScreen::open_selected() {
    if (selected_project_.empty()) {
        set_status("Select a project before opening it.");
        return false;
    }
    if (!open_callback_) {
        set_status("The Proteus Editor launch service is unavailable.");
        return false;
    }
    if (!open_callback_(selected_project_)) return false;
    show_selected_project();
    set_status("Opening project in Proteus Editor…");
    return true;
}

void ProjectLibraryScreen::show_selected_project() {
    const auto found = std::find_if(projects_.begin(), projects_.end(), [this](const auto& entry) {
        return entry.root == selected_project_;
    });
    if (found == projects_.end()) return;
    title_label_->text = found->metadata.title;
    details_label_->text = found->metadata.project_type + "  |  v" + found->metadata.version +
        "  |  " + (found->metadata.author.empty() ? "Unknown author" : found->metadata.author);
    description_label_->text = found->metadata.description;
    description_label_->text = compact_text(std::move(description_label_->text), 220);
    selected_icon_->texture_path = icon_path_for(*found).string();
    update_feature_status();
    set_status(found->valid() ? "Selected " + found->metadata.title : found->error);
}

void ProjectLibraryScreen::update_target_status() {
    try {
        const auto profile = workspace_.discover(workspace_.load(selected_platform_));
        std::string state = profile.detected && profile.toolchain_valid
            ? "Detected and toolchain valid" : "SDK or compiler not fully validated";
        target_label_->text = selected_platform_ + "  ·  " + state;
    } catch (const std::exception& error) {
        target_label_->text = selected_platform_ + "  ·  " + error.what();
    }
    update_feature_status();
}

void ProjectLibraryScreen::update_feature_status() {
    std::set<std::string> required;
    const auto selected = std::find_if(projects_.begin(), projects_.end(), [this](const auto& entry) {
        return entry.root == selected_project_;
    });
    if (selected != projects_.end()) {
        try {
            const auto document = proteus::host::load_scene_document(selected->root,
                selected->metadata.main_scene);
            collect_project_features(document.root, required);
        } catch (const std::exception&) {
            required.insert("scene unavailable");
        }
    }
    std::string cmake_text;
    if (selected != projects_.end()) {
        std::ifstream input(selected->root / "CMakeLists.txt");
        cmake_text.assign(std::istreambuf_iterator<char>(input), std::istreambuf_iterator<char>());
    }
    static const char* known_features[] = {"proteus-ui", "proteus-input", "proteus-image",
        "proteus-audio", "proteus-video", "proteus-3d"};
    static const char* link_markers[] = {"proteus-ui-", "proteus-sdl2", "proteus-image",
        "proteus-sdl2-mixer", "proteus-video-ffmpeg", "proteus-gfx-"};
    const auto true_icon = (project_manager_data_dir() / "assets/status-true.png").string();
    const auto false_icon = (project_manager_data_dir() / "assets/status-false.png").string();
    for (std::size_t i = 0; i < feature_labels_.size(); ++i) {
        const std::string feature = known_features[i];
        const bool is_required = required.count(feature) != 0;
        const bool linked = is_required && !cmake_text.empty() &&
            cmake_text.find(link_markers[i]) != std::string::npos;
        const auto verification = selected == projects_.end() ? std::filesystem::path{} :
            selected->root / ".proteus" / "verification" / (selected_platform_ + ".json");
        std::string verification_text;
        if (is_required && std::filesystem::is_regular_file(verification)) {
            std::ifstream input(verification);
            verification_text.assign(std::istreambuf_iterator<char>(input),
                std::istreambuf_iterator<char>());
        }
        const bool verified = is_required && has_compile_link_record(feature, selected_platform_) &&
            verification_text.find("\"runtime_verified\": true") != std::string::npos;
        feature_status_icons_[i][0]->texture_path = (is_required ? true_icon : false_icon);
        feature_status_icons_[i][1]->texture_path = (linked ? true_icon : false_icon);
        feature_status_icons_[i][2]->texture_path = (verified ? true_icon : false_icon);
    }
}

void ProjectLibraryScreen::set_build_callback(std::function<void()> callback) {
    build_callback_ = std::move(callback);
}
