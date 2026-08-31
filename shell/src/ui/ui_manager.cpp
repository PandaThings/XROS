#include "ui_manager.h"
#include "scene/scene_manager.h"
#include "scene/spatial_panel.h"
#include "rmlui_render_interface.h"
#include "rmlui_system_interface.h"
#include "xros/ai/ai_service.hpp"
#include "xros/hal/device_manager.hpp"
#include <iostream>
#include <sstream>
#include <cstdio>
#include <ctime>

#include "vs_ui.spirv.h"
#include "fs_ui.spirv.h"
#include "vs_ui.glsl.h"
#include "fs_ui.glsl.h"

namespace xros {

bool UIManager::init(RenderManager& rm) {
    m_rm = &rm;

    m_uiProgram = m_rm->loadShaderPair(
        vs_ui_spirv, sizeof(vs_ui_spirv),
        fs_ui_spirv, sizeof(fs_ui_spirv),
        vs_ui_glsl,  sizeof(vs_ui_glsl),
        fs_ui_glsl,  sizeof(fs_ui_glsl),
        "ui"
    );

    RmlUiRenderInterface::initVertexLayout();

    m_renderInterface = new RmlUiRenderInterface(m_uiProgram, RenderManager::VIEW_UI);
    m_systemInterface = new RmlUiSystemInterface();

    Rml::SetRenderInterface(m_renderInterface);
    Rml::SetSystemInterface(m_systemInterface);

    if (!Rml::Initialise()) {
        std::cerr << "UIManager: Failed to initialize RmlUi.\n";
        return false;
    }

    m_rmlContext = Rml::CreateContext("main", Rml::Vector2i(rm.width(), rm.height()));
    if (!m_rmlContext) {
        std::cerr << "UIManager: Failed to create RmlUi context.\n";
        return false;
    }

    // Load font from assets and register as fallback
    Rml::LoadFontFace("/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf", true);
    Rml::LoadFontFace("/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf", false);

    // Load the main UI document — try multiple paths so dev mode works without /opt/xros
    const std::vector<std::string> rmlPaths = {
        "/opt/xros/assets/ui/main.rml",                          // Installed (ISO / production)
        "../assets/ui/main.rml",                                  // Relative to build dir
        "../../assets/ui/main.rml",                               // Two levels up from build
        "/home/parthi/Documents/Aquesa/XROS/shell/assets/ui/main.rml" // Dev fallback
    };
    for (const auto& path : rmlPaths) {
        m_doc = m_rmlContext->LoadDocument(path.c_str());
        if (m_doc) {
            m_doc->Show();
            std::cout << "UIManager: Loaded main.rml from: " << path << "\n";
            break;
        }
    }
    if (!m_doc) {
        std::cerr << "UIManager: Warning — could not load main.rml from any known path.\n";
    }

    m_rmlInitialised = true;
    std::cout << "UIManager: RmlUi Initialized.\n";
    return true;
}

void UIManager::shutdown() {
    if (m_rmlInitialised) {
        Rml::Shutdown();
        delete m_renderInterface;
        delete m_systemInterface;
        m_rmlInitialised = false;
    }
    if (bgfx::isValid(m_uiProgram)) {
        bgfx::destroy(m_uiProgram);
        m_uiProgram = BGFX_INVALID_HANDLE;
    }
}

void UIManager::toggleDiagnostics() {
    m_showDiagnostics = !m_showDiagnostics;
}

void UIManager::setVoiceCaption(const std::string& heardText, const std::string& actionResult) {
    if (m_rmlContext && m_doc) {
        if (auto* el = m_doc->GetElementById("ai-prompt-text")) {
            std::string promptStr = "🎙️ Hearing: \"" + heardText + "\"";
            el->SetInnerRML(promptStr.c_str());
        }
        if (!actionResult.empty()) {
            if (auto* el = m_doc->GetElementById("ai-caption-text")) {
                std::string captionStr = "⚡ Action Executed: " + actionResult;
                el->SetInnerRML(captionStr.c_str());
            }
        }
    }
}

void UIManager::updateStatus(const XRSession& xr, const RenderStats& stats, const CameraBackground& camera) {
    m_lastStats = stats;
    m_xrStatus = xr.statusString();

    // Push live data into RmlUi document elements
    if (m_rmlContext && m_doc) {
        // Clock
        if (auto* el = m_doc->GetElementById("hud-clock")) {
            std::time_t t = std::time(nullptr);
            char buf[32];
            std::strftime(buf, sizeof(buf), "%H:%M:%S", std::localtime(&t));
            el->SetInnerRML(buf);
        }
        // Battery & Temp
        auto* powerSvc = hal::DeviceManager::get().getPowerService();
        if (powerSvc) {
            if (auto* el = m_doc->GetElementById("hud-battery")) {
                char buf[32];
                snprintf(buf, sizeof(buf), "%d%%", powerSvc->getBatteryPercentage());
                el->SetInnerRML(buf);
            }
            if (auto* el = m_doc->GetElementById("hud-temp")) {
                char buf[32];
                snprintf(buf, sizeof(buf), "%d°C", static_cast<int>(powerSvc->getCpuTemperature()));
                el->SetInnerRML(buf);
            }
        }
        // FPS
        if (auto* el = m_doc->GetElementById("fps-counter")) {
            char buf[32];
            snprintf(buf, sizeof(buf), "%.1f", stats.fps);
            el->SetInnerRML(buf);
        }
        // AI State
        if (auto* el = m_doc->GetElementById("hud-ai-status")) {
            std::string aiStateStr = "UNI AI: " + ai::to_string(ai::AIService::get().getState());
            el->SetInnerRML(aiStateStr.c_str());
        }
        // Audio / Mic Level Indicator
        auto* audioSvc = hal::DeviceManager::get().getAudioService();
        if (audioSvc) {
            if (auto* el = m_doc->GetElementById("voice-indicator")) {
                int levelPct = static_cast<int>(audioSvc->getMicAudioLevel() * 100.0f * 4.0f);
                if (levelPct > 100) levelPct = 100;
                char buf[64];
                snprintf(buf, sizeof(buf), "🎙️ MIC: %d%%", levelPct);
                el->SetInnerRML(buf);
            }
        }
        // Backward compatibility elements
        if (auto* el = m_doc->GetElementById("xr-status")) {
            el->SetInnerRML(m_xrStatus.c_str());
        }
        if (auto* el = m_doc->GetElementById("cam-status")) {
            el->SetInnerRML(camera.statusString().c_str());
        }
        if (auto* el = m_doc->GetElementById("cam-frames")) {
            char buf[32];
            snprintf(buf, sizeof(buf), "%u", camera.frameCount());
            el->SetInnerRML(buf);
        }
    }

    // Hardware debug text overlay (bgfx text layer)
    bgfx::dbgTextClear();
    bgfx::dbgTextPrintf(1, 1, 0x0f, "[AQUESA XROS HARDWARE DEBUGGER]");
    bgfx::dbgTextPrintf(1, 2, 0x0e, "Camera: %s", camera.statusString().c_str());
    bgfx::dbgTextPrintf(1, 3, 0x0a, "Camera Dequeues: %u frames", camera.frameCount());
    if (auto* audioSvc = hal::DeviceManager::get().getAudioService()) {
        bgfx::dbgTextPrintf(1, 4, 0x0b, "Audio Subsystem: %s", audioSvc->getAudioDiagnosticString().c_str());
    }
}

void UIManager::render(uint32_t width, uint32_t height) {
    if (m_rmlInitialised && m_rmlContext) {
        if (m_rmlContext->GetDimensions().x != width || m_rmlContext->GetDimensions().y != height) {
            m_rmlContext->SetDimensions(Rml::Vector2i(width, height));
        }
        
        m_renderInterface->UpdateProjection(width, height);
        m_rmlContext->Update();
        m_rmlContext->Render();
    }

    if (m_showDiagnostics) {
        renderDebugOverlay(width, height, m_lastStats, m_xrStatus);
    }
}

void UIManager::renderDebugOverlay(uint32_t width, uint32_t height,
                                   const RenderStats& stats,
                                   const std::string& xrStatus) 
{
    // Old bgfx ascii overlay removed; diagnostics are now in the RmlUi document
}

} // namespace xros
