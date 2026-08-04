#include "input_manager.h"
#include <iostream>

namespace xros {

bool InputManager::init() {
    return true;
}

void InputManager::shutdown() {
    m_listeners.clear();
}

bool InputManager::poll() {
    auto* inputService = hal::DeviceManager::get().getInputService();
    if (!inputService) {
        return true;
    }

    hal::InputEvent e;
    while (inputService->pollEvent(e)) {
        if (e.action == hal::InputAction::Quit) {
            dispatch(Action::Quit);
            return false;
        }
        dispatch(e.action, e.value);
    }
    
    m_mouseX = inputService->getMouseX();
    m_mouseY = inputService->getMouseY();
    
    return true;
}

void InputManager::dispatch(Action action, float value) {
    InputEvent ev{action, value};
    for (auto& cb : m_listeners) {
        cb(ev);
    }
}

} // namespace xros
