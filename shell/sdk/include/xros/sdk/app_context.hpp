#pragma once

#include "xros/services/services.hpp"
#include "xros/hal/device_manager.hpp"

namespace xros {
namespace sdk {

class AppContext {
public:
    AppContext(const std::string& appId) : m_appId(appId) {}

    std::string getAppId() const { return m_appId; }

    // Controlled SDK API accessors
    bool pushNotification(const std::string& title, const std::string& message, services::NotificationPriority priority = services::NotificationPriority::Normal) {
        if (services::PermissionManager::get().checkPermission(m_appId, services::PermissionScope::SystemControl) == services::PermissionState::Denied) {
            return false;
        }
        services::NotificationManager::get().pushNotification(m_appId, title, message, priority);
        return true;
    }

    std::string getSetting(const std::string& key, const std::string& defaultVal = "") const {
        return services::SettingsManager::get().getString(key, defaultVal);
    }

    void setSetting(const std::string& key, const std::string& val) {
        services::SettingsManager::get().setString(key, val);
    }

    services::ResourceStats getSystemResources() const {
        return services::ResourceManager::get().getStats();
    }

    bool getImuOrientation(float& x, float& y, float& z, float& w) const {
        if (services::PermissionManager::get().checkPermission(m_appId, services::PermissionScope::Sensors) == services::PermissionState::Denied) {
            return false;
        }
        if (auto* sensor = hal::DeviceManager::get().getSensorService()) {
            sensor->getOrientation(x, y, z, w);
            return true;
        }
        return false;
    }

private:
    std::string m_appId;
};

} // namespace sdk
} // namespace xros
