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
    // 1. Initialize HAL
    if (!hal::DeviceManager::get().initialize()) {
        std::cerr << "Failed to initialize HAL DeviceManager.\n";
        return false;
    }

    auto* display = hal::DeviceManager::get().getDisplayService();
    if (!display) {
        std::cerr << "Failed to get DisplayService from HAL.\n";
        return false;
    }

    // 2. Render Manager (bgfx)
    if (!m_render.init(display->getNativeWindowHandle(), display->getNativeDisplayType(), m_cfg.windowWidth, m_cfg.windowHeight)) {
        std::cerr << "RenderManager failed to init.\n";
        return false;
    }

    // 3. XR Session (OpenXR)
    m_xr.init(); // Soft fail -> goes into dev/simulation mode

    // 4. Input Manager
    if (!m_input.init()) return false;
    m_input.addListener([this](const InputEvent& ev) { onInput(ev); });

    // 5. Scene Manager
    if (!m_scene.init(m_render)) return false;

    // 6. UI Manager
    if (!m_ui.init(m_render)) return false;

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
    auto* timeService = hal::DeviceManager::get().getTimeService();
    uint64_t lastTimeMs = timeService ? timeService->getMonotonicTimeMs() : 0;

    while (m_running && !m_shutdown) {
        // Time delta
        uint64_t nowMs = timeService ? timeService->getMonotonicTimeMs() : 0;
        float dt = (nowMs - lastTimeMs) / 1000.0f;
        lastTimeMs = nowMs;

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
    
    hal::DeviceManager::get().shutdown();
    
    m_shutdown = true;
}

} // namespace xros
