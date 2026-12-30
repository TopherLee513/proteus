#include "project.hpp"

#include <algorithm>
#include <chrono>
#include <fstream>
#include <iostream>
#include <stdexcept>

using namespace proteus::host;

namespace {
void require(bool condition, const std::string& message) {
    if (!condition) throw std::runtime_error(message);
}
}

int main() {
    const auto stamp = std::chrono::steady_clock::now().time_since_epoch().count();
    const auto root = fs::temp_directory_path() / ("proteus project manifest " + std::to_string(stamp));
    try {
        const auto default_button = make_default_scene_node("Button");
        require(default_button.type == "Button" && default_button.name == "Button" &&
                default_button.properties.at("size") == "144,44" &&
                default_button.properties.at("anchors") == "0,0,0,0" &&
                default_button.properties.at("enabled") == "true",
            "New Button node does not have visible, editable UI defaults");
        const auto default_gamepad = make_default_scene_node("WiiUGamePadViewport", "Inventory");
        require(default_gamepad.name == "Inventory" &&
                default_gamepad.properties.at("anchors") == "0,0,1,1",
            "Wii U GamePad viewport does not default to filling its parent");
        const auto default_item_list = make_default_scene_node("ItemList", "Targets");
        require(default_item_list.properties.at("size") == "240,180" &&
                default_item_list.properties.at("items").empty() &&
                default_item_list.properties.at("selected") == "-1" &&
                default_item_list.properties.at("row_height") == "32",
            "New ItemList does not have useful selection and layout defaults");
        const auto default_vbox = make_default_scene_node("VBoxContainer", "Menu");
        require(default_vbox.properties.at("size") == "320,240" &&
                default_vbox.properties.at("separation") == "8" &&
                default_vbox.properties.at("padding") == "8" &&
                default_vbox.properties.at("fill_cross_axis") == "true",
            "New VBoxContainer does not have useful layout defaults");
        const auto default_mesh = make_default_scene_node("MeshInstance3D");
        require(default_mesh.properties.at("scale") == "1,1,1" &&
                default_mesh.properties.at("rotation_quaternion") == "0,0,0,1",
            "New 3D nodes do not have identity transform defaults");
        const std::pair<const char*, const char*> ui_sizes[] = {
            {"Panel", "240,160"}, {"ColorRect", "160,64"}, {"TabContainer", "320,240"},
            {"HBoxContainer", "320,240"}, {"VBoxContainer", "320,240"},
            {"ScrollBox", "240,180"}, {"ItemList", "240,180"}, {"TextureRect", "128,128"},
            {"Button", "144,44"}, {"CheckBox", "160,36"},
            {"Label", "160,32"}, {"LineEdit", "200,40"}
        };
        for (const auto& expected : ui_sizes) {
            const auto node = make_default_scene_node(expected.first);
            require(node.properties.at("size") == expected.second,
                std::string("New ") + expected.first + " has no useful initial size");
        }
        const auto default_color_rect = make_default_scene_node("ColorRect", "Accent");
        require(default_color_rect.properties.at("color") == "0.8,0.2,0.25,1",
            "New ColorRect does not have a serialized default color");
        fs::create_directories(root / "new project");
        auto metadata = default_project_metadata(root / "new project");
        metadata.title = "Portable Sample";
        metadata.description = "A test app for the Proteus Engine.";
        metadata.author = "Proteus Test";
        initialize_project(root / "new project", metadata);

        const auto projectRoot = root / "new project";
        fs::create_directories(root / "library" / "Beta");
        save_project_metadata(root / "library" / "Beta", default_project_metadata(root / "library" / "Beta"));
        fs::create_directories(root / "library" / "alpha");
        save_project_metadata(root / "library" / "alpha", default_project_metadata(root / "library" / "alpha"));
        fs::create_directories(root / "library" / ".hidden");
        save_project_metadata(root / "library" / ".hidden", default_project_metadata(root / "library" / ".hidden"));
        fs::create_directories(root / "library" / "Nested" / "Ignored");
        save_project_metadata(root / "library" / "Nested" / "Ignored",
                              default_project_metadata(root / "library" / "Nested" / "Ignored"));
        fs::create_directories(root / "library" / "Broken");
        std::ofstream(root / "library" / "Broken" / "proteus.project") << "{ broken";
        const auto libraryEntries = scan_project_library(root / "library");
        require(libraryEntries.size() == 3 && libraryEntries[0].root.filename() == "alpha" &&
                libraryEntries[1].root.filename() == "Beta" && !libraryEntries[2].valid(),
            "Project library scan did not sort direct children, skip hidden/nested folders, or preserve invalid entries");
        save_project_library_root(root / "workspace", root / "library");
        require(load_project_library_root(root / "workspace") == fs::absolute(root / "library").lexically_normal(),
            "Project library selection did not persist in the workspace");
        for (const auto& relative : {"proteus.project", "CMakeLists.txt", "src/main.cpp",
                                     "assets", "scenes/main.scene.json"})
            require(fs::exists(projectRoot / relative), "Missing generated project file: " + std::string(relative));
        for (const auto& relative : {"assets/images/mascot.png", "assets/icon.png", "assets/audio/sound.wav",
                                     "assets/fonts/DejaVuSans.ttf", "assets/data/config.json",
                                     "assets/models/model.gltf"})
            require(fs::is_regular_file(projectRoot / relative), "Missing bundled sample asset: " + std::string(relative));
        fs::create_directories(projectRoot / "assets" / "z folder");
        fs::create_directories(projectRoot / "assets" / "A folder");
        std::ofstream(projectRoot / "assets" / "poster.PNG") << "image fixture";
        std::ofstream(projectRoot / "assets" / ".hidden.png") << "hidden fixture";
        const auto outsideImage = root / "outside.png";
        std::ofstream(outsideImage) << "outside fixture";
        std::error_code symlinkError;
        fs::create_symlink(outsideImage, projectRoot / "assets" / "outside-link.png", symlinkError);
        const auto images = list_project_resources(projectRoot, "assets", ProjectResourceFilter::Image);
        std::string image_listing;
        for (const auto& image : images)
            image_listing += (image.directory ? "[dir] " : "[file] ") + image.name + " ";
        require(images.size() == 10 && images[0].directory && images[0].name == "A folder" &&
                images[1].directory && images[1].name == "audio" &&
                images[2].directory && images[2].name == "brand" &&
                images[3].directory && images[3].name == "data" &&
                images[4].directory && images[4].name == "fonts" &&
                images[5].directory && images[5].name == "images" &&
                images[6].directory && images[6].name == "models" &&
                images[7].directory && images[7].name == "z folder" &&
                images[8].name == "icon.png" && images[9].name == "poster.PNG",
            "Project resource picker did not filter, hide, or sort image entries as expected: " + image_listing);
        require(symlinkError || std::none_of(images.begin(), images.end(), [](const ProjectResourceEntry& entry) {
                    return entry.name == "outside-link.png";
                }), "Project resource picker included a symlink to a resource outside the project");
        const auto models = list_project_resources(projectRoot, "assets/models", ProjectResourceFilter::Model);
        std::string model_listing;
        for (const auto& model : models) model_listing += model.relative_path + " ";
        require(models.size() == 2 && models[0].relative_path == "assets/models/model.gltf" &&
                models[1].relative_path == "assets/models/model.obj",
            "Project resource picker did not filter model files: " + model_listing);
        bool rejected_escape = false;
        try { (void)list_project_resources(projectRoot, "../outside", ProjectResourceFilter::Any); }
        catch (const std::runtime_error&) { rejected_escape = true; }
        require(rejected_escape, "Project resource picker accepted a path outside the project root");
        auto loaded = load_project_metadata(projectRoot);
        require(loaded.title == metadata.title, "Project title did not round-trip");
        require(loaded.description == metadata.description, "Project description did not round-trip");
        require(loaded.author == metadata.author, "Project author did not round-trip");
        require(loaded.engine == "ProteusEngine", "Engine identity was not recorded");
        require(!loaded.engine_version.empty(), "Engine version was not recorded");
        const auto initialScene = load_scene_document(projectRoot, loaded.main_scene);
        require(initialScene.root.id.size() == 36 && !initialScene.requires_save,
            "Initialized project scene did not persist a stable root UUID");
        require(initialScene.root.type == "Control" && initialScene.root.children.size() == 5,
            "Initialized sample scene is not a supported UI scene");
        require(initialScene.root.children[0].type == "TextureRect" &&
                initialScene.root.children[0].properties.at("texture") == "assets/images/mascot.png" &&
                initialScene.root.children[1].properties.at("stream") == "assets/audio/sound.wav" &&
                initialScene.root.children[2].type == "Label" &&
                initialScene.root.children[3].type == "Button" &&
                initialScene.root.children[4].name == "Exit",
            "Initialized sample scene uses runtime-unsupported node or resource fields");

        SceneDocument featureScene;
        featureScene.root = make_default_scene_node("Control", "Root");
        auto textureNode = make_default_scene_node("TextureRect", "Logo");
        textureNode.properties["texture"] = "assets/logo.png";
        featureScene.root.children.push_back(std::move(textureNode));
        auto audioNode = make_default_scene_node("AudioStreamPlayer", "Music");
        featureScene.root.children.push_back(std::move(audioNode));
        auto meshNode = make_default_scene_node("MeshInstance3D", "Model");
        meshNode.properties["mesh"] = "assets/model.GLB";
        featureScene.root.children.push_back(std::move(meshNode));
        featureScene.root.children.push_back(make_default_scene_node("Button", "UseController"));
        auto body2d = make_default_scene_node("Node2D", "Body2D");
        body2d.properties["physics2d_shape"] = "box";
        body2d.properties["physics2d_enabled"] = "true";
        featureScene.root.children.push_back(std::move(body2d));
        auto body3d = make_default_scene_node("Node3D", "Body3D");
        body3d.properties["physics_shape"] = "sphere";
        featureScene.root.children.push_back(std::move(body3d));
        featureScene.root.children.push_back(make_default_scene_node("VideoStreamPlayer", "Cutscene"));
        auto listNode = make_default_scene_node("ItemList", "Targets");
        listNode.properties["items"] = "Linux\nWii U";
        featureScene.root.children.push_back(std::move(listNode));
        featureScene.root.children.push_back(make_default_scene_node("WiiUGamePadViewport", "Inventory"));
        const auto features = inspect_project_features(featureScene, "wiiu",
            "target_link_libraries(app PRIVATE Proteus::proteus-ui-gx2 "
            "Proteus::proteus-sdl2-image Proteus::proteus-ui-sdl2 Proteus::proteus-scene-gltf)", true);
        const auto feature = [&features](const char* id) -> const ProjectFeatureStatus& {
            const auto found = std::find_if(features.begin(), features.end(),
                [id](const ProjectFeatureStatus& item) { return item.id == id; });
            if (found == features.end()) throw std::runtime_error(std::string("Missing feature row: ") + id);
            return *found;
        };
        require(feature("proteus-ui").required && feature("proteus-ui").linked &&
                feature("proteus-ui").verified && feature("proteus-ui").target == "proteus-ui-gx2",
            "Project feature table did not resolve the required Wii U UI backend and successful build");
        require(feature("proteus-image").required && feature("proteus-image").linked &&
                feature("proteus-audio").required && feature("proteus-audio").linked &&
                feature("proteus-gltf").required && feature("proteus-gltf").linked &&
                feature("proteus-physics2d").required && feature("proteus-physics3d").required &&
                feature("proteus-video").required &&
                feature("proteus-font").required && feature("proteus-input").required,
            "Project feature table missed media, physics, or renderer requirements");
        require(feature("proteus-wiiu-gamepad").required &&
                feature("proteus-wiiu-gamepad").target.empty() &&
                !feature("proteus-wiiu-gamepad").linked &&
                !feature("proteus-wiiu-gamepad").verified,
            "Project feature table hid the missing native Wii U GamePad output backend");
        require(feature("proteus-input").required &&
                feature("proteus-input").target == "proteus-input-wiiu" &&
                !feature("proteus-input").linked && !feature("proteus-input").verified,
            "Project feature table did not identify the missing Wii U input adapter");
        const auto linkedInputFeatures = inspect_project_features(featureScene, "wiiu",
            "target_link_libraries(app PRIVATE Proteus::proteus-input-wiiu)", true);
        const auto linkedInput = std::find_if(linkedInputFeatures.begin(), linkedInputFeatures.end(),
            [](const ProjectFeatureStatus& item) { return item.id == "proteus-input"; });
        require(linkedInput != linkedInputFeatures.end() && linkedInput->required &&
                linkedInput->linked && linkedInput->verified,
            "Project feature table did not verify a linked Wii U input adapter");
        const auto commentOnlyFeatures = inspect_project_features(featureScene, "wiiu",
            "# target_link_libraries(app PRIVATE Proteus::proteus-ui-gx2)\n"
            "message(\"Proteus::proteus-sdl2-image\")\n", true);
        require(std::none_of(commentOnlyFeatures.begin(), commentOnlyFeatures.end(),
                [](const ProjectFeatureStatus& item) { return item.linked || item.verified; }),
            "Project feature table treated a comment or message text as a linked CMake target");
        const auto plainTargetFeatures = inspect_project_features(featureScene, "wiiu",
            "target_link_libraries(app PRIVATE proteus-ui-gx2)", true);
        const auto plainUi = std::find_if(plainTargetFeatures.begin(), plainTargetFeatures.end(),
            [](const ProjectFeatureStatus& item) { return item.id == "proteus-ui"; });
        require(plainUi != plainTargetFeatures.end() && plainUi->linked && plainUi->verified,
            "Project feature table did not recognize a directly linked unqualified Engine target");
        const auto unavailable_features = inspect_project_features(featureScene, "xbox360", "", true);
        const auto unavailable_ui = std::find_if(unavailable_features.begin(), unavailable_features.end(),
            [](const ProjectFeatureStatus& item) { return item.id == "proteus-ui"; });
        require(unavailable_ui != unavailable_features.end() && unavailable_ui->required &&
                unavailable_ui->target.empty() && !unavailable_ui->linked && !unavailable_ui->verified,
            "Project feature table claimed an unavailable Xbox 360 UI backend");
        const auto ignored_gamepad = std::find_if(unavailable_features.begin(), unavailable_features.end(),
            [](const ProjectFeatureStatus& item) { return item.id == "proteus-wiiu-gamepad"; });
        require(ignored_gamepad != unavailable_features.end() && !ignored_gamepad->required,
            "Project feature table treated Wii U GamePad output as required on Xbox 360");
        const auto unavailable_input = std::find_if(unavailable_features.begin(), unavailable_features.end(),
            [](const ProjectFeatureStatus& item) { return item.id == "proteus-input"; });
        require(unavailable_input != unavailable_features.end() && unavailable_input->required &&
                unavailable_input->target.empty() && !unavailable_input->linked,
            "Project feature table claimed an Xbox 360 input adapter was available");

        std::ifstream cmake(projectRoot / "CMakeLists.txt");
        const std::string cmakeText((std::istreambuf_iterator<char>(cmake)), std::istreambuf_iterator<char>());
        require(cmakeText.find("Proteus::proteus-engine") != std::string::npos,
            "Generated CMake app does not link Proteus Engine");
        require(cmakeText.find("Proteus::proteus-sdl2") != std::string::npos,
            "Generated CMake app does not link the Proteus SDL2 layer");
        require(cmakeText.find("SDL2::SDL2main") != std::string::npos,
            "Generated CMake app does not use the SDK SDL2 main shim when available");
        require(cmakeText.find("${SDL2_TARGET}") != std::string::npos,
            "Generated CMake app does not use the SDK's selected SDL2 link target");
        require(cmakeText.find("PROTEUS_SAMPLE_HAS_RUNTIME_SCENE=1") != std::string::npos &&
                cmakeText.find("${CMAKE_CURRENT_SOURCE_DIR}/scenes") != std::string::npos,
            "Generated CMake app does not enable and stage its runtime scene when dependencies exist");
        require(cmakeText.find("Proteus::proteus-physics3d-scene") != std::string::npos &&
                cmakeText.find("PROTEUS_SAMPLE_HAS_PHYSICS3D=1") != std::string::npos,
            "Generated CMake app does not conditionally link the optional physics scene backend");
        require(cmakeText.find("Proteus::proteus-physics2d-scene") != std::string::npos &&
                cmakeText.find("PROTEUS_SAMPLE_HAS_PHYSICS2D=1") != std::string::npos,
            "Generated CMake app does not conditionally link the optional 2D physics scene backend");
        require(cmakeText.find("LINK_GROUP:RESCAN,SDL2_mixer::SDL2_mixer-static,SDL2::SDL2-static") != std::string::npos,
            "Generated CMake app does not rescan static SDL audio link dependencies");
        std::ifstream source(projectRoot / "src/main.cpp");
        const std::string sourceText((std::istreambuf_iterator<char>(source)), std::istreambuf_iterator<char>());
        require(sourceText.find("SDL_CreateWindow") != std::string::npos &&
                sourceText.find("proteus_sdl2_create_renderer") != std::string::npos,
            "Generated app does not create its default SDL2 window and renderer");
        require(sourceText.find("SDL_InitSubSystem(SDL_INIT_AUDIO)") != std::string::npos &&
                sourceText.find("load_start_scene") != std::string::npos &&
                sourceText.find("scene_renderer->draw") != std::string::npos &&
                sourceText.find("scene_tree->dispatch_input") != std::string::npos &&
                sourceText.find("proteus_sdl2_translate_event") != std::string::npos &&
                sourceText.find("physics_scene->step") != std::string::npos &&
                sourceText.find("physics_scene2d->step") != std::string::npos &&
                sourceText.find("Start selected") != std::string::npos,
            "Generated app does not load, render, step physics, and route input through its main scene");
        require(sourceText.find("--frames") != std::string::npos &&
                sourceText.find("PROTEUS_SAMPLE_HAS_IMAGE") != std::string::npos &&
                sourceText.find("PROTEUS_SAMPLE_HAS_TTF") != std::string::npos,
            "Generated app is missing finite smoke-run or optional asset rendering paths");

        SceneDocument multiDisplay;
        multiDisplay.root = SceneNode{"Control", "Main", {}, {}};
        SceneNode gamepad{"WiiUGamePadViewport", "InventoryDisplay", {}, {}};
        gamepad.children.push_back(SceneNode{"Button", "UseItem", {}, {}});
        SceneNode androidOnly{"Control", "PhoneOverlay", {}, {{"requires_platform", "android"}}};
        androidOnly.children.push_back(SceneNode{"Label", "TouchHint", {}, {}});
        androidOnly.children.push_back(SceneNode{"Button", "TouchButton", {}, {}});
        multiDisplay.root.children.push_back(gamepad);
        multiDisplay.root.children.push_back(androidOnly);
        multiDisplay.root.children.push_back(SceneNode{"Button", "Pause", {}, {}});
        multiDisplay.connections.push_back({"InventoryDisplay/UseItem", "pressed", ".", "use_item"});
        multiDisplay.connections.push_back({"PhoneOverlay/TouchButton", "pressed", ".", "phone_action"});
        save_scene_document(projectRoot, "scenes/multidisplay.scene.json", multiDisplay);
        auto desktopScene = load_scene_document(projectRoot, "scenes/multidisplay.scene.json");
        require(desktopScene.root.id.size() == 36 && desktopScene.root.children[0].id.size() == 36 &&
                desktopScene.root.children[0].children[0].id.size() == 36 &&
                desktopScene.root.children[0].id != desktopScene.root.children[0].children[0].id,
            "Scene save did not assign unique stable UUIDs to every node");
        require(desktopScene.connections.size() == 2 &&
                desktopScene.connections[0].source_path == "InventoryDisplay/UseItem" &&
                desktopScene.connections[1].method == "phone_action",
            "Scene signal connections did not survive serialization or equality checks");

        SceneDocument optionsScene;
        optionsScene.root = SceneNode{"Control", "Options", {}, {}};
        optionsScene.root.children.push_back(SceneNode{"CheckBox", "Music", {},
            {{"text", "Music enabled"}, {"checked", "true"}}});
        optionsScene.connections.push_back({"Music", "toggled", ".", "set_music_enabled"});
        save_scene_document(projectRoot, "scenes/options.scene.json", optionsScene);
        const auto restoredOptions = load_scene_document(projectRoot, "scenes/options.scene.json");
        require(restoredOptions.root.children.size() == 1 &&
                restoredOptions.root.children.front().type == "CheckBox" &&
                restoredOptions.root.children.front().properties.at("checked") == "true" &&
                restoredOptions.connections.size() == 1 &&
                restoredOptions.connections.front().signal == "toggled" &&
                restoredOptions.connections.front().method == "set_music_enabled",
            "CheckBox state or toggled signal did not survive project scene serialization");

        SceneDocument itemListScene;
        itemListScene.root = make_default_scene_node("Control", "ProjectBrowser");
        auto projectList = make_default_scene_node("ItemList", "Projects");
        projectList.properties["items"] = "Simple Sample\nUI Demo";
        itemListScene.root.children.push_back(std::move(projectList));
        itemListScene.connections.push_back({"Projects", "item_selected", ".", "open_project"});
        save_scene_document(projectRoot, "scenes/item-list.scene.json", itemListScene);
        const auto restoredItemList = load_scene_document(projectRoot, "scenes/item-list.scene.json");
        require(restoredItemList.root.children.size() == 1 &&
                restoredItemList.root.children.front().type == "ItemList" &&
                restoredItemList.root.children.front().properties.at("items") == "Simple Sample\nUI Demo" &&
                restoredItemList.connections.size() == 1 &&
                restoredItemList.connections.front().signal == "item_selected",
            "ItemList rows or selection signal did not survive project scene serialization");

        SceneDocument physicsDocument;
        physicsDocument.root = SceneNode{"Node3D", "PhysicsWorld", {}, {}};
        physicsDocument.root.children.push_back(SceneNode{"MeshInstance3D", "Player", {},
            {{"physics_shape", "capsule"}, {"physics_dimensions", "0.4,1.2,0.4"},
             {"physics_mass", "2"}, {"physics_enabled", "true"}}});
        save_scene_document(projectRoot, "scenes/physics.scene.json", physicsDocument);
        const auto restoredPhysics = load_scene_document(projectRoot, "scenes/physics.scene.json");
        require(restoredPhysics.root.children[0].properties.at("physics_shape") == "capsule" &&
                restoredPhysics.root.children[0].properties.at("physics_dimensions") == "0.4,1.2,0.4" &&
                restoredPhysics.root.children[0].properties.at("physics_mass") == "2" &&
                restoredPhysics.root.children[0].properties.at("physics_enabled") == "true",
            "Physics collider Inspector properties did not survive scene save/load");
        const auto persistedRootId = desktopScene.root.id;
        require(filter_scene_for_platform(desktopScene, "linux") == 5 &&
                desktopScene.root.children.size() == 1 && desktopScene.root.children[0].name == "Pause" &&
                desktopScene.connections.empty(),
            "Non-Wii U scene filtering did not remove platform-only subtrees");
        auto wiiuScene = load_scene_document(projectRoot, "scenes/multidisplay.scene.json");
        require(wiiuScene.root.id == persistedRootId && scene_documents_equal(wiiuScene,
                load_scene_document(projectRoot, "scenes/multidisplay.scene.json")),
            "Scene node UUID changed across save/reload");
        const auto recoveryFile = scene_recovery_file(root / "state", projectRoot,
            "scenes/multidisplay.scene.json");
        require(!load_scene_recovery(recoveryFile).has_value() &&
                recoveryFile.string().find(projectRoot.string()) == std::string::npos,
            "Scene recovery was not isolated in workspace state");
        clear_scene_recovery(recoveryFile);
        auto recoveredSnapshot = wiiuScene;
        recoveredSnapshot.root.name = "Recovered Scene";
        save_scene_recovery(recoveryFile, recoveredSnapshot);
        recoveredSnapshot.root.name = "Updated Recovery Snapshot";
        save_scene_recovery(recoveryFile, recoveredSnapshot);
        const auto loadedRecovery = load_scene_recovery(recoveryFile);
        require(loadedRecovery && scene_documents_equal(*loadedRecovery, recoveredSnapshot),
            "Scene recovery snapshot did not survive save and reload");
        clear_scene_recovery(recoveryFile);
        require(!load_scene_recovery(recoveryFile).has_value(),
            "Cleared scene recovery snapshot remained available");
        require(filter_scene_for_platform(wiiuScene, "wiiu") == 3 &&
                wiiuScene.root.children.size() == 2 && wiiuScene.root.children[0].type == "WiiUGamePadViewport" &&
                wiiuScene.connections.size() == 1 && wiiuScene.connections[0].method == "use_item",
            "Wii U scene filtering did not preserve the GamePad viewport subtree");

        fs::create_directories(projectRoot / "scenes");
        std::ofstream(projectRoot / "scenes/legacy.scene.json")
            << R"({"schema_version":1,"root":{"type":"Node2D","name":"Legacy","children":[{"type":"Sprite2D","name":"Sprite"}]}})";
        auto legacyScene = load_scene_document(projectRoot, "scenes/legacy.scene.json");
        require(legacyScene.requires_save && legacyScene.root.id.size() == 36 &&
                legacyScene.root.children[0].id.size() == 36,
            "Legacy scene without UUIDs was not migrated in memory");
        const auto legacyId = legacyScene.root.id;
        save_scene_document(projectRoot, "scenes/legacy.scene.json", legacyScene);
        auto migratedScene = load_scene_document(projectRoot, "scenes/legacy.scene.json");
        require(!migratedScene.requires_save && migratedScene.root.id == legacyId,
            "Legacy scene UUID migration did not persist on save");
        std::ofstream(projectRoot / "scenes/duplicate.scene.json")
            << R"({"schema_version":1,"root":{"type":"Node","name":"R","id":"00000000-0000-4000-8000-000000000001","children":[{"type":"Node","name":"C","id":"00000000-0000-4000-8000-000000000001"}]}})";
        bool duplicateRejected = false;
        try { (void)load_scene_document(projectRoot, "scenes/duplicate.scene.json"); }
        catch (const std::runtime_error& error) { duplicateRejected = std::string(error.what()).find("unique") != std::string::npos; }
        require(duplicateRejected, "Scene document accepted duplicate stable node IDs");

        SceneHistory history(3);
        history.reset(multiDisplay);
        auto editedScene = multiDisplay;
        editedScene.root.name = "Edited Root";
        require(history.record(editedScene), "Scene history did not record a change");
        auto secondEdit = editedScene;
        secondEdit.root.children[0].name = "Inventory";
        require(history.record(secondEdit), "Scene history did not record a second change");
        auto historyScene = secondEdit;
        require(history.undo(historyScene) && scene_documents_equal(historyScene, editedScene),
            "Scene history undo did not restore the previous snapshot");
        require(history.redo(historyScene) && scene_documents_equal(historyScene, secondEdit),
            "Scene history redo did not restore the next snapshot");
        require(history.undo(historyScene), "Scene history could not prepare a branch edit");
        auto branchEdit = historyScene;
        branchEdit.root.name = "Branched Root";
        require(history.record(branchEdit) && !history.can_redo(),
            "Recording after undo did not discard stale redo snapshots");
        require(!history.record(branchEdit), "Scene history recorded an unchanged snapshot");

        SceneDocument hierarchy;
        hierarchy.root.children.push_back(SceneNode{"Node2D", "First", {}, {}});
        hierarchy.root.children.push_back(SceneNode{"Node2D", "Second", {}, {}});
        hierarchy.root.children.push_back(SceneNode{"Node2D", "Third", {}, {}});
        hierarchy.root.children[2].children.push_back(SceneNode{"Node2D", "Leaf", {}, {}});
        hierarchy.connections.push_back({"Third", "pressed", "Third/Leaf", "on_leaf"});
        std::vector<std::size_t> movingPath{2};
        require(move_scene_node(hierarchy, movingPath, SceneNodeMove::Up) && movingPath == std::vector<std::size_t>{1} &&
                hierarchy.root.children[1].name == "Third",
            "Scene node move-up did not preserve the selected node");
        require(move_scene_node(hierarchy, movingPath, SceneNodeMove::IntoPreviousSibling) &&
                movingPath == std::vector<std::size_t>({0, 0}) &&
                hierarchy.root.children[0].children[0].name == "Third" &&
                hierarchy.connections[0].source_path == "First/Third" &&
                hierarchy.connections[0].target_path == "First/Third/Leaf",
            "Scene node indent did not reparent the subtree and signal NodePaths");
        require(move_scene_node(hierarchy, movingPath, SceneNodeMove::OutToGrandparent) &&
                movingPath == std::vector<std::size_t>{1} && hierarchy.root.children[1].name == "Third",
            "Scene node outdent did not place the node after its previous parent");
        require(hierarchy.connections[0].source_path == "Third" &&
                hierarchy.connections[0].target_path == "Third/Leaf",
            "Scene node outdent did not restore the serialized signal NodePaths");
        rewrite_scene_node_path_prefix(hierarchy, "Third", "Renamed");
        require(hierarchy.connections[0].source_path == "Renamed" &&
                hierarchy.connections[0].target_path == "Renamed/Leaf",
            "Scene node rename did not update serialized signal NodePaths");
        std::vector<std::size_t> rootPath;
        require(!move_scene_node(hierarchy, rootPath, SceneNodeMove::Down),
            "Scene root was allowed to move");

        loaded.title = "Renamed Sample";
        save_project_metadata(projectRoot, loaded);
        require(load_project_metadata(projectRoot).title == "Renamed Sample", "Manifest save did not persist changes");

        fs::create_directories(root / "not empty");
        std::ofstream(root / "not empty" / "keep.txt") << "preserve";
        bool rejected = false;
        try { initialize_project(root / "not empty", default_project_metadata(root / "not empty")); }
        catch (const std::runtime_error&) { rejected = true; }
        require(rejected, "Project initialization accepted a non-empty directory");
        require(fs::is_regular_file(root / "not empty" / "keep.txt"), "Non-empty directory contents changed");

        fs::create_directories(root / "unsafe");
        auto unsafe = default_project_metadata(root / "unsafe");
        unsafe.main_scene = "../outside.scene.json";
        rejected = false;
        try { initialize_project(root / "unsafe", unsafe); }
        catch (const std::runtime_error&) { rejected = true; }
        require(rejected, "Project initialization accepted a path outside the project root");
        require(fs::is_empty(root / "unsafe"), "Invalid project metadata created files");

        fs::remove_all(root);
        std::cout << "Proteus project manifest round-trip and safe initialization passed\n";
        return 0;
    } catch (const std::exception& error) {
        std::error_code ignored;
        fs::remove_all(root, ignored);
        std::cerr << error.what() << '\n';
        return 1;
    }
}
