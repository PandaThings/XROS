#include "render_manager.h"
// bx/platform.h defines the BX_PLATFORM_* macros used below. bgfx/bgfx.h does
// NOT pull it in, and an undefined macro in #if silently evaluates to 0 — which
// would compile out the whole platformData block and leave bgfx without a
// window handle. Keep this include.
#include <bx/platform.h>
#include "xros/hal/device_manager.hpp"
#include <iostream>
#include <string>
#include <vector>

namespace xros {

bool RenderManager::init(void* nwh, void* ndt, uint32_t width, uint32_t height) {
    m_width  = width;
    m_height = height;

    bgfx::Init init;
    init.resolution.width  = m_width;
    init.resolution.height = m_height;
    init.resolution.reset  = BGFX_RESET_VSYNC;
#ifdef XROS_DEBUG
    init.debug = true;
#endif

    init.platformData.nwh = nwh;
    init.platformData.ndt = ndt;

    if (!init.platformData.nwh) {
        std::cerr << "RenderManager: No native window handle — cannot init bgfx.\n";
        return false;
    }

    // Prefer Vulkan (needed for the OpenXR path later), fall back to OpenGL.
    // XROS_RENDERER=opengl|vulkan overrides, which is handy inside a VM where
    // the Vulkan driver may be present but unusable.
    std::vector<bgfx::RendererType::Enum> candidates;
    if (const char* pref = std::getenv("XROS_RENDERER")) {
        if (std::string(pref) == "opengl") candidates = {bgfx::RendererType::OpenGL};
        else if (std::string(pref) == "vulkan") candidates = {bgfx::RendererType::Vulkan};
    }
    if (candidates.empty()) {
        candidates = {bgfx::RendererType::Vulkan, bgfx::RendererType::OpenGL};
    }

    bool ok = false;
    for (auto type : candidates) {
        init.type = type;
        std::cout << "RenderManager: Trying renderer "
                  << bgfx::getRendererName(type) << "...\n";
        if (bgfx::init(init)) { ok = true; break; }
        std::cerr << "RenderManager: " << bgfx::getRendererName(type)
                  << " init failed.\n";
    }
    if (!ok) {
        std::cerr << "RenderManager: Failed to initialize bgfx (all renderers failed).\n";
        return false;
    }

    m_renderer = bgfx::getRendererType();
    std::cout << "RenderManager: Initialized with renderer: " << bgfx::getRendererName(m_renderer) << "\n";

    // Debug text configuration
    bgfx::setDebug(BGFX_DEBUG_TEXT);
    
    // VIEW_3D (1): 3D scene — does NOT clear color (camera BG layer owns that)
    bgfx::setViewClear(VIEW_3D, BGFX_CLEAR_DEPTH, 0x00000000, 1.0f, 0);
    bgfx::setViewRect(VIEW_3D, 0, 0, bgfx::BackbufferRatio::Equal);
    bgfx::setViewName(VIEW_3D, "XROS 3D Scene");

    // VIEW_UI (2): UI overlay (no clear, draws on top)
    bgfx::setViewClear(VIEW_UI, BGFX_CLEAR_NONE);
    bgfx::setViewRect(VIEW_UI, 0, 0, bgfx::BackbufferRatio::Equal);
    bgfx::setViewMode(VIEW_UI, bgfx::ViewMode::Sequential);
    bgfx::setViewName(VIEW_UI, "XROS UI");

    m_initialised = true;
    m_lastTime = hal::DeviceManager::get().getTimeService()->getMonotonicTimeUs();
    return true;
}

void RenderManager::resize(uint32_t width, uint32_t height) {
    if (width == m_width && height == m_height) return;
    m_width  = width;
    m_height = height;
    bgfx::reset(m_width, m_height, BGFX_RESET_VSYNC);
    bgfx::setViewRect(VIEW_3D, 0, 0, bgfx::BackbufferRatio::Equal);
    bgfx::setViewRect(VIEW_UI, 0, 0, bgfx::BackbufferRatio::Equal);
}

void RenderManager::beginFrame() {
    bgfx::touch(0);       // Ensure Camera BG view 0 clears and renders
    bgfx::touch(VIEW_3D); // Ensure 3D view 1 is touched
    
    // Stats calculation
    uint64_t now = hal::DeviceManager::get().getTimeService()->getMonotonicTimeUs();
    m_stats.frameMs = (float)(now - m_lastTime) / 1000.0f;
    if (m_stats.frameMs > 0.0f) {
        m_stats.fps = 1000.0f / m_stats.frameMs;
    }
    m_lastTime = now;
    
    const bgfx::Stats* bgfxStats = bgfx::getStats();
    m_stats.drawCalls = bgfxStats->numDraw;
    m_stats.gpuMemory = bgfxStats->gpuMemoryUsed;
}

void RenderManager::endFrame() {
    // bgfx::frame() presents the backbuffer itself. Do not also call
    // SDL_GL_SwapWindow — bgfx owns the context, on another thread.
    bgfx::frame();
    m_frameCount++;
}

void RenderManager::shutdown() {
    if (m_initialised) {
        bgfx::shutdown();
        m_initialised = false;
    }
}

bgfx::ProgramHandle RenderManager::loadShaderPair(
    const uint8_t* spirvVS, uint32_t spirvVSSize,
    const uint8_t* spirvFS, uint32_t spirvFSSize,
    const uint8_t* glslVS,  uint32_t glslVSSize,
    const uint8_t* glslFS,  uint32_t glslFSSize,
    const char*    name) 
{
    const uint8_t* vsData; uint32_t vsSize;
    const uint8_t* fsData; uint32_t fsSize;

    if (m_renderer == bgfx::RendererType::Vulkan) {
        vsData = spirvVS; vsSize = spirvVSSize;
        fsData = spirvFS; fsSize = spirvFSSize;
    } else {
        vsData = glslVS; vsSize = glslVSSize;
        fsData = glslFS; fsSize = glslFSSize;
    }

    const bgfx::Memory* memVS = bgfx::copy(vsData, vsSize);
    const bgfx::Memory* memFS = bgfx::copy(fsData, fsSize);

    bgfx::ShaderHandle vsh = bgfx::createShader(memVS);
    bgfx::setName(vsh, std::string(std::string(name) + "_vs").c_str());
    
    bgfx::ShaderHandle fsh = bgfx::createShader(memFS);
    bgfx::setName(fsh, std::string(std::string(name) + "_fs").c_str());

    // Program takes ownership of shaders and destroys them when destroyed.
    return bgfx::createProgram(vsh, fsh, true); 
}

} // namespace xros
