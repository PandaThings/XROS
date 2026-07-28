#include "xros_shell.h"
#include <iostream>
#include <chrono>
#include <ctime>
#include <glm/gtc/matrix_transform.hpp>

namespace xros {

XROSShell::XROSShell(const ShellConfig& cfg) : m_cfg(cfg) {}

XROSShell::~XROSShell() {
    shutdown();
}

int XROSShell::run() {
    if (!initSubsystems()) {
        std::cerr << "Failed to initialize XROS Shell subsystems.\n";
        return 1;
    }

    m_running = true;
    mainLoop();
    shutdown();
    return 0;
}

bool XROSShell::initSubsystems() {
    if (!initSDL()) return false;

    // 1. Render Manager (bgfx)
    if (!m_render.init(m_window, m_cfg.windowWidth, m_cfg.windowHeight)) {
        std::cerr << "RenderManager failed to init.\n";
        return false;
    }

    // 2. XR Session (OpenXR)
    m_xr.init(); // Soft fail -> goes into dev/simulation mode

    // 3. Input Manager
    if (!m_input.init()) return false;
    m_input.addListener([this](const InputEvent& ev) { onInput(ev); });

    // 4. Scene Manager
    if (!m_scene.init(m_render)) return false;

    // 5. UI Manager
    if (!m_ui.init(m_render)) return false;

    return true;
}

bool XROSShell::initSDL() {
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_EVENTS) < 0) {
        std::cerr << "SDL_Init failed: " << SDL_GetError() << "\n";
        return false;
    }

    // No SDL_WINDOW_OPENGL and no SDL_GL_SetAttribute calls: bgfx creates its
    // own context (GL or Vulkan) from the native window handle and picks the
    // visual itself. Requesting a GL visual here would pin us to GL and can
    // conflict with bgfx's context on its render thread.
    uint32_t flags = SDL_WINDOW_SHOWN | SDL_WINDOW_RESIZABLE;
    if (m_cfg.fullscreen) flags |= SDL_WINDOW_FULLSCREEN_DESKTOP;

    m_window = SDL_CreateWindow(
        "XROS Shell",
        SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
        m_cfg.windowWidth, m_cfg.windowHeight,
        flags
    );

    if (!m_window) {
        std::cerr << "SDL_CreateWindow failed: " << SDL_GetError() << "\n";
        return false;
    }

    return true;
}

void XROSShell::onInput(const InputEvent& ev) {
    if (ev.action == Action::Quit) {
        m_running = false;
    } else if (ev.action == Action::ToggleDiagnostics && ev.value > 0.5f) {
        m_ui.toggleDiagnostics();
    }
}

void XROSShell::buildCamera(glm::mat4& view, glm::mat4& proj) const {
    // Basic fixed camera for dev mode (look slightly down at the grid)
    glm::vec3 eye = glm::vec3(0.0f, 1.5f, 2.5f);
    glm::vec3 at  = glm::vec3(0.0f, 1.0f, 0.0f);
    glm::vec3 up  = glm::vec3(0.0f, 1.0f, 0.0f);

    float aspect = (float)m_render.width() / (float)m_render.height();
    
    // glm perspective expects fov in radians
    proj = glm::perspective(glm::radians(60.0f), aspect, 0.1f, 100.0f);
    view = glm::lookAt(eye, at, up);
}

void XROSShell::mainLoop() {
    auto lastTime = std::chrono::high_resolution_clock::now();

    while (m_running && !m_shutdown) {
        // Time delta
        auto now = std::chrono::high_resolution_clock::now();
        float dt = std::chrono::duration<float>(now - lastTime).count();
        lastTime = now;

        // Poll Input
        if (!m_input.poll()) {
            m_running = false;
        }

        // Update Systems
        m_scene.update(dt);
        
        // Feed status to UI
        m_ui.updateStatus(m_xr, m_render.stats());

        // Push live clock to the top bar of the status panel
        if (auto* panel = m_scene.statusPanel()) {
            std::time_t t = std::time(nullptr);
            char timeBuf[32];
            std::strftime(timeBuf, sizeof(timeBuf), "%H:%M:%S", std::localtime(&t));
            panel->setLines({ std::string(timeBuf) });
        }

        // Render
        m_render.beginFrame();

        glm::mat4 view, proj;
        buildCamera(view, proj);

        m_scene.render(view, proj);
        m_ui.render(m_render.width(), m_render.height());

        m_render.endFrame();
    }
}

void XROSShell::shutdown() {
    if (m_shutdown) return;
    
    std::cout << "Shutting down XROS Shell...\n";
    m_ui.shutdown();
    m_scene.shutdown();
    m_input.shutdown();
    m_xr.shutdown();
    m_render.shutdown();
    
    if (m_window) {
        SDL_DestroyWindow(m_window);
        m_window = nullptr;
    }
    SDL_Quit();
    m_shutdown = true;
}

} // namespace xros
