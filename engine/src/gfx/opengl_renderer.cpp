#define GL_GLEXT_PROTOTYPES
#include <SDL.h>
#include <SDL_opengl.h>

#include <proteus/gfx_opengl.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <new>
#include <string>
#include <vector>

struct ProteusGfxOpenGL {
    SDL_Window *window = nullptr;
    SDL_GLContext context = nullptr;
    bool depth_buffer = false;
    bool target_active = false;
    void *active_target = nullptr;
    uint32_t active_width = 0;
    uint32_t active_height = 0;
    GLuint program = 0;
    GLuint vao = 0;
    GLuint vertex_buffer = 0;
    GLuint index_buffer = 0;
    GLint mvp_location = -1;
    GLint viewport_location = -1;
    GLint use_2d_location = -1;
    GLint use_texture_location = -1;
};

struct ProteusGfxOpenGLTarget {
    GLuint framebuffer = 0;
    GLuint texture = 0;
    GLuint depth_buffer = 0;
    uint32_t width = 0;
    uint32_t height = 0;
};

namespace {

struct GpuVertex {
    float position[3];
    float uv[2];
    uint8_t color[4];
};

constexpr char vertex_shader_source[] =
    "#version 330 core\n"
    "layout(location=0) in vec3 aPosition;\n"
    "layout(location=1) in vec2 aUv;\n"
    "layout(location=2) in vec4 aColor;\n"
    "uniform mat4 uMvp;\n"
    "uniform vec2 uViewport;\n"
    "uniform int uUse2D;\n"
    "out vec2 vUv;\n"
    "out vec4 vColor;\n"
    "void main(){\n"
    "  if(uUse2D!=0) gl_Position=vec4(aPosition.x/uViewport.x*2.0-1.0,1.0-aPosition.y/uViewport.y*2.0,0.0,1.0);\n"
    "  else gl_Position=uMvp*vec4(aPosition,1.0);\n"
    "  vUv=aUv; vColor=aColor;\n"
    "}\n";

constexpr char fragment_shader_source[] =
    "#version 330 core\n"
    "in vec2 vUv;\n"
    "in vec4 vColor;\n"
    "uniform sampler2D uTexture;\n"
    "uniform int uUseTexture;\n"
    "out vec4 outColor;\n"
    "void main(){ outColor=vColor*(uUseTexture!=0?texture(uTexture,vUv):vec4(1.0)); }\n";

bool make_current(ProteusGfxOpenGL *renderer) {
    if (!renderer || !renderer->window || !renderer->context) {
        SDL_SetError("OpenGL renderer is not initialized");
        return false;
    }
    if (SDL_GL_MakeCurrent(renderer->window, renderer->context) != 0) return false;
    return true;
}

GLuint compile_shader(GLenum type, const char *source) {
    const GLuint shader = glCreateShader(type);
    if (!shader) {
        SDL_SetError("OpenGL could not allocate a shader object");
        return 0;
    }
    glShaderSource(shader, 1, &source, nullptr);
    glCompileShader(shader);
    GLint compiled = GL_FALSE;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &compiled);
    if (compiled == GL_TRUE) return shader;
    GLint length = 0;
    glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &length);
    std::string log(static_cast<std::size_t>(std::max(length, 1)), '\0');
    glGetShaderInfoLog(shader, length, nullptr, &log[0]);
    SDL_SetError("OpenGL shader compilation failed: %s", log.c_str());
    glDeleteShader(shader);
    return 0;
}

bool create_program(ProteusGfxOpenGL *renderer) {
    const GLuint vertex = compile_shader(GL_VERTEX_SHADER, vertex_shader_source);
    if (!vertex) return false;
    const GLuint fragment = compile_shader(GL_FRAGMENT_SHADER, fragment_shader_source);
    if (!fragment) {
        glDeleteShader(vertex);
        return false;
    }
    const GLuint program = glCreateProgram();
    if (!program) {
        glDeleteShader(vertex);
        glDeleteShader(fragment);
        SDL_SetError("OpenGL could not allocate a shader program");
        return false;
    }
    glAttachShader(program, vertex);
    glAttachShader(program, fragment);
    glLinkProgram(program);
    glDeleteShader(vertex);
    glDeleteShader(fragment);
    GLint linked = GL_FALSE;
    glGetProgramiv(program, GL_LINK_STATUS, &linked);
    if (linked != GL_TRUE) {
        GLint length = 0;
        glGetProgramiv(program, GL_INFO_LOG_LENGTH, &length);
        std::string log(static_cast<std::size_t>(std::max(length, 1)), '\0');
        glGetProgramInfoLog(program, length, nullptr, &log[0]);
        SDL_SetError("OpenGL shader program link failed: %s", log.c_str());
        glDeleteProgram(program);
        return false;
    }
    renderer->program = program;
    renderer->mvp_location = glGetUniformLocation(program, "uMvp");
    renderer->viewport_location = glGetUniformLocation(program, "uViewport");
    renderer->use_2d_location = glGetUniformLocation(program, "uUse2D");
    renderer->use_texture_location = glGetUniformLocation(program, "uUseTexture");
    return renderer->mvp_location >= 0 && renderer->viewport_location >= 0 &&
           renderer->use_2d_location >= 0 && renderer->use_texture_location >= 0;
}

bool check_geometry(const void *vertices, uint32_t vertex_count, const uint32_t *indices,
                    uint32_t index_count) {
    if (!vertices || !vertex_count || !indices || !index_count || index_count % 3u ||
        vertex_count > static_cast<uint32_t>(std::numeric_limits<GLsizei>::max()) ||
        index_count > static_cast<uint32_t>(std::numeric_limits<GLsizei>::max()) ||
        vertex_count > static_cast<uint64_t>(std::numeric_limits<GLsizeiptr>::max()) / sizeof(GpuVertex) ||
        index_count > static_cast<uint64_t>(std::numeric_limits<GLsizeiptr>::max()) / sizeof(uint32_t)) {
        SDL_SetError("OpenGL geometry requires vertices and indexed triangles");
        return false;
    }
    for (uint32_t i = 0; i < index_count; ++i) {
        if (indices[i] >= vertex_count) {
            SDL_SetError("OpenGL geometry index is outside the vertex array");
            return false;
        }
    }
    return true;
}

bool bind_geometry(ProteusGfxOpenGL *renderer, const std::vector<GpuVertex> &vertices,
                   const uint32_t *indices, uint32_t index_count, void *texture, uint32_t flags,
                   bool is_2d, uint32_t width, uint32_t height, const float *mvp) {
    if (!make_current(renderer)) return false;
    glUseProgram(renderer->program);
    glBindVertexArray(renderer->vao);
    glBindBuffer(GL_ARRAY_BUFFER, renderer->vertex_buffer);
    glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(vertices.size() * sizeof(GpuVertex)),
                 vertices.data(), GL_STREAM_DRAW);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, renderer->index_buffer);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, static_cast<GLsizeiptr>(index_count * sizeof(uint32_t)),
                 indices, GL_STREAM_DRAW);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, static_cast<GLuint>(reinterpret_cast<uintptr_t>(texture)));
    glUniform1i(renderer->use_texture_location, texture ? 1 : 0);
    glUniform1i(renderer->use_2d_location, is_2d ? 1 : 0);
    glUniform2f(renderer->viewport_location, static_cast<float>(width), static_cast<float>(height));
    if (mvp) glUniformMatrix4fv(renderer->mvp_location, 1, GL_FALSE, mvp);
    glViewport(0, 0, static_cast<GLsizei>(width), static_cast<GLsizei>(height));
    if (is_2d) glDisable(GL_DEPTH_TEST);
    else {
        glEnable(GL_DEPTH_TEST);
        glDepthFunc(GL_LEQUAL);
    }
    if (flags & PROTEUS_GFX_OPENGL_BLEND) {
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        if (!is_2d) glDepthMask(GL_FALSE);
    } else glDisable(GL_BLEND);
    glDrawElements(GL_TRIANGLES, static_cast<GLsizei>(index_count), GL_UNSIGNED_INT, nullptr);
    glDepthMask(GL_TRUE);
    glBindVertexArray(0);
    return glGetError() == GL_NO_ERROR;
}

} // namespace

extern "C" ProteusGfxOpenGLResult proteus_gfx_opengl_create(
    void *sdl_window, ProteusGfxOpenGL **renderer_out) try {
    if (renderer_out) *renderer_out = nullptr;
    if (!sdl_window || !renderer_out) return PROTEUS_GFX_OPENGL_INVALID_ARGUMENT;
    auto *renderer = new ProteusGfxOpenGL;
    renderer->window = static_cast<SDL_Window *>(sdl_window);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
    SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 24);
    renderer->context = SDL_GL_CreateContext(renderer->window);
    if (!renderer->context || !make_current(renderer)) {
        if (renderer->context) SDL_GL_DeleteContext(renderer->context);
        delete renderer;
        return PROTEUS_GFX_OPENGL_UNSUPPORTED;
    }
    int depth_bits = 0;
    if (SDL_GL_GetAttribute(SDL_GL_DEPTH_SIZE, &depth_bits) < 0) depth_bits = 0;
    renderer->depth_buffer = depth_bits > 0;
    int drawable_width = 0, drawable_height = 0;
    SDL_GL_GetDrawableSize(renderer->window, &drawable_width, &drawable_height);
    renderer->active_width = drawable_width > 0 ? static_cast<uint32_t>(drawable_width) : 0;
    renderer->active_height = drawable_height > 0 ? static_cast<uint32_t>(drawable_height) : 0;
    if (!renderer->active_width || !renderer->active_height) {
        SDL_GL_DeleteContext(renderer->context);
        delete renderer;
        return PROTEUS_GFX_OPENGL_RENDER_ERROR;
    }
    if (!create_program(renderer)) {
        SDL_GL_DeleteContext(renderer->context);
        delete renderer;
        return PROTEUS_GFX_OPENGL_UNSUPPORTED;
    }
    glGenVertexArrays(1, &renderer->vao);
    glGenBuffers(1, &renderer->vertex_buffer);
    glGenBuffers(1, &renderer->index_buffer);
    glBindVertexArray(renderer->vao);
    glBindBuffer(GL_ARRAY_BUFFER, renderer->vertex_buffer);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, renderer->index_buffer);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(GpuVertex),
                          reinterpret_cast<const void *>(offsetof(GpuVertex, position)));
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, sizeof(GpuVertex),
                          reinterpret_cast<const void *>(offsetof(GpuVertex, uv)));
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 4, GL_UNSIGNED_BYTE, GL_TRUE, sizeof(GpuVertex),
                          reinterpret_cast<const void *>(offsetof(GpuVertex, color)));
    glBindVertexArray(0);
    if (glGetError() != GL_NO_ERROR) {
        SDL_SetError("OpenGL resource initialization failed");
        glDeleteBuffers(1, &renderer->index_buffer);
        glDeleteBuffers(1, &renderer->vertex_buffer);
        glDeleteVertexArrays(1, &renderer->vao);
        glDeleteProgram(renderer->program);
        SDL_GL_DeleteContext(renderer->context);
        delete renderer;
        return PROTEUS_GFX_OPENGL_RENDER_ERROR;
    }
    *renderer_out = renderer;
    return PROTEUS_GFX_OPENGL_OK;
} catch (...) {
    SDL_SetError("OpenGL renderer allocation failed");
    return PROTEUS_GFX_OPENGL_RENDER_ERROR;
}

extern "C" int proteus_gfx_opengl_has_depth_buffer(const ProteusGfxOpenGL *renderer) {
    return renderer && renderer->depth_buffer ? 1 : 0;
}

extern "C" ProteusGfxOpenGLResult proteus_gfx_opengl_create_render_target_rgba8(
    ProteusGfxOpenGL *renderer, uint32_t width, uint32_t height,
    void **target_out, void **texture_out) try {
    if (target_out) *target_out = nullptr;
    if (texture_out) *texture_out = nullptr;
    if (!renderer || !target_out || !texture_out || !width || !height || renderer->target_active ||
        width > static_cast<uint32_t>(std::numeric_limits<GLsizei>::max()) ||
        height > static_cast<uint32_t>(std::numeric_limits<GLsizei>::max()))
        return PROTEUS_GFX_OPENGL_INVALID_ARGUMENT;
    if (!make_current(renderer)) return PROTEUS_GFX_OPENGL_RENDER_ERROR;
    auto *target = new ProteusGfxOpenGLTarget;
    target->width = width;
    target->height = height;
    glGenTextures(1, &target->texture);
    glBindTexture(GL_TEXTURE_2D, target->texture);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, static_cast<GLsizei>(width),
                 static_cast<GLsizei>(height), 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glGenFramebuffers(1, &target->framebuffer);
    glBindFramebuffer(GL_FRAMEBUFFER, target->framebuffer);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D,
                           target->texture, 0);
    glGenRenderbuffers(1, &target->depth_buffer);
    glBindRenderbuffer(GL_RENDERBUFFER, target->depth_buffer);
    glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT24,
                          static_cast<GLsizei>(width), static_cast<GLsizei>(height));
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER,
                              target->depth_buffer);
    const GLenum draw_buffer = GL_COLOR_ATTACHMENT0;
    glDrawBuffers(1, &draw_buffer);
    const bool complete = glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE;
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glBindTexture(GL_TEXTURE_2D, 0);
    if (!target->texture || !target->framebuffer || !target->depth_buffer || !complete ||
        glGetError() != GL_NO_ERROR) {
        if (target->framebuffer) glDeleteFramebuffers(1, &target->framebuffer);
        if (target->depth_buffer) glDeleteRenderbuffers(1, &target->depth_buffer);
        if (target->texture) glDeleteTextures(1, &target->texture);
        delete target;
        return PROTEUS_GFX_OPENGL_RENDER_ERROR;
    }
    *target_out = target;
    *texture_out = reinterpret_cast<void *>(static_cast<uintptr_t>(target->texture));
    return PROTEUS_GFX_OPENGL_OK;
} catch (...) {
    return PROTEUS_GFX_OPENGL_RENDER_ERROR;
}

extern "C" void proteus_gfx_opengl_destroy_render_target(
    ProteusGfxOpenGL *renderer, void *target_handle) {
    auto *target = static_cast<ProteusGfxOpenGLTarget *>(target_handle);
    if (!renderer || !target) return;
    if (make_current(renderer)) {
        if (renderer->active_target == target) {
            glBindFramebuffer(GL_FRAMEBUFFER, 0);
            renderer->target_active = false;
            renderer->active_target = nullptr;
            int drawable_width = 0, drawable_height = 0;
            SDL_GL_GetDrawableSize(renderer->window, &drawable_width, &drawable_height);
            renderer->active_width = drawable_width > 0 ? static_cast<uint32_t>(drawable_width) : 0;
            renderer->active_height = drawable_height > 0 ? static_cast<uint32_t>(drawable_height) : 0;
        }
        if (target->framebuffer) glDeleteFramebuffers(1, &target->framebuffer);
        if (target->depth_buffer) glDeleteRenderbuffers(1, &target->depth_buffer);
        if (target->texture) glDeleteTextures(1, &target->texture);
    }
    delete target;
}

extern "C" ProteusGfxOpenGLResult proteus_gfx_opengl_begin_render_target(
    ProteusGfxOpenGL *renderer, void *target_handle) {
    auto *target = static_cast<ProteusGfxOpenGLTarget *>(target_handle);
    if (!renderer || !target) return PROTEUS_GFX_OPENGL_INVALID_ARGUMENT;
    if (renderer->target_active) return PROTEUS_GFX_OPENGL_UNSUPPORTED;
    if (!make_current(renderer)) return PROTEUS_GFX_OPENGL_RENDER_ERROR;
    glBindFramebuffer(GL_FRAMEBUFFER, target->framebuffer);
    glViewport(0, 0, static_cast<GLsizei>(target->width), static_cast<GLsizei>(target->height));
    if (glGetError() != GL_NO_ERROR) {
        glBindFramebuffer(GL_FRAMEBUFFER, 0);
        return PROTEUS_GFX_OPENGL_RENDER_ERROR;
    }
    renderer->target_active = true;
    renderer->active_target = target;
    renderer->active_width = target->width;
    renderer->active_height = target->height;
    return PROTEUS_GFX_OPENGL_OK;
}

extern "C" ProteusGfxOpenGLResult proteus_gfx_opengl_end_render_target(
    ProteusGfxOpenGL *renderer) {
    if (!renderer) return PROTEUS_GFX_OPENGL_INVALID_ARGUMENT;
    if (!renderer->target_active) return PROTEUS_GFX_OPENGL_INVALID_ARGUMENT;
    if (!make_current(renderer)) return PROTEUS_GFX_OPENGL_RENDER_ERROR;
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    int drawable_width = 0, drawable_height = 0;
    SDL_GL_GetDrawableSize(renderer->window, &drawable_width, &drawable_height);
    renderer->active_width = drawable_width > 0 ? static_cast<uint32_t>(drawable_width) : 0;
    renderer->active_height = drawable_height > 0 ? static_cast<uint32_t>(drawable_height) : 0;
    const bool failed = !renderer->active_width || !renderer->active_height ||
        glGetError() != GL_NO_ERROR;
    renderer->target_active = false;
    renderer->active_target = nullptr;
    if (failed)
        return PROTEUS_GFX_OPENGL_RENDER_ERROR;
    return PROTEUS_GFX_OPENGL_OK;
}

extern "C" void proteus_gfx_opengl_destroy(ProteusGfxOpenGL *renderer) {
    if (!renderer) return;
    if (make_current(renderer)) {
        glDeleteBuffers(1, &renderer->index_buffer);
        glDeleteBuffers(1, &renderer->vertex_buffer);
        glDeleteVertexArrays(1, &renderer->vao);
        glDeleteProgram(renderer->program);
    }
    if (renderer->context) SDL_GL_DeleteContext(renderer->context);
    delete renderer;
}

extern "C" ProteusGfxOpenGLResult proteus_gfx_opengl_clear(
    ProteusGfxOpenGL *renderer, float r, float g, float b, float a, int clear_depth) {
    if (!renderer || !std::isfinite(r) || !std::isfinite(g) || !std::isfinite(b) || !std::isfinite(a))
        return PROTEUS_GFX_OPENGL_INVALID_ARGUMENT;
    if (!make_current(renderer)) return PROTEUS_GFX_OPENGL_RENDER_ERROR;
    if (!renderer->active_width || !renderer->active_height) return PROTEUS_GFX_OPENGL_RENDER_ERROR;
    glViewport(0, 0, static_cast<GLsizei>(renderer->active_width),
               static_cast<GLsizei>(renderer->active_height));
    glClearColor(std::clamp(r, 0.0f, 1.0f), std::clamp(g, 0.0f, 1.0f),
                 std::clamp(b, 0.0f, 1.0f), std::clamp(a, 0.0f, 1.0f));
    glClear(GL_COLOR_BUFFER_BIT | (clear_depth ? GL_DEPTH_BUFFER_BIT : 0));
    return glGetError() == GL_NO_ERROR ? PROTEUS_GFX_OPENGL_OK : PROTEUS_GFX_OPENGL_RENDER_ERROR;
}

extern "C" ProteusGfxOpenGLResult proteus_gfx_opengl_present(ProteusGfxOpenGL *renderer) {
    if (!renderer) return PROTEUS_GFX_OPENGL_INVALID_ARGUMENT;
    if (renderer->target_active) return PROTEUS_GFX_OPENGL_INVALID_ARGUMENT;
    if (!make_current(renderer)) return PROTEUS_GFX_OPENGL_RENDER_ERROR;
    SDL_GL_SwapWindow(renderer->window);
    return PROTEUS_GFX_OPENGL_OK;
}

extern "C" ProteusGfxOpenGLResult proteus_gfx_opengl_create_texture_rgba8(
    ProteusGfxOpenGL *renderer, const uint8_t *pixels, uint32_t width, uint32_t height,
    uint32_t pitch_bytes, void **texture_out) {
    if (texture_out) *texture_out = nullptr;
    if (!renderer || !pixels || !width || !height || width > static_cast<uint32_t>(std::numeric_limits<GLsizei>::max()) ||
        height > static_cast<uint32_t>(std::numeric_limits<GLsizei>::max()) || !texture_out ||
        pitch_bytes < static_cast<uint64_t>(width) * 4u || pitch_bytes % 4u ||
        pitch_bytes / 4u > static_cast<uint32_t>(std::numeric_limits<GLint>::max()))
        return PROTEUS_GFX_OPENGL_INVALID_ARGUMENT;
    if (!make_current(renderer)) return PROTEUS_GFX_OPENGL_RENDER_ERROR;
    GLuint texture = 0;
    glGenTextures(1, &texture);
    glBindTexture(GL_TEXTURE_2D, texture);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glPixelStorei(GL_UNPACK_ROW_LENGTH, static_cast<GLint>(pitch_bytes / 4u));
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, static_cast<GLsizei>(width), static_cast<GLsizei>(height),
                 0, GL_RGBA, GL_UNSIGNED_BYTE, pixels);
    glPixelStorei(GL_UNPACK_ROW_LENGTH, 0);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    if (glGetError() != GL_NO_ERROR || !texture) {
        if (texture) glDeleteTextures(1, &texture);
        return PROTEUS_GFX_OPENGL_RENDER_ERROR;
    }
    *texture_out = reinterpret_cast<void *>(static_cast<uintptr_t>(texture));
    return PROTEUS_GFX_OPENGL_OK;
}

extern "C" void proteus_gfx_opengl_destroy_texture(ProteusGfxOpenGL *renderer, void *texture_handle) {
    const GLuint texture = static_cast<GLuint>(reinterpret_cast<uintptr_t>(texture_handle));
    if (texture && make_current(renderer)) glDeleteTextures(1, &texture);
}

extern "C" ProteusGfxOpenGLResult proteus_gfx_opengl_draw_triangles_2d(
    ProteusGfxOpenGL *renderer, uint32_t width, uint32_t height, void *texture,
    const ProteusGfxVertex2D *vertices, uint32_t vertex_count,
    const uint32_t *indices, uint32_t index_count, uint32_t flags) try {
    if (!renderer || !width || !height || width > static_cast<uint32_t>(std::numeric_limits<GLsizei>::max()) ||
        height > static_cast<uint32_t>(std::numeric_limits<GLsizei>::max()) ||
        (flags & ~PROTEUS_GFX_OPENGL_BLEND) || !check_geometry(vertices, vertex_count, indices, index_count))
        return PROTEUS_GFX_OPENGL_INVALID_ARGUMENT;
    std::vector<GpuVertex> converted(vertex_count);
    for (uint32_t i = 0; i < vertex_count; ++i) {
        if (!std::isfinite(vertices[i].x) || !std::isfinite(vertices[i].y) ||
            !std::isfinite(vertices[i].u) || !std::isfinite(vertices[i].v))
            return PROTEUS_GFX_OPENGL_INVALID_ARGUMENT;
        converted[i] = {{vertices[i].x, vertices[i].y, 0.0f},
                        {vertices[i].u, vertices[i].v},
                        {vertices[i].rgba[0], vertices[i].rgba[1], vertices[i].rgba[2], vertices[i].rgba[3]}};
    }
    return bind_geometry(renderer, converted, indices, index_count, texture, flags, true, width, height, nullptr)
        ? PROTEUS_GFX_OPENGL_OK : PROTEUS_GFX_OPENGL_RENDER_ERROR;
} catch (...) {
    SDL_SetError("OpenGL 2D geometry allocation failed");
    return PROTEUS_GFX_OPENGL_RENDER_ERROR;
}

extern "C" ProteusGfxOpenGLResult proteus_gfx_opengl_draw_triangles_3d(
    ProteusGfxOpenGL *renderer, void *texture, const ProteusGfxVertex3D *vertices,
    uint32_t vertex_count, const uint32_t *indices, uint32_t index_count,
    const float mvp[16], uint32_t flags) try {
    if (!renderer || !mvp || (flags & ~PROTEUS_GFX_OPENGL_BLEND) ||
        !check_geometry(vertices, vertex_count, indices, index_count))
        return PROTEUS_GFX_OPENGL_INVALID_ARGUMENT;
    for (int i = 0; i < 16; ++i)
        if (!std::isfinite(mvp[i])) return PROTEUS_GFX_OPENGL_INVALID_ARGUMENT;
    std::vector<GpuVertex> converted(vertex_count);
    for (uint32_t i = 0; i < vertex_count; ++i) {
        if (!std::isfinite(vertices[i].x) || !std::isfinite(vertices[i].y) ||
            !std::isfinite(vertices[i].z) || !std::isfinite(vertices[i].u) || !std::isfinite(vertices[i].v))
            return PROTEUS_GFX_OPENGL_INVALID_ARGUMENT;
        converted[i] = {{vertices[i].x, vertices[i].y, vertices[i].z},
                        {vertices[i].u, vertices[i].v},
                        {vertices[i].rgba[0], vertices[i].rgba[1], vertices[i].rgba[2], vertices[i].rgba[3]}};
    }
    return bind_geometry(renderer, converted, indices, index_count, texture, flags, false,
                         renderer->active_width, renderer->active_height, mvp)
        ? PROTEUS_GFX_OPENGL_OK : PROTEUS_GFX_OPENGL_RENDER_ERROR;
} catch (...) {
    SDL_SetError("OpenGL 3D geometry allocation failed");
    return PROTEUS_GFX_OPENGL_RENDER_ERROR;
}
