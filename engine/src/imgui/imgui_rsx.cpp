#include <proteus/imgui_rsx.h>

#include <proteus/gfx_rsx.h>
#include <SDL.h>
#include <imgui.h>
#include <imgui_impl_sdl2.h>

#include <algorithm>
#include <cmath>
#include <limits>
#include <new>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

struct ProteusImGuiRsx {
    struct Texture {
        ProteusGfxRsxTexture *native = nullptr;
        bool font_atlas = false;
    };
    struct Operation {
        const ImDrawList *list = nullptr;
        const ImDrawCmd *command = nullptr;
        uint32_t first_index = 0;
        uint32_t index_count = 0;
        bool callback = false;
    };

    ImGuiContext *context = nullptr;
    ImGuiContext *previous = nullptr;
    void *rsx_context = nullptr;
    ProteusGfxRsxPipeline *pipeline = nullptr;
    uint32_t width = 0;
    uint32_t height = 0;
    uint64_t next_texture_id = 1;
    uint64_t font_texture_id = 0;
    ProteusGfxRsxMesh *frame_mesh = nullptr;
    std::unordered_map<uint64_t, Texture> textures;
    std::string error;
    bool active = false;
};

namespace {

void set_error(ProteusImGuiRsx *ui, const char *message) {
    if (ui) ui->error = message ? message : "Unknown Proteus ImGui RSX error";
}

bool valid_dimensions(uint32_t width, uint32_t height) {
    return width > 0 && height > 0 && width <= 4096 && height <= 4096;
}

ProteusGfxRsxTexture *upload_texture(const uint8_t *rgba, uint32_t width,
                                    uint32_t height, uint32_t pitch) {
    ProteusGfxRsxTexture *texture = nullptr;
    if (proteus_gfx_rsx_texture_create_rgba8(
            rgba, width, height, pitch, &texture) != PROTEUS_GFX_RSX_OK)
        return nullptr;
    return texture;
}

bool convert_draw_data(ProteusImGuiRsx *ui, const ImDrawData *data,
                       std::vector<ProteusGfxVertex3D> &vertices,
                       std::vector<uint32_t> &indices,
                       std::vector<ProteusImGuiRsx::Operation> &operations) {
    if (!data || data->DisplaySize.x <= 0 || data->DisplaySize.y <= 0 ||
        !std::isfinite(data->FramebufferScale.x) ||
        !std::isfinite(data->FramebufferScale.y) ||
        data->FramebufferScale.x <= 0 || data->FramebufferScale.y <= 0) {
        set_error(ui, "ImGui draw data has invalid display dimensions or framebuffer scale");
        return false;
    }
    const float pixel_width = data->DisplaySize.x * data->FramebufferScale.x;
    const float pixel_height = data->DisplaySize.y * data->FramebufferScale.y;
    if (!std::isfinite(pixel_width) || !std::isfinite(pixel_height) ||
        std::fabs(pixel_width - static_cast<float>(ui->width)) > 1.5f ||
        std::fabs(pixel_height - static_cast<float>(ui->height)) > 1.5f) {
        set_error(ui, "ImGui framebuffer size differs from the configured RSX surface");
        return false;
    }
    if (data->TotalVtxCount < 0 || data->TotalIdxCount < 0 ||
        static_cast<uint64_t>(data->TotalVtxCount) > std::numeric_limits<uint32_t>::max() ||
        static_cast<uint64_t>(data->TotalIdxCount) > std::numeric_limits<uint32_t>::max()) {
        set_error(ui, "ImGui draw data exceeds the RSX mesh index limits");
        return false;
    }
    vertices.reserve(static_cast<size_t>(data->TotalVtxCount));
    indices.reserve(static_cast<size_t>(data->TotalIdxCount));
    operations.reserve(static_cast<size_t>(data->TotalIdxCount / 3 + data->CmdListsCount));

    for (int list_index = 0; list_index < data->CmdListsCount; ++list_index) {
        const ImDrawList *list = data->CmdLists[list_index];
        const uint64_t list_vertex_base = vertices.size();
        if (list_vertex_base + static_cast<uint64_t>(list->VtxBuffer.Size) >
            std::numeric_limits<uint32_t>::max()) {
            set_error(ui, "ImGui vertex offsets exceed the RSX mesh index range");
            return false;
        }
        for (int vertex_index = 0; vertex_index < list->VtxBuffer.Size; ++vertex_index) {
            const ImDrawVert &source = list->VtxBuffer[vertex_index];
            ProteusGfxVertex3D vertex{};
            const float pixel_x = (source.pos.x - data->DisplayPos.x) * data->FramebufferScale.x;
            const float pixel_y = (source.pos.y - data->DisplayPos.y) * data->FramebufferScale.y;
            vertex.x = 2.0f * pixel_x / static_cast<float>(ui->width) - 1.0f;
            vertex.y = 1.0f - 2.0f * pixel_y / static_cast<float>(ui->height);
            vertex.z = 0.0f;
            vertex.u = source.uv.x;
            vertex.v = source.uv.y;
            vertex.rgba[0] = static_cast<uint8_t>((source.col >> IM_COL32_R_SHIFT) & 0xffu);
            vertex.rgba[1] = static_cast<uint8_t>((source.col >> IM_COL32_G_SHIFT) & 0xffu);
            vertex.rgba[2] = static_cast<uint8_t>((source.col >> IM_COL32_B_SHIFT) & 0xffu);
            vertex.rgba[3] = static_cast<uint8_t>((source.col >> IM_COL32_A_SHIFT) & 0xffu);
            vertices.push_back(vertex);
        }
        for (int cmd_index = 0; cmd_index < list->CmdBuffer.Size; ++cmd_index) {
            const ImDrawCmd *command = &list->CmdBuffer[cmd_index];
            if (command->UserCallback) {
                operations.push_back({list, command, 0, 0, true});
                continue;
            }
            if (command->ElemCount == 0) continue;
            if (command->IdxOffset > static_cast<unsigned int>(list->IdxBuffer.Size) ||
                command->ElemCount > static_cast<unsigned int>(list->IdxBuffer.Size) - command->IdxOffset ||
                indices.size() + command->ElemCount > std::numeric_limits<uint32_t>::max()) {
                set_error(ui, "ImGui draw command references indices outside its draw list");
                return false;
            }
            const uint32_t first = static_cast<uint32_t>(indices.size());
            for (unsigned int index = 0; index < command->ElemCount; ++index) {
                const uint64_t vertex_index = list_vertex_base + command->VtxOffset +
                    list->IdxBuffer[static_cast<int>(command->IdxOffset + index)];
                if (vertex_index >= vertices.size()) {
                    set_error(ui, "ImGui draw command references a vertex outside its draw list");
                    return false;
                }
                indices.push_back(static_cast<uint32_t>(vertex_index));
            }
            operations.push_back({list, command, first, command->ElemCount, false});
        }
    }
    return true;
}

bool draw_operations(ProteusImGuiRsx *ui, const ImDrawData *data,
                     const ProteusGfxRsxMesh *mesh,
                     const std::vector<ProteusImGuiRsx::Operation> &operations) {
    for (const auto &operation : operations) {
        const ImDrawCmd *command = operation.command;
        if (operation.callback) {
            if (command->UserCallback != ImDrawCallback_ResetRenderState)
                command->UserCallback(operation.list, command);
            continue;
        }
        const ImVec2 clip_min{
            (command->ClipRect.x - data->DisplayPos.x) * data->FramebufferScale.x,
            (command->ClipRect.y - data->DisplayPos.y) * data->FramebufferScale.y};
        const ImVec2 clip_max{
            (command->ClipRect.z - data->DisplayPos.x) * data->FramebufferScale.x,
            (command->ClipRect.w - data->DisplayPos.y) * data->FramebufferScale.y};
        if (!std::isfinite(clip_min.x) || !std::isfinite(clip_min.y) ||
            !std::isfinite(clip_max.x) || !std::isfinite(clip_max.y)) {
            set_error(ui, "ImGui draw command contains a non-finite clip rectangle");
            return false;
        }
        const auto bounded = [](float value, uint32_t extent, bool round_up) {
            if (value <= 0.0f) return 0;
            if (value >= static_cast<float>(extent)) return static_cast<int>(extent);
            return static_cast<int>(round_up ? std::ceil(value) : std::floor(value));
        };
        const int x0 = bounded(clip_min.x, ui->width, false);
        const int y0 = bounded(clip_min.y, ui->height, false);
        const int x1 = bounded(clip_max.x, ui->width, true);
        const int y1 = bounded(clip_max.y, ui->height, true);
        if (x1 <= x0 || y1 <= y0) continue;

        const auto state = proteus_gfx_rsx_set_viewport_scissor(
            ui->rsx_context, 0, 0, static_cast<uint16_t>(ui->width),
            static_cast<uint16_t>(ui->height), static_cast<uint16_t>(x0),
            static_cast<uint16_t>(y0), static_cast<uint16_t>(x1 - x0),
            static_cast<uint16_t>(y1 - y0), 0, 1);
        if (state != PROTEUS_GFX_RSX_OK) {
            set_error(ui, "RSX rejected ImGui viewport/scissor state");
            return false;
        }
        const auto texture_id = static_cast<uint64_t>(command->GetTexID());
        const auto texture = ui->textures.find(texture_id);
        if (texture == ui->textures.end() || !texture->second.native) {
            set_error(ui, "ImGui draw command references an unregistered RSX texture ID");
            return false;
        }
        const auto result = proteus_gfx_rsx_draw_mesh_textured_range(
            ui->rsx_context, ui->pipeline, mesh, texture->second.native,
            operation.first_index, operation.index_count);
        if (result != PROTEUS_GFX_RSX_OK) {
            set_error(ui, "RSX rejected an ImGui indexed draw command");
            return false;
        }
    }
    const auto state = proteus_gfx_rsx_set_render_state(
        ui->rsx_context, 0, 0, static_cast<uint16_t>(ui->width),
        static_cast<uint16_t>(ui->height), 0, 1);
    if (state != PROTEUS_GFX_RSX_OK) {
        set_error(ui, "RSX failed to restore the full ImGui render area");
        return false;
    }
    return true;
}

void destroy_frame_mesh(ProteusImGuiRsx *ui) {
    if (!ui || !ui->frame_mesh) return;
    proteus_gfx_rsx_mesh_destroy(ui->frame_mesh);
    ui->frame_mesh = nullptr;
}

} // namespace

extern "C" ProteusImGuiRsx *proteus_imgui_rsx_create(
    void *window, void *rsx_context, void *pipeline,
    uint32_t width, uint32_t height) {
    if (!window || !rsx_context || !pipeline || !valid_dimensions(width, height)) return nullptr;
    ProteusImGuiRsx *ui = nullptr;
    try { ui = new ProteusImGuiRsx; }
    catch (...) { return nullptr; }
    ui->rsx_context = rsx_context;
    ui->pipeline = static_cast<ProteusGfxRsxPipeline *>(pipeline);
    ui->width = width;
    ui->height = height;
    ui->previous = ImGui::GetCurrentContext();
    ui->context = ImGui::CreateContext();
    if (!ui->context) { delete ui; return nullptr; }
    ImGui::SetCurrentContext(ui->context);
    auto &io = ImGui::GetIO();
    io.IniFilename = nullptr;
    io.LogFilename = nullptr;
    io.BackendRendererName = "Proteus_RSX";
    io.BackendFlags |= ImGuiBackendFlags_RendererHasVtxOffset;
    if (!ImGui_ImplSDL2_InitForOther(static_cast<SDL_Window *>(window))) {
        ImGui::DestroyContext(ui->context);
        ImGui::SetCurrentContext(ui->previous);
        delete ui;
        return nullptr;
    }
    unsigned char *pixels = nullptr;
    int font_width = 0, font_height = 0;
    io.Fonts->GetTexDataAsRGBA32(&pixels, &font_width, &font_height);
    auto *font_texture = upload_texture(pixels, static_cast<uint32_t>(font_width),
                                        static_cast<uint32_t>(font_height),
                                        static_cast<uint32_t>(font_width) * 4u);
    if (!font_texture) {
        ImGui_ImplSDL2_Shutdown();
        ImGui::DestroyContext(ui->context);
        ImGui::SetCurrentContext(ui->previous);
        delete ui;
        return nullptr;
    }
    ui->font_texture_id = ui->next_texture_id++;
    try { ui->textures.emplace(ui->font_texture_id, ProteusImGuiRsx::Texture{font_texture, true}); }
    catch (...) {
        proteus_gfx_rsx_texture_destroy(font_texture);
        ImGui_ImplSDL2_Shutdown();
        ImGui::DestroyContext(ui->context);
        ImGui::SetCurrentContext(ui->previous);
        delete ui;
        return nullptr;
    }
    io.Fonts->SetTexID(static_cast<ImTextureID>(ui->font_texture_id));
    ImGui::SetCurrentContext(ui->previous);
    return ui;
}

extern "C" void proteus_imgui_rsx_destroy(ProteusImGuiRsx *ui) {
    if (!ui) return;
    const auto *restore = ui->active ? ui->previous : ImGui::GetCurrentContext();
    ImGui::SetCurrentContext(ui->context);
    if (ui->active) ImGui::EndFrame();
    destroy_frame_mesh(ui);
    ImGui_ImplSDL2_Shutdown();
    for (auto &entry : ui->textures) proteus_gfx_rsx_texture_destroy(entry.second.native);
    ui->textures.clear();
    ImGui::DestroyContext(ui->context);
    ImGui::SetCurrentContext(restore == ui->context ? nullptr : const_cast<ImGuiContext *>(restore));
    delete ui;
}

extern "C" int proteus_imgui_rsx_event(ProteusImGuiRsx *ui, const void *event) {
    if (!ui || !event) return 0;
    auto *previous = ImGui::GetCurrentContext();
    ImGui::SetCurrentContext(ui->context);
    const bool handled = ImGui_ImplSDL2_ProcessEvent(static_cast<const SDL_Event *>(event));
    ImGui::SetCurrentContext(previous);
    return handled ? 1 : 0;
}

extern "C" int proteus_imgui_rsx_begin(ProteusImGuiRsx *ui) {
    if (!ui || ui->active) return 0;
    ui->previous = ImGui::GetCurrentContext();
    ImGui::SetCurrentContext(ui->context);
    ImGui_ImplSDL2_NewFrame();
    ImGui::NewFrame();
    ui->active = true;
    ui->error.clear();
    return 1;
}

extern "C" int proteus_imgui_rsx_render(ProteusImGuiRsx *ui) {
    if (!ui || !ui->active || ImGui::GetCurrentContext() != ui->context) return 0;
    ImGui::Render();
    ui->active = false;
    const ImDrawData *data = ImGui::GetDrawData();
    destroy_frame_mesh(ui);
    std::vector<ProteusGfxVertex3D> vertices;
    std::vector<uint32_t> indices;
    std::vector<ProteusImGuiRsx::Operation> operations;
    bool result = false;
    try {
        if (convert_draw_data(ui, data, vertices, indices, operations)) {
            ProteusGfxRsxMesh *mesh = nullptr;
            if (indices.empty()) result = draw_operations(ui, data, nullptr, operations);
            else {
                const auto create = proteus_gfx_rsx_mesh_create(
                    vertices.data(), static_cast<uint32_t>(vertices.size()),
                    indices.data(), static_cast<uint32_t>(indices.size()), &mesh);
                if (create != PROTEUS_GFX_RSX_OK) set_error(ui, "Unable to upload ImGui frame geometry to RSX");
                else if (draw_operations(ui, data, mesh, operations)) {
                    ui->frame_mesh = mesh;
                    result = true;
                } else proteus_gfx_rsx_mesh_destroy(mesh);
            }
        }
    } catch (...) {
        set_error(ui, "Host allocation failed while translating ImGui draw data");
    }
    ImGui::SetCurrentContext(ui->previous);
    return result ? 1 : 0;
}

extern "C" int proteus_imgui_rsx_resize(ProteusImGuiRsx *ui, uint32_t width, uint32_t height) {
    if (!ui || ui->active || !valid_dimensions(width, height)) return 0;
    ui->width = width;
    ui->height = height;
    return 1;
}

extern "C" uint64_t proteus_imgui_rsx_texture_create(
    ProteusImGuiRsx *ui, const uint8_t *rgba, uint32_t width,
    uint32_t height, uint32_t pitch) {
    if (!ui || ui->active || !rgba || !width || !height) return 0;
    auto *texture = upload_texture(rgba, width, height, pitch);
    if (!texture) { set_error(ui, "Unable to upload ImGui RGBA8 texture to RSX"); return 0; }
    try {
        const uint64_t id = ui->next_texture_id++;
        ui->textures.emplace(id, ProteusImGuiRsx::Texture{texture, false});
        return id;
    } catch (...) {
        proteus_gfx_rsx_texture_destroy(texture);
        set_error(ui, "Host allocation failed while registering an ImGui texture");
        return 0;
    }
}

extern "C" int proteus_imgui_rsx_texture_destroy(ProteusImGuiRsx *ui, uint64_t id) {
    if (!ui || ui->active || !id || id == ui->font_texture_id) return 0;
    const auto found = ui->textures.find(id);
    if (found == ui->textures.end()) return 0;
    proteus_gfx_rsx_texture_destroy(found->second.native);
    ui->textures.erase(found);
    return 1;
}

extern "C" const char *proteus_imgui_rsx_error(const ProteusImGuiRsx *ui) {
    return ui ? ui->error.c_str() : "Invalid Proteus ImGui RSX context";
}
