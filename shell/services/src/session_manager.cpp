#include "xros/services/session_manager.hpp"
#include "xros/services/event_bus.hpp"
#include "xros/hal/device_manager.hpp"
#include "xros/hal/logger.hpp"
#include <chrono>

namespace xros {
namespace services {

SessionManager::SessionManager() {
    m_activeUser.userId = "user_default";
    m_activeUser.displayName = "Aquesa User";
    m_activeUser.role = "Owner";
    m_activeUser.isAuthenticated = true;
    m_sessionStartTimeMs = std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::steady_clock::now().time_since_epoch()).count();
}

SessionManager& SessionManager::get() {
    static SessionManager instance;
    return instance;
}

UserProfile SessionManager::getActiveUser() const {
    std::lock_guard<std::mutex> lock(m_mutex);
    return m_activeUser;
}

bool SessionManager::startSession(const std::string& userId, const std::string& displayName) {
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        m_activeUser.userId = userId;
        m_activeUser.displayName = displayName;
        m_activeUser.isAuthenticated = true;
        m_sessionStartTimeMs = std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::steady_clock::now().time_since_epoch()).count();
    }

    hal::Logger::get().info("SessionManager", "Started user session for: " + displayName + " (" + userId + ")");
    EventBus::get().publish(EventType::UserAuthenticated, "SessionManager", userId);
    return true;
}

void SessionManager::endSession() {
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        m_activeUser.isAuthenticated = false;
    }
    hal::Logger::get().info("SessionManager", "Ended user session.");
}

uint64_t SessionManager::getSessionDurationSeconds() const {
    std::lock_guard<std::mutex> lock(m_mutex);
    auto nowMs = std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::steady_clock::now().time_since_epoch()).count();
    return (nowMs > m_sessionStartTimeMs) ? (nowMs - m_sessionStartTimeMs) / 1000 : 0;
}

} // namespace services
} // namespace xros
