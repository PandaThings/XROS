#pragma once

namespace xros {
namespace hal {

// Note: Values match the existing input manager actions for compatibility during transition
enum class InputAction {
    Quit,
    ToggleDiagnostics,
    NavigateUp,
    NavigateDown,
    NavigateLeft,
    NavigateRight,
    Select,
    Back,
    VoiceCommand,
    LaunchSettings,
    QueryBattery,
    QueryTime,
};

struct InputEvent {
    InputAction action;
    float value = 1.0f;
};

class IInputService {
public:
    virtual ~IInputService() = default;

    virtual bool initialize() = 0;
    virtual void shutdown() = 0;

    // Polls for the next input event. Returns true if an event was retrieved.
    virtual bool pollEvent(InputEvent& event) = 0;

    // Direct state querying (for mouse/pointers)
    virtual int getMouseX() const = 0;
    virtual int getMouseY() const = 0;
};

} // namespace hal
} // namespace xros
