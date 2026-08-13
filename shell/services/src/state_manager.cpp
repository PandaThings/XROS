#include "xros/services/state_manager.hpp"
#include "xros/services/event_bus.hpp"
#include "xros/hal/logger.hpp"

namespace xros {
namespace services {

static std::string stateToString(SystemState s) {
    switch (s) {
        case SystemState::Booting:      return "BOOTING";
        case SystemState::Initializing: return "INITIALIZING";
        case SystemState::Ready:        return "READY";
        case SystemState::Active:       return "ACTIVE";
        case SystemState::Suspended:    return "SUSPENDED";
        case SystemState::Locked:       return "LOCKED";
        case SystemState::Recovery:     return "RECOVERY";
        case SystemState::Shutdown:     return "SHUTDOWN";
        default:                        return "UNKNOWN";
    }
}

SystemStateManager& SystemStateManager::get() {
    static SystemStateManager instance;
    return instance;
}

SystemState SystemStateManager::getState() const {
    std::lock_guard<std::mutex> lock(m_mutex);
    return m_state;
}

std::string SystemStateManager::getStateString() const {
    return stateToString(getState());
}

bool SystemStateManager::setState(SystemState newState, const std::string& reason) {
    std::string oldStateStr, newStateStr;
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        if (m_state == newState) return true;

        oldStateStr = stateToString(m_state);
        m_state = newState;
        newStateStr = stateToString(m_state);
    }

    hal::Logger::get().info("StateManager", "System State Transition: " + oldStateStr + " -> " + newStateStr + " (Reason: " + reason + ")");
    EventBus::get().publish(EventType::SystemStateChanged, "StateManager", oldStateStr + "->" + newStateStr + " (" + reason + ")");
    return true;
}

} // namespace services
} // namespace xros
