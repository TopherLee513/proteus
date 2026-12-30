#include <proteus/scene_json.hpp>
#if defined(PROTEUS_SCENE_JSON_TEST_PHYSICS3D)
#include <proteus/scene_physics3d.hpp>
#endif
#if defined(PROTEUS_SCENE_JSON_TEST_PHYSICS2D)
#include <proteus/scene_physics2d.hpp>
#endif

#include <cstdio>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <string>

namespace {
void require(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
}

std::unique_ptr<proteus::Node> load(const std::string& json, std::string& error,
                                   const std::string& resource_root = "") {
    return proteus::load_scene_json(json, error, resource_root);
}
}

int main() {
    try {
        const std::string document = R"json({
          "schema_version": 1,
          "root": {
            "type": "Control", "name": "MainMenu", "id": "00000000-0000-4000-8000-000000000001", "size": "640,480",
            "children": [
              {"type":"TextureRect","name":"Logo","id":"00000000-0000-4000-8000-000000000002","texture":"assets/logo.png",
               "position":"24,12","size":"120,90","aspect_mode":"centered",
               "extension_key":"kept"},
              {"type":"Button","name":"Start","text":"Play",
               "position":"32,128","size":"180,48"},
              {"type":"AudioStreamPlayer","name":"Music","stream":"assets/music.wav",
               "autoplay":"true","looping":"false","output_route":"main"},
              {"type":"VideoStreamPlayer","name":"Intro","stream":"assets/intro.mp4"},
              {"type":"Label","name":"Title","text":"Proteus Game","autowrap":"true","position":"12,300","size":"200,32"},
              {"type":"Node3D","name":"Transform","position":"4,5,6","scale":"2,3,4","rotation_quaternion":"0,0,0.70710678,0.70710678"},
              {"type":"MeshInstance3D","name":"Mesh","mesh":"assets/sample.glb","position":"1,2,3"},
              {"type":"Camera3D","name":"MainCamera","position":"0,0,2","field_of_view_degrees":"60","near_plane":"0.1","far_plane":"200"}
            ]
          }
        })json";
        std::string error;
        auto root = load(document, error, "/project");
        require(root != nullptr, error.c_str());
        require(root->class_name() == std::string("Control") && root->name == "MainMenu",
            "Scene root identity was not loaded");
        auto line_edit_scene = load(R"({"schema_version":1,"root":{"type":"Control","name":"Form","children":[{"type":"LineEdit","name":"Name","text":"Ada","placeholder":"Player name","max_length":"20","editable":"true","size":"240,38"}]}})", error);
        const auto* line_edit = line_edit_scene && !line_edit_scene->children().empty()
            ? proteus::node_cast<proteus::LineEdit>(line_edit_scene->children()[0].get()) : nullptr;
        require(line_edit && line_edit->text == "Ada" && line_edit->placeholder == "Player name" &&
                line_edit->max_length == 20 && line_edit->editable,
            "LineEdit JSON properties were not loaded");
        auto item_list_scene = load(R"({"schema_version":1,"root":{"type":"Control","name":"Root","size":"200,120","children":[{"type":"ItemList","name":"Items","position":"10,10","size":"160,80","items":"First\nSecond\nThird","row_height":"24"}]},"connections":[{"source":"Items","signal":"item_selected","target":".","method":"on_item_selected"}]})", error);
        auto* loaded_list = item_list_scene && !item_list_scene->children().empty()
            ? proteus::node_cast<proteus::ItemList>(item_list_scene->children()[0].get()) : nullptr;
        require(loaded_list && loaded_list->items.size() == 3 && loaded_list->row_height == 24 &&
                loaded_list->selected == -1, "ItemList JSON properties were not loaded");
        proteus::SceneTree item_list_tree(std::move(item_list_scene));
        int selections = 0;
        require(item_list_tree.bind_method(".", "on_item_selected", [&]() { ++selections; }) &&
                item_list_tree.connect_scene_signals(error), "ItemList scene signal did not connect");
        require(item_list_tree.pointer_down({20, 40}, {200, 120}) && loaded_list->selected == 1 &&
                loaded_list->focused && selections == 1, "ItemList pointer selection or signal failed");
        ProteusInputEvent down{};
        down.type = PROTEUS_INPUT_KEY_DOWN;
        down.action = PROTEUS_ACTION_DOWN;
        require(item_list_tree.dispatch_input(down, {200, 120}) && loaded_list->selected == 2 &&
                selections == 2 && !loaded_list->select(3), "ItemList keyboard selection bounds failed");
        require(!load(R"({"schema_version":1,"root":{"type":"ItemList","name":"Bad","items":"One","selected":"1"}})", error),
                "Out-of-range ItemList selection was accepted");
        auto connected_scene = load(R"({"schema_version":1,"root":{"type":"Control","name":"Form","size":"320,200","children":[{"type":"Button","name":"Start","text":"Start","size":"100,40"},{"type":"LineEdit","name":"Name","position":"0,50","size":"180,36"},{"type":"CheckBox","name":"Music","text":"Music enabled","checked":"true","position":"0,100","size":"180,32"}]},"connections":[{"source":"Start","signal":"pressed","target":".","method":"start_game"},{"source":"Name","signal":"text_submitted","target":".","method":"save_name"},{"source":"Music","signal":"toggled","target":".","method":"set_music_enabled"}]})", error);
        require(connected_scene && connected_scene->signal_connections.size() == 3,
                connected_scene ? "Scene signal connection count changed" : error.c_str());
        proteus::SceneTree connected_tree(std::move(connected_scene));
        int starts = 0;
        std::string submitted_name;
        bool music_enabled = true;
        require(connected_tree.bind_method(".", "start_game", [&]() { ++starts; }) &&
                connected_tree.bind_method(".", "save_name", [&](const std::string& value) {
                    submitted_name = value;
                }) && connected_tree.bind_method(".", "set_music_enabled", [&](bool value) {
                    music_enabled = value;
                }), "Scene method binding failed");
        require(connected_tree.connect_scene_signals(error), error.c_str());
        require(connected_tree.pointer_down({10, 10}, {320, 200}) && starts == 1,
                "Serialized Button.pressed connection did not invoke its bound method");
        require(connected_tree.focus_next_text_control() && connected_tree.text_input("Ada") &&
                connected_tree.text_submit() && submitted_name == "Ada",
                "Serialized LineEdit.text_submitted connection did not pass text to its method");
        auto* music_checkbox = proteus::node_cast<proteus::CheckBox>(
            connected_tree.root()->get_node("Music"));
        require(music_checkbox && music_checkbox->checked,
                "CheckBox JSON checked property was not loaded");
        music_checkbox->set_checked(false);
        require(!music_enabled, "Serialized CheckBox.toggled connection did not pass its boolean value");
        require(!load(R"({"schema_version":1,"root":{"type":"Control","name":"Form","children":[{"type":"Button","name":"Start"}]},"connections":[{"source":"Start","signal":"text_changed","target":".","method":"bad_signal"}]})", error) &&
                error.find("not supported") != std::string::npos,
                "Runtime loader accepted a signal unsupported by its source node");
        auto* root_ui = dynamic_cast<proteus::NodeUI*>(root.get());
        require(root_ui && root_ui->size.x == 640 && root_ui->size.y == 480,
            "Root Control geometry was not loaded");
        require(root->children().size() == 8, "Scene child count changed");
        auto panel_scene = load(R"({"schema_version":1,"root":{"type":"Control","name":"PanelRoot","children":[{"type":"Panel","name":"ThemePanel","size":"40,30","background_color":"0.2,0.3,0.4,0.8","border_color":"1,0.5,0.25,1","border_width":"3"}]}})", error, "/project");
        require(panel_scene != nullptr, error.c_str());
        require(panel_scene->children().size() == 1 &&
                proteus::node_cast<proteus::Panel>(panel_scene->children().front().get()) != nullptr,
                "Panel scene node type was not instantiated");
        const auto* panel_ui = proteus::node_cast<proteus::NodeUI>(panel_scene->children().front().get());
        const auto* panel_style = proteus::node_cast<proteus::Panel>(panel_scene->children().front().get());
        require(panel_ui && panel_ui->size.x == 40 && panel_style &&
                std::abs(panel_style->background_color.g - 0.3f) < 0.0001f &&
                std::abs(panel_style->border_color.r - 1.0f) < 0.0001f &&
                panel_style->border_width == 3.0f,
                "Panel geometry or editable style properties were not loaded");
        require(!load(R"({"schema_version":1,"root":{"type":"Panel","name":"InvalidPanel","border_width":"-1"}})", error) &&
                error.find("border_width") != std::string::npos,
                "Panel accepted a negative border width");
        auto color_rect_scene = load(R"({"schema_version":1,"root":{"type":"ColorRect","name":"Accent","size":"40,30","color":"0.2,0.4,0.8,0.75"}})", error);
        const auto* color_rect = color_rect_scene ? proteus::node_cast<proteus::ColorRect>(color_rect_scene.get()) : nullptr;
        require(color_rect && color_rect->size.x == 40 && color_rect->size.y == 30 &&
                std::abs(color_rect->color.g - 0.4f) < 0.0001f &&
                std::abs(color_rect->color.a - 0.75f) < 0.0001f,
                "ColorRect geometry or color values were not loaded");
        require(!load(R"({"schema_version":1,"root":{"type":"ColorRect","name":"BadColor","color":"1.2,0,0,1"}})", error) &&
                error.find("color channels") != std::string::npos,
                "ColorRect accepted an out-of-range color channel");
        auto themed_scene = load(R"({"schema_version":1,"root":{"type":"Control","name":"ThemedRoot","theme_override":"true","theme_panel_background":"0.12,0.13,0.14,1","theme_focus":"0.8,0.1,0.2,1","theme_padding":"10","children":[{"type":"Button","name":"Child","text":"Apply"}]}})", error);
        const auto* themed_root = themed_scene ? proteus::node_cast<proteus::NodeUI>(themed_scene.get()) : nullptr;
        require(themed_root && themed_root->theme &&
                std::abs(themed_root->theme->panel_background.r - 0.12f) < 0.0001f &&
                std::abs(themed_root->theme->focus.r - 0.8f) < 0.0001f &&
                themed_root->theme->padding == 10.0f,
                "Serialized NodeUI theme override was not loaded");
        require(!load(R"({"schema_version":1,"root":{"type":"Control","name":"InvalidTheme","theme_override":"true","theme_text":"1.2,1,1,1"}})", error) &&
                error.find("theme colors") != std::string::npos,
                "Scene loader accepted an invalid theme color channel");
        auto tab_scene = load(R"({"schema_version":1,"root":{"type":"TabContainer","name":"Pages","size":"400,240","current_tab":"1","tab_bar_height":"32","children":[{"type":"Control","name":"Home"},{"type":"Control","name":"Settings"}]}})", error);
        auto* tabs = tab_scene ? proteus::node_cast<proteus::TabContainer>(tab_scene.get()) : nullptr;
        require(tabs && tabs->current_tab == 1 && tabs->tab_bar_height == 32 &&
                !proteus::scene_child_is_active(*tabs, 0) && proteus::scene_child_is_active(*tabs, 1),
            "TabContainer JSON properties or active-page selection were not loaded");
        auto invalid_tab_scene = load(R"({"schema_version":1,"root":{"type":"TabContainer","name":"Pages","current_tab":"2","children":[{"type":"Control","name":"Home"}]}})", error);
        require(!invalid_tab_scene && error.find("outside") != std::string::npos,
            "TabContainer accepted a current_tab outside its child page range");
        auto box_scene = load(R"({"schema_version":1,"root":{"type":"VBoxContainer","name":"Layout","size":"200,100","padding":"10","separation":"5","fill_cross_axis":"true","children":[{"type":"Button","name":"First","size":"80,20"},{"type":"Button","name":"Second","size":"70,30","expand_vertical":"true"},{"type":"Button","name":"Hidden","size":"60,40","visible":"false"},{"type":"Button","name":"Last","size":"50,10"}]}})", error);
        auto* vertical = box_scene ? proteus::node_cast<proteus::VBoxContainer>(box_scene.get()) : nullptr;
        const auto first_layout = vertical
            ? proteus::resolve_control_rect(*proteus::node_cast<proteus::NodeUI>(vertical->children()[0].get()), {}, {200, 100})
            : proteus::Rect2{};
        const auto second_layout = vertical
            ? proteus::resolve_control_rect(*proteus::node_cast<proteus::NodeUI>(vertical->children()[1].get()), {}, {200, 100})
            : proteus::Rect2{};
        const auto last_layout = vertical
            ? proteus::resolve_control_rect(*proteus::node_cast<proteus::NodeUI>(vertical->children()[3].get()), {}, {200, 100})
            : proteus::Rect2{};
        require(vertical && proteus::node_cast<proteus::Control>(vertical) &&
                vertical->padding == 10 && vertical->separation == 5 &&
                vertical->fill_cross_axis && first_layout.position.x == 10 && first_layout.position.y == 10 &&
                first_layout.size.x == 180 && first_layout.size.y == 20 &&
                second_layout.position.x == 10 && second_layout.position.y == 35 &&
                second_layout.size.x == 180 && second_layout.size.y == 40 &&
                proteus::node_cast<proteus::NodeUI>(vertical->children()[1].get())->expand_vertical &&
                last_layout.position.y == 80,
            "VBoxContainer did not expand a flagged child in scene order");
        auto row_scene = load(R"({"schema_version":1,"root":{"type":"HBoxContainer","name":"Toolbar","size":"200,100","padding":"10","separation":"5","main_alignment":"end","cross_alignment":"end","children":[{"type":"Button","name":"Build","size":"30,20"},{"type":"Button","name":"Run","size":"40,24"}]}})", error);
        auto* horizontal = row_scene ? proteus::node_cast<proteus::HBoxContainer>(row_scene.get()) : nullptr;
        const auto second_row_layout = horizontal
            ? proteus::resolve_control_rect(*proteus::node_cast<proteus::NodeUI>(horizontal->children()[1].get()), {}, {200, 100})
            : proteus::Rect2{};
        require(horizontal && horizontal->main_alignment == proteus::BoxMainAlignment::End &&
                horizontal->cross_alignment == proteus::BoxCrossAlignment::End &&
                second_row_layout.position.x == 150 && second_row_layout.position.y == 66 &&
                second_row_layout.size.x == 40 && second_row_layout.size.y == 24,
            "HBoxContainer did not apply main and cross alignment");
        auto expanding_row_scene = load(R"({"schema_version":1,"root":{"type":"HBoxContainer","name":"ExpandingToolbar","size":"100,40","padding":"5","separation":"5","children":[{"type":"Button","name":"Flexible","size":"10,20","expand_horizontal":"true"},{"type":"Button","name":"Fixed","size":"10,20"}]}})", error);
        auto* expanding_row = expanding_row_scene ? proteus::node_cast<proteus::HBoxContainer>(expanding_row_scene.get()) : nullptr;
        const auto flexible_layout = expanding_row
            ? proteus::resolve_control_rect(*proteus::node_cast<proteus::NodeUI>(expanding_row->children()[0].get()), {}, {100, 40})
            : proteus::Rect2{};
        const auto fixed_layout = expanding_row
            ? proteus::resolve_control_rect(*proteus::node_cast<proteus::NodeUI>(expanding_row->children()[1].get()), {}, {100, 40})
            : proteus::Rect2{};
        require(expanding_row && flexible_layout.size.x == 75 && fixed_layout.position.x == 85 &&
                flexible_layout.size.y == 30,
            "HBoxContainer did not distribute main-axis expansion or fill the cross axis");
        auto spaced_row_scene = load(R"({"schema_version":1,"root":{"type":"HBoxContainer","name":"SpacedToolbar","size":"200,40","padding":"10","separation":"5","main_alignment":"space_between","children":[{"type":"Button","name":"One","size":"20,20"},{"type":"Button","name":"Two","size":"20,20"},{"type":"Button","name":"Three","size":"20,20"}]}})", error);
        auto* spaced_row = spaced_row_scene ? proteus::node_cast<proteus::HBoxContainer>(spaced_row_scene.get()) : nullptr;
        const auto middle_row_layout = spaced_row
            ? proteus::resolve_control_rect(*proteus::node_cast<proteus::NodeUI>(spaced_row->children()[1].get()), {}, {200, 40})
            : proteus::Rect2{};
        require(spaced_row && middle_row_layout.position.x == 90,
            "HBoxContainer space-between alignment did not distribute the remaining gap");
        auto nested_box_scene = load(R"({"schema_version":1,"root":{"type":"VBoxContainer","name":"Outer","size":"200,100","children":[{"type":"VBoxContainer","name":"Inner","size":"0,0","children":[{"type":"Button","name":"Tall","size":"50,20"},{"type":"Button","name":"Wide","size":"30,40"}]}]}})", error);
        auto* outer_box = nested_box_scene ? proteus::node_cast<proteus::VBoxContainer>(nested_box_scene.get()) : nullptr;
        auto* inner_box = outer_box ? proteus::node_cast<proteus::VBoxContainer>(outer_box->children()[0].get()) : nullptr;
        const auto nested_layout = inner_box
            ? proteus::resolve_control_rect(*inner_box, {}, {200, 100}) : proteus::Rect2{};
        require(inner_box && nested_layout.size.x == 184 && nested_layout.size.y == 84 &&
                proteus::resolve_control_rect(*proteus::node_cast<proteus::NodeUI>(inner_box->children()[1].get()),
                    nested_layout.position, nested_layout.size).position.y == 44,
            "Nested BoxContainer minimum size did not include children, padding, and separation");
        auto invalid_box_scene = load(R"({"schema_version":1,"root":{"type":"HBoxContainer","name":"InvalidLayout","padding":"-1","children":[{"type":"Button","name":"Play"}]}})", error);
        require(!invalid_box_scene && error.find("box layout") != std::string::npos,
            "BoxContainer accepted negative layout padding");
        auto scroll_scene = load(R"({"schema_version":1,"root":{"type":"ScrollBox","name":"Items","size":"120,48","vertical_scrolling":"true","horizontal_scrolling":"false","show_scrollbar":"false","wheel_step":"30","scroll_offset":"0,30","children":[{"type":"Control","name":"Content","position":"0,0","size":"240,160"}]}})", error);
        auto* scroll_box = scroll_scene ? proteus::node_cast<proteus::ScrollBox>(scroll_scene.get()) : nullptr;
        require(scroll_box && scroll_box->vertical_scrolling && !scroll_box->horizontal_scrolling &&
                !scroll_box->show_scrollbar && scroll_box->wheel_step == 30 &&
                scroll_box->scroll_offset.y == 30 && scroll_box->max_scroll_offset().y == 112,
            "ScrollBox JSON properties, content bounds, or scroll offset were not loaded");
        require(root->editor_id == "00000000-0000-4000-8000-000000000001" &&
                root->children()[0]->editor_id == "00000000-0000-4000-8000-000000000002",
            "Stable editor node IDs were not preserved by the runtime loader");
        const auto* root_by_id = root->find_by_editor_id("00000000-0000-4000-8000-000000000001");
        auto* texture_by_id = root->find_by_editor_id("00000000-0000-4000-8000-000000000002");
        require(root_by_id == root.get() && texture_by_id == root->children()[0].get(),
            "Runtime scene UUID lookup did not resolve nested nodes");
        require(root->find_by_editor_id("") == nullptr &&
                root->find_by_editor_id("missing") == nullptr,
            "Runtime scene UUID lookup matched an empty or missing ID");
        const proteus::Node& const_root = *root;
        require(const_root.find_by_editor_id("00000000-0000-4000-8000-000000000002") ==
                root->children()[0].get(), "Const runtime scene UUID lookup failed");
        auto* texture = dynamic_cast<proteus::TextureRect*>(root->children()[0].get());
        require(texture && texture->texture_path == "/project/assets/logo.png" &&
            texture->aspect_mode == proteus::TextureRect::AspectMode::KeepCentered &&
            texture->position.x == 24 && texture->size.y == 90,
            "TextureRect properties were not loaded");
        require(texture->properties.at("extension_key") == "kept",
            "Unknown string properties were not preserved");
        auto* button = dynamic_cast<proteus::Button*>(root->children()[1].get());
        require(button && button->text == "Play" && button->position.y == 128,
            "Button properties were not loaded");
        auto* audio = dynamic_cast<proteus::AudioStreamPlayer*>(root->children()[2].get());
        require(audio && audio->stream.path == "/project/assets/music.wav" && audio->autoplay &&
            !audio->looping, "AudioStreamPlayer properties were not loaded");
        auto* video = dynamic_cast<proteus::VideoStreamPlayer*>(root->children()[3].get());
        require(video && video->stream.path == "/project/assets/intro.mp4",
            "VideoStreamPlayer properties were not loaded");
        auto* label = dynamic_cast<proteus::Label*>(root->children()[4].get());
        require(label && label->text == "Proteus Game" && label->autowrap && label->position.x == 12 &&
                label->size.y == 32, "Label properties were not loaded");
        auto* transformed = dynamic_cast<proteus::Node3D*>(root->children()[5].get());
        require(transformed && transformed->transform.origin.x == 4 &&
                transformed->transform.origin.y == 5 && transformed->transform.origin.z == 6 &&
                transformed->transform.basis.rows[0].x < .001f &&
                transformed->transform.basis.rows[0].y > 1.99f &&
                transformed->transform.basis.rows[1].x < -2.99f &&
                transformed->transform.basis.rows[1].y < .001f &&
                transformed->transform.basis.rows[2].z == 4,
            "Node3D position, quaternion rotation, or scale was not instantiated");
        auto* mesh = dynamic_cast<proteus::MeshInstance3D*>(root->children()[6].get());
        require(mesh && mesh->class_name() == std::string("MeshInstance3D") &&
                mesh->mesh_path == "/project/assets/sample.glb" &&
                mesh->transform.origin.x == 1 && mesh->transform.origin.y == 2 &&
                mesh->transform.origin.z == 3,
            "MeshInstance3D type, resource reference, or transform was not preserved");
        auto* camera = dynamic_cast<proteus::Camera3D*>(root->children()[7].get());
        require(camera && camera->field_of_view_degrees == 60 && camera->near_plane == .1f &&
                camera->far_plane == 200 && camera->transform.origin.z == 2,
            "Camera3D transform or perspective values were not instantiated");
        auto orthographic = load(R"({"schema_version":1,"root":{"type":"Node3D","name":"World","children":[{"type":"Camera3D","name":"MapCamera","projection":"orthographic","orthographic_size":"24","near_plane":"0.2","far_plane":"500"}]}})", error);
        require(orthographic != nullptr, error.c_str());
        auto* map_camera = dynamic_cast<proteus::Camera3D*>(orthographic->children()[0].get());
        require(map_camera && map_camera->projection == proteus::Camera3DProjection::Orthographic &&
                map_camera->orthographic_size == 24 && map_camera->near_plane == .2f &&
                map_camera->far_plane == 500,
            "Camera3D orthographic projection settings were not instantiated");
        auto invalid_projection = load(R"({"schema_version":1,"root":{"type":"Camera3D","name":"BadCamera","projection":"fisheye"}})", error);
        require(invalid_projection == nullptr && error.find("unknown projection mode") != std::string::npos,
            "Camera3D accepted an unknown projection mode");
        auto invalid_orthographic = load(R"({"schema_version":1,"root":{"type":"Camera3D","name":"BadCamera","projection":"orthographic","orthographic_size":"0"}})", error);
        require(invalid_orthographic == nullptr && error.find("invalid projection values") != std::string::npos,
            "Camera3D accepted a non-positive orthographic size");
        auto lit_scene = load(R"({"schema_version":1,"root":{"type":"Node3D","name":"World","children":[{"type":"DirectionalLight3D","name":"Key","color":"0.5,0.75,1,1","energy":"0.8"}]}})", error);
        require(lit_scene != nullptr, error.c_str());
        auto* key_light = dynamic_cast<proteus::DirectionalLight3D*>(lit_scene->children()[0].get());
        require(key_light && key_light->color.r == .5f && key_light->color.g == .75f &&
                key_light->color.b == 1 && key_light->energy == .8f,
            "DirectionalLight3D color or energy was not instantiated");
        auto negative_light = load(R"({"schema_version":1,"root":{"type":"DirectionalLight3D","name":"BadLight","energy":"-1"}})", error);
        require(negative_light == nullptr && error.find("negative energy") != std::string::npos,
            "DirectionalLight3D accepted negative energy");

        auto hierarchy = load(R"({"schema_version":1,"root":{"type":"Node3D","name":"World","position":"1,0,0","rotation_quaternion":"0,0,0.70710678,0.70710678","children":[{"type":"Node3D","name":"Parent","scale":"2,2,2","children":[{"type":"MeshInstance3D","name":"Child","position":"1,0,0"}]}]}})", error);
        require(hierarchy != nullptr, error.c_str());
        auto* world = dynamic_cast<proteus::Node3D*>(hierarchy.get());
        auto* child = dynamic_cast<proteus::Node3D*>(world->children()[0]->children()[0].get());
        const auto world_transform = child->global_transform();
        require(std::abs(world_transform.origin.x - 1) < .001f &&
                std::abs(world_transform.origin.y - 2) < .001f &&
                std::abs(world_transform.origin.z) < .001f &&
                std::abs(world_transform.basis.rows[0].y - 2) < .001f,
            "Nested Node3D transforms did not compose parent translation, rotation, and scale");
        auto detached = world->children()[0]->remove_child(child);
        const auto detached_transform = child->global_transform();
        require(detached && std::abs(detached_transform.origin.x - 1) < .001f &&
                detached_transform.origin.y == 0,
            "Detached Node3D kept a stale ancestor transform");

        const auto multi_display = load(R"({"schema_version":1,"root":{"type":"Control","name":"Root","children":[{"type":"WiiUGamePadViewport","name":"DRC","size":"854,480","children":[{"type":"Button","name":"Inventory","position":"12,16","size":"96,40"}]}]}})", error);
        require(multi_display && multi_display->children().size() == 1 &&
                dynamic_cast<proteus::WiiUGamePadViewport*>(multi_display->children()[0].get()),
            "Wii U GamePad viewport was not represented as a runtime node");
        auto gamepad_root = load(R"({"schema_version":1,"root":{"type":"WiiUGamePadViewport","name":"DRCRoot","children":[{"type":"Button","name":"OnlyOnGamePad"}]}})", error);
        require(gamepad_root && gamepad_root->class_name() == std::string("WiiUGamePadViewport"),
            "Wii U GamePad viewport was rejected as a scene root");
        const auto bad_property = load(R"({"schema_version":1,"root":{"type":"Button","name":"B","position":"1,2,3"}})", error);
        require(!bad_property && error.find("position") != std::string::npos,
            "Malformed vector property was accepted");
        const auto bad_camera = load(R"({"schema_version":1,"root":{"type":"Node3D","name":"World","children":[{"type":"Camera3D","name":"BadCamera","field_of_view_degrees":"180"}]}})", error);
        require(!bad_camera && error.find("projection") != std::string::npos,
            "Camera3D accepted an invalid field of view");
        const auto traversal = load(R"({"schema_version":1,"root":{"type":"TextureRect","name":"T","texture":"../escape.png"}})", error, "/project");
        require(!traversal && error.find("cannot escape") != std::string::npos,
            "Resource path traversal was accepted");
        const auto invalid_device = load(R"({"schema_version":1,"root":{"type":"Node","name":"Root","children":[{"type":"AudioStreamPlayer","name":"A","output_device_id":"4294967296"}]}})", error);
        require(!invalid_device && error.find("output_device_id") != std::string::npos,
            "Out-of-range audio device id was accepted");
        auto max_device = load(R"({"schema_version":1,"root":{"type":"Node","name":"Root","children":[{"type":"AudioStreamPlayer","name":"A","output_device_id":"4294967295"}]}})", error);
        auto* max_audio = max_device && !max_device->children().empty()
            ? dynamic_cast<proteus::AudioStreamPlayer*>(max_device->children()[0].get()) : nullptr;
        require(max_audio && max_audio->output_route.device_id == 0xffffffffu,
            "Maximum 32-bit audio device id was not parsed");
#if defined(PROTEUS_SCENE_JSON_TEST_PHYSICS3D)
        auto physics_scene = load(R"({"schema_version":1,"root":{"type":"Node3D","name":"World","children":[{"type":"Node3D","name":"RigidBody","position":"1,2,3","physics_shape":"capsule","physics_dimensions":"0.4,1.2,0.4","physics_mass":"2.5","physics_friction":"0.8","physics_restitution":"0.6","physics_collision_layer":"4","physics_collision_mask":"10","physics_enabled":"false"}]}})", error);
        auto* physics_node = physics_scene && !physics_scene->children().empty()
            ? dynamic_cast<proteus::Node3D*>(physics_scene->children()[0].get()) : nullptr;
        auto* physics_body = physics_node
            ? physics_node->get_component<proteus::physics::PhysicsBody3DComponent>() : nullptr;
        require(physics_body && physics_body->shape() ==
                    proteus::physics::PhysicsBody3DComponent::Shape::Capsule &&
                physics_body->dimensions().x == .4f && physics_body->dimensions().y == 1.2f &&
                physics_body->dimensions().z == .4f && physics_body->mass() == 2.5f &&
                physics_body->friction() == .8f && physics_body->restitution() == .6f &&
                physics_body->collision_layer() == 4 && physics_body->collision_mask() == 10 &&
                !physics_body->enabled,
            "Serialized physics collider, material, or filter configuration was not attached to Node3D");
        auto bad_physics = load(R"({"schema_version":1,"root":{"type":"Node3D","name":"World","physics_shape":"triangle"}})", error);
        require(!bad_physics && error.find("physics_shape") != std::string::npos,
            "Unknown serialized physics shape was accepted");
        const auto bad_filter = load(R"({"schema_version":1,"root":{"type":"Node3D","name":"World","physics_shape":"box","physics_collision_layer":"65536"}})", error);
        require(!bad_filter && error.find("physics_collision_layer") != std::string::npos,
            "Out-of-range physics collision layer was accepted");
        auto hinge_scene = load(R"({"schema_version":1,"root":{"type":"Node3D","name":"HingeA","id":"00000000-0000-4000-8000-000000000201","physics_shape":"box","physics_joint_type":"hinge","physics_joint_body":"00000000-0000-4000-8000-000000000202","physics_joint_pivot_a":"1,0,0","physics_joint_pivot_b":"-1,0,0","children":[{"type":"Node3D","name":"HingeB","id":"00000000-0000-4000-8000-000000000202","physics_shape":"box"}]}})", error);
        auto* hinge_owner = hinge_scene
            ? dynamic_cast<proteus::Node3D*>(hinge_scene.get()) : nullptr;
        auto* hinge_component = hinge_owner
            ? hinge_owner->get_component<proteus::physics::PhysicsHingeJoint3DComponent>() : nullptr;
        require(hinge_component && hinge_component->body_b_editor_id() ==
                "00000000-0000-4000-8000-000000000202" &&
                hinge_component->pivot_a().x == 1 && hinge_component->pivot_b().x == -1,
            "Serialized hinge joint references or local pivots were not attached");
        const auto missing_joint_target = load(R"({"schema_version":1,"root":{"type":"Node3D","name":"HingeA","id":"00000000-0000-4000-8000-000000000203","physics_shape":"box","physics_joint_type":"hinge","physics_joint_body":"00000000-0000-4000-8000-000000000299"}})", error);
        require(!missing_joint_target && error.find("does not resolve") != std::string::npos,
            "Serialized hinge with a missing target was accepted");
        const auto joint_without_body = load(R"({"schema_version":1,"root":{"type":"Node3D","name":"NoBody","id":"00000000-0000-4000-8000-000000000204","physics_joint_type":"hinge","physics_joint_body":"00000000-0000-4000-8000-000000000205","children":[{"type":"Node3D","name":"Target","id":"00000000-0000-4000-8000-000000000205","physics_shape":"box"}]}})", error);
        require(!joint_without_body && error.find("owner must also define") != std::string::npos,
            "Hinge joint without an owner physics body was accepted");
#endif
#if defined(PROTEUS_SCENE_JSON_TEST_PHYSICS2D)
        auto physics2d_scene = load(R"({"schema_version":1,"root":{"type":"Node2D","name":"World","children":[{"type":"Node2D","name":"Body2D","position":"2,3","rotation":"0.5","physics2d_shape":"box","physics2d_dimensions":"0.25,0.75","physics2d_dynamic":"false","physics2d_density":"2.5","physics2d_enabled":"true"}]}})", error);
        auto* physics2d_node = physics2d_scene && !physics2d_scene->children().empty()
            ? dynamic_cast<proteus::Node2D*>(physics2d_scene->children()[0].get()) : nullptr;
        auto* physics2d_body = physics2d_node
            ? physics2d_node->get_component<proteus::physics::PhysicsBody2DComponent>() : nullptr;
        require(physics2d_body && physics2d_body->half_extents().x == 0.25f &&
                physics2d_body->half_extents().y == 0.75f &&
                !physics2d_body->dynamic_body() && physics2d_body->density() == 2.5f &&
                physics2d_body->enabled,
            "Serialized 2D physics collider was not attached to Node2D");
        const auto bad_physics2d = load(R"({"schema_version":1,"root":{"type":"Node2D","name":"World","physics2d_shape":"box","physics2d_dimensions":"0,-1"}})", error);
        require(!bad_physics2d && error.find("physics2d") != std::string::npos,
            "Invalid serialized 2D collider dimensions were accepted");
#endif
        const auto wrong_version = load(R"({"schema_version":2,"root":{"type":"Node","name":"Root"}})", error);
        require(!wrong_version && error.find("schema_version 1") != std::string::npos,
            "Unsupported scene schema version was accepted");
        const auto duplicate_ids = load(R"({"schema_version":1,"root":{"type":"Node","name":"Root","id":"00000000-0000-4000-8000-000000000001","children":[{"type":"Node","name":"Child","id":"00000000-0000-4000-8000-000000000001"}]}})", error);
        require(!duplicate_ids && error.find("unique") != std::string::npos,
            "Duplicate scene editor IDs were accepted");
        const auto malformed_id = load(R"({"schema_version":1,"root":{"type":"Node","name":"Root","id":"not-a-uuid"}})", error);
        require(!malformed_id && error.find("UUID") != std::string::npos,
            "Malformed scene editor ID was accepted");
        const auto resource_dir = std::filesystem::current_path() / "scene-json-resource-root-test";
        std::filesystem::create_directories(resource_dir / "scenes");
        const auto scene_path = resource_dir / "scenes" / "main.scene.json";
        {
            std::ofstream scene_file(scene_path, std::ios::binary);
            scene_file << R"({"schema_version":1,"root":{"type":"Control","name":"Root","children":[{"type":"TextureRect","name":"Logo","texture":"assets/logo.png"}]}})";
            require(static_cast<bool>(scene_file), "Could not create file-based scene fixture");
        }
        auto file_scene = proteus::load_scene_json_file(scene_path.string(), error);
        const auto* file_texture = file_scene && !file_scene->children().empty()
            ? dynamic_cast<const proteus::TextureRect*>(file_scene->children()[0].get()) : nullptr;
        require(file_texture && file_texture->texture_path ==
                (resource_dir / "scenes" / "assets" / "logo.png").string(),
            "File-based scene resources did not default to the scene directory");
        auto override_scene = proteus::load_scene_json_file(scene_path.string(), error,
            (resource_dir / "project").string());
        const auto* override_texture = override_scene && !override_scene->children().empty()
            ? dynamic_cast<const proteus::TextureRect*>(override_scene->children()[0].get()) : nullptr;
        require(override_texture && override_texture->texture_path ==
                (resource_dir / "project" / "assets" / "logo.png").string(),
            "Explicit scene resource root was not preserved");
        std::filesystem::remove_all(resource_dir);
        const std::string oversized(16u * 1024u * 1024u + 1u, ' ');
        const auto too_large = load(oversized, error);
        require(!too_large && error.find("16 MiB") != std::string::npos,
            "Oversized scene document was accepted");
        return 0;
    } catch (const std::exception& exception) {
        std::fprintf(stderr, "%s\n", exception.what());
        return 1;
    }
}
