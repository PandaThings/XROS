#include "xros/services/permission_manager.hpp"
#include "xros/services/event_bus.hpp"
#include "xros/hal/logger.hpp"

namespace xros {
namespace services {

PermissionManager& PermissionManager::get() {
    static PermissionManager instance;
    return instance;
}

bool PermissionManager::initialize() {
    std::lock_guard<std::mutex> lock(m_mutex);
    // Core system services get automatic grants
    std::string sysApp = "system.xros.shell";
    m_permissions[sysApp][PermissionScope::Camera] = PermissionState::Granted;
    m_permissions[sysApp][PermissionScope::Microphone] = PermissionState::Granted;
    m_permissions[sysApp][PermissionScope::Sensors] = PermissionState::Granted;
    m_permissions[sysApp][PermissionScope::Location] = PermissionState::Granted;
    m_permissions[sysApp][PermissionScope::Network] = PermissionState::Granted;
    m_permissions[sysApp][PermissionScope::SystemControl] = PermissionState::Granted;

    hal::Logger::get().info("PermissionManager", "PermissionManager initialized with system defaults.");
    return true;
}

bool PermissionManager::start() { return true; }
void PermissionManager::stop() {}

std::string PermissionManager::scopeToString(PermissionScope scope) const {
    switch (scope) {
        case PermissionScope::Camera:        return "Camera";
        case PermissionScope::Microphone:    return "Microphone";
        case PermissionScope::Sensors:       return "Sensors";
        case PermissionScope::Location:      return "Location";
        case PermissionScope::Network:       return "Network";
        case PermissionScope::SystemControl: return "SystemControl";
        default:                             return "Unknown";
    }
}

PermissionState PermissionManager::checkPermission(const std::string& appId, PermissionScope scope) const {
    std::lock_guard<std::mutex> lock(m_mutex);
    auto appIt = m_permissions.find(appId);
    if (appIt != m_permissions.end()) {
        auto scopeIt = appIt->second.find(scope);
        if (scopeIt != appIt->second.end()) {
            return scopeIt->second;
        }
    }
    return PermissionState::Prompt; // Default to prompt for unconfigured permissions
}

void PermissionManager::grantPermission(const std::string& appId, PermissionScope scope) {
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        m_permissions[appId][scope] = PermissionState::Granted;
    }
    hal::Logger::get().info("PermissionManager", "Granted " + scopeToString(scope) + " permission to: " + appId);
    EventBus::get().publish(EventType::AppStateChanged, "PermissionManager", "Granted:" + appId + ":" + scopeToString(scope));
}

void PermissionManager::denyPermission(const std::string& appId, PermissionScope scope) {
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        m_permissions[appId][scope] = PermissionState::Denied;
    }
    hal::Logger::get().warning("PermissionManager", "Denied " + scopeToString(scope) + " permission to: " + appId);
    EventBus::get().publish(EventType::AppStateChanged, "PermissionManager", "Denied:" + appId + ":" + scopeToString(scope));
}

} // namespace services
} // namespace xros
