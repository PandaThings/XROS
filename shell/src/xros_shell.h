#pragma once
// ─────────────────────────────────────────────────────────────────────────────
// XROSShell — top-level shell orchestrator
// ─────────────────────────────────────────────────────────────────────────────

#include "render/render_manager.h"
#include "render/camera_background.h"
#include "xr/xr_session.h"
#include "scene/scene_manager.h"
#include "ui/ui_manager.h"
#include "input/input_manager.h"

#include "xros/hal/device_manager.hpp"
#include <cstdint>
#include <string>

namespace xros {

struct ShellConfig {
    uint32_t    windowWidth  = 1280;
    uint32_t    windowHeight = 720;
    bool        fullscreen   = false;
    std::string logPath      = "/var/log/xros/shell.log";
    bool        verbose      = false;
};

class XROSShell {
public:
    explicit XROSShell(const ShellConfig& cfg);
    ~XROSShell();

    // Returns 0 on clean exit, non-zero on error.
    int run();

private:
    bool initSubsystems();
    void mainLoop();
    void shutdown();

    void onInput(const InputEvent& ev);

    // Compute camera view/proj for the current frame.
    void buildCamera(glm::mat4& view, glm::mat4& proj) const;

    ShellConfig     m_cfg;
    bool            m_running   = false;
    bool            m_shutdown  = false;

    RenderManager     m_render;
    CameraBackground  m_camera;   // USB passthrough (soft-fails if no device)
    XRSession         m_xr;
    SceneManager      m_scene;
    UIManager         m_ui;
    InputManager      m_input;
};

} // namespace xros
