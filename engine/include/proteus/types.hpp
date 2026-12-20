#pragma once
// Proteus engine records. Value types follow the Godot 4 field layout so console
// and Android backend adapters can map them. These types are not the Godot API.
#include <cstdint>
#include <cmath>
#include <algorithm>
#include <memory>
#include <string>
#include <typeinfo>
#include <utility>
#include <vector>

namespace proteus {

using real_t = float;
using String = std::string;
using StringName = std::string;
using NodePath = std::string;

struct Vector2 { real_t x = 0; real_t y = 0; };
struct Vector2i { int32_t x = 0; int32_t y = 0; };
struct Vector3 { real_t x = 0; real_t y = 0; real_t z = 0; };
struct Vector3i { int32_t x = 0; int32_t y = 0; int32_t z = 0; };
struct Vector4 { real_t x = 0; real_t y = 0; real_t z = 0; real_t w = 0; };
struct Vector4i { int32_t x = 0; int32_t y = 0; int32_t z = 0; int32_t w = 0; };

inline constexpr Vector2 make_vector2(real_t x = 0, real_t y = 0) { return {x, y}; }
inline constexpr Vector3 make_vector3(real_t x = 0, real_t y = 0, real_t z = 0) { return {x, y, z}; }
inline constexpr Vector4 make_vector4(real_t x = 0, real_t y = 0, real_t z = 0, real_t w = 0) { return {x, y, z, w}; }
inline constexpr Vector2 operator+(Vector2 a, Vector2 b) { return {a.x + b.x, a.y + b.y}; }
inline constexpr Vector2 operator-(Vector2 a, Vector2 b) { return {a.x - b.x, a.y - b.y}; }
inline constexpr Vector2 operator*(Vector2 a, real_t scalar) { return {a.x * scalar, a.y * scalar}; }
inline constexpr Vector3 operator+(Vector3 a, Vector3 b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline constexpr Vector3 operator-(Vector3 a, Vector3 b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline constexpr Vector3 operator*(Vector3 a, real_t scalar) { return {a.x * scalar, a.y * scalar, a.z * scalar}; }

struct Rect2 { Vector2 position; Vector2 size; };
struct Rect2i { Vector2i position; Vector2i size; };
struct AABB { Vector3 position; Vector3 size; };
struct Plane { Vector3 normal{0, 1, 0}; real_t d = 0; };
struct Quaternion { real_t x = 0; real_t y = 0; real_t z = 0; real_t w = 1; };
struct Color { real_t r = 1; real_t g = 1; real_t b = 1; real_t a = 1; };

using PackedByteArray = std::vector<uint8_t>;
using PackedInt32Array = std::vector<int32_t>;
using PackedInt64Array = std::vector<int64_t>;
using PackedFloat32Array = std::vector<real_t>;
using PackedFloat64Array = std::vector<double>;
using PackedStringArray = std::vector<String>;
using PackedVector2Array = std::vector<Vector2>;
using PackedVector2iArray = std::vector<Vector2i>;
using PackedVector3Array = std::vector<Vector3>;
using PackedVector3iArray = std::vector<Vector3i>;
using PackedVector4Array = std::vector<Vector4>;

// Godot Basis stores three row axes. Identity is the standard basis.
struct Basis {
    Vector3 rows[3]{{1, 0, 0}, {0, 1, 0}, {0, 0, 1}};
};

// Godot Transform2D columns: x axis, y axis, origin.
struct Transform2D {
    Vector2 x{1, 0};
    Vector2 y{0, 1};
    Vector2 origin;
};

inline Vector2 transform_vector(const Transform2D& transform, Vector2 value) {
    return transform.x * value.x + transform.y * value.y;
}

inline Transform2D compose_transform(const Transform2D& parent,
                                     const Transform2D& local) {
    return {transform_vector(parent, local.x), transform_vector(parent, local.y),
            parent.origin + transform_vector(parent, local.origin)};
}

// Godot Transform3D: basis plus origin. Euler rotation is not stored.
struct Transform3D {
    Basis basis;
    Vector3 origin;
};

/** Transform a vector by a Godot-style basis whose rows store local axes. */
inline Vector3 transform_vector(const Basis& basis, Vector3 value) {
    return basis.rows[0] * value.x + basis.rows[1] * value.y + basis.rows[2] * value.z;
}

/** Compose a parent transform with a local transform. */
inline Transform3D compose_transform(const Transform3D& parent, const Transform3D& local) {
    Transform3D result;
    for (std::size_t axis = 0; axis < 3; ++axis)
        result.basis.rows[axis] = transform_vector(parent.basis, local.basis.rows[axis]);
    result.origin = parent.origin + transform_vector(parent.basis, local.origin);
    return result;
}

// Column-major 4x4. CPU-side only; each graphics backend builds its own GPU matrix.
struct Projection {
    Vector4 columns[4]{};
};

struct RID {
    uint64_t id = 0;
    bool valid() const { return id != 0; }
};

enum class TargetPlatform : uint16_t {
    Linux, Windows, Android,
    GameCube, Wii, WiiU, Switch,
    PS3, PS4, PSP, Vita,
    Xbox, Xbox360
};

enum class BuildOption : uint8_t { Debug, Release, RelWithDebInfo, MinSizeRel };
enum class GraphicsBackend : uint8_t { None, OpenGL, OpenGLES, Vulkan, GX, GX2, RSX, GU, GXM, GNM, Software };
enum class AudioBackend : uint8_t { None, SDL2, Software };
enum class InputBackend : uint8_t { None, SDL2, Software };
enum class RenderPath : uint8_t { SDL2, Native };

// Selected once per build. Native consoles keep SDL2 for input and audio where a
// port exists, and use a graphics backend the SDL renderer does not replace.
struct BackendAdapter {
    TargetPlatform platform = TargetPlatform::Linux;
    BuildOption build = BuildOption::Release;
    RenderPath render_path = RenderPath::SDL2;
    GraphicsBackend graphics = GraphicsBackend::OpenGL;
    AudioBackend audio = AudioBackend::SDL2;
    InputBackend input = InputBackend::SDL2;
    const char* name = "sdl2-opengl";
};

enum class ImageFormat : uint16_t { R8, Rg8, Rgb8, Rgba8, R16, Rgba16F, R32F, Rgba32F, Bc1, Bc3, Bc7 };
struct Image {
    int32_t width = 0;
    int32_t height = 0;
    int32_t depth = 1;
    int32_t mipmaps = 1;
    ImageFormat format = ImageFormat::Rgba8;
    PackedByteArray data;
};

enum class TextureType : uint8_t { Tex2D, Tex2DArray, Cubemap, Tex3D };
enum class TextureFilter : uint8_t { Nearest, Linear };
enum class TextureRepeat : uint8_t { Repeat, Clamp, Mirror };
struct Texture {
    RID rid;
    TextureType type = TextureType::Tex2D;
    TextureFilter filter = TextureFilter::Linear;
    TextureRepeat repeat = TextureRepeat::Repeat;
    Image image;
};

enum class MeshPrimitive : uint8_t { Points, Lines, Triangles, TriangleStrip };
struct MeshSurface {
    MeshPrimitive primitive = MeshPrimitive::Triangles;
    std::vector<Vector3> positions;
    std::vector<Vector3> normals;
    std::vector<Vector4> tangents;
    std::vector<Vector2> uvs;
    std::vector<Vector2> uvs2;
    std::vector<Color> colors;
    std::vector<Vector4> bones;
    std::vector<Vector4> weights;
    std::vector<uint32_t> indices;
    int32_t material = -1;
};
struct Mesh {
    std::vector<MeshSurface> surfaces;
    AABB bounds;
};

enum class TextureSlot : uint8_t { Albedo, Normal, Metallic, Roughness, Occlusion, Emissive, Height, Count };
struct Material {
    Color albedo{1, 1, 1, 1};
    real_t metallic = 0;
    real_t roughness = 1;
    real_t specular = 0.5f;
    Color emission{0, 0, 0, 1};
    RID textures[static_cast<int>(TextureSlot::Count)]{};
};

enum class ShaderStage : uint8_t { Vertex, Fragment, Compute };
struct ShaderSource {
    ShaderStage stage = ShaderStage::Vertex;
    std::string code;
    PackedByteArray bytecode;
};

enum class AudioFormat : uint8_t { Pcm8, Pcm16, Pcm32F };
enum class AudioOutputRouteKind : uint8_t { Main, ControllerSpeaker, WiiRemoteSpeaker, WiiUGamePad };
struct AudioOutputRoute {
    AudioOutputRouteKind kind = AudioOutputRouteKind::Main;
    uint32_t device_id = 0;
};
struct AudioStream {
    int32_t sample_rate = 44100;
    int32_t channels = 2;
    AudioFormat format = AudioFormat::Pcm16;
    PackedByteArray frames;
    std::string path;
};

enum class LightType : uint8_t { Directional, Omni, Spot };
struct Light {
    LightType type = LightType::Directional;
    Color color{1, 1, 1, 1};
    real_t energy = 1;
    real_t range = 5;
    real_t spot_angle_degrees = 45;
    Transform3D transform;
};

enum class CameraProjection : uint8_t { Perspective, Orthogonal };
struct Camera {
    CameraProjection projection = CameraProjection::Perspective;
    real_t fov_degrees = 75;
    real_t size = 1;
    real_t near_plane = 0.05f;
    real_t far_plane = 4000;
    Transform3D transform;
};

struct Environment {
    Color background{0, 0, 0, 1};
    Color ambient{0.1f, 0.1f, 0.1f, 1};
    Color fog{0.5f, 0.5f, 0.5f, 1};
    real_t fog_density = 0;
    bool fog_enabled = false;
};

enum class InputEventType : uint8_t { None, Key, MouseButton, MouseMotion, JoyButton, JoyAxis, ScreenTouch };
struct InputEvent {
    InputEventType type = InputEventType::None;
    int32_t device = 0;
    int32_t code = 0;
    real_t value = 0;
    Vector2 position;
    bool pressed = false;
};

enum class AnimationInterpolation : uint8_t { Nearest, Linear, Cubic };
// Vector4 holds a float, Vector2, Vector3, or quaternion key. Unused lanes stay 0.
struct AnimationKey { real_t time = 0; Vector4 value; };
struct AnimationTrack {
    std::string path;
    AnimationInterpolation interpolation = AnimationInterpolation::Linear;
    std::vector<AnimationKey> keys;
};
struct Animation {
    std::string name;
    real_t length = 0;
    bool loop = true;
    std::vector<AnimationTrack> tracks;
};

struct Bone {
    std::string name;
    int32_t parent = -1;
    Transform3D rest;
};
struct Skeleton { std::vector<Bone> bones; };

enum class ShapeKind : uint8_t { Box, Sphere, Capsule, Convex, Trimesh };
struct CollisionShape {
    ShapeKind kind = ShapeKind::Box;
    Vector3 size{1, 1, 1};
    real_t radius = 0.5f;
    real_t height = 1;
    std::vector<Vector3> vertices;
    std::vector<uint32_t> indices;
};

struct FontGlyph { int32_t codepoint = 0; Rect2 uv; Vector2 advance; Vector2 offset; };
struct Font {
    int32_t pixel_size = 16;
    RID atlas;
    std::vector<FontGlyph> glyphs;
};

struct ResourceRef {
    std::string path;
    std::string type;
    uint64_t uid = 0;
};

struct SceneNode {
    std::string name;
    std::string type;
    int32_t parent = -1;
    Transform3D transform;
    ResourceRef resource;
};
struct Scene { std::vector<SceneNode> nodes; };

enum class AssetKind : uint16_t {
    Unknown, Image, Texture, Mesh, Material, Shader, Audio, Animation, Skeleton,
    Scene, Font, Script, Environment
};
struct AssetHeader {
    AssetKind kind = AssetKind::Unknown;
    std::string name;
    ResourceRef source;
};

inline real_t length_squared(Vector2 value) { return value.x * value.x + value.y * value.y; }
inline real_t length(Vector2 value) { return std::sqrt(length_squared(value)); }
inline Vector2 normalized(Vector2 value) {
    const real_t magnitude = length(value);
    return magnitude > 0 ? value * (1.f / magnitude) : Vector2{};
}
inline real_t dot(Vector2 a, Vector2 b) { return a.x * b.x + a.y * b.y; }
inline real_t length_squared(Vector3 value) { return value.x * value.x + value.y * value.y + value.z * value.z; }
inline real_t length(Vector3 value) { return std::sqrt(length_squared(value)); }
inline Vector3 normalized(Vector3 value) {
    const real_t magnitude = length(value);
    return magnitude > 0 ? value * (1.f / magnitude) : Vector3{};
}
inline real_t dot(Vector3 a, Vector3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline Vector3 cross(Vector3 a, Vector3 b) {
    return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
}
using PackedColorArray = std::vector<Color>;

class Variant;
using Array = std::vector<Variant>;
class Dictionary;

/** A small, portable dynamic value for project properties and script bridges.
 * Arrays and dictionaries use shared value storage; it is not a Godot Variant
 * ABI and intentionally omits engine-specific object/resource types.
 */
class Variant {
public:
    enum class Type : uint8_t { Nil, Bool, Integer, Float, String, Vector2, Vector3, Vector4, Array, Dictionary };

    Variant() = default;
    Variant(bool value);
    Variant(int value);
    Variant(int64_t value);
    Variant(real_t value);
    Variant(const char* value);
    Variant(std::string value);
    Variant(Vector2 value);
    Variant(Vector3 value);
    Variant(Vector4 value);
    Variant(Array value);
    Variant(Dictionary value);

    Type type() const { return value_ ? value_->type() : Type::Nil; }
    template<class T> bool is() const { return value_ && value_->type_tag() == type_tag<T>(); }
    template<class T> const T* get_if() const {
        if (!is<T>()) return nullptr;
        return &static_cast<const Holder<T>*>(value_.get())->value;
    }
    template<class T> T* get_if() {
        if (!is<T>()) return nullptr;
        return &static_cast<Holder<T>*>(value_.get())->value;
    }
    Array* as_array() { return get_if<Array>(); }
    const Array* as_array() const { return get_if<Array>(); }
    Dictionary* as_dictionary() { return get_if<Dictionary>(); }
    const Dictionary* as_dictionary() const { return get_if<Dictionary>(); }

private:
    struct ValueBase {
        virtual ~ValueBase() = default;
        virtual Type type() const = 0;
        virtual const void* type_tag() const = 0;
    };
    template<class T> struct Holder final : ValueBase {
        explicit Holder(T item, Type kind) : value(std::move(item)), kind(kind) {}
        Type type() const override { return kind; }
        const void* type_tag() const override { return Variant::type_tag<T>(); }
        T value;
        Type kind;
    };
    template<class T> static const void* type_tag() {
        static const char tag = 0;
        return &tag;
    }
    template<class T> void set(T value, Type kind) { value_ = std::make_shared<Holder<T>>(std::move(value), kind); }
    std::shared_ptr<ValueBase> value_;
};

inline Variant::Variant(bool value) { set(value, Type::Bool); }
inline Variant::Variant(int value) { set(static_cast<int64_t>(value), Type::Integer); }
inline Variant::Variant(int64_t value) { set(value, Type::Integer); }
inline Variant::Variant(real_t value) { set(value, Type::Float); }
inline Variant::Variant(const char* value) { set(std::string(value ? value : ""), Type::String); }
inline Variant::Variant(std::string value) { set(std::move(value), Type::String); }
inline Variant::Variant(Vector2 value) { set(value, Type::Vector2); }
inline Variant::Variant(Vector3 value) { set(value, Type::Vector3); }
inline Variant::Variant(Vector4 value) { set(value, Type::Vector4); }
inline Variant::Variant(Array value) { set(std::move(value), Type::Array); }

/** Small insertion-ordered string-key dictionary for portable scene properties. */
class Dictionary {
public:
    struct Entry { std::string first; Variant second; };
    using iterator = std::vector<Entry>::iterator;
    using const_iterator = std::vector<Entry>::const_iterator;
    Variant& operator[](const std::string& key) {
        auto found = find(key);
        if (found != end()) return found->second;
        entries_.push_back(Entry{key, Variant{}});
        return entries_.back().second;
    }
    iterator find(const std::string& key) {
        return std::find_if(entries_.begin(), entries_.end(), [&](const Entry& entry) { return entry.first == key; });
    }
    const_iterator find(const std::string& key) const {
        return std::find_if(entries_.begin(), entries_.end(), [&](const Entry& entry) { return entry.first == key; });
    }
    iterator begin() { return entries_.begin(); }
    iterator end() { return entries_.end(); }
    const_iterator begin() const { return entries_.begin(); }
    const_iterator end() const { return entries_.end(); }
    std::size_t size() const { return entries_.size(); }
    bool empty() const { return entries_.empty(); }
private:
    std::vector<Entry> entries_;
};

inline Variant::Variant(Dictionary value) { set(std::move(value), Type::Dictionary); }

inline Basis basis_from_quaternion(Quaternion q, Vector3 scale) {
    const real_t length_sq = q.x * q.x + q.y * q.y + q.z * q.z + q.w * q.w;
    const real_t s = length_sq > 0 ? 2.f / length_sq : 0;
    const real_t xs = q.x * s, ys = q.y * s, zs = q.z * s;
    const real_t wx = q.w * xs, wy = q.w * ys, wz = q.w * zs;
    const real_t xx = q.x * xs, xy = q.x * ys, xz = q.x * zs;
    const real_t yy = q.y * ys, yz = q.y * zs, zz = q.z * zs;
    Basis basis;
    basis.rows[0] = Vector3{(1 - (yy + zz)) * scale.x, (xy + wz) * scale.x, (xz - wy) * scale.x};
    basis.rows[1] = Vector3{(xy - wz) * scale.y, (1 - (xx + zz)) * scale.y, (yz + wx) * scale.y};
    basis.rows[2] = Vector3{(xz + wy) * scale.z, (yz - wx) * scale.z, (1 - (xx + yy)) * scale.z};
    return basis;
}

inline Transform3D transform_from_trs(Vector3 position, Quaternion rotation, Vector3 scale) {
    Transform3D transform;
    transform.basis = basis_from_quaternion(rotation, scale);
    transform.origin = position;
    return transform;
}

inline Projection projection_perspective(real_t fov_y_radians, real_t aspect, real_t z_near, real_t z_far) {
    Projection projection;
    const real_t f = 1.f / std::tan(fov_y_radians * 0.5f);
    projection.columns[0] = Vector4{f / aspect, 0, 0, 0};
    projection.columns[1] = Vector4{0, f, 0, 0};
    projection.columns[2] = Vector4{0, 0, (z_far + z_near) / (z_near - z_far), -1};
    projection.columns[3] = Vector4{0, 0, (2 * z_far * z_near) / (z_near - z_far), 0};
    return projection;
}

inline BackendAdapter backend_for(TargetPlatform platform, BuildOption build = BuildOption::Release) {
    BackendAdapter adapter;
    adapter.platform = platform;
    adapter.build = build;
    adapter.audio = AudioBackend::SDL2;
    adapter.input = InputBackend::SDL2;
    adapter.render_path = RenderPath::Native;
    switch (platform) {
    case TargetPlatform::Linux:
    case TargetPlatform::Windows:
        adapter.graphics = GraphicsBackend::OpenGL;
        adapter.render_path = RenderPath::SDL2;
        adapter.name = "sdl2-opengl";
        break;
    case TargetPlatform::Android:
        adapter.graphics = GraphicsBackend::OpenGLES;
        adapter.render_path = RenderPath::SDL2;
        adapter.name = "sdl2-gles";
        break;
    case TargetPlatform::GameCube:
    case TargetPlatform::Wii:
        adapter.graphics = GraphicsBackend::GX;
        adapter.name = "gx";
        break;
    case TargetPlatform::WiiU:
        adapter.graphics = GraphicsBackend::GX2;
        adapter.name = "gx2";
        break;
    case TargetPlatform::PS3:
        adapter.graphics = GraphicsBackend::RSX;
        adapter.name = "rsx";
        break;
    case TargetPlatform::PSP:
        adapter.graphics = GraphicsBackend::GU;
        adapter.name = "gu";
        break;
    case TargetPlatform::Vita:
        adapter.graphics = GraphicsBackend::GXM;
        adapter.name = "gxm";
        break;
    case TargetPlatform::PS4:
        adapter.graphics = GraphicsBackend::GNM;
        adapter.name = "gnm";
        break;
    case TargetPlatform::Switch:
        adapter.graphics = GraphicsBackend::OpenGLES;
        adapter.name = "switch-gles";
        break;
    default:
        adapter.graphics = GraphicsBackend::None;
        adapter.audio = AudioBackend::None;
        adapter.input = InputBackend::None;
        adapter.name = "none";
        break;
    }
    return adapter;
}

}
