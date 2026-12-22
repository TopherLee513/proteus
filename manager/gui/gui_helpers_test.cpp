#include "gui_helpers.hpp"

#include <iostream>
#include <string>
#include <vector>

namespace {

using proteus::gui::SceneNodeMove;
using proteus::host::SceneDocument;
using proteus::host::SceneNode;

bool require(bool condition, const char* message) {
    if (condition) return true;
    std::cerr << message << '\n';
    return false;
}

SceneNode named(const char* name) {
    SceneNode node;
    node.type = "Node2D";
    node.name = name;
    return node;
}

} // namespace

int main() {
    SceneDocument scene;
    scene.root.type = "Node";
    scene.root.name = "Root";
    auto first = named("First");
    first.children.push_back(named("FirstA"));
    first.children.push_back(named("FirstB"));
    scene.root.children.push_back(std::move(first));
    scene.root.children.push_back(named("Second"));
    scene.root.children.push_back(named("Third"));

    std::vector<std::size_t> path{0};
    if (!require(!proteus::gui::can_move_scene_node(scene, path, SceneNodeMove::Up),
                 "first sibling should not move up") ||
        !require(proteus::gui::can_move_scene_node(scene, path, SceneNodeMove::Down),
                 "first sibling should move down") ||
        !require(proteus::gui::move_scene_node(scene, path, SceneNodeMove::Down),
                 "moving a sibling down failed") ||
        !require(path == std::vector<std::size_t>{1} && scene.root.children[1].name == "First",
                 "moving down did not update node order and selection")) return 1;

    if (!require(proteus::gui::move_scene_node(scene, path, SceneNodeMove::Up),
                 "moving a sibling up failed") ||
        !require(path == std::vector<std::size_t>{0} && scene.root.children[0].name == "First",
                 "moving up did not update node order and selection")) return 1;

    path = {1};
    if (!require(proteus::gui::move_scene_node(scene, path, SceneNodeMove::Indent),
                 "indenting into the previous sibling failed") ||
        !require(path == std::vector<std::size_t>{0, 2} &&
                 scene.root.children[0].children[2].name == "Second",
                 "indent did not preserve the node or update selection")) return 1;

    if (!require(proteus::gui::can_move_scene_node(scene, path, SceneNodeMove::Outdent),
                 "nested node should be able to outdent") ||
        !require(proteus::gui::move_scene_node(scene, path, SceneNodeMove::Outdent),
                 "outdenting to the parent level failed") ||
        !require(path == std::vector<std::size_t>{1} && scene.root.children[1].name == "Second",
                 "outdent did not preserve the node or update selection")) return 1;

    path = {2};
    if (!require(!proteus::gui::can_move_scene_node(scene, path, SceneNodeMove::Down),
                 "last sibling should not move down")) return 1;
    path = {0};
    if (!require(!proteus::gui::can_move_scene_node(scene, path, SceneNodeMove::Indent),
                 "first sibling should not indent into a previous sibling")) return 1;

    path.clear();
    return require(!proteus::gui::can_move_scene_node(scene, path, SceneNodeMove::Up),
                   "root should not move") ? 0 : 1;
}
