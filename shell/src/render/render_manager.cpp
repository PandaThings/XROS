#include "render_manager.h"
// bx/platform.h defines the BX_PLATFORM_* macros used below. bgfx/bgfx.h does
// NOT pull it in, and an undefined macro in #if silently evaluates to 0 — which
// would compile out the whole platformData block and leave bgfx without a
// window handle. Keep this include.
#include <bx/platform.h>
#include <SDL2/SDL_syswm.h>
#include <iostream>
#include <string>
#include <vector>

namespace xros {

bool RenderManager::init(SDL_Window* window, uint32_t width, uint32_t height) {
    m_width  = width;
    m_height = height;
    m_window = window; // Store window for swapping buffers

    SDL_SysWMinfo wmi;
    SDL_VERSION(&wmi.version);
    if (!SDL_GetWindowWMInfo(window, &wmi)) {
        std::cerr << "RenderManager: SDL_GetWindowWMInfo failed.\n";
        return false;
    }

    std::cout << "RenderManager: SDL Window Subsystem: " << wmi.subsystem << "\n";

    // bgfx creates and owns the GL/EGL (or Vulkan) context itself from the
    // native window handle, on its own render thread. Do not create an SDL GL
    // context here — two contexts on the same window is what broke this before.
    bgfx::Init init;
    init.resolution.width  = m_width;
    init.resolution.height = m_height;
    init.resolution.reset  = BGFX_RESET_VSYNC;
#ifdef XROS_DEBUG
    // Vulkan validation layers must actually be installed for this to succeed,
    // so only ask for them in debug builds.
    init.debug = true;
#endif

#if BX_PLATFORM_LINUX || BX_PLATFORM_BSD
    if (wmi.subsystem == SDL_SYSWM_WAYLAND) {
        std::cout << "RenderManager: Configuring for Wayland\n";
        init.platformData.ndt  = wmi.info.wl.display;
        init.platformData.nwh  = wmi.info.wl.surface;
        init.platformData.type = bgfx::NativeWindowHandleType::Wayland;
    } else if (wmi.subsystem == SDL_SYSWM_X11) {
        std::cout << "RenderManager: Configuring for X11\n";
        init.platformData.ndt  = wmi.info.x11.display;
        init.platformData.nwh  = (void*)(uintptr_t)wmi.info.x11.window;
        init.platformData.type = bgfx::NativeWindowHandleType::Default;
    } else {
        std::cerr << "RenderManager: Unsupported SDL window subsystem: "
                  << wmi.subsystem << "\n";
        return false;
    }
#elif BX_PLATFORM_WINDOWS
    init.platformData.nwh = wmi.info.win.window;
#elif BX_PLATFORM_OSX
    init.platformData.nwh = wmi.info.cocoa.window;
#else
#error "XROS: no platformData mapping for this platform (is bx/platform.h included?)"
#endif

    if (!init.platformData.nwh) {
        std::cerr << "RenderManager: No native window handle — cannot init bgfx.\n";
        return false;
    }

    // Prefer Vulkan (needed for the OpenXR path later), fall back to OpenGL.
    // XROS_RENDERER=opengl|vulkan overrides, which is handy inside a VM where
    // the Vulkan driver may be present but unusable.
    std::vector<bgfx::RendererType::Enum> candidates;
    if (const char* pref = SDL_getenv("XROS_RENDERER")) {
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
    
    // View 0: 3D Scene (clears color and depth)
    bgfx::setViewClear(VIEW_3D, BGFX_CLEAR_COLOR | BGFX_CLEAR_DEPTH, 0x1a1a1aff, 1.0f, 0);
    bgfx::setViewRect(VIEW_3D, 0, 0, bgfx::BackbufferRatio::Equal);
    bgfx::setViewName(VIEW_3D, "XROS 3D Scene");

    // View 1: UI overlay (does not clear, overlays on top of 3D)
    bgfx::setViewClear(VIEW_UI, BGFX_CLEAR_NONE);
    bgfx::setViewRect(VIEW_UI, 0, 0, bgfx::BackbufferRatio::Equal);
    bgfx::setViewMode(VIEW_UI, bgfx::ViewMode::Sequential); // draw strictly in order
    bgfx::setViewName(VIEW_UI, "XROS UI");

    m_initialised = true;
    m_lastTime = SDL_GetPerformanceCounter();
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
    bgfx::touch(VIEW_3D); // Ensure the view is cleared even if no draw calls are made
    
    // Stats calculation
    uint64_t now = SDL_GetPerformanceCounter();
    uint64_t freq = SDL_GetPerformanceFrequency();
    m_stats.frameMs = (float)(now - m_lastTime) * 1000.0f / (float)freq;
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
