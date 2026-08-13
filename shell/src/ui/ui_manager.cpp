#include "ui_manager.h"
#include "scene/scene_manager.h"
#include "scene/spatial_panel.h" // For M2 we pipe text here
#include "rmlui_render_interface.h"
#include "rmlui_system_interface.h"
#include <iostream>
#include <sstream>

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

    // Load the main UI document from the assets directory
    m_doc = m_rmlContext->LoadDocument("/opt/xros/assets/ui/main.rml");
    if (m_doc) {
        m_doc->Show();
        std::cout << "UIManager: Loaded main.rml document.\n";
    } else {
        std::cerr << "UIManager: Warning — could not load main.rml (file may not exist yet).\n";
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

void UIManager::updateStatus(const XRSession& xr, const RenderStats& stats, const CameraBackground& camera) {
    m_lastStats = stats;
    m_xrStatus = xr.statusString();

    // Push live data into RmlUi document elements
    if (m_rmlContext && m_doc) {
        if (auto* el = m_doc->GetElementById("xr-status")) {
            el->SetInnerRML(m_xrStatus.c_str());
        }
        if (auto* el = m_doc->GetElementById("fps-counter")) {
            char buf[32];
            std::snprintf(buf, sizeof(buf), "%.1f", stats.fps);
            el->SetInnerRML(buf);
        }
        if (auto* el = m_doc->GetElementById("frame-time")) {
            char buf[32];
            std::snprintf(buf, sizeof(buf), "%.2f ms", stats.frameMs);
            el->SetInnerRML(buf);
        }
        if (auto* el = m_doc->GetElementById("cam-status")) {
            el->SetInnerRML(camera.statusString().c_str());
        }
        if (auto* el = m_doc->GetElementById("cam-frames")) {
            char buf[32];
            std::snprintf(buf, sizeof(buf), "%u", camera.frameCount());
            el->SetInnerRML(buf);
        }
    }

    // Hardware debug text overlay (always visible via bgfx text layer)
    bgfx::dbgTextClear();
    bgfx::dbgTextPrintf(1, 1, 0x0f, "[AQUESA XROS HARDWARE DEBUGGER]");
    bgfx::dbgTextPrintf(1, 2, 0x0e, "Camera: %s", camera.statusString().c_str());
    bgfx::dbgTextPrintf(1, 3, 0x0a, "Camera Dequeues: %u frames", camera.frameCount());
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
