#pragma once
// ─────────────────────────────────────────────────────────────────────────────
// InputManager — Unified input abstraction
// ─────────────────────────────────────────────────────────────────────────────
// Sources:   SDL2 keyboard + mouse (dev/QEMU)
//            OpenXR controller actions (future: when HMD attached)
// Actions are source-agnostic so the scene/UI never depend on SDL2 directly.
// ─────────────────────────────────────────────────────────────────────────────

#include <SDL2/SDL.h>
#include <functional>
#include <vector>

namespace xros {

enum class Action {
    Quit,
    ToggleDiagnostics,
    NavigateUp,
    NavigateDown,
    NavigateLeft,
    NavigateRight,
    Select,
    Back,
};

struct InputEvent {
    Action action;
    float  value = 1.0f; // analogue: 0..1; digital: 0 or 1
};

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
