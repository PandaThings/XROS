#pragma once
// ─────────────────────────────────────────────────────────────────────────────
// InputManager — Unified input abstraction
// ─────────────────────────────────────────────────────────────────────────────
// Sources:   HAL InputService (which wraps SDL2 or evdev)
//            OpenXR controller actions (future: when HMD attached)
// Actions are source-agnostic so the scene/UI never depend on OS APIs directly.
// ─────────────────────────────────────────────────────────────────────────────

#include "xros/hal/device_manager.hpp"
#include <functional>
#include <vector>

namespace xros {

using Action = hal::InputAction;
using InputEvent = hal::InputEvent;

using InputCallback = std::function<void(const InputEvent&)>;

class InputManager {
public:
    InputManager()  = default;
    ~InputManager() = default;

    bool init();
    void shutdown();

    // Call every frame. Returns false when a Quit event is received.
    bool poll();

    // Register a listener for input events.
    void addListener(InputCallback cb) { m_listeners.push_back(std::move(cb)); }

    // Raw SDL2 mouse position (for UI hit-testing in dev mode).
    int mouseX() const { return m_mouseX; }
    int mouseY() const { return m_mouseY; }

private:
    void dispatch(Action action, float value = 1.0f);

    std::vector<InputCallback> m_listeners;
    bool m_quit    = false;
    int  m_mouseX  = 0;
    int  m_mouseY  = 0;
};

} // namespace xros
