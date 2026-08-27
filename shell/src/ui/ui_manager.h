#pragma once
// ─────────────────────────────────────────────────────────────────────────────
// UIManager — RmlUi integration and diagnostic overlay
// ─────────────────────────────────────────────────────────────────────────────

#include "render/render_manager.h"
#include "render/camera_background.h"
#include "xr/xr_session.h"
#include <bgfx/bgfx.h>
#include <RmlUi/Core.h>
#include <string>

namespace xros {

class UIManager {
public:
    UIManager()  = default;
    ~UIManager() = default;

    bool init(RenderManager& rm);
    void shutdown();

    // Build status lines from XR session, render stats, and camera feed.
    void updateStatus(const XRSession& xr, const RenderStats& stats, const CameraBackground& camera);

    // Toggle the bgfx diagnostics overlay (F1).
    void toggleDiagnostics();
    bool diagnosticsVisible() const { return m_showDiagnostics; }

    // Live AI Voice Caption and Action display
    void setVoiceCaption(const std::string& heardText, const std::string& actionResult = "");

    // Call each frame to render UI overlay.
    void render(uint32_t width, uint32_t height);

private:
    void renderDebugOverlay(uint32_t width, uint32_t height,
                            const RenderStats& stats,
                            const std::string& xrStatus);

    RenderManager*       m_rm              = nullptr;
    bool                 m_showDiagnostics = false;
    bool                 m_rmlInitialised  = false;
    std::string          m_xrStatus;
    RenderStats          m_lastStats;
    bgfx::ProgramHandle  m_uiProgram = BGFX_INVALID_HANDLE;

    // RmlUi context (one per display surface)
    Rml::Context*        m_rmlContext = nullptr;
    Rml::ElementDocument*m_doc        = nullptr;
    class RmlUiRenderInterface* m_renderInterface = nullptr;
    class RmlUiSystemInterface* m_systemInterface = nullptr;
};

} // namespace xros
