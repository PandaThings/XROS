#include "ui_manager.h"
#include "scene/scene_manager.h"
#include "scene/spatial_panel.h" // For M2 we pipe text here
#include <iostream>
#include <sstream>

namespace xros {

bool UIManager::init(RenderManager& rm) {
    m_rm = &rm;
    // RmlUi init is bypassed for M2 (simulated via SpatialPanel text)
    // We keep the architecture in place for M3 integration.
    std::cout << "UIManager: Initialized (RmlUi stub for M2).\n";
    return true;
}

void UIManager::shutdown() {
    // Cleanup RmlUi when implemented
}

void UIManager::toggleDiagnostics() {
    m_showDiagnostics = !m_showDiagnostics;
}

void UIManager::updateStatus(const XRSession& xr, const RenderStats& stats) {
    m_lastStats = stats;
    m_xrStatus = xr.statusString();
    
    // For M2, we feed lines directly to the scene panel's debug output
    // In M3 this goes to RmlUi document elements
}

void UIManager::render(uint32_t width, uint32_t height) {
    if (m_showDiagnostics) {
        renderDebugOverlay(width, height, m_lastStats, m_xrStatus);
    }
}

void UIManager::renderDebugOverlay(uint32_t width, uint32_t height,
                                   const RenderStats& stats,
                                   const std::string& xrStatus) 
{
    bgfx::dbgTextPrintf(2, 2, 0x0f, "XROS DIAGNOSTICS");
    bgfx::dbgTextPrintf(2, 4, 0x07, "FPS:        %.1f", stats.fps);
    bgfx::dbgTextPrintf(2, 5, 0x07, "Frame Time: %.2f ms", stats.frameMs);
    bgfx::dbgTextPrintf(2, 6, 0x07, "Draw Calls: %u", stats.drawCalls);
    bgfx::dbgTextPrintf(2, 7, 0x07, "GPU Memory: %.1f MB", (float)stats.gpuMemory / (1024.0f * 1024.0f));
    
    uint8_t color = (xrStatus.find("HARDWARE") != std::string::npos) ? 0x0a : 0x0e;
    bgfx::dbgTextPrintf(2, 9, color, "XR Mode: %s", xrStatus.c_str());
    
    bgfx::dbgTextPrintf(2, 11, 0x08, "Press F1 to hide.");
}

} // namespace xros
