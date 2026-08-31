#include "xros_shell.h"
#include <iostream>
#include <chrono>
#include <ctime>
#include <glm/gtc/matrix_transform.hpp>

#include "xros/hal/diagnostics.hpp"
#include "xros/hal/logger.hpp"
#include "xros/services/services.hpp"
#include "xros/runtime/app_lifecycle_manager.hpp"
#include "xros/runtime/spatial_compositor.hpp"
#include "xros/ai/ai_service.hpp"
#include "xros/ai/action_engine.hpp"
#include "clock/clock_app.hpp"
#include "monitor/monitor_app.hpp"
#include "settings/settings_app.hpp"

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

    // 2. Register & Start XROS System Services (Phase 2 & Phase 4 UNI AI)
    services::SystemStateManager::get().setState(services::SystemState::Initializing, "Booting Services");
    auto& svcMgr = services::ServiceManager::get();
    svcMgr.registerService(std::shared_ptr<services::IService>(&services::SettingsManager::get(), [](services::IService*){}));
    svcMgr.registerService(std::shared_ptr<services::IService>(&services::PermissionManager::get(), [](services::IService*){}));
    svcMgr.registerService(std::shared_ptr<services::IService>(&services::NotificationManager::get(), [](services::IService*){}));
    svcMgr.registerService(std::shared_ptr<services::IService>(&services::ResourceManager::get(), [](services::IService*){}));
    svcMgr.registerService(std::shared_ptr<services::IService>(&services::IdentityManager::get(), [](services::IService*){}));
    svcMgr.registerService(std::shared_ptr<services::IService>(&ai::AIService::get(), [](services::IService*){}));
    svcMgr.startAllServices();

    // 3. Register & Launch XROS SDK Applications (Phase 3)
    runtime::SpatialCompositor::get().initialize();
    auto& appRuntime = runtime::AppLifecycleManager::get();
    auto clockApp = std::make_shared<apps::ClockApp>();
    auto monitorApp = std::make_shared<apps::SystemMonitorApp>();
    auto settingsApp = std::make_shared<apps::SettingsApp>();

    appRuntime.registerApp(clockApp);
    appRuntime.registerApp(monitorApp);
    appRuntime.registerApp(settingsApp);

    appRuntime.launchApp("com.aquesa.clock");
    appRuntime.launchApp("com.aquesa.systemmonitor");
    appRuntime.launchApp("com.aquesa.settings");

    runtime::SpatialCompositor::get().createWindow("com.aquesa.clock", 1.0f, 0.75f);
    runtime::SpatialCompositor::get().createWindow("com.aquesa.systemmonitor", 1.2f, 0.8f);

    // Log System Active State
    services::SystemStateManager::get().setState(services::SystemState::Active, "Runtime & Apps Live");
    services::NotificationManager::get().pushNotification("XROS Kernel", "System Ready", "Phase 3 SDK Applications & Spatial Compositor Online", services::NotificationPriority::Normal);

    // Print HAL diagnostics report to logger
    hal::Logger::get().info("XROSShell", "HAL & Services online. Diagnostic Report:\n" +
                                        hal::DiagnosticManager::get().generateFormattedReport());

    auto* display = hal::DeviceManager::get().getDisplayService();
    if (!display) {
        std::cerr << "Failed to get DisplayService from HAL.\n";
        return false;
    }

    // 2. Render Manager (bgfx)
    // Size bgfx to the window the HAL actually created, not to ShellConfig.
    // LinuxDisplay picks the desktop mode via SDL_GetDesktopDisplayMode, so on
    // any panel that is not exactly 1920x1080 the config values would leave the
    // backbuffer and every view rect mismatched against the real surface.
    const uint32_t surfaceW = display->width()  > 0 ? (uint32_t)display->width()  : m_cfg.windowWidth;
    const uint32_t surfaceH = display->height() > 0 ? (uint32_t)display->height() : m_cfg.windowHeight;
    std::cout << "XROSShell: Display surface " << surfaceW << "x" << surfaceH << "\n";

    if (!m_render.init(display->getNativeWindowHandle(), display->getNativeDisplayType(), surfaceW, surfaceH)) {
        std::cerr << "RenderManager failed to init.\n";
        return false;
    }

    // 3. Camera Background (soft-fail — no camera = black background)
    m_camera.init(m_render, "/dev/video0");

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
    } else if (ev.action == Action::LaunchSettings && ev.value > 0.5f) {
        ai::ActionIntent intent{ai::ActionType::LaunchApp, "com.aquesa.settings", ""};
        auto result = ai::ActionEngine::get().execute(intent, "com.aquesa.shell");
        m_ui.setVoiceCaption("Open settings", result.resultData);
        if (auto* audioSvc = hal::DeviceManager::get().getAudioService()) {
            audioSvc->speakText(result.resultData);
        }
    } else if (ev.action == Action::QueryBattery && ev.value > 0.5f) {
        ai::ActionIntent intent{ai::ActionType::QuerySystemResource, "battery", ""};
        auto result = ai::ActionEngine::get().execute(intent, "com.aquesa.shell");
        m_ui.setVoiceCaption("What is my battery level?", result.resultData);
        if (auto* audioSvc = hal::DeviceManager::get().getAudioService()) {
            audioSvc->speakText(result.resultData);
        }
    } else if (ev.action == Action::QueryTime && ev.value > 0.5f) {
        ai::ActionIntent intent{ai::ActionType::QuerySystemResource, "time", ""};
        auto result = ai::ActionEngine::get().execute(intent, "com.aquesa.shell");
        m_ui.setVoiceCaption("What time is it?", result.resultData);
        if (auto* audioSvc = hal::DeviceManager::get().getAudioService()) {
            audioSvc->speakText(result.resultData);
        }
    } else if (ev.action == Action::VoiceCommand && ev.value > 0.5f) {
        ai::ActionIntent intent{ai::ActionType::QueryHardwareStatus, "", ""};
        auto result = ai::ActionEngine::get().execute(intent, "com.aquesa.shell");
        m_ui.setVoiceCaption("Hey UNI, check system stats", result.resultData);
        if (auto* audioSvc = hal::DeviceManager::get().getAudioService()) {
            audioSvc->speakText(result.resultData);
        }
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

        // Update Systems & SDK Apps
        m_scene.update(dt);
        runtime::AppLifecycleManager::get().updateAllApps(dt);

        // Poll Live Microphone Audio & Voice STT Input
        if (auto* audioSvc = hal::DeviceManager::get().getAudioService()) {
            std::string spokenText;
            if (audioSvc->pollVoiceText(spokenText)) {
                m_ui.setVoiceCaption(spokenText, "UNI AI Thinking...");

                ai::AIRequest req;
                req.requestId = "voice_" + std::to_string(nowMs);
                req.input.hasText = true;
                req.input.text = spokenText;
                req.requiredCapabilities = {ai::AICapability::LocalCommand};

                ai::AIService::get().ask(req, [this, spokenText, audioSvc](const ai::AIResponse& resp) {
                    std::string actionSummary = resp.responseText;
                    if (!resp.actions.empty()) {
                        for (const auto& act : resp.actions) {
                            auto res = ai::ActionEngine::get().execute(act, "com.aquesa.shell");
                            if (res.success) {
                                actionSummary = res.resultData;
                            }
                        }
                    }
                    m_ui.setVoiceCaption(spokenText, actionSummary);
                    if (!actionSummary.empty()) {
                        audioSvc->speakText(actionSummary);
                    }
                });
            }
        }
        
        // Feed status to UI
        m_ui.updateStatus(m_xr, m_render.stats(), m_camera);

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

        // Camera passthrough layer (renders first, behind everything)
        m_camera.update();
        m_camera.render(m_render.width(), m_render.height());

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
    m_camera.shutdown();
    m_input.shutdown();
    m_xr.shutdown();
    m_render.shutdown();
    
    hal::DeviceManager::get().shutdown();
    
    m_shutdown = true;
}

} // namespace xros
