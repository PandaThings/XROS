#pragma once
// ─────────────────────────────────────────────────────────────────────────────
// RenderManager — bgfx rendering layer
// ─────────────────────────────────────────────────────────────────────────────
// Wraps bgfx initialisation, frame management, and shader loading.
// The shell never calls bgfx directly — everything goes through here,
// keeping the rendering implementation replaceable.
// ─────────────────────────────────────────────────────────────────────────────

#include <bgfx/bgfx.h>
#include <cstdint>
#include <string>

namespace xros {

struct RenderStats {
    float    fps        = 0.0f;
    float    frameMs    = 0.0f;
    uint32_t drawCalls  = 0;
    uint64_t gpuMemory  = 0; // bytes
};

class RenderManager {
public:
    RenderManager()  = default;
    ~RenderManager() = default;

    // Initialise bgfx with the given native window handles.
    // Tries Vulkan first, falls back to OpenGL automatically.
    bool init(void* nwh, void* ndt, uint32_t width, uint32_t height);

    // Call once per frame before any draw calls.
    void beginFrame();

    // Advance frame counter and swap buffers.
    void endFrame();

    // Clean shutdown.
    void shutdown();

    // Load a compiled shader pair (Vulkan SPIRV + OpenGL GLSL) from embedded
    // C arrays. Selects the correct binary based on active renderer.
    bgfx::ProgramHandle loadShaderPair(
        const uint8_t* spirvVS, uint32_t spirvVSSize,
        const uint8_t* spirvFS, uint32_t spirvFSSize,
        const uint8_t* glslVS,  uint32_t glslVSSize,
        const uint8_t* glslFS,  uint32_t glslFSSize,
        const char*    name);

    // Resize the framebuffer (called on SDL resize events).
    void resize(uint32_t width, uint32_t height);

    // Accessors
    uint32_t    width()  const { return m_width; }
    uint32_t    height() const { return m_height; }
    RenderStats stats()  const { return m_stats; }
    bool        isVulkan()const{ return m_renderer == bgfx::RendererType::Vulkan; }

    // bgfx view IDs used by the shell
    // VIEW_BG (0) is owned by CameraBackground — renders first
    static constexpr bgfx::ViewId VIEW_3D = 1;
    static constexpr bgfx::ViewId VIEW_UI = 2;

private:
    uint32_t             m_width    = 1280;
    uint32_t             m_height   = 720;
    bgfx::RendererType::Enum m_renderer = bgfx::RendererType::Noop;
    RenderStats          m_stats;
    uint32_t             m_frameCount = 0;
    uint64_t             m_lastTime   = 0;
    bool                 m_initialised = false;
};

} // namespace xros
