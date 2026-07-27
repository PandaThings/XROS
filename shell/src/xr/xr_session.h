#pragma once
// ─────────────────────────────────────────────────────────────────────────────
// XRSession — OpenXR probe and session lifecycle
// ─────────────────────────────────────────────────────────────────────────────
// Handles:
//   • OpenXR instance creation
//   • System probe (HMD detection)
//   • Graceful fallback to development/simulation mode
//   • Session creation (Phase 2 enhancement: swapchain rendering)
// ─────────────────────────────────────────────────────────────────────────────

#include <openxr/openxr.h>
#include <string>
#include <vector>

namespace xros {

enum class XRMode {
    Hardware,    // Physical HMD detected and session created
    Simulation,  // No HMD — dev mode, renders to flat window
};

struct XRSystemInfo {
    std::string runtimeName;
    std::string runtimeVersion;
    std::string systemName;
    bool        handTrackingSupported = false;
    bool        eyeGazeSupported      = false;
};

class XRSession {
public:
    XRSession()  = default;
    ~XRSession() = default;

    // Initialise OpenXR. Never throws; falls back to simulation if no HMD.
    bool init();

    // Cleanly destroy the OpenXR instance.
    void shutdown();

    // Query current mode.
    XRMode      mode()       const { return m_mode; }
    bool        isHardware() const { return m_mode == XRMode::Hardware; }
    bool        isSimulation()const{ return m_mode == XRMode::Simulation; }

    // Discovered system info (populated on successful probe).
    const XRSystemInfo& systemInfo() const { return m_info; }

    // Human-readable status string for the diagnostic panel.
    std::string statusString() const;

private:
    bool probeSystem();
    std::string xrVersionString(XrVersion v) const;

    XrInstance   m_instance  = XR_NULL_HANDLE;
    XrSystemId   m_systemId  = XR_NULL_SYSTEM_ID;
    XRMode       m_mode      = XRMode::Simulation;
    XRSystemInfo m_info;
    bool         m_initialised = false;
};

} // namespace xros
