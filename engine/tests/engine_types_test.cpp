#include "proteus/types.hpp"
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <type_traits>

static int fails = 0;
static void expect(bool ok, const char* message) {
    if (!ok) {
        std::cerr << message << '\n';
        ++fails;
    }
}

int main() {
    using namespace proteus;
    static_assert(std::is_standard_layout<Vector3>::value, "Vector3 layout");
    static_assert(sizeof(Vector2) == 8, "Vector2");
    static_assert(sizeof(Vector3) == 12, "Vector3");
    static_assert(sizeof(Quaternion) == 16, "Quaternion");
    static_assert(sizeof(Color) == 16, "Color");
    static_assert(sizeof(Basis) == 36, "Basis");

    const Quaternion identity;
    expect(identity.w == 1.f && identity.x == 0.f, "quaternion identity is (0,0,0,1)");
    const Transform3D placed = transform_from_trs(Vector3{1, 2, 3}, identity, Vector3{2, 3, 4});
    expect(placed.origin.x == 1.f && placed.origin.y == 2.f && placed.origin.z == 3.f, "transform origin");
    expect(placed.basis.rows[0].x == 2.f && placed.basis.rows[0].y == 0.f, "basis scale x");
    expect(placed.basis.rows[1].y == 3.f && placed.basis.rows[2].z == 4.f, "basis scale yz");

    const Projection camera = projection_perspective(3.14159265f * 0.5f, 1.f, 0.1f, 100.f);
    expect(std::fabs(camera.columns[1].y - 1.f) < 0.001f, "90 degree projection scale");
    expect(camera.columns[2].w == -1.f, "perspective clip row");

    const BackendAdapter wiiu = backend_for(TargetPlatform::WiiU, BuildOption::Release);
    const BackendAdapter ps3 = backend_for(TargetPlatform::PS3);
    const BackendAdapter android = backend_for(TargetPlatform::Android);
    const BackendAdapter pc = backend_for(TargetPlatform::Linux);
    expect(wiiu.graphics == GraphicsBackend::GX2 && wiiu.audio == AudioBackend::SDL2, "wii u adapter");
    expect(ps3.graphics == GraphicsBackend::RSX && ps3.render_path == RenderPath::Native, "ps3 adapter");
    expect(android.graphics == GraphicsBackend::OpenGLES && android.render_path == RenderPath::SDL2, "android adapter");
    expect(pc.render_path == RenderPath::SDL2 && pc.graphics == GraphicsBackend::OpenGL, "linux adapter");
    expect(backend_for(TargetPlatform::GameCube).graphics == GraphicsBackend::GX, "gamecube adapter");
    expect(backend_for(TargetPlatform::Wii).name != nullptr, "wii adapter name");

    Mesh mesh;
    mesh.surfaces.push_back(MeshSurface{});
    mesh.surfaces[0].positions.push_back(Vector3{0, 0, 0});
    expect(mesh.surfaces[0].primitive == MeshPrimitive::Triangles, "mesh primitive");

    Variant nil;
    Variant integer(int64_t{42});
    Variant text("portable value");
    expect(nil.type() == Variant::Type::Nil, "default Variant is nil");
    expect(integer.type() == Variant::Type::Integer && integer.is<int64_t>() &&
           integer.get_if<int64_t>() && *integer.get_if<int64_t>() == 42,
           "integer Variant stores and reports its exact type");
    expect(!integer.is<int>() && integer.get_if<std::string>() == nullptr,
           "Variant rejects mismatched requested types");
    expect(text.type() == Variant::Type::String && text.get_if<std::string>() &&
           *text.get_if<std::string>() == "portable value", "string Variant");

    Dictionary dictionary;
    dictionary["title"] = Variant("Proteus");
    dictionary["version"] = Variant(1);
    dictionary["position"] = Variant(Vector3{1, 2, 3});
    Array values;
    values.emplace_back(true);
    values.emplace_back(real_t{2.5f});
    dictionary["values"] = Variant(std::move(values));
    expect(dictionary.size() == 4, "Dictionary inserts distinct keys");
    expect(dictionary["version"].get_if<int64_t>() &&
           *dictionary["version"].get_if<int64_t>() == 1,
           "Dictionary integer value round-trips");
    const auto* stored_position = dictionary["position"].get_if<Vector3>();
    expect(stored_position && stored_position->z == 3, "Dictionary vector value round-trips");
    const auto* stored_values = dictionary["values"].as_array();
    expect(stored_values && stored_values->size() == 2 &&
           stored_values->at(0).type() == Variant::Type::Bool &&
           stored_values->at(1).type() == Variant::Type::Float,
           "Array values retain heterogeneous types");
    Variant dictionary_value(dictionary);
    expect(dictionary_value.type() == Variant::Type::Dictionary &&
           dictionary_value.as_dictionary() &&
           dictionary_value.as_dictionary()->size() == dictionary.size(),
           "Dictionary Variant preserves entries");
    return fails == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
