#include <proteus/imgui_gx2.h>

#include <proteus/gfx_gx2.h>
#include <SDL.h>
#include <imgui.h>
#include <imgui_impl_sdl2.h>

#include <algorithm>
#include <cmath>
#include <limits>
#include <new>
#include <string>
#include <unordered_map>
#include <vector>

struct ProteusImGuiGx2 {
    struct Texture { ProteusGfxGx2Texture *native = nullptr; };
    struct Command {
        const ImDrawList *list = nullptr;
        const ImDrawCmd *cmd = nullptr;
        uint32_t first = 0;
        uint32_t count = 0;
        bool callback = false;
    };
    ImGuiContext *context = nullptr;
    ImGuiContext *previous = nullptr;
    void *shader_group = nullptr;
    uint32_t width = 0, height = 0;
    uint64_t next_id = 1, font_id = 0;
    ProteusGfxGx2Mesh *frame_mesh = nullptr;
    std::unordered_map<uint64_t, Texture> textures;
    std::string error;
    bool active = false;
};

namespace {
void fail(ProteusImGuiGx2 *ui, const char *message) { if (ui) ui->error = message; }
bool dimensions(uint32_t w, uint32_t h) { return w && h && w <= 4096 && h <= 4096; }

bool collect(ProteusImGuiGx2 *ui, const ImDrawData *data,
             std::vector<ProteusGfxVertex3D> &vertices,
             std::vector<uint32_t> &indices,
             std::vector<ProteusImGuiGx2::Command> &commands) {
    if (!data || data->DisplaySize.x <= 0 || data->DisplaySize.y <= 0 ||
        !std::isfinite(data->FramebufferScale.x) || !std::isfinite(data->FramebufferScale.y) ||
        data->FramebufferScale.x <= 0 || data->FramebufferScale.y <= 0 ||
        std::fabs(data->DisplaySize.x * data->FramebufferScale.x - ui->width) > 1.5f ||
        std::fabs(data->DisplaySize.y * data->FramebufferScale.y - ui->height) > 1.5f) {
        fail(ui, "ImGui framebuffer dimensions do not match the configured GX2 target");
        return false;
    }
    if (data->TotalVtxCount < 0 || data->TotalIdxCount < 0 ||
        static_cast<uint64_t>(data->TotalVtxCount) > UINT32_MAX ||
        static_cast<uint64_t>(data->TotalIdxCount) > UINT32_MAX) {
        fail(ui, "ImGui draw data exceeds GX2 mesh limits");
        return false;
    }
    vertices.reserve(static_cast<size_t>(data->TotalVtxCount));
    indices.reserve(static_cast<size_t>(data->TotalIdxCount));
    for (int li = 0; li < data->CmdListsCount; ++li) {
        const ImDrawList *list = data->CmdLists[li];
        const uint64_t base = vertices.size();
        if (base + static_cast<uint64_t>(list->VtxBuffer.Size) > UINT32_MAX) {
            fail(ui, "ImGui vertex offsets exceed GX2 mesh limits"); return false;
        }
        for (int vi = 0; vi < list->VtxBuffer.Size; ++vi) {
            const ImDrawVert &src = list->VtxBuffer[vi];
            ProteusGfxVertex3D v{};
            const float x = (src.pos.x - data->DisplayPos.x) * data->FramebufferScale.x;
            const float y = (src.pos.y - data->DisplayPos.y) * data->FramebufferScale.y;
            v.x = 2.0f * x / ui->width - 1.0f; v.y = 1.0f - 2.0f * y / ui->height;
            v.z = 0; v.u = src.uv.x; v.v = src.uv.y;
            v.rgba[0] = static_cast<uint8_t>((src.col >> IM_COL32_R_SHIFT) & 255u);
            v.rgba[1] = static_cast<uint8_t>((src.col >> IM_COL32_G_SHIFT) & 255u);
            v.rgba[2] = static_cast<uint8_t>((src.col >> IM_COL32_B_SHIFT) & 255u);
            v.rgba[3] = static_cast<uint8_t>((src.col >> IM_COL32_A_SHIFT) & 255u);
            vertices.push_back(v);
        }
        for (int ci = 0; ci < list->CmdBuffer.Size; ++ci) {
            const ImDrawCmd *cmd = &list->CmdBuffer[ci];
            if (cmd->UserCallback) { commands.push_back({list, cmd, 0, 0, true}); continue; }
            if (!cmd->ElemCount) continue;
            if (cmd->IdxOffset > static_cast<unsigned>(list->IdxBuffer.Size) ||
                cmd->ElemCount > static_cast<unsigned>(list->IdxBuffer.Size) - cmd->IdxOffset ||
                indices.size() + cmd->ElemCount > UINT32_MAX) {
                fail(ui, "ImGui command index range is outside its draw list"); return false;
            }
            const uint32_t first = static_cast<uint32_t>(indices.size());
            for (unsigned i = 0; i < cmd->ElemCount; ++i) {
                const uint64_t index = base + cmd->VtxOffset + list->IdxBuffer[cmd->IdxOffset + i];
                if (index >= vertices.size()) { fail(ui, "ImGui command vertex offset is invalid"); return false; }
                indices.push_back(static_cast<uint32_t>(index));
            }
            commands.push_back({list, cmd, first, cmd->ElemCount, false});
        }
    }
    return true;
}

int bounded(float v, uint32_t extent, bool up) {
    if (v <= 0) return 0;
    if (v >= static_cast<float>(extent)) return static_cast<int>(extent);
    return static_cast<int>(up ? std::ceil(v) : std::floor(v));
}

bool draw(ProteusImGuiGx2 *ui, const ImDrawData *data,
          const ProteusGfxGx2Mesh *mesh,
          const std::vector<ProteusImGuiGx2::Command> &commands) {
    for (const auto &op : commands) {
        const ImDrawCmd *cmd = op.cmd;
        if (op.callback) {
            if (cmd->UserCallback != ImDrawCallback_ResetRenderState) cmd->UserCallback(op.list, cmd);
            continue;
        }
        const float x0f = (cmd->ClipRect.x - data->DisplayPos.x) * data->FramebufferScale.x;
        const float y0f = (cmd->ClipRect.y - data->DisplayPos.y) * data->FramebufferScale.y;
        const float x1f = (cmd->ClipRect.z - data->DisplayPos.x) * data->FramebufferScale.x;
        const float y1f = (cmd->ClipRect.w - data->DisplayPos.y) * data->FramebufferScale.y;
        if (!std::isfinite(x0f) || !std::isfinite(y0f) || !std::isfinite(x1f) || !std::isfinite(y1f)) {
            fail(ui, "ImGui clip rectangle contains a non-finite coordinate"); return false;
        }
        const int x0 = bounded(x0f, ui->width, false), y0 = bounded(y0f, ui->height, false);
        const int x1 = bounded(x1f, ui->width, true), y1 = bounded(y1f, ui->height, true);
        if (x1 <= x0 || y1 <= y0) continue;
        ProteusGfxGx2RenderState state{};
        state.viewport_width = static_cast<float>(ui->width);
        state.viewport_height = static_cast<float>(ui->height);
        state.viewport_far_z = 1.0f;
        state.scissor_x = static_cast<uint32_t>(x0); state.scissor_y = static_cast<uint32_t>(y0);
        state.scissor_width = static_cast<uint32_t>(x1 - x0);
        state.scissor_height = static_cast<uint32_t>(y1 - y0);
        state.alpha_blend = 1;
        if (proteus_gfx_gx2_set_render_state(&state) != PROTEUS_GFX_GX2_OK) {
            fail(ui, "GX2 rejected ImGui viewport/scissor state"); return false;
        }
        auto texture = ui->textures.find(static_cast<uint64_t>(cmd->GetTexID()));
        if (texture == ui->textures.end() || !texture->second.native) {
            fail(ui, "ImGui command references an unregistered GX2 texture ID"); return false;
        }
        if (proteus_gfx_gx2_draw_mesh_textured_clip_range(ui->shader_group, mesh,
                texture->second.native, op.first, op.count) != PROTEUS_GFX_GX2_OK) {
            fail(ui, "GX2 rejected an ImGui indexed textured draw"); return false;
        }
    }
    return true;
}

void destroy_mesh(ProteusImGuiGx2 *ui) {
    if (ui && ui->frame_mesh) { proteus_gfx_gx2_mesh_destroy(ui->frame_mesh); ui->frame_mesh = nullptr; }
}
}

extern "C" ProteusImGuiGx2 *proteus_imgui_gx2_create(void *window, void *group,
                                                       uint32_t width, uint32_t height) {
    if (!window || !group || !dimensions(width, height)) return nullptr;
    auto *ui = new (std::nothrow) ProteusImGuiGx2;
    if (!ui) return nullptr;
    ui->shader_group = group; ui->width = width; ui->height = height;
    ui->previous = ImGui::GetCurrentContext(); ui->context = ImGui::CreateContext();
    if (!ui->context) { delete ui; return nullptr; }
    ImGui::SetCurrentContext(ui->context);
    auto &io = ImGui::GetIO(); io.IniFilename = nullptr; io.LogFilename = nullptr;
    io.BackendRendererName = "Proteus_GX2";
    io.BackendFlags |= ImGuiBackendFlags_RendererHasVtxOffset;
    if (!ImGui_ImplSDL2_InitForOther(static_cast<SDL_Window *>(window))) {
        ImGui::DestroyContext(ui->context); ImGui::SetCurrentContext(ui->previous); delete ui; return nullptr;
    }
    unsigned char *pixels = nullptr; int w = 0, h = 0;
    io.Fonts->GetTexDataAsRGBA32(&pixels, &w, &h);
    ProteusGfxGx2Texture *font = nullptr;
    if (w <= 0 || h <= 0 || proteus_gfx_gx2_texture_create_rgba8(pixels, w, h,
            static_cast<uint32_t>(w) * 4, &font) != PROTEUS_GFX_GX2_OK) {
        ImGui_ImplSDL2_Shutdown(); ImGui::DestroyContext(ui->context);
        ImGui::SetCurrentContext(ui->previous); delete ui; return nullptr;
    }
    ui->font_id = ui->next_id++;
    try { ui->textures.emplace(ui->font_id, ProteusImGuiGx2::Texture{font}); }
    catch (...) { proteus_gfx_gx2_texture_destroy(font); ImGui_ImplSDL2_Shutdown();
        ImGui::DestroyContext(ui->context); ImGui::SetCurrentContext(ui->previous); delete ui; return nullptr; }
    io.Fonts->SetTexID(static_cast<ImTextureID>(ui->font_id));
    ImGui::SetCurrentContext(ui->previous);
    return ui;
}

extern "C" void proteus_imgui_gx2_destroy(ProteusImGuiGx2 *ui) {
    if (!ui) return;
    ImGuiContext *restore = ui->active ? ui->previous : ImGui::GetCurrentContext();
    ImGui::SetCurrentContext(ui->context); if (ui->active) ImGui::EndFrame();
    destroy_mesh(ui); ImGui_ImplSDL2_Shutdown();
    for (auto &item : ui->textures) proteus_gfx_gx2_texture_destroy(item.second.native);
    ImGui::DestroyContext(ui->context); ImGui::SetCurrentContext(restore == ui->context ? nullptr : restore);
    delete ui;
}
extern "C" int proteus_imgui_gx2_event(ProteusImGuiGx2 *ui, const void *event) {
    if (!ui || !event) return 0;
    auto *previous = ImGui::GetCurrentContext(); ImGui::SetCurrentContext(ui->context);
    const bool handled = ImGui_ImplSDL2_ProcessEvent(static_cast<const SDL_Event *>(event));
    ImGui::SetCurrentContext(previous); return handled ? 1 : 0;
}
extern "C" int proteus_imgui_gx2_begin(ProteusImGuiGx2 *ui) {
    if (!ui || ui->active) return 0;
    ui->previous = ImGui::GetCurrentContext(); ImGui::SetCurrentContext(ui->context);
    ImGui_ImplSDL2_NewFrame(); ImGui::NewFrame(); ui->active = true; ui->error.clear(); return 1;
}
extern "C" int proteus_imgui_gx2_render(ProteusImGuiGx2 *ui) {
    if (!ui || !ui->active || ImGui::GetCurrentContext() != ui->context) return 0;
    ImGui::Render(); ui->active = false; const ImDrawData *data = ImGui::GetDrawData();
    destroy_mesh(ui); std::vector<ProteusGfxVertex3D> vertices;
    std::vector<uint32_t> indices; std::vector<ProteusImGuiGx2::Command> commands;
    bool result = false;
    try {
        if (collect(ui, data, vertices, indices, commands)) {
            if (indices.empty()) result = draw(ui, data, nullptr, commands);
            else {
                ProteusGfxGx2Mesh *mesh = nullptr;
                const auto made = proteus_gfx_gx2_mesh_create(vertices.data(),
                    static_cast<uint32_t>(vertices.size()), indices.data(),
                    static_cast<uint32_t>(indices.size()), &mesh);
                if (made != PROTEUS_GFX_GX2_OK) fail(ui, "Unable to upload ImGui geometry to GX2");
                else if (draw(ui, data, mesh, commands)) { ui->frame_mesh = mesh; result = true; }
                else proteus_gfx_gx2_mesh_destroy(mesh);
            }
        }
    } catch (...) { fail(ui, "Host allocation failed while translating ImGui draw data"); }
    ImGui::SetCurrentContext(ui->previous); return result ? 1 : 0;
}
extern "C" int proteus_imgui_gx2_resize(ProteusImGuiGx2 *ui, uint32_t w, uint32_t h) {
    if (!ui || ui->active || !dimensions(w, h)) return 0; ui->width = w; ui->height = h; return 1;
}
extern "C" uint64_t proteus_imgui_gx2_texture_create(ProteusImGuiGx2 *ui,
    const uint8_t *rgba, uint32_t w, uint32_t h, uint32_t pitch) {
    if (!ui || ui->active || !rgba || !dimensions(w, h) || pitch < w * 4u) return 0;
    ProteusGfxGx2Texture *texture = nullptr;
    if (proteus_gfx_gx2_texture_create_rgba8(rgba, w, h, pitch, &texture) != PROTEUS_GFX_GX2_OK) {
        fail(ui, "Unable to upload RGBA8 image to GX2"); return 0;
    }
    try { const uint64_t id = ui->next_id++;
        ui->textures.emplace(id, ProteusImGuiGx2::Texture{texture}); return id; }
    catch (...) { proteus_gfx_gx2_texture_destroy(texture); fail(ui, "Texture registry allocation failed"); return 0; }
}
extern "C" int proteus_imgui_gx2_texture_destroy(ProteusImGuiGx2 *ui, uint64_t id) {
    if (!ui || ui->active || !id || id == ui->font_id) return 0;
    auto found = ui->textures.find(id); if (found == ui->textures.end()) return 0;
    proteus_gfx_gx2_texture_destroy(found->second.native); ui->textures.erase(found); return 1;
}
extern "C" const char *proteus_imgui_gx2_error(const ProteusImGuiGx2 *ui) {
    return ui ? ui->error.c_str() : "Invalid Proteus ImGui GX2 context";
}
