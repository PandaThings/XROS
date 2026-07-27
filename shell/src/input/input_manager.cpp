#include "input_manager.h"
#include <iostream>

namespace xros {

bool InputManager::init() {
    // SDL Input is already initialized by the main shell (SDL_INIT_EVENTS)
    return true;
}

void InputManager::shutdown() {
    m_listeners.clear();
}

bool InputManager::poll() {
    SDL_Event e;
    while (SDL_PollEvent(&e)) {
        if (e.type == SDL_QUIT) {
            dispatch(Action::Quit);
            return false; // Tell caller we are done
        }
        
        if (e.type == SDL_KEYDOWN && !e.key.repeat) {
            switch (e.key.keysym.sym) {
                case SDLK_ESCAPE: dispatch(Action::Quit); return false;
                case SDLK_F1:     dispatch(Action::ToggleDiagnostics, 1.0f); break;
                
                // Basic dev navigation mapping
                case SDLK_UP:     dispatch(Action::NavigateUp, 1.0f); break;
                case SDLK_DOWN:   dispatch(Action::NavigateDown, 1.0f); break;
                case SDLK_LEFT:   dispatch(Action::NavigateLeft, 1.0f); break;
                case SDLK_RIGHT:  dispatch(Action::NavigateRight, 1.0f); break;
                case SDLK_RETURN: dispatch(Action::Select, 1.0f); break;
                case SDLK_BACKSPACE: dispatch(Action::Back, 1.0f); break;
            }
        }
        
        if (e.type == SDL_KEYUP) {
            // Can dispatch key-up events here if UI requires it (value = 0.0f)
        }
        
        if (e.type == SDL_MOUSEMOTION) {
            m_mouseX = e.motion.x;
            m_mouseY = e.motion.y;
            // Future: raycast mouse for dev-mode spatial picking
        }
    }
    return true;
}

void InputManager::dispatch(Action action, float value) {
    InputEvent ev{action, value};
    for (auto& cb : m_listeners) {
        cb(ev);
    }
}

} // namespace xros
