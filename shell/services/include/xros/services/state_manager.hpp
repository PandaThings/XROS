#pragma once

#include <string>
#include <mutex>

namespace xros {
namespace services {

enum class SystemState {
    Booting,
    Initializing,
    Ready,
    Active,
    Suspended,
    Locked,
    Recovery,
    Shutdown
};

class SystemStateManager {
public:
    static SystemStateManager& get();

    SystemState getState() const;
    std::string getStateString() const;

    bool setState(SystemState newState, const std::string& reason = "");

private:
    SystemStateManager() = default;
    ~SystemStateManager() = default;

    mutable std::mutex m_mutex;
    SystemState m_state = SystemState::Booting;
};

} // namespace services
} // namespace xros
